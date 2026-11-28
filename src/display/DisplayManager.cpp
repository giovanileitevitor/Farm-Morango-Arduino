#include "DisplayManager.h"
#include "config.h"

namespace {
  const char* TITULO = "Morango";
  const char* SUB    = "Farm";
  const int CHAR_W = 24, CHAR_H = 32;            // texto tamanho 4
  const int X_TITULO = (320 - 7 * CHAR_W) / 2;   // 76
  const int Y_TITULO = 40;
  const int X_SUB_FINAL = (320 - 4 * CHAR_W) / 2; // 112
  const int Y_SUB = 96;

  const int BAR_H = 28;
  const int FOOTER_H = 28;

  const uint16_t COR_FUNDO = ST77XX_BLACK;
  const uint16_t COR_TEXTO = ST77XX_WHITE;
  const uint16_t COR_TEXTO2 = ST77XX_YELLOW;
  const uint16_t COR_TEXTO3 = ST77XX_CYAN;
  const uint16_t COR_TEXTO4 = ST77XX_MAGENTA;
  const uint16_t COR_TEXTO5 = ST77XX_ORANGE;
  const uint16_t COR_TEXTO6 = ST77XX_GREEN;
  const uint16_t COR_TEXTO7 = ST77XX_BLUE;
  const uint16_t COR_TEXTO8 = ST77XX_RED;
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

void DisplayManager::setBrightness(uint8_t level) {
  (void)level;   // este módulo não tem controle de backlight
}

void DisplayManager::leaveStandby() {
  if (_inStandby) {
    _tft.fillScreen(COR_FUNDO);
    _inStandby = false;
  }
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

void DisplayManager::drawStatusBar(bool wifiOk, long rssi) {
  _tft.fillRect(0, 0, SCREEN_WIDTH, BAR_H, COR_BARRA);
  _tft.setTextSize(2);
  _tft.setTextColor(COR_TEXTO);
  _tft.setCursor(6, 6);
  _tft.print(NOME_PROJETO);

  if (wifiOk) {
    int nivel = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
    for (int i = 0; i < 4; i++) {
      int h = 6 + i * 5;               // 6, 11, 16, 21
      int x = 270 + i * 10;
      if (i < nivel) _tft.fillRect(x, 25 - h, 7, h, COR_TEXTO);
      else           _tft.drawRect(x, 25 - h, 7, h, COR_TEXTO);
    }
  } else {
    _tft.setCursor(296, 6);
    _tft.print("X");
  }
}

// ---------- Telas ----------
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

void DisplayManager::showMessage(const String& linha1, const String& linha2) {
  _tft.fillScreen(COR_FUNDO);
  _inStandby = false;
  _tft.setTextSize(2);
  _tft.setTextColor(COR_TEXTO);
  _tft.setCursor(4, 8);
  _tft.println(linha1);
  _tft.setCursor(4, 40);
  _tft.println(linha2);
}

void DisplayManager::showText(const String& text, bool wifiOk, long rssi, const String& footer) {
  leaveStandby();
  drawStatusBar(wifiOk, rssi);

  // área do texto (redesenha só esta região, sem apagar a tela toda)
  _tft.fillRect(0, BAR_H, SCREEN_WIDTH, SCREEN_HEIGHT - BAR_H - FOOTER_H, COR_FUNDO);
  _tft.setTextSize(2);
  _tft.setTextColor(COR_TEXTO);
  _tft.setTextWrap(true);
  _tft.setCursor(4, BAR_H + 8);
  _tft.print(text);

  // rodapé
  _tft.fillRect(0, SCREEN_HEIGHT - FOOTER_H, SCREEN_WIDTH, FOOTER_H, COR_FUNDO);
  if (footer.length() > 0) {
    _tft.setCursor(4, SCREEN_HEIGHT - FOOTER_H + 6);
    _tft.print(footer);
  }
}

void DisplayManager::showIP(const String& ip, bool wifiOk, long rssi) {
  _tft.fillScreen(COR_FUNDO);
  _inStandby = false;
  drawStatusBar(wifiOk, rssi);

  _tft.setTextSize(2);
  _tft.setTextColor(COR_TEXTO);
  _tft.setCursor(4, 44);
  _tft.println(wifiOk ? "WiFi conectado!" : "Sem WiFi");
  _tft.setCursor(4, 90);
  _tft.println("Acesse no celular:");
  _tft.setTextSize(3);
  _tft.setCursor(4, 130);
  _tft.print(ip);
}

void DisplayManager::updateStandbyAnimation(const char* line1, const char* line2) {
  if (millis() - _lastFrame < 30) return;
  _lastFrame = millis();

  if (!_inStandby) {                    // primeiro quadro: limpa a tela uma única vez
    _tft.fillScreen(COR_FUNDO);
    _inStandby = true;
    _px = -1;
  }

  int len = max((int)strlen(line1), (int)strlen(line2));
  int w = 32 + 12 * len;                // morango + texto tamanho 2
  int h = 36;

  if (_px >= 0) _tft.fillRect(_px, _py, _pw, _ph, COR_FUNDO);   // apaga só o quadro anterior

  _x += _dx;
  _y += _dy;
  if (_x <= 0)                 { _x = 0;                 _dx = 2;  }
  if (_x + w >= SCREEN_WIDTH)  { _x = SCREEN_WIDTH - w;  _dx = -2; }
  if (_y <= 0)                 { _y = 0;                 _dy = 2;  }
  if (_y + h >= SCREEN_HEIGHT) { _y = SCREEN_HEIGHT - h; _dy = -2; }

  drawStrawberry(_x + 14, _y + 18, 10);
  _tft.setTextSize(2);
  _tft.setTextColor(COR_TEXTO);
  _tft.setCursor(_x + 30, _y + 2);
  _tft.print(line1);
  _tft.setCursor(_x + 30, _y + 20);
  _tft.print(line2);

  _px = _x; _py = _y; _pw = w; _ph = h;
}