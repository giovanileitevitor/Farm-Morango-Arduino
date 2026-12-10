#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <functional>

struct SensorView {
  int status = 0;            // 0 = aguardando, 1 = ok, 2 = falha
  bool hasValue = false;     // existe algum valor para mostrar?
  float temperature = 0;
  float humidity = 0;
  float soilMoisture = 0;
  bool hasSoilValue = false;
  bool fanOn = false;
  bool waterOn = false;
  bool heaterOn = false;
};

class WebPortal {
public:
  using TextHandler = std::function<void(const String&)>;

  void begin();
  void update();                               // server.handleClient()
  void onText(TextHandler cb);                 // novo texto recebido
  void onActivity(std::function<void()> cb);   // acesso à página ou envio de texto
  void setCurrentText(const String& t);        // texto mostrado na página
  void setSensorData(const SensorView& v);     // dados do sensor para a página

private:
  WebServer _server{80};
  TextHandler _onText;
  std::function<void()> _onActivity;
  String _current;
  SensorView _sensor;

  String _buildPage();
  void _handleRoot();
  void _handleSend();
  void _handleControl();
  void _handleData();
};
