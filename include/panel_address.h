#pragma once
#include <stdint.h>

// Cada interruptor cerrado conecta su GPIO a masa.
inline uint32_t panelAddress(bool dip1High, bool dip2High, bool dip3High, bool dip4High) {
  return 0x100u + (dip1High ? 0 : 1) + (dip2High ? 0 : 2)
                + (dip3High ? 0 : 4) + (dip4High ? 0 : 8);
}
