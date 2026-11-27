#include "SensorManager.h"

SensorManager::SensorManager(uint8_t pin, uint8_t type) : _dht(pin, type) {}

void SensorManager::begin() {
  _dht.begin();
}

void SensorManager::resetBuffer() {
  _idx = 0;
  _count = 0;
  _sumT = 0;
  _sumH = 0;
}

void SensorManager::update() {
  if (millis() - _lastRead < 2000) return;   // DHT11: no mínimo 1 s entre leituras
  _lastRead = millis();

  float h = _dht.readHumidity();
  float t = _dht.readTemperature();

  if (isnan(h) || isnan(t)) {
    if (_failures < LIMITE_FALHAS) _failures++;
    Serial.printf("Falha na leitura do DHT11 (%d/%d)\n", _failures, LIMITE_FALHAS);
    if (isFailing()) resetBuffer();          // descarta dados antigos
    return;
  }

  _failures = 0;                             // leitura válida: sensor recuperado
  _lastT = t;                                // guarda a última leitura real
  _lastH = h;
  _hasLast = true;

  if (_count == N_AMOSTRAS) {
    _sumT -= _bufT[_idx];
    _sumH -= _bufH[_idx];
  } else {
    _count++;
  }
  _bufT[_idx] = t;
  _bufH[_idx] = h;
  _sumT += t;
  _sumH += h;
  _idx = (_idx + 1) % N_AMOSTRAS;
}

float SensorManager::temperature() const {
  if (isFailing()) return TEMP_PADRAO;
  return _count ? _sumT / _count : NAN;
}

float SensorManager::humidity() const {
  if (isFailing()) return UMID_PADRAO;
  return _count ? _sumH / _count : NAN;
}