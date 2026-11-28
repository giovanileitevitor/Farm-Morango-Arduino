#include "DisplayManager.h"
#include "config.h"
#include <math.h>
#include <Fonts/FreeSans9pt7b.h>

namespace {
  const char* TITULO = "Morango";
  const char* SUB    = "Farm";
  const int CHAR_W = 24, CHAR_H = 32;            // texto tamanho 4
  const int X_TITULO = (320 - 7 * CHAR_W) / 2;   // 76
  const int Y_TITULO = 40;
  const int X_SUB_FINAL = (320 - 4 * CHAR_W) / 2; // 112
  const int Y_SUB = 96;

  const int BAR_H = 28;

  const uint16_t COR_FUNDO = ST77XX_BLACK;
  const uint16_t COR_FUNDO_STANDBY = 0xF514;       // vermelho claro
  const uint16_t COR_TEXTO = ST77XX_WHITE;
  const uint16_t COR_BARRA = 0xD149;             // vermelho morango
}

DisplayManager::DisplayManager()
  : _tft(TFT_CS, TFT_DC, TFT_RST) {}

bool DisplayManager::begin() {
  SPI.begin(TFT_SCK, -1, TFT_MOSI, TFT_CS);   // sem MISO
  _tft.init(240, 320);                        // resolução em retrato
  _tft.setSPISpeed(40000000);
  _tft.setRotation(1);                        // paisagem; use 3 para girar 180°
  _tft.fillScreen(COR_FUNDO);
  return true;
}

// ---------- Desenhos ----------
void DisplayManager::drawStrawberry(int cx, int cy, int r) {
  _tft.fillCircle(cx, cy, r, ST77XX_RED);
  _tft.fillTriangle(cx - r, cy, cx + r, cy, cx, cy + r + r / 2 + 1, ST77XX_RED);

  // folhas (coroa verde)
  _tft.fillTriangle(cx - r / 2, cy - r + 2, cx + r / 2, cy - r + 2,
                    cx, cy - r - r / 3, ST77XX_GREEN);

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

void DisplayManager::drawRotatingAsterisk() {
  if (millis() - _lastAsteriskFrame < 40) return;
  _lastAsteriskFrame = millis();

  const int cx = SCREEN_WIDTH - 16;
  const int cy = BAR_H / 2;
  _tft.fillRect(cx - 12, 0, 25, BAR_H, COR_FUNDO_STANDBY);
  for (int i = 0; i < 3; i++) {
    float angle = (_asteriskAngle + i * 60) * 0.0174533f;
    int dx = (int)lroundf(cosf(angle) * 9);
    int dy = (int)lroundf(sinf(angle) * 9);
    _tft.drawLine(cx - dx, cy - dy, cx + dx, cy + dy, COR_BARRA);
  }
  _asteriskAngle = (_asteriskAngle + 8) % 360;
}

// ---------- Splash screen ----------
void DisplayManager::playBootAnimation() {
  _inStandby = false;
  _tft.fillScreen(COR_FUNDO);
  _tft.setTextSize(4);
  _tft.setTextColor(COR_TEXTO);
  const int total = strlen(TITULO);

  // 1) Letras de "Morango" caem, uma por vez (só a coluna da letra é redesenhada)
  for (int i = 0; i < total; i++) {
    int x = X_TITULO + i * CHAR_W;
    for (int y = -CHAR_H; y <= Y_TITULO; y += 8) {
      _tft.fillRect(x, 0, CHAR_W, Y_TITULO + CHAR_H, COR_FUNDO);
      _tft.setCursor(x, y);
      _tft.write(TITULO[i]);
      delay(15);
    }
  }

  // 2) "Farm" desliza da direita
  _tft.setTextColor(COR_BARRA);
  for (int x = SCREEN_WIDTH; ; x -= 12) {
    if (x < X_SUB_FINAL) x = X_SUB_FINAL;
    _tft.fillRect(x, Y_SUB, 4 * CHAR_W + 12, CHAR_H, COR_FUNDO);
    _tft.setCursor(x, Y_SUB);
    _tft.print(SUB);
    delay(15);
    if (x == X_SUB_FINAL) break;
  }

  // 3) Morango cresce ao lado de "Farm"
  for (int r = 2; r <= 16; r += 2) {
    drawStrawberry(262, 108, r);
    delay(60);
  }

  // 4) Barra de carregamento
  _tft.drawRect(40, 170, 240, 20, COR_TEXTO);
  for (int p = 0; p <= 100; p += 4) {
    _tft.fillRect(42, 172, (236 * p) / 100, 16, ST77XX_YELLOW);
    delay(25);
  }
}

void DisplayManager::updateStandbyScreen(const char* line1, const char* line2, const char* line3,
                                         bool wifiOk, const String& ip, const char* wifiSsid) {
  bool changed = !_inStandby || _standbyLine1 != line1 || _standbyLine2 != line2 ||
                 _standbyLine3 != line3 || _standbyWifiOk != wifiOk || _standbyIp != ip ||
                 _standbySsid != wifiSsid;
  if (!changed) {
    drawRotatingAsterisk();
    return;
  }

  _standbyLine1 = line1;
  _standbyLine2 = line2;
  _standbyLine3 = line3;
  _standbyWifiOk = wifiOk;
  _standbyIp = ip;
  _standbySsid = wifiSsid;

  _tft.fillScreen(COR_FUNDO_STANDBY);
  _inStandby = true;
  _tft.fillRect(0, 0, SCREEN_WIDTH, BAR_H, COR_FUNDO_STANDBY);
  drawStrawberry(16, 14, 8);

  _tft.setFont(&FreeSans9pt7b);
  _tft.setTextSize(1);
  _tft.setTextColor(ST77XX_BLACK);
  _tft.setCursor(32, 19);
  _tft.print(NOME_PROJETO);
  _tft.setCursor(8, 44);
  _tft.print(line1);
  int line2X = 8;
  _tft.setCursor(line2X, 61);
  _tft.print(line2);
  const char* grau = strstr(line2, " C");
  if (grau) {
    String prefix(line2);
    prefix.remove((unsigned int)(grau - line2));
    int16_t prefixX, prefixY;
    uint16_t prefixW, prefixH;
    _tft.getTextBounds(prefix.c_str(), 0, 0, &prefixX, &prefixY, &prefixW, &prefixH);
    _tft.drawCircle(line2X + prefixW + 2, 57, 2, ST77XX_BLACK);
  }
  _tft.setCursor(8, 78);
  _tft.print(line3);
  String connectionLine = wifiOk ? "Conectado: " : "Desconectado: ";
  connectionLine += wifiSsid;
  _tft.setCursor(8, 95);
  _tft.print(connectionLine);
  String ipLine = "IP: " + ip;
  _tft.setCursor(8, 112);
  _tft.print(ipLine);
  _tft.setFont(nullptr);
  drawRotatingAsterisk();
}
