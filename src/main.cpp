#include <Arduino.h>
#include <ArduinoOTA.h>
#include "config.h"
#include "secrets.h"
#include "ota_secrets.h"
#include "display/DisplayManager.h"
#include "network/WifiManager.h"
#include "network/WebPortal.h"
#include "network/SupabaseClient.h"
#include "sensor/SensorManager.h"
#include "app/TextUtils.h"

DisplayManager display;
WifiManager    wifi(WIFI_SSID, WIFI_PASS, LED_PIN);
WebPortal      portal;
SensorManager  sensor(DHT_PIN, DHT11);
SupabaseClient supabase;

String textoAtual = NOME_PROJETO;
String mensagemWeb;
unsigned long ultimoEnvio = 0;
bool jaEnviou = false;

// Estado das saídas físicas dos relés dos atuadores.
bool aguaLigada = false;
bool ventoLigado = false;
bool aquecedorLigado = false;
bool cicloFanAtivo = false;
unsigned long inicioFaseFan = 0;
char standbyL2[32] = "";
char standbyL3[32] = "";
unsigned long ultimaAtualizacaoStandby = 0;
unsigned long ultimaAtualizacaoPortal = 0;
String standbyIp = "0.0.0.0";
bool otaIniciado = false;

void iniciarOta() {
  ArduinoOTA.setHostname("morango-farm");
  ArduinoOTA.setPort(3232);
  ArduinoOTA.setPassword(OTA_PASSWORD);
  ArduinoOTA.onStart([]() {
    Serial.println("[OTA] Atualizacao iniciada");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("[OTA] Atualizacao concluida; reiniciando");
  });
  ArduinoOTA.onError([](ota_error_t erro) {
    Serial.printf("[OTA] Erro: %u\n", static_cast<unsigned int>(erro));
  });
  ArduinoOTA.begin();
  otaIniciado = true;
  Serial.printf("[OTA] Pronto em %s.local (%s), porta 3232\n",
                ArduinoOTA.getHostname().c_str(), WiFi.localIP().toString().c_str());
}

void enviaLeitura() {
  FarmReading r = { sensor.temperature(), sensor.humidity(), aguaLigada, ventoLigado };
  supabase.send(r);
  ultimoEnvio = millis();
  jaEnviou = true;
}

void atualizaCicloFan() {
  if (!cicloFanAtivo) return;

  const unsigned long agora = millis();
  while (agora - inicioFaseFan >= FAN_CYCLE_INTERVAL) {
    inicioFaseFan += FAN_CYCLE_INTERVAL;
    ventoLigado = !ventoLigado;
    digitalWrite(FAN_RELAY_PIN, ventoLigado ? HIGH : LOW);
    jaEnviou = false;  // publica cada mudança de estado no próximo ciclo
  }
}

void atualizaTextoStandby() {
  if (sensor.hasLastValid()) {
    snprintf(standbyL2, sizeof(standbyL2), "Temp: %.1f C", sensor.lastTemperature());
    snprintf(standbyL3, sizeof(standbyL3), "Umidade: %.1f %%", sensor.lastHumidity());
  } else {
    snprintf(standbyL2, sizeof(standbyL2), "Temp: --.- C");
    snprintf(standbyL3, sizeof(standbyL3), "Umidade: --.- %%");
  }
}

void atualizaPortal() {
  SensorView v;
  v.fanOn = ventoLigado;
  v.waterOn = aguaLigada;
  v.heaterOn = aquecedorLigado;
  if (sensor.isFailing()) {
    v.status = 2;
    v.hasValue = sensor.hasLastValid();          // mostra a última leitura real, se houver
    v.temperature = sensor.lastTemperature();
    v.humidity = sensor.lastHumidity();
  } else if (sensor.hasData()) {
    v.status = 1;
    v.hasValue = true;
    v.temperature = sensor.temperature();        // média móvel
    v.humidity = sensor.humidity();
  } else {
    v.status = 0;                                // ainda aguardando a primeira leitura
  }
  portal.setSensorData(v);
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);
  digitalWrite(FAN_RELAY_PIN, LOW);
  pinMode(FAN_RELAY_PIN, OUTPUT);
  digitalWrite(WATER_RELAY_PIN, LOW);
  pinMode(WATER_RELAY_PIN, OUTPUT);
  digitalWrite(HEATER_RELAY_PIN, LOW);
  pinMode(HEATER_RELAY_PIN, OUTPUT);

  if (!display.begin()) {
    Serial.println("Falha ao iniciar o display SSD1306");
    while (true) {
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      delay(100);
    }
  }

  sensor.begin();
  wifi.startConnect();
  display.playBootAnimation();

  supabase.begin(SUPABASE_URL, SUPABASE_KEY);

  // O texto recebido pelo HTTP aparece no campo Mensagem Web do TFT.
  portal.onText([](const String& t) {
    String comando = t;
    comando.trim();
    comando.toUpperCase();

    bool estadoAlterado = false;
    if (comando == "FAN: ON") {
      // Inicia ou reinicia o ciclo: 30 s ligado, depois alterna a cada 30 s.
      cicloFanAtivo = true;
      inicioFaseFan = millis();
      if (!ventoLigado) {
        ventoLigado = true;
        digitalWrite(FAN_RELAY_PIN, HIGH);
        estadoAlterado = true;
      }
    } else if (comando == "FAN: OFF") {
      estadoAlterado = cicloFanAtivo || ventoLigado;
      cicloFanAtivo = false;
      ventoLigado = false;
      digitalWrite(FAN_RELAY_PIN, LOW);
    } else if (comando == "WATER: ON" && !aguaLigada) {
      aguaLigada = true;
      digitalWrite(WATER_RELAY_PIN, HIGH);
      estadoAlterado = true;
    } else if (comando == "WATER: OFF" && aguaLigada) {
      aguaLigada = false;
      digitalWrite(WATER_RELAY_PIN, LOW);
      estadoAlterado = true;
    } else if (comando == "HEATER: ON" && !aquecedorLigado) {
      aquecedorLigado = true;
      digitalWrite(HEATER_RELAY_PIN, HIGH);
      estadoAlterado = true;
    } else if (comando == "HEATER: OFF" && aquecedorLigado) {
      aquecedorLigado = false;
      digitalWrite(HEATER_RELAY_PIN, LOW);
      estadoAlterado = true;
    }

    textoAtual = TextUtils::semAcentos(t).substring(0, MAX_TEXTO);
    mensagemWeb = textoAtual;
    portal.setCurrentText(textoAtual);

    // Registra o novo estado no próximo ciclo de envio, sem esperar 5 minutos.
    if (estadoAlterado) jaEnviou = false;
  });

  portal.begin();
  portal.setCurrentText(textoAtual);
  atualizaTextoStandby();
  standbyIp = WiFi.localIP().toString();
  display.updateStandbyScreen(standbyL2, standbyL3, standbyIp,
                              WIFI_SSID, mensagemWeb, supabase.lastStatus(),
                              sensor.hasData() && !sensor.isFailing(), false,
                              ventoLigado, aguaLigada, aquecedorLigado);
  ultimaAtualizacaoStandby = millis();
}

void loop() {
  wifi.update();
  atualizaCicloFan();

  if (wifi.isConnected()) {
    if (!otaIniciado) iniciarOta();
    ArduinoOTA.handle();
  } else if (otaIniciado) {
    ArduinoOTA.end();
    otaIniciado = false;
  }

  portal.update();
  sensor.update();

  if (millis() - ultimaAtualizacaoPortal >= 1000) {
    ultimaAtualizacaoPortal = millis();
    atualizaPortal();
  }

  // Envio para o Supabase a cada 5 min (com leitura válida ou valores padrão em falha)
  if ((sensor.hasData() || sensor.isFailing()) && wifi.isConnected() &&
      (!jaEnviou || millis() - ultimoEnvio >= INTERVALO_ENVIO)) {
    enviaLeitura();
  }

  if (millis() - ultimaAtualizacaoStandby >= 1000) {
    ultimaAtualizacaoStandby = millis();
    atualizaTextoStandby();
    standbyIp = WiFi.localIP().toString();
  }
  display.updateStandbyScreen(standbyL2, standbyL3, standbyIp,
                              WIFI_SSID, mensagemWeb, supabase.lastStatus(),
                              sensor.hasData() && !sensor.isFailing(), false,
                              ventoLigado, aguaLigada, aquecedorLigado);
}
