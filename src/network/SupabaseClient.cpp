#include "SupabaseClient.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>

void SupabaseClient::begin(const char* url, const char* key) {
  _url = url;
  _key = key;
  _queue = xQueueCreate(1, sizeof(FarmReading));   // guarda só a leitura mais recente
  xTaskCreatePinnedToCore(taskEntry, "supabase", 8192, this, 1, nullptr, 0);
}

void SupabaseClient::send(const FarmReading& r) {
  if (_queue) {
    _lastStatus = -3;  // aguardando resposta da API
    xQueueOverwrite(_queue, &r);
  }
}

void SupabaseClient::taskEntry(void* arg) {
  static_cast<SupabaseClient*>(arg)->run();
}

void SupabaseClient::run() {
  FarmReading r;
  for (;;) {
    if (xQueueReceive(_queue, &r, portMAX_DELAY) == pdTRUE) {
      post(r);
    }
  }
}

void SupabaseClient::post(const FarmReading& r) {
  if (WiFi.status() != WL_CONNECTED) {
    _lastStatus = -1;
    return;
  }

  // temperature e umidade são varchar na tabela, então vão como texto
  char payload[160];
  snprintf(payload, sizeof(payload),
           "{\"device_id\":\"farm_01\",\"temperature\":\"%.1f\",\"umidade\":\"%.1f\",\"water_on\":%s,\"wind_on\":%s}",
           r.temperature, r.humidity,
           r.waterOn ? "true" : "false",
           r.windOn ? "true" : "false");

  WiFiClientSecure client;
  client.setInsecure();            // só para testes; em produção use setCACert()

  HTTPClient http;
  http.setTimeout(8000);
  if (!http.begin(client, _url)) {
    _lastStatus = -2;
    return;
  }
  http.addHeader("Content-Type", "application/json");
  http.addHeader("apikey", _key);
  http.addHeader("Authorization", String("Bearer ") + _key);
  http.addHeader("Prefer", "return=minimal");

  int code = http.POST((uint8_t*)payload, strlen(payload));
  _lastStatus = code;
  Serial.printf("Supabase HTTP %d | %s\n", code, payload);
  if (code < 0)          Serial.println(http.errorToString(code));
  else if (code >= 300)  Serial.println(http.getString());
  http.end();
}
