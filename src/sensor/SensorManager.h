#pragma once
#include <Arduino.h>
#include <DHT.h>
#include "config.h"

constexpr int N_AMOSTRAS = 3;   // tamanho da média móvel

class SensorManager {
public:
  SensorManager(uint8_t pin, uint8_t type);
  void begin();
  void update();                        // não bloqueante, chamar no loop()
  bool hasData() const { return _count > 0; }
  bool isFailing() const { return _failures >= LIMITE_FALHAS; }
  float temperature() const;            // média móvel, ou padrão se o sensor falhou
  float humidity() const;               // média móvel, ou padrão se o sensor falhou
  bool hasLastValid() const { return _hasLast; }
  float lastTemperature() const { return _lastT; }   // última leitura válida (bruta)
  float lastHumidity() const { return _lastH; }

private:
  DHT _dht;
  float _bufT[N_AMOSTRAS] = {0};
  float _bufH[N_AMOSTRAS] = {0};
  int _idx = 0;
  int _count = 0;
  int _failures = 0;
  float _sumT = 0, _sumH = 0;
  unsigned long _lastRead = 0;
  float _lastT = 0, _lastH = 0;
  bool _hasLast = false;

  void resetBuffer();
};