#include "WebPortal.h"
#include "config.h"
#include "app/TextUtils.h"

void WebPortal::begin() {
  _server.on("/", HTTP_GET, [this] { _handleRoot(); });
  _server.on("/enviar", HTTP_POST, [this] { _handleSend(); });
  _server.on("/dados", HTTP_GET, [this] { _handleData(); });
  _server.onNotFound([this] {
    _server.send(404, "text/plain", "Pagina nao encontrada");
  });
  _server.begin();
}

void WebPortal::update() {
  _server.handleClient();
}

void WebPortal::onText(TextHandler cb)               { _onText = cb; }
void WebPortal::onActivity(std::function<void()> cb) { _onActivity = cb; }
void WebPortal::setCurrentText(const String& t)      { _current = t; }
void WebPortal::setSensorData(const SensorView& v)   { _sensor = v; }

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

// JSON consultado pela página a cada 2 s.
// Não chama _onActivity: a atualização automática não deve impedir o standby.
void WebPortal::_handleData() {
  char json[96];
  if (_sensor.hasValue) {
    snprintf(json, sizeof(json), "{\"t\":%.1f,\"u\":%.0f,\"s\":%d}",
             _sensor.temperature, _sensor.humidity, _sensor.status);
  } else {
    snprintf(json, sizeof(json), "{\"t\":null,\"u\":null,\"s\":%d}", _sensor.status);
  }
  _server.sendHeader("Cache-Control", "no-store");
  _server.send(200, "application/json", json);
}

String WebPortal::_buildPage() {
  String html = F(R"rawliteral(<!DOCTYPE html><html lang='pt-BR'><head>
<meta charset='UTF-8'>
<meta name='viewport' content='width=device-width, initial-scale=1'>
<title>Morango Farm</title>
<style>
body{font-family:sans-serif;background:#fff0f3;margin:0;padding:20px;color:#00008b}
.card{max-width:420px;margin:auto;background:#fff;border-radius:16px;padding:20px;box-shadow:0 4px 12px rgba(0,0,0,.12)}
h1{color:#00008b;margin-top:0;font-size:1.5rem}
h2{font-size:1rem;color:#00008b;margin:20px 0 8px}
.medidas{display:flex;gap:12px}
.medida{flex:1;background:#fff0f3;border-radius:12px;padding:12px;text-align:center}
.valor{font-size:2rem;font-weight:bold;color:#00008b}
.rotulo{font-size:.85rem;color:#00008b}
#status{margin-top:8px;font-size:.85rem;color:#00008b;text-align:center}
#status.falha{color:#00008b;font-weight:bold}
textarea{width:100%;box-sizing:border-box;font-size:1.1rem;padding:10px;border:2px solid #f2a5b5;border-radius:10px;resize:none;color:#00008b}
textarea::placeholder{color:#00008b}
button{width:100%;margin-top:12px;padding:14px;font-size:1.1rem;border:none;border-radius:10px;background:#d6284a;color:#00008b}
button:active{background:#a81d38}
small{color:#00008b}
.atual{margin-top:16px;padding:10px;background:#f5f5f5;border-radius:10px;word-break:break-word}
</style></head><body><div class='card'>
<h1>&#127827; Morango Farm</h1>

<div class='medidas'>
  <div class='medida'><div class='valor'><span id='t'>--</span>&deg;C</div><div class='rotulo'>Temperatura</div></div>
  <div class='medida'><div class='valor'><span id='u'>--</span>%</div><div class='rotulo'>Umidade</div></div>
</div>
<div id='status'>Carregando...</div>

<h2>Enviar texto para o display</h2>
<form method='POST' action='/enviar'>
<textarea name='texto' rows='4' maxlength=')rawliteral");
  html += String(MAX_TEXTO);
  html += F(R"rawliteral(' placeholder='Digite o texto para o display...' required></textarea>
<button type='submit'>Enviar para o display</button>
</form>
<small>M&aacute;ximo de )rawliteral");
  html += String(MAX_TEXTO);
  html += F(R"rawliteral( caracteres.</small>
<div class='atual'><b>No display agora:</b><br>)rawliteral");
  html += TextUtils::escapaHtml(_current);
  html += F(R"rawliteral(</div></div>
<script>
function atualiza(){
  fetch('/dados').then(function(r){return r.json();}).then(function(d){
    document.getElementById('t').textContent = d.t === null ? '--' : d.t.toFixed(1);
    document.getElementById('u').textContent = d.u === null ? '--' : d.u.toFixed(0);
    var st = document.getElementById('status');
    st.className = '';
    if (d.s === 1) st.textContent = 'Sensor OK - atualiza a cada 2 s';
    else if (d.s === 2) { st.textContent = d.t === null ? 'ERRO NO SENSOR DHT11' : 'Sensor falhou - mostrando a ultima leitura'; st.className = 'falha'; }
    else st.textContent = 'Aguardando primeira leitura...';
  }).catch(function(){
    var st = document.getElementById('status');
    st.textContent = 'Sem conexao com o ESP32';
    st.className = 'falha';
  });
}
atualiza();
setInterval(atualiza, 2000);
</script></body></html>)rawliteral");
  return html;
}
