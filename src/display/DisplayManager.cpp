#include "DisplayManager.h"
#include "config.h"

namespace {
  const char* TITULO = "Morango";
  const char* SUB    = "Farm";
  const int X_TITULO = 22;
  const int Y_TITULO = 6;
  const int X_SUB_FINAL = 40;
  const int Y_SUB = 28;
  const int ALTURA_BARRA = 11;
  const int LOGO_W = 86;
  const int LOGO_H = 14;
}

DisplayManager::DisplayManager()
  : _oled(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire, -1) {}

bool DisplayManager::begin() {
  Wire.begin(SDA_PIN, SCL_PIN);
  if (!_oled.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    return false;
  }
  _oled.setRotation(2);   // 180°; use 0 para a orientação normal
  _oled.clearDisplay();
  _oled.display();
  return true;
}

void DisplayManager::setBrightness(uint8_t level) {
  _oled.ssd1306_command(SSD1306_SETCONTRAST);
  _oled.ssd1306_command(level);
}

// ---------- Desenhos básicos ----------
void DisplayManager::drawStrawberry(int cx, int cy, int r) {
  _oled.fillCircle(cx, cy, r, SSD1306_WHITE);
  _oled.fillTriangle(cx - r, cy, cx + r, cy, cx, cy + r + r / 2 + 1, SSD1306_WHITE);
  if (r >= 5) {
    _oled.drawPixel(cx - 2, cy - 1, SSD1306_BLACK);
    _oled.drawPixel(cx + 2, cy - 1, SSD1306_BLACK);
    _oled.drawPixel(cx,     cy + 2, SSD1306_BLACK);
    _oled.drawPixel(cx - 2, cy + 3, SSD1306_BLACK);
    _oled.drawPixel(cx + 2, cy + 3, SSD1306_BLACK);
    _oled.drawLine(cx, cy - r, cx - 3, cy - r - 3, SSD1306_WHITE);
    _oled.drawLine(cx, cy - r, cx + 3, cy - r - 3, SSD1306_WHITE);
    _oled.drawLine(cx, cy - r, cx,     cy - r - 4, SSD1306_WHITE);
  }
}

void DisplayManager::drawTitle(int letters, int yAnim) {
  _oled.setTextSize(2);
  _oled.setTextColor(SSD1306_WHITE);
  for (int i = 0; i < letters; i++) {
    int y = (i == letters - 1) ? yAnim : Y_TITULO;
    _oled.setCursor(X_TITULO + i * 12, y);
    _oled.write(TITULO[i]);
  }
}

void DisplayManager::drawStatusBar(bool wifiOk, long rssi) {
  _oled.fillRect(0, 0, SCREEN_WIDTH, ALTURA_BARRA, SSD1306_WHITE);
  _oled.setTextSize(1);
  _oled.setTextColor(SSD1306_BLACK);
  _oled.setCursor(2, 2);
  _oled.print(NOME_PROJETO);

  if (wifiOk) {
    int nivel = rssi > -55 ? 4 : rssi > -65 ? 3 : rssi > -75 ? 2 : 1;
    for (int i = 0; i < 4; i++) {
      int h = 2 + i * 2;
      int x = 108 + i * 5;
      if (i < nivel) _oled.fillRect(x, 9 - h, 3, h, SSD1306_BLACK);
      else           _oled.drawRect(x, 9 - h, 3, h, SSD1306_BLACK);
    }
  } else {
    _oled.setCursor(116, 2);
    _oled.print("X");
  }
  _oled.setTextColor(SSD1306_WHITE);
}

// ---------- Telas ----------
void DisplayManager::playBootAnimation() {
  const int total = strlen(TITULO);

  for (int letra = 1; letra <= total; letra++) {
    for (int y = -16; y <= Y_TITULO; y += 4) {
      _oled.clearDisplay();
      drawTitle(letra, y);
      _oled.display();
      delay(15);
    }
  }

  for (int x = SCREEN_WIDTH; x >= X_SUB_FINAL; x -= 6) {
    _oled.clearDisplay();
    drawTitle(total, Y_TITULO);
    _oled.setCursor(x, Y_SUB);
    _oled.print(SUB);
    _oled.display();
    delay(15);
  }

  for (int r = 1; r <= 6; r++) {
    _oled.clearDisplay();
    drawTitle(total, Y_TITULO);
    _oled.setCursor(X_SUB_FINAL, Y_SUB);
    _oled.print(SUB);
    drawStrawberry(108, 36, r);
    _oled.display();
    delay(80);
  }

  for (int p = 0; p <= 100; p += 4) {
    _oled.fillRect(14, 52, 100, 10, SSD1306_BLACK);
    _oled.drawRect(14, 52, 100, 10, SSD1306_WHITE);
    _oled.fillRect(16, 54, (96 * p) / 100, 6, SSD1306_WHITE);
    _oled.display();
    delay(25);
  }
}

void DisplayManager::showMessage(const String& linha1, const String& linha2) {
  _oled.clearDisplay();
  _oled.setTextSize(1);
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setCursor(0, 0);
  _oled.println(linha1);
  _oled.println(linha2);
  _oled.display();
}

// void DisplayManager::showText(const String& text, bool wifiOk, long rssi) {
//   _oled.clearDisplay();
//   drawStatusBar(wifiOk, rssi);

//   _oled.setTextSize(1);
//   _oled.setTextColor(SSD1306_WHITE);
//   _oled.setTextWrap(true);
//   _oled.setCursor(0, 14);
//   _oled.print(text);
//   _oled.display();
// }

void DisplayManager::showIP(const String& ip, bool wifiOk, long rssi) {
  _oled.clearDisplay();
  drawStatusBar(wifiOk, rssi);

  _oled.setTextSize(1);
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setCursor(0, 16);
  _oled.println(wifiOk ? "WiFi conectado!" : "Sem WiFi");
  _oled.println();
  _oled.println("Acesse no celular:");
  _oled.print(ip);
  _oled.display();
}

void DisplayManager::updateStandbyAnimation() {
  if (millis() - _lastFrame < 40) return;   // ~25 quadros por segundo
  _lastFrame = millis();

  _x += _dx;
  _y += _dy;
  if (_x <= 0 || _x + LOGO_W >= SCREEN_WIDTH)  _dx = -_dx;
  if (_y <= 0 || _y + LOGO_H >= SCREEN_HEIGHT) _dy = -_dy;

  _oled.clearDisplay();
  drawStrawberry(_x + 5, _y + 5, 4);
  _oled.setTextSize(1);
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setCursor(_x + 14, _y + 3);
  _oled.print(NOME_PROJETO);
  _oled.display();
}

void DisplayManager::updateStandbyAnimation(const char* line1, const char* line2) {
  if (millis() - _lastFrame < 40) return;   // ~25 quadros por segundo
  _lastFrame = millis();

  int len = max((int)strlen(line1), (int)strlen(line2));
  int w = 14 + 6 * len;    // morango (14 px) + texto (6 px por caractere)
  int h = 18;              // duas linhas de texto

  _x += _dx;
  _y += _dy;
  if (_x <= 0)                  { _x = 0;                  _dx = 1;  }
  if (_x + w >= SCREEN_WIDTH)   { _x = SCREEN_WIDTH - w;   _dx = -1; }
  if (_y <= 0)                  { _y = 0;                  _dy = 1;  }
  if (_y + h >= SCREEN_HEIGHT)  { _y = SCREEN_HEIGHT - h;  _dy = -1; }

  _oled.clearDisplay();
  drawStrawberry(_x + 5, _y + 8, 4);
  _oled.setTextSize(1);
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setCursor(_x + 14, _y + 1);
  _oled.print(line1);
  _oled.setCursor(_x + 14, _y + 10);
  _oled.print(line2);
  _oled.display();
}

void DisplayManager::showText(const String& text, bool wifiOk, long rssi, const String& footer) {
  _oled.clearDisplay();
  drawStatusBar(wifiOk, rssi);

  _oled.setTextSize(1);
  _oled.setTextColor(SSD1306_WHITE);
  _oled.setTextWrap(true);
  _oled.setCursor(0, 14);
  _oled.print(text);

  if (footer.length() > 0) {          // última linha da tela
    _oled.setCursor(0, 56);
    _oled.print(footer);
  }
  _oled.display();
}