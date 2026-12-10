#pragma once
#include <Arduino.h>

constexpr int LED_PIN = 2;  // D2 / GPIO 2: LED azul de status Wi-Fi
// constexpr int SDA_PIN = 21;
// constexpr int SCL_PIN = 22;
// constexpr uint8_t OLED_ADDRESS = 0x3C;
// constexpr int SCREEN_WIDTH = 128;
// constexpr int SCREEN_HEIGHT = 64;

constexpr int MAX_TEXTO = 100;
constexpr unsigned long TEMPO_STANDBY = 30000UL;
constexpr const char* NOME_PROJETO = "Morango Farm";
constexpr int DHT_PIN = 4;                          // GPIO do DHT11 (ajuste conforme sua ligação)
constexpr int FAN_RELAY_PIN = 19;                   // GPIO do relé do ventilador
constexpr int WATER_RELAY_PIN = 25;                 // GPIO do relé da bomba d'água
constexpr int HEATER_RELAY_PIN = 26;                // GPIO do relé do aquecedor
constexpr unsigned long FAN_CYCLE_INTERVAL = 30000UL; // 30 segundos ligado/desligado
constexpr unsigned long INTERVALO_ENVIO = 300000UL; // 5 minutos
constexpr float TEMP_PADRAO = 0.0f;       // valor enviado se o sensor falhar
constexpr float UMID_PADRAO = 10.0f;
constexpr int   LIMITE_FALHAS = 3;        // leituras inválidas seguidas até declarar falha

// Pinos do TFT (SPI)
constexpr int TFT_CS   = 5;
constexpr int TFT_DC   = 21;   // antes 27
constexpr int TFT_RST  = 22;   // antes 26
constexpr int TFT_SCK  = 18;
constexpr int TFT_MOSI = 23;

constexpr int SCREEN_WIDTH = 240;
constexpr int SCREEN_HEIGHT = 320;   // TFT SPI retrato 240x320
