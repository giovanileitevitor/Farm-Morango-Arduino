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
                           const String& webMessage, int apiStatus,
                           bool fanOn, bool pumpOn, bool heaterOn);

private:
  Adafruit_ST7789 _tft;

  bool _inStandby = false;
  String _standbyTemperature, _standbyHumidity, _standbyIp, _standbySsid, _standbyWebMessage;
  int _standbyApiStatus = -999;
  bool _standbyFanOn = false;
  bool _standbyPumpOn = false;
  bool _standbyHeaterOn = false;
  uint8_t _animationFrame = 0;
  unsigned long _lastAnimationMs = 0;

  void drawStrawberry(int cx, int cy, int r);
  void drawThermometerIcon(int cx, int cy, uint8_t frame);
  void drawHumidityIcon(int cx, int cy, uint8_t frame);
  void drawSoilResistorIcon(int cx, int cy);
  void drawFanIcon(int cx, int cy, uint16_t color, uint8_t frame);
  void drawPumpIcon(int cx, int cy, uint16_t color, uint8_t frame);
  void drawFlameIcon(int cx, int cy, uint16_t color, uint8_t frame);
  void drawIndicatorRow(const char* temperatureText, const char* humidityText,
                        bool fanOn, bool pumpOn, bool heaterOn,
                        uint8_t frame, bool drawValues);
  void drawWifiIcon(int cx, int cy);
  void drawApiStatusIcon(int statusCode);
};
