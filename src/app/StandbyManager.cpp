#include "StandbyManager.h"

StandbyManager::StandbyManager(unsigned long timeoutMs)
  : _timeout(timeoutMs) {}

void StandbyManager::update() {
  if (!_active && millis() - _last > _timeout) {
    _active = true;
    Serial.println("Standby ativado");
    if (_enter) _enter();
  }
}

void StandbyManager::registerActivity() {
  _last = millis();
  if (_active) {
    _active = false;
    Serial.println("Standby encerrado");
    if (_exit) _exit();
  }
}

void StandbyManager::onEnter(std::function<void()> cb) { _enter = cb; }
void StandbyManager::onExit(std::function<void()> cb)  { _exit = cb; }