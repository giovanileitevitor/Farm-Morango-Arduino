#include <Arduino.h>
#include "config.h"
#include "secrets.h"
#include "display/DisplayManager.h"
#include "network/WifiManager.h"
#include "network/WebPortal.h"
#include "network/SupabaseClient.h"
#include "sensor/SensorManager.h"
#include "app/StandbyManager.h"
#include "app/TextUtils.h"

DisplayManager display;
WifiManager    wifi(WIFI_SSID, WIFI_PASS, LED_PIN);
WebPortal      portal;
StandbyManager standby(TEMPO_STANDBY);
SensorManager  sensor(DHT_PIN, DHT11);
SupabaseClient supabase;

String textoAtual = NOME_PROJETO;
String ultimoRodape = "";
unsigned long ultimoEnvio = 0;
bool jaEnviou = false;

// Estados dos atuadores (ainda sem hardware ligado: seguem false)
bool aguaLigada = false;
bool ventoLigado = false;
char standbyL1[16] = "";
char standbyL2[16] = "";
unsigned long ultimoTextoStandby = 0;
unsigned long ultimaAtualizacaoPortal = 0;

String montaRodape() {
  char buf[32];
  if (sensor.isFailing()) {
    snprintf(buf, sizeof(buf), "SENSOR FALHOU %.0fC/%.0f%%", TEMP_PADRAO, UMID_PADRAO);
    return String(buf);
  }
  if (!sensor.hasData()) return "Sensor: aguardando";
  snprintf(buf, sizeof(buf), "T:%.1fC U:%.0f%% %s",
           sensor.temperature(), sensor.humidity(),
           supabase.lastStatus() == 201 ? "OK" : "--");
  return String(buf);
}

void redesenha() {
  ultimoRodape = montaRodape();
  display.showText(textoAtual, wifi.isConnected(), WiFi.RSSI(), ultimoRodape);
}

void enviaLeitura() {
  FarmReading r = { sensor.temperature(), sensor.humidity(), aguaLigada, ventoLigado };
  supabase.send(r);
  ultimoEnvio = millis();
  jaEnviou = true;
}

void atualizaTextoStandby() {
  if (sensor.hasLastValid()) {
    snprintf(standbyL1, sizeof(standbyL1), "T:%.1fC", sensor.lastTemperature());
    snprintf(standbyL2, sizeof(standbyL2), "U:%.0f%%", sensor.lastHumidity());
  } else {
    snprintf(standbyL1, sizeof(standbyL1), "ERRO SENSOR");
    snprintf(standbyL2, sizeof(standbyL2), "DHT11");
  }
}

void atualizaPortal() {
  SensorView v;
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

  if (!display.begin()) {
    Serial.println("Falha ao iniciar o display SSD1306");
    while (true) {
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      delay(100);
    }
  }

  sensor.begin();
  display.playBootAnimation();

  display.showMessage("Conectando ao WiFi...", WIFI_SSID);
  wifi.connect(20000);
  display.showIP(WiFi.localIP().toString(), wifi.isConnected(), WiFi.RSSI());
  delay(4000);

  supabase.begin(SUPABASE_URL, SUPABASE_KEY);

  // Ligações entre os módulos
  portal.onActivity([] { standby.registerActivity(); });
  portal.onText([](const String& t) {
    textoAtual = TextUtils::semAcentos(t).substring(0, MAX_TEXTO);
    portal.setCurrentText(textoAtual);
    redesenha();
  });
  wifi.onChange([](bool) { if (!standby.isActive()) redesenha(); });
  standby.onEnter([] {
    display.setBrightness(0x30);
    atualizaTextoStandby();
    ultimoTextoStandby = millis();
  });
  standby.onExit([]  { 
    display.setBrightness(0xCF); 
    redesenha(); 
  });

  portal.begin();
  portal.setCurrentText(textoAtual);
  redesenha();
  standby.registerActivity();
}

void loop() {
  portal.update();
  wifi.update();
  standby.update();
  sensor.update();

  if (millis() - ultimaAtualizacaoPortal >= 1000) {
    ultimaAtualizacaoPortal = millis();
    atualizaPortal();
  }

  // Envio para o Supabase a cada 10 s (com leitura válida ou valores padrão em falha)
  if ((sensor.hasData() || sensor.isFailing()) && wifi.isConnected() &&
      (!jaEnviou || millis() - ultimoEnvio >= INTERVALO_ENVIO)) {
    enviaLeitura();
  }

 if (standby.isActive()) {
    if (millis() - ultimoTextoStandby >= 1000) {   // atualiza o texto 1x por segundo
      ultimoTextoStandby = millis();
      atualizaTextoStandby();
    }
    display.updateStandbyAnimation(standbyL1, standbyL2);
  } else if (montaRodape() != ultimoRodape) {
    redesenha();
  }
}