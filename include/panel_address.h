#pragma once
#include <stdint.h>

// Cada interruptor cerrado conecta su GPIO a masa.
inline uint32_t panelAddress(bool gpio8, bool gpio9, bool gpio10, bool gpio11) {
  return 0x100u + (gpio8 ? 0 : 1) + (gpio9 ? 0 : 2)
                + (gpio10 ? 0 : 4) + (gpio11 ? 0 : 8);
}
