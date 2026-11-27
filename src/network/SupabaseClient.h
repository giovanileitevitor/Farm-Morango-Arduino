#pragma once
#include <Arduino.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

struct FarmReading {
  float temperature;
  float humidity;
  bool waterOn;
  bool windOn;
};

class SupabaseClient {
public:
  void begin(const char* url, const char* key);
  void send(const FarmReading& r);        // não bloqueante: só entrega à task
  int lastStatus() const { return _lastStatus; }   // 201 = inserido com sucesso

private:
  const char* _url = nullptr;
  const char* _key = nullptr;
  QueueHandle_t _queue = nullptr;
  volatile int _lastStatus = 0;

  static void taskEntry(void* arg);
  void run();
  void post(const FarmReading& r);
};