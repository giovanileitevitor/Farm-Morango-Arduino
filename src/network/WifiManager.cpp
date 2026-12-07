#include "WifiManager.h"

WifiManager::WifiManager(const char* ssid, const char* pass, int ledPin)
  : _ssid(ssid), _pass(pass), _led(ledPin) {}

void WifiManager::startConnect() {
  pinMode(_led, OUTPUT);
  _ledState = false;
  _lastLedToggle = millis();
  digitalWrite(_led, LOW);

  WiFi.mode(WIFI_STA);
  WiFi.begin(_ssid, _pass);
  _last = isConnected();
  _lastCheck = millis();
}

bool WifiManager::connect(unsigned long timeoutMs) {
  startConnect();

  unsigned long inicio = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - inicio < timeoutMs) {
    delay(250);
    Serial.print(".");
  }
  Serial.println();

  _last = isConnected();
  _ledState = false;
  digitalWrite(_led, LOW);
  _lastLedToggle = millis();
  return _last;
}

void WifiManager::update() {
  bool agora = isConnected();
  unsigned long now = millis();

  // Pisca o LED azul em intervalos de 500 ms enquanto houver Wi-Fi.
  if (agora && now - _lastLedToggle >= 500) {
    _ledState = !_ledState;
    digitalWrite(_led, _ledState ? HIGH : LOW);
    _lastLedToggle = now;
  } else if (!agora && _ledState) {
    _ledState = false;
    digitalWrite(_led, LOW);
  }

  if (now - _lastCheck < 3000) return;
  _lastCheck = now;

  if (agora != _last) {
    _last = agora;
    if (_onChange) _onChange(agora);
  }

  if (!agora) {
    Serial.println("WiFi desconectado, reconectando...");
    WiFi.disconnect();
    WiFi.begin(_ssid, _pass);
  }
}

bool WifiManager::isConnected() const {
  return WiFi.status() == WL_CONNECTED;
}

void WifiManager::onChange(std::function<void(bool)> cb) {
  _onChange = cb;
}
