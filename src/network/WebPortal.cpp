#include "WebPortal.h"
#include "config.h"
#include "app/TextUtils.h"

void WebPortal::begin() {
  _server.on("/", HTTP_GET, [this] { _handleRoot(); });
  _server.on("/enviar", HTTP_POST, [this] { _handleSend(); });
  _server.on("/controle", HTTP_POST, [this] { _handleControl(); });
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

void WebPortal::_handleControl() {
  String device = _server.arg("device");
  String state = _server.arg("state");
  device.trim();
  state.trim();
  device.toUpperCase();
  state.toUpperCase();

  const bool knownDevice = device == "FAN" || device == "WATER" || device == "HEATER";
  if (!knownDevice || (state != "ON" && state != "OFF")) {
    _server.send(400, "application/json", "{\"ok\":false,\"error\":\"invalid control\"}");
    return;
  }
  if (!_onText) {
    _server.send(503, "application/json", "{\"ok\":false,\"error\":\"control unavailable\"}");
    return;
  }

  if (_onActivity) _onActivity();
  _onText(device + ": " + state);
  _server.send(200, "application/json", "{\"ok\":true}");
}

// JSON consultado pela página a cada 2 s.
// Não chama _onActivity: a atualização automática não deve impedir o standby.
void WebPortal::_handleData() {
  char json[192];
  if (_sensor.hasValue) {
    snprintf(json, sizeof(json),
             "{\"t\":%.1f,\"u\":%.0f,\"soil\":%s,\"s\":%d,\"fan\":%s,\"water\":%s,\"heater\":%s}",
             _sensor.temperature, _sensor.humidity,
             _sensor.hasSoilValue ? String(_sensor.soilMoisture, 0).c_str() : "null",
             _sensor.status, _sensor.fanOn ? "true" : "false",
             _sensor.waterOn ? "true" : "false", _sensor.heaterOn ? "true" : "false");
  } else {
    snprintf(json, sizeof(json),
             "{\"t\":null,\"u\":null,\"soil\":null,\"s\":%d,\"fan\":%s,\"water\":%s,\"heater\":%s}",
             _sensor.status, _sensor.fanOn ? "true" : "false",
             _sensor.waterOn ? "true" : "false", _sensor.heaterOn ? "true" : "false");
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
.medidas{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px}
.medida{min-width:0;background:#fff0f3;border-radius:12px;padding:8px 4px;text-align:center}
.valor{font-size:1.35rem;font-weight:bold;color:#00008b;white-space:nowrap}
.rotulo{font-size:.85rem;color:#00008b}
#status{margin-top:8px;font-size:.85rem;color:#00008b;text-align:center}
#status.falha{color:#00008b;font-weight:bold}
.atuadores{display:grid;grid-template-columns:repeat(3,minmax(0,1fr));gap:8px;margin-top:12px}
.atuador{min-width:0;background:#fff0f3;border-radius:12px;padding:10px 4px;text-align:center}
.atuador .rotulo{display:block;margin-bottom:4px}
.estado{font-size:1rem;font-weight:bold}
.estado.ligado{color:#008000}
.estado.desligado{color:#666}
.output-btn{width:100%;box-sizing:border-box;margin-top:8px;padding:8px 3px;font-size:.78rem;border:none;border-radius:8px;color:#fff;background:#008000}
.output-btn.ligado{background:#b42335}
.output-btn:disabled{opacity:.6}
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
  <div class='medida'><div class='valor'><span id='soil'>--</span>%</div><div class='rotulo'>Resist&ecirc;ncia do solo</div></div>
</div>
<div id='status'>Carregando...</div>
<h2>Teste das sa&iacute;das</h2>
<div class='atuadores'>
  <div class='atuador'><span class='rotulo'>Ventilador</span><span id='fan' class='estado desligado'>Desligado</span><button type='button' class='output-btn' id='fanBtn' onclick="alternar('fan')">Ligar FAN</button></div>
  <div class='atuador'><span class='rotulo'>Bomba d'água</span><span id='water' class='estado desligado'>Desligada</span><button type='button' class='output-btn' id='waterBtn' onclick="alternar('water')">Ligar bomba</button></div>
  <div class='atuador'><span class='rotulo'>Aquecedor</span><span id='heater' class='estado desligado'>Desligado</span><button type='button' class='output-btn' id='heaterBtn' onclick="alternar('heater')">Ligar aquecedor</button></div>
</div>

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
var estadosSaida = {fan:false,water:false,heater:false};
var controlePendente = false;
function alternar(dispositivo){
  if(controlePendente) return;
  var ligado = estadosSaida[dispositivo];
  var state = ligado ? 'OFF' : 'ON';
  controlePendente = true;
  document.querySelectorAll('.output-btn').forEach(function(button){button.disabled=true;});
  var device = dispositivo === 'fan' ? 'FAN' : (dispositivo === 'water' ? 'WATER' : 'HEATER');
  fetch('/controle',{method:'POST',headers:{'Content-Type':'application/x-www-form-urlencoded'},body:'device='+device+'&state='+state})
    .then(function(r){if(!r.ok) throw new Error('Falha no comando'); return r.json();})
    .then(function(){atualiza();})
    .catch(function(){document.getElementById('status').textContent='Falha ao enviar o comando';document.getElementById('status').className='falha';})
    .finally(function(){controlePendente=false;document.querySelectorAll('.output-btn').forEach(function(button){button.disabled=false;});});
}
function atualizaBotao(id,dispositivo,ligado,label){
  estadosSaida[dispositivo]=ligado;
  var button=document.getElementById(id);
  button.textContent=(ligado?'Desligar ':'Ligar ')+label;
  button.className='output-btn '+(ligado?'ligado':'');
}
function atualiza(){
  fetch('/dados').then(function(r){return r.json();}).then(function(d){
    document.getElementById('t').textContent = d.t === null ? '--' : d.t.toFixed(1);
    document.getElementById('u').textContent = d.u === null ? '--' : d.u.toFixed(0);
    document.getElementById('soil').textContent = d.soil === null ? '--' : d.soil.toFixed(0);
    var fan = document.getElementById('fan');
    fan.textContent = d.fan ? 'Ligado' : 'Desligado';
    fan.className = 'estado ' + (d.fan ? 'ligado' : 'desligado');
    atualizaBotao('fanBtn','fan',d.fan,'FAN');
    var water = document.getElementById('water');
    water.textContent = d.water ? 'Ligada' : 'Desligada';
    water.className = 'estado ' + (d.water ? 'ligado' : 'desligado');
    atualizaBotao('waterBtn','water',d.water,'bomba');
    var heater = document.getElementById('heater');
    heater.textContent = d.heater ? 'Ligado' : 'Desligado';
    heater.className = 'estado ' + (d.heater ? 'ligado' : 'desligado');
    atualizaBotao('heaterBtn','heater',d.heater,'aquecedor');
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
