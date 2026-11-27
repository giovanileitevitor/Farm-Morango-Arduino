#pragma once
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

class DisplayManager {
public:
  DisplayManager();
  bool begin();
  void playBootAnimation();                         // bloqueante, só no boot
  void showMessage(const String& linha1, const String& linha2 = "");
  void showText(const String& text, bool wifiOk, long rssi, const String& footer = "");
  void showIP(const String& ip, bool wifiOk, long rssi);
  void updateStandbyAnimation();                    // não bloqueante
  void setBrightness(uint8_t level);
  void updateStandbyAnimation(const char* line1, const char* line2);   // não bloqueante

private:
  Adafruit_SSD1306 _oled;

  // estado da animação de standby
  unsigned long _lastFrame = 0;
  int _x = 10, _y = 20, _dx = 1, _dy = 1;

  void drawStatusBar(bool wifiOk, long rssi);
  void drawStrawberry(int cx, int cy, int r);
  void drawTitle(int letters, int yAnim);
};