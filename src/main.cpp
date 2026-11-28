#include <Arduino.h>
#include "config.h"
#include "secrets.h"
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
unsigned long ultimoEnvio = 0;
bool jaEnviou = false;

// Estados dos atuadores (ainda sem hardware ligado: seguem false)
bool aguaLigada = false;
bool ventoLigado = false;
char standbyL1[32] = "Dados do sensor DHT11:";
char standbyL2[32] = "";
char standbyL3[32] = "";
unsigned long ultimaAtualizacaoStandby = 0;
unsigned long ultimaAtualizacaoPortal = 0;
String standbyIp = "0.0.0.0";
bool standbyWifiOk = false;

void enviaLeitura() {
  FarmReading r = { sensor.temperature(), sensor.humidity(), aguaLigada, ventoLigado };
  supabase.send(r);
  ultimoEnvio = millis();
  jaEnviou = true;
}

void atualizaTextoStandby() {
  if (sensor.hasLastValid()) {
    snprintf(standbyL1, sizeof(standbyL1), "Dados do sensor DHT11:");
    snprintf(standbyL2, sizeof(standbyL2), "Temp: %.1f C", sensor.lastTemperature());
    snprintf(standbyL3, sizeof(standbyL3), "Umidade: %.1f %%", sensor.lastHumidity());
  } else {
    snprintf(standbyL1, sizeof(standbyL1), "Dados do sensor DHT11:");
    snprintf(standbyL2, sizeof(standbyL2), "Temp: --.- C");
    snprintf(standbyL3, sizeof(standbyL3), "Umidade: --.- %%");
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

  wifi.connect(20000);

  supabase.begin(SUPABASE_URL, SUPABASE_KEY);

  // O texto recebido continua visível no portal; o TFT mantém a tela do sensor.
  portal.onText([](const String& t) {
    textoAtual = TextUtils::semAcentos(t).substring(0, MAX_TEXTO);
    portal.setCurrentText(textoAtual);
  });

  portal.begin();
  portal.setCurrentText(textoAtual);
  atualizaTextoStandby();
  standbyWifiOk = wifi.isConnected();
  standbyIp = WiFi.localIP().toString();
  display.updateStandbyScreen(standbyL1, standbyL2, standbyL3, standbyWifiOk, standbyIp, WIFI_SSID);
  ultimaAtualizacaoStandby = millis();
}

void loop() {
  portal.update();
  wifi.update();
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

  if (millis() - ultimaAtualizacaoStandby >= 1000) {
    ultimaAtualizacaoStandby = millis();
    atualizaTextoStandby();
    standbyWifiOk = wifi.isConnected();
    standbyIp = WiFi.localIP().toString();
  }
  display.updateStandbyScreen(standbyL1, standbyL2, standbyL3, standbyWifiOk, standbyIp, WIFI_SSID);
}
