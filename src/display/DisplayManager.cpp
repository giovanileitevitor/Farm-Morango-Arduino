#include "DisplayManager.h"
#include "config.h"
#include <Fonts/FreeSans9pt7b.h>
#include <Fonts/FreeSansBold12pt7b.h>

namespace {
  const uint16_t COR_FUNDO = ST77XX_WHITE;
  const uint16_t COR_FUNDO_PAGINA = ST77XX_WHITE;
  const uint16_t COR_CARTAO = ST77XX_WHITE;
  const uint16_t COR_TILE = ST77XX_WHITE;
  const uint16_t COR_ICONE_VERDE = 0x0400;        // verde #008000, sem tom limão
  const uint16_t COR_TEXTO_AZUL = 0x0011;       // azul escuro RGB565
}

DisplayManager::DisplayManager()
  : _tft(TFT_CS, TFT_DC, TFT_RST) {}

bool DisplayManager::begin() {
  SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);   // sem MISO
  _tft.init(240, 240);                        // controlador ST7789, 240x240
  _tft.setSPISpeed(40000000);
  _tft.setRotation(0);                        // texto em pé no display quadrado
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

void DisplayManager::drawThermometerIcon(int cx, int cy) {
  _tft.drawRoundRect(cx - 3, cy - 9, 7, 17, 3, COR_ICONE_VERDE);
  _tft.drawLine(cx, cy - 5, cx, cy + 6, COR_ICONE_VERDE);
  _tft.fillCircle(cx, cy + 7, 4, COR_ICONE_VERDE);
}

void DisplayManager::drawHumidityIcon(int cx, int cy) {
  _tft.fillCircle(cx, cy + 3, 6, COR_ICONE_VERDE);
  _tft.fillTriangle(cx, cy - 9, cx - 6, cy + 3, cx + 6, cy + 3, COR_ICONE_VERDE);
}

void DisplayManager::drawWifiIcon(int cx, int cy) {
  const uint16_t color = COR_ICONE_VERDE;
  _tft.drawLine(cx - 7, cy, cx - 5, cy - 2, color);
  _tft.drawLine(cx - 5, cy - 2, cx, cy - 5, color);
  _tft.drawLine(cx, cy - 5, cx + 5, cy - 2, color);
  _tft.drawLine(cx + 5, cy - 2, cx + 7, cy, color);
  _tft.drawLine(cx - 4, cy + 2, cx - 2, cy, color);
  _tft.drawLine(cx - 2, cy, cx, cy - 1, color);
  _tft.drawLine(cx, cy - 1, cx + 2, cy, color);
  _tft.drawLine(cx + 2, cy, cx + 4, cy + 2, color);
  _tft.fillCircle(cx, cy + 5, 1, color);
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
  _tft.setCursor((SCREEN_WIDTH - largura) / 2, 207);
  _tft.print(versao);
  const char* inventor = "Giovani L Vitor";
  _tft.getTextBounds(inventor, 0, 0, &x1, &y1, &largura, &altura);
  _tft.setCursor((SCREEN_WIDTH - largura) / 2, 228);
  _tft.print(inventor);

  auto desenhaCrescimento = [this](unsigned long elapsed) {
    const int soloY = 174;
    _tft.fillRect(72, 55, 96, 123, COR_CARTAO);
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
                                         const String& webMessage, int apiStatus) {
  bool changed = !_inStandby || _standbyTemperature != temperatureText ||
                 _standbyHumidity != humidityText || _standbyIp != ip ||
                 _standbySsid != wifiSsid || _standbyWebMessage != webMessage ||
                 _standbyApiStatus != apiStatus;
  if (!changed) return;

  _standbyTemperature = temperatureText;
  _standbyHumidity = humidityText;
  _standbyIp = ip;
  _standbySsid = wifiSsid;
  _standbyWebMessage = webMessage;
  _standbyApiStatus = apiStatus;

  _tft.fillScreen(COR_FUNDO_PAGINA);
  _inStandby = true;

  drawStrawberry(22, 20, 8);
  _tft.setFont(&FreeSans9pt7b);
  _tft.setTextSize(1);
  _tft.setTextColor(COR_TEXTO_AZUL);
  _tft.setCursor(42, 24);
  _tft.print(NOME_PROJETO);
  drawApiStatusIcon(apiStatus);

  const int tileY = 40;
  const int tileW = 102;
  const int tileH = 58;
  const int tempTileX = 12;
  const int humidityTileX = 126;
  _tft.fillRoundRect(tempTileX, tileY, tileW, tileH, 12, COR_TILE);
  _tft.fillRoundRect(humidityTileX, tileY, tileW, tileH, 12, COR_TILE);

  const char* tempValue = strstr(temperatureText, ": ");
  tempValue = tempValue ? tempValue + 2 : "--.- C";
  const char* humidityValue = strstr(humidityText, ": ");
  humidityValue = humidityValue ? humidityValue + 2 : "--.- %";

  _tft.setFont(&FreeSans9pt7b);
  _tft.setTextColor(COR_TEXTO_AZUL);
  int16_t boundsX, boundsY;
  uint16_t boundsW, boundsH;
  _tft.getTextBounds(tempValue, 0, 0, &boundsX, &boundsY, &boundsW, &boundsH);
  int tempGroupX = tempTileX + (tileW - (18 + (int)boundsW)) / 2;
  drawThermometerIcon(tempGroupX + 5, 68);
  int tempX = tempGroupX + 18;
  _tft.setCursor(tempX, 73);
  _tft.print(tempValue);
  const char* grau = strstr(tempValue, " C");
  if (grau) {
    String prefix(tempValue);
    prefix.remove((unsigned int)(grau - tempValue));
    int16_t prefixX, prefixY;
    uint16_t prefixW, prefixH;
    _tft.getTextBounds(prefix.c_str(), 0, 0, &prefixX, &prefixY, &prefixW, &prefixH);
    _tft.drawCircle(tempX + prefixW + 2, 67, 1, COR_TEXTO_AZUL);
  }

  _tft.getTextBounds(humidityValue, 0, 0, &boundsX, &boundsY, &boundsW, &boundsH);
  int humidityGroupX = humidityTileX + (tileW - (18 + (int)boundsW)) / 2;
  drawHumidityIcon(humidityGroupX + 6, 68);
  int humidityX = humidityGroupX + 18;
  _tft.setCursor(humidityX, 73);
  _tft.print(humidityValue);

  // Nome do Wi-Fi e IP centralizados na mesma linha.
  const int networkX = 12;
  const int networkY = 105;
  const int networkW = SCREEN_WIDTH - 24;
  _tft.fillRoundRect(networkX, networkY, networkW, 38, 10, COR_TILE);
  _tft.setFont(nullptr);
  _tft.setTextSize(1);
  _tft.setTextColor(COR_TEXTO_AZUL);
  String networkText = String(wifiSsid) + " (" + ip + ")";
  int16_t networkTextX, networkTextY;
  uint16_t networkTextWidth, networkTextHeight;
  _tft.getTextBounds(networkText.c_str(), 0, 0, &networkTextX, &networkTextY,
                     &networkTextWidth, &networkTextHeight);
  const int networkGroupWidth = 18 + networkTextWidth;
  const int networkGroupX = networkX + (networkW - networkGroupWidth) / 2;
  drawWifiIcon(networkGroupX + 7, networkY + 19);
  _tft.setCursor(networkGroupX + 18, networkY + 23);
  _tft.print(networkText);

  _tft.fillRoundRect(12, 153, SCREEN_WIDTH - 24, 76, 10, COR_TILE);
  _tft.setTextColor(COR_TEXTO_AZUL);
  _tft.setCursor(20, 169);
  _tft.print("Mensagem Web:");
  _tft.setTextColor(COR_TEXTO_AZUL);
  _tft.setCursor(20, 184);
  _tft.setTextWrap(true);
  _tft.print(webMessage);
  _tft.setTextWrap(false);
  _tft.setFont(nullptr);
}
