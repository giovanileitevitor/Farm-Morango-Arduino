#include <Arduino.h>
#include "config.h"
#include "secrets.h"
#include "display/DisplayManager.h"
#include "network/WifiManager.h"
#include "network/WebPortal.h"
#include "app/StandbyManager.h"
#include "app/TextUtils.h"

DisplayManager display;
WifiManager    wifi(WIFI_SSID, WIFI_PASS, LED_PIN);
WebPortal      portal;
StandbyManager standby(TEMPO_STANDBY);

String textoAtual = NOME_PROJETO;

void redesenha() {
  display.showText(textoAtual, wifi.isConnected(), WiFi.RSSI());
}

void setup() {
  Serial.begin(115200);
  pinMode(LED_PIN, OUTPUT);

  if (!display.begin()) {
    Serial.println("Falha ao iniciar o display SSD1306");
    while (true) {                       // pisca o LED rápido para sinalizar o erro
      digitalWrite(LED_PIN, !digitalRead(LED_PIN));
      delay(100);
    }
  }

  display.playBootAnimation();

  display.showMessage("Conectando ao WiFi...", WIFI_SSID);
  wifi.connect(20000);
  display.showIP(WiFi.localIP().toString(), wifi.isConnected(), WiFi.RSSI());
  delay(4000);

  // Ligações entre os módulos
  portal.onActivity([] { standby.registerActivity(); });
  portal.onText([](const String& t) {
    textoAtual = TextUtils::semAcentos(t).substring(0, MAX_TEXTO);
    portal.setCurrentText(textoAtual);
    redesenha();
  });
  wifi.onChange([](bool) { if (!standby.isActive()) redesenha(); });
  standby.onEnter([] { display.setBrightness(0x30); });
  standby.onExit([]  { display.setBrightness(0xCF); redesenha(); });

  portal.begin();
  portal.setCurrentText(textoAtual);
  redesenha();
  standby.registerActivity();            // zera o contador dos 30 s
}

void loop() {
  portal.update();
  wifi.update();
  standby.update();
  if (standby.isActive()) display.updateStandbyAnimation();
}