#pragma once
#include <Arduino.h>
#include <WiFi.h>
#include <functional>

class WifiManager {
public:
  WifiManager(const char* ssid, const char* pass, int ledPin);
  void startConnect();                      // inicia conexão sem bloquear
  bool connect(unsigned long timeoutMs);   // bloqueante, usar só no boot
  void update();                           // chamar no loop()
  bool isConnected() const;
  void onChange(std::function<void(bool)> cb);

private:
  const char* _ssid;
  const char* _pass;
  int _led;
  bool _last = false;
  unsigned long _lastCheck = 0;
  unsigned long _lastLedToggle = 0;
  bool _ledState = false;
  std::function<void(bool)> _onChange;
};
