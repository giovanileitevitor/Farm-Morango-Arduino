#pragma once
#include <Arduino.h>

constexpr int LED_PIN = 2;
constexpr int SDA_PIN = 21;
constexpr int SCL_PIN = 22;
constexpr int SCREEN_WIDTH = 128;
constexpr int SCREEN_HEIGHT = 64;
constexpr uint8_t OLED_ADDRESS = 0x3C;
constexpr int MAX_TEXTO = 100;
constexpr unsigned long TEMPO_STANDBY = 30000UL;
constexpr const char* NOME_PROJETO = "Morango Farm";