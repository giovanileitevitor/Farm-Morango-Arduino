#pragma once
#include <Arduino.h>
#include <functional>

class StandbyManager {
public:
  StandbyManager(unsigned long timeoutMs);
  void update();
  void registerActivity();
  void onEnter(std::function<void()> cb);
  void onExit(std::function<void()> cb);
  bool isActive() const { return _active; }

private:
  unsigned long _timeout;
  unsigned long _last = 0;
  bool _active = false;
  std::function<void()> _enter;
  std::function<void()> _exit;
};