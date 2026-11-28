#pragma once
#include <Arduino.h>
#include <SPI.h>
#include <Adafruit_GFX.h>
#include <Adafruit_ST7789.h>

class DisplayManager {
public:
  DisplayManager();
  bool begin();
  void playBootAnimation();                         // bloqueante, só no boot
  void showMessage(const String& linha1, const String& linha2 = "");
  void showText(const String& text, bool wifiOk, long rssi, const String& footer = "");
  void showIP(const String& ip, bool wifiOk, long rssi);
  void updateStandbyAnimation(const char* line1, const char* line2);  // não bloqueante
  void setBrightness(uint8_t level);

private:
  Adafruit_ST7789 _tft;

  bool _inStandby = false;
  unsigned long _lastFrame = 0;
  int _x = 20, _y = 40, _dx = 2, _dy = 2;
  int _px = -1, _py = 0, _pw = 0, _ph = 0;   // retângulo anterior (para apagar)

  void leaveStandby();
  void drawStatusBar(bool wifiOk, long rssi);
  void drawStrawberry(int cx, int cy, int r);
};