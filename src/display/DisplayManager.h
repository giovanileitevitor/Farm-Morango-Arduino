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
  void updateStandbyScreen(const char* temperatureText, const char* humidityText,
                           const String& ip, const char* wifiSsid,
                           const String& webMessage, int apiStatus);

private:
  Adafruit_ST7789 _tft;

  bool _inStandby = false;
  String _standbyTemperature, _standbyHumidity, _standbyIp, _standbySsid, _standbyWebMessage;
  int _standbyApiStatus = -999;

  void drawStrawberry(int cx, int cy, int r);
  void drawThermometerIcon(int cx, int cy);
  void drawHumidityIcon(int cx, int cy);
  void drawWifiIcon(int cx, int cy);
  void drawApiStatusIcon(int statusCode);
};
