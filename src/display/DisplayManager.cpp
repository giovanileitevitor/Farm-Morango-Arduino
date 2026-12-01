#include "DisplayManager.h"
#include "config.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>

namespace {
  const uint16_t COR_FUNDO = 0x2104;              // grafite RGB565
  const uint16_t COR_FUNDO_PAGINA = 0x2104;
  const uint16_t COR_CARTAO = 0x2104;
  const uint16_t COR_TILE = 0x2104;
  const uint16_t COR_ICONE_VERDE = 0x07E0;        // verde claro RGB565
  const uint16_t COR_ICONE_DESLIGADO = 0xBDF7;    // cinza claro para atuador desligado
  const uint16_t COR_TEXTO_AZUL = ST77XX_WHITE;   // alto contraste no fundo escuro
}

DisplayManager::DisplayManager()
  : _tft(TFT_CS, TFT_DC, TFT_RST) {}

bool DisplayManager::begin() {
  SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);   // sem MISO
  _tft.init(SCREEN_WIDTH, SCREEN_HEIGHT);     // ST7789, TFT SPI 240x320
  _tft.setSPISpeed(40000000);
  _tft.setRotation(0);                        // retrato, texto em pé
  _tft.invertDisplay(false);                  // evita cores complementares no painel
  _tft.fillScreen(COR_FUNDO);
  return true;
}

// ---------- Desenhos ----------
void DisplayManager::drawStrawberry(int cx, int cy, int r) {
  _tft.fillCircle(cx, cy, r, ST77XX_RED);
  _tft.fillTriangle(cx - r, cy, cx + r, cy, cx, cy + r + r / 2 + 1, ST77XX_RED);

  // folhas (coroa verde)
  _tft.fillTriangle(cx - r / 2, cy - r + 2, cx + r / 2, cy - r + 2,
                    cx, cy - r - r / 3, COR_ICONE_VERDE);

  // sementes
  if (r >= 8) {
    int s = r / 4;
    _tft.fillRect(cx - r / 2, cy - s, 2, 2, ST77XX_YELLOW);
    _tft.fillRect(cx + r / 2, cy - s, 2, 2, ST77XX_YELLOW);
    _tft.fillRect(cx,         cy + s, 2, 2, ST77XX_YELLOW);
    _tft.fillRect(cx - r / 3, cy + r / 2 + 2, 2, 2, ST77XX_YELLOW);
    _tft.fillRect(cx + r / 3, cy + r / 2 + 2, 2, 2, ST77XX_YELLOW);
  }
}

void DisplayManager::drawThermometerIcon(int cx, int cy, uint8_t frame) {
  _tft.drawRoundRect(cx - 5, cy - 14, 11, 25, 5, COR_ICONE_VERDE);
  _tft.fillCircle(cx, cy + 9, 6, COR_ICONE_VERDE);
  _tft.drawLine(cx, cy - 9, cx, cy + 5, COR_ICONE_VERDE);

  // O nível do mercúrio sobe e desce suavemente.
  const int level = 4 + (frame <= 6 ? frame : 12 - frame);
  _tft.fillRect(cx - 2, cy + 4 - level, 5, level, COR_ICONE_VERDE);
}

void DisplayManager::drawHumidityIcon(int cx, int cy, uint8_t frame) {
  _tft.fillCircle(cx, cy + 4, 9, COR_ICONE_VERDE);
  _tft.fillTriangle(cx, cy - 15, cx - 9, cy + 4, cx + 9, cy + 4, COR_ICONE_VERDE);
  // Reflexo branco deslocado dá a impressão de uma gota em movimento.
  const int glintY = cy - 5 + (frame % 4);
  _tft.drawLine(cx - 2, glintY, cx - 1, glintY - 2, ST77XX_WHITE);
  _tft.drawPixel(cx - 1, glintY - 3, ST77XX_WHITE);
}

void DisplayManager::drawSoilResistorIcon(int cx, int cy) {
  const uint16_t color = COR_ICONE_VERDE;
  _tft.drawLine(cx - 16, cy, cx - 11, cy, color);
  _tft.drawLine(cx - 11, cy, cx - 7, cy - 7, color);
  _tft.drawLine(cx - 7, cy - 7, cx - 2, cy + 7, color);
  _tft.drawLine(cx - 2, cy + 7, cx + 3, cy - 7, color);
  _tft.drawLine(cx + 3, cy - 7, cx + 8, cy + 7, color);
  _tft.drawLine(cx + 8, cy + 7, cx + 12, cy, color);
  _tft.drawLine(cx + 12, cy, cx + 16, cy, color);
}

void DisplayManager::drawFanIcon(int cx, int cy, uint16_t color, uint8_t frame) {
  // Três pás ocupam posições sucessivas para sugerir rotação contínua.
  const int8_t dx[12] = { 0, 6, 10, 12, 10, 6, 0, -6, -10, -12, -10, -6 };
  const int8_t dy[12] = { -12, -10, -6, 0, 6, 10, 12, 10, 6, 0, -6, -10 };
  const uint8_t phase = frame % 12;
  for (uint8_t blade = 0; blade < 3; ++blade) {
    uint8_t point = (phase + blade * 4) % 12;
    _tft.drawLine(cx, cy, cx + dx[point], cy + dy[point], color);
    _tft.drawLine(cx + 1, cy, cx + dx[point], cy + dy[point], color);
  }
  _tft.fillCircle(cx, cy, 3, color);
}

void DisplayManager::drawPumpIcon(int cx, int cy, uint16_t color, uint8_t frame) {
  // Carcaça ampliada e rotor interno animado.
  _tft.drawRoundRect(cx - 11, cy - 7, 17, 16, 3, color);
  _tft.drawLine(cx + 6, cy - 3, cx + 12, cy - 3, color);
  _tft.drawLine(cx + 12, cy - 3, cx + 12, cy - 10, color);
  _tft.drawLine(cx - 9, cy + 11, cx + 4, cy + 11, color);
  _tft.drawCircle(cx - 3, cy + 1, 5, color);
  const int8_t dx[12] = { 0, 3, 4, 5, 4, 3, 0, -3, -4, -5, -4, -3 };
  const int8_t dy[12] = { -5, -4, -3, 0, 3, 4, 5, 4, 3, 0, -3, -4 };
  const uint8_t phase = frame % 12;
  for (uint8_t blade = 0; blade < 3; ++blade) {
    uint8_t point = (phase + blade * 4) % 12;
    _tft.drawLine(cx - 3, cy + 1, cx - 3 + dx[point], cy + 1 + dy[point], color);
  }
  _tft.fillCircle(cx - 3, cy + 1, 2, color);
}

void DisplayManager::drawFlameIcon(int cx, int cy, uint16_t color, uint8_t frame) {
  const int flicker = frame % 3;
  _tft.fillTriangle(cx, cy - 15 - flicker, cx - 10, cy + 8, cx + 10, cy + 8, color);
  _tft.fillCircle(cx, cy + 4, 9, color);
  // Recorte interno e claro para dar forma de chama ao símbolo.
  _tft.fillTriangle(cx, cy - 4 - flicker, cx - 4, cy + 6, cx + 4, cy + 6,
                    COR_FUNDO_PAGINA);
  _tft.fillCircle(cx, cy + 5, 4, COR_FUNDO_PAGINA);
}

void DisplayManager::drawIndicatorRow(const char* temperatureText, const char* humidityText,
                                     bool fanOn, bool pumpOn, bool heaterOn,
                                     uint8_t frame, bool drawValues) {
  const int tempX = 40;
  const int humidityX = 120;
  const int soilX = 200;
  const int fanX = 40;
  const int pumpX = 120;
  const int heaterX = 200;
  const int sensorY = 60;
  const int actuatorY = 132;
  if (drawValues) {
    _tft.fillRect(8, 42, SCREEN_WIDTH - 16, 130, COR_FUNDO_PAGINA);
  } else {
    // Limpa apenas cada desenho animado, sem piscar os valores ou a tela toda.
    _tft.fillRect(tempX - 10, sensorY - 19, 20, 38, COR_FUNDO_PAGINA);
    _tft.fillRect(humidityX - 12, sensorY - 20, 24, 40, COR_FUNDO_PAGINA);
    _tft.fillRect(soilX - 18, sensorY - 12, 36, 25, COR_FUNDO_PAGINA);
    _tft.fillRect(fanX - 15, actuatorY - 17, 30, 35, COR_FUNDO_PAGINA);
    _tft.fillRect(pumpX - 15, actuatorY - 18, 31, 37, COR_FUNDO_PAGINA);
    _tft.fillRect(heaterX - 13, actuatorY - 19, 26, 37, COR_FUNDO_PAGINA);
  }

  drawThermometerIcon(tempX, sensorY, frame);
  drawHumidityIcon(humidityX, sensorY, frame);
  drawSoilResistorIcon(soilX, sensorY);
  drawFanIcon(fanX, actuatorY, fanOn ? COR_ICONE_VERDE : COR_ICONE_DESLIGADO, frame);
  drawPumpIcon(pumpX, actuatorY, pumpOn ? COR_ICONE_VERDE : COR_ICONE_DESLIGADO, frame);
  drawFlameIcon(heaterX, actuatorY,
                heaterOn ? COR_ICONE_VERDE : COR_ICONE_DESLIGADO, frame);

  const char* tempValue = strstr(temperatureText, ": ");
  tempValue = tempValue ? tempValue + 2 : "--.- C";
  const char* humidityValue = strstr(humidityText, ": ");
  humidityValue = humidityValue ? humidityValue + 2 : "--.- %";
  const char* soilValue = "-- %";  // sem sensor/pino configurado ainda

  _tft.setFont(&FreeSans9pt7b);
  _tft.setTextSize(1);
  _tft.setTextColor(COR_TEXTO_AZUL);
  if (!drawValues) return;

  auto centralizaTexto = [this](int centerX, int y, const char* text) {
    int16_t bx, by;
    uint16_t width, height;
    _tft.getTextBounds(text, 0, 0, &bx, &by, &width, &height);
    _tft.setCursor(centerX - (int)width / 2, y);
    _tft.print(text);
  };
  centralizaTexto(tempX, 100, tempValue);
  centralizaTexto(humidityX, 100, humidityValue);
  centralizaTexto(soilX, 100, soilValue);
  centralizaTexto(fanX, 168, fanOn ? "ON" : "OFF");
  centralizaTexto(pumpX, 168, pumpOn ? "ON" : "OFF");
  centralizaTexto(heaterX, 168, heaterOn ? "ON" : "OFF");
  _tft.drawRoundRect(4, 39, SCREEN_WIDTH - 8, 137, 10, ST77XX_WHITE);
  _tft.setFont(nullptr);
}

void DisplayManager::drawWifiIcon(int cx, int cy) {
  const uint16_t color = COR_ICONE_VERDE;
  _tft.drawLine(cx - 10, cy, cx - 7, cy - 3, color);
  _tft.drawLine(cx - 7, cy - 3, cx, cy - 7, color);
  _tft.drawLine(cx, cy - 7, cx + 7, cy - 3, color);
  _tft.drawLine(cx + 7, cy - 3, cx + 10, cy, color);
  _tft.drawLine(cx - 6, cy + 4, cx - 4, cy + 2, color);
  _tft.drawLine(cx - 4, cy + 2, cx, cy, color);
  _tft.drawLine(cx, cy, cx + 4, cy + 2, color);
  _tft.drawLine(cx + 4, cy + 2, cx + 6, cy + 4, color);
  _tft.fillCircle(cx, cy + 8, 2, color);
}

void DisplayManager::drawApiStatusIcon(int statusCode) {
  const int cx = 220;
  const int cy = 14;
  uint16_t color = statusCode >= 200 && statusCode < 300 ? COR_ICONE_VERDE :
                   statusCode == 0 || statusCode == -3 ? COR_ICONE_VERDE : ST77XX_RED;
  _tft.drawCircle(cx, cy, 7, color);

  if (statusCode >= 200 && statusCode < 300) {
    _tft.drawLine(cx, cy + 4, cx, cy - 3, color);
    _tft.drawLine(cx, cy - 3, cx - 4, cy + 1, color);
    _tft.drawLine(cx, cy - 3, cx + 4, cy + 1, color);
    _tft.drawLine(cx - 5, cy + 5, cx + 5, cy + 5, color);
  } else if (statusCode != 0 && statusCode != -3) {
    _tft.drawLine(cx - 3, cy - 3, cx + 3, cy + 3, color);
    _tft.drawLine(cx + 3, cy - 3, cx - 3, cy + 3, color);
  }
}

// ---------- Splash screen ----------
void DisplayManager::playBootAnimation() {
  _inStandby = false;
  const unsigned long inicio = millis();
  _tft.fillScreen(COR_FUNDO_PAGINA);

  _tft.setFont(&FreeSansBold12pt7b);
  _tft.setTextSize(1);
  _tft.setTextColor(COR_TEXTO_AZUL);
  int16_t x1, y1;
  uint16_t largura, altura;
  _tft.getTextBounds(NOME_PROJETO, 0, 0, &x1, &y1, &largura, &altura);
  _tft.setCursor((SCREEN_WIDTH - largura) / 2, 42);
  _tft.print(NOME_PROJETO);

  _tft.setFont(&FreeSans9pt7b);
  _tft.setTextColor(COR_TEXTO_AZUL);
  const char* versao = "V 1.0.0";
  _tft.getTextBounds(versao, 0, 0, &x1, &y1, &largura, &altura);
  _tft.setCursor((SCREEN_WIDTH - largura) / 2, 282);
  _tft.print(versao);
  const char* inventor = "Giovani L Vitor";
  _tft.getTextBounds(inventor, 0, 0, &x1, &y1, &largura, &altura);
  _tft.setCursor((SCREEN_WIDTH - largura) / 2, 303);
  _tft.print(inventor);

  auto desenhaCrescimento = [this](unsigned long elapsed) {
    const int soloY = 226;
    _tft.fillRect(72, 80, 96, 148, COR_CARTAO);
    _tft.drawLine(92, soloY, 148, soloY, 0x8200);

    if (elapsed < 800) {
      _tft.fillCircle(120, soloY - 4, 3, 0x8200); // semente
      return;
    }

    unsigned long crescimento = elapsed < 2800 ? elapsed - 800 : 2000;
    int alturaHaste = (int)min(52UL, crescimento * 52UL / 2000UL);
    int topo = soloY - alturaHaste;
    _tft.drawLine(120, soloY, 120, topo, COR_ICONE_VERDE);
    _tft.drawLine(119, soloY, 119, topo + 3, COR_ICONE_VERDE);

    if (alturaHaste > 12) {
      int folhaY = soloY - alturaHaste / 2;
      _tft.drawLine(120, folhaY, 107, folhaY - 7, COR_ICONE_VERDE);
      _tft.fillTriangle(107, folhaY - 7, 116, folhaY - 3, 111, folhaY + 1, COR_ICONE_VERDE);
    }
    if (alturaHaste > 30) {
      int folhaY = topo + 13;
      _tft.drawLine(120, folhaY, 133, folhaY - 7, COR_ICONE_VERDE);
      _tft.fillTriangle(133, folhaY - 7, 124, folhaY - 3, 129, folhaY + 1, COR_ICONE_VERDE);
    }

    if (elapsed >= 2800) {
      int raioFruta = (int)min(16UL, 2UL + (elapsed - 2800) * 14UL / 700UL);
      drawStrawberry(120, topo, raioFruta);
    }
  };

  while (millis() - inicio < 5000UL) {
    desenhaCrescimento(millis() - inicio);
    delay(35);
  }
  desenhaCrescimento(5000);
}

void DisplayManager::updateStandbyScreen(const char* temperatureText, const char* humidityText,
                                         const String& ip, const char* wifiSsid,
                                         const String& webMessage, int apiStatus,
                                         bool fanOn, bool pumpOn, bool heaterOn) {
  const unsigned long now = millis();
  bool changed = !_inStandby || _standbyTemperature != temperatureText ||
                 _standbyHumidity != humidityText || _standbyIp != ip ||
                 _standbySsid != wifiSsid || _standbyWebMessage != webMessage ||
                 _standbyApiStatus != apiStatus || _standbyFanOn != fanOn ||
                 _standbyPumpOn != pumpOn || _standbyHeaterOn != heaterOn;
  const bool animationDue = now - _lastAnimationMs >= 120;
  if (!changed && !animationDue) return;

  if (changed) {
    _standbyTemperature = temperatureText;
    _standbyHumidity = humidityText;
    _standbyIp = ip;
    _standbySsid = wifiSsid;
    _standbyWebMessage = webMessage;
    _standbyApiStatus = apiStatus;
    _standbyFanOn = fanOn;
    _standbyPumpOn = pumpOn;
    _standbyHeaterOn = heaterOn;

    _tft.fillScreen(COR_FUNDO_PAGINA);
    _inStandby = true;

    drawStrawberry(22, 20, 8);
    _tft.setFont(&FreeSans9pt7b);
    _tft.setTextSize(1);
    _tft.setTextColor(COR_TEXTO_AZUL);
    _tft.setCursor(42, 24);
    _tft.print(NOME_PROJETO);
    drawApiStatusIcon(apiStatus);

    // Nome do Wi-Fi e IP centralizados na mesma linha.
    const int networkX = 4;
    const int networkY = 181;
    const int networkW = SCREEN_WIDTH - 8;
    _tft.fillRoundRect(networkX, networkY, networkW, 44, 10, COR_TILE);
    _tft.drawRoundRect(networkX, networkY, networkW, 44, 10, ST77XX_WHITE);
    _tft.setFont(nullptr);
    _tft.setTextSize(1);
    _tft.setTextColor(COR_TEXTO_AZUL);
    String networkText = String(wifiSsid) + " (" + ip + ")";
    int16_t networkTextX, networkTextY;
    uint16_t networkTextWidth, networkTextHeight;
    _tft.getTextBounds(networkText.c_str(), 0, 0, &networkTextX, &networkTextY,
                       &networkTextWidth, &networkTextHeight);
    const int wifiSlotWidth = 26;
    const int networkGroupWidth = wifiSlotWidth + networkTextWidth;
    const int networkGroupX = networkX + (networkW - networkGroupWidth) / 2;
    const int wifiCenterY = networkY + 22;
    drawWifiIcon(networkGroupX + 12, wifiCenterY);
    const int networkTextTop = networkY + (44 - (int)networkTextHeight) / 2;
    _tft.setCursor(networkGroupX + wifiSlotWidth, networkTextTop - networkTextY);
    _tft.print(networkText);

    _tft.fillRoundRect(4, 231, SCREEN_WIDTH - 8, 77, 10, COR_FUNDO_PAGINA);
    _tft.drawRoundRect(4, 231, SCREEN_WIDTH - 8, 77, 10, ST77XX_WHITE);
    _tft.setTextColor(COR_TEXTO_AZUL);
    _tft.setCursor(12, 250);
    _tft.setTextWrap(true);
    _tft.print(webMessage);
    _tft.setTextWrap(false);
    _tft.setFont(nullptr);
  }

  if (animationDue) {
    _animationFrame = (_animationFrame + 1) % 12;
    _lastAnimationMs = now;
  }
  drawIndicatorRow(temperatureText, humidityText, fanOn, pumpOn, heaterOn,
                   _animationFrame, changed);
}
