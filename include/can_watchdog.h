#pragma once
#include <stdint.h>

class CanWatchdog {
  uint32_t lastSeen = 0;
  bool active = false;

 public:
  void received(uint32_t now) {
    lastSeen = now;
    active = true;
  }

  // Devuelve true una sola vez por fallo, incluso si millis() desborda.
  bool lost(uint32_t now, uint32_t timeout, bool controllerFault) {
    if (!active || (!controllerFault && (!timeout || now - lastSeen < timeout))) return false;
    active = false;
    return true;
  }
};
