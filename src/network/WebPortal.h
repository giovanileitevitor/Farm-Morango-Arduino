#pragma once
#include <Arduino.h>
#include <WebServer.h>
#include <functional>

class WebPortal {
public:
  using TextHandler = std::function<void(const String&)>;

  void begin();
  void update();                               // server.handleClient()
  void onText(TextHandler cb);                 // novo texto recebido
  void onActivity(std::function<void()> cb);   // qualquer acesso à página
  void setCurrentText(const String& t);        // texto mostrado na página

private:
  WebServer _server{80};
  TextHandler _onText;
  std::function<void()> _onActivity;
  String _current;

  String _buildPage();
  void _handleRoot();
  void _handleSend();
};