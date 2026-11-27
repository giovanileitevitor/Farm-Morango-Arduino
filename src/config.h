#pragma once
#include <Arduino.h>

constexpr int LED_PIN = 2;
// constexpr int SDA_PIN = 21;
// constexpr int SCL_PIN = 22;
// constexpr uint8_t OLED_ADDRESS = 0x3C;
// constexpr int SCREEN_WIDTH = 128;
// constexpr int SCREEN_HEIGHT = 64;

constexpr int MAX_TEXTO = 100;
constexpr unsigned long TEMPO_STANDBY = 30000UL;
constexpr const char* NOME_PROJETO = "Morango Farm";
constexpr int DHT_PIN = 4;                          // GPIO do DHT11 (ajuste conforme sua ligação)
constexpr unsigned long INTERVALO_ENVIO = 30000UL;  // 30 segundos
constexpr float TEMP_PADRAO = 0.0f;       // valor enviado se o sensor falhar
constexpr float UMID_PADRAO = 10.0f;
constexpr int   LIMITE_FALHAS = 3;        // leituras inválidas seguidas até declarar falha

// Pinos do TFT (SPI)
constexpr int TFT_CS   = 5;
constexpr int TFT_DC   = 27;
constexpr int TFT_RST  = 26;
constexpr int TFT_BL   = 25;   // backlight (PWM)
constexpr int TFT_SCK  = 18;
constexpr int TFT_MOSI = 23;
constexpr int TFT_MISO = 19;

constexpr int SCREEN_WIDTH = 320;    // modo paisagem
constexpr int SCREEN_HEIGHT = 240;