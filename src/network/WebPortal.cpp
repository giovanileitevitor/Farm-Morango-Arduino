#include "WebPortal.h"
#include "config.h"
#include "app/TextUtils.h"

void WebPortal::begin() {
  _server.on("/", HTTP_GET,   [this] { _handleRoot(); });
  _server.on("/enviar", HTTP_POST, [this] { _handleSend(); });
  _server.onNotFound([this] {
    _server.send(404, "text/plain", "Pagina nao encontrada");
  });
  _server.begin();
}

void WebPortal::update() {
  _server.handleClient();
}

void WebPortal::onText(TextHandler cb)            { _onText = cb; }
void WebPortal::onActivity(std::function<void()> cb) { _onActivity = cb; }
void WebPortal::setCurrentText(const String& t)   { _current = t; }

void WebPortal::_handleRoot() {
  if (_onActivity) _onActivity();
  _server.send(200, "text/html; charset=utf-8", _buildPage());
}

void WebPortal::_handleSend() {
  if (_onActivity) _onActivity();

  if (_server.hasArg("texto")) {
    String texto = _server.arg("texto");
    texto.trim();
    if (texto.length() > 0 && _onText) {
      _onText(texto);
    }
  }
  _server.sendHeader("Location", "/");
  _server.send(303);
}

String WebPortal::_buildPage() {
  String html = F(
    "<!DOCTYPE html><html lang='pt-BR'><head>"
    "<meta charset='UTF-8'>"
    "<meta name='viewport' content='width=device-width, initial-scale=1'>"
    "<title>Morango Farm</title>"
    "<style>"
    "body{font-family:sans-serif;background:#fff0f3;margin:0;padding:20px;color:#333}"
    ".card{max-width:420px;margin:auto;background:#fff;border-radius:16px;padding:20px;"
    "box-shadow:0 4px 12px rgba(0,0,0,.12)}"
    "h1{color:#d6284a;margin-top:0;font-size:1.5rem}"
    "textarea{width:100%;box-sizing:border-box;font-size:1.1rem;padding:10px;"
    "border:2px solid #f2a5b5;border-radius:10px;resize:none}"
    "button{width:100%;margin-top:12px;padding:14px;font-size:1.1rem;border:none;"
    "border-radius:10px;background:#d6284a;color:#fff}"
    "button:active{background:#a81d38}"
    "small{color:#777}"
    ".atual{margin-top:16px;padding:10px;background:#f5f5f5;border-radius:10px;word-break:break-word}"
    "</style></head><body><div class='card'>"
    "<h1>&#127827; Morango Farm</h1>"
    "<form method='POST' action='/enviar'>"
    "<textarea name='texto' rows='4' maxlength='");
  html += String(MAX_TEXTO);
  html += F("' placeholder='Digite o texto para o display...' required></textarea>"
            "<button type='submit'>Enviar para o display</button>"
            "</form>"
            "<small>M&aacute;ximo de ");
  html += String(MAX_TEXTO);
  html += F(" caracteres.</small>"
            "<div class='atual'><b>No display agora:</b><br>");
  html += TextUtils::escapaHtml(_current);
  html += F("</div></div></body></html>");
  return html;
}