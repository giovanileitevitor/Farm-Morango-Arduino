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
  void updateStandbyScreen(const char* line1, const char* line2, const char* line3,
                           bool wifiOk, const String& ip, const char* wifiSsid);

private:
  Adafruit_ST7789 _tft;

  bool _inStandby = false;
  String _standbyLine1, _standbyLine2, _standbyLine3, _standbyIp, _standbySsid;
  bool _standbyWifiOk = false;
  unsigned long _lastAsteriskFrame = 0;
  uint16_t _asteriskAngle = 0;

  void drawStrawberry(int cx, int cy, int r);
  void drawRotatingAsterisk();
};
