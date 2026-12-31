#pragma once
#include "panel_font.h"
#include <string.h>

inline bool isOffCommand(const char *data, unsigned length) {
  while (length && (data[length - 1] == 0 || data[length - 1] == ' ')) --length;
  return !length || (length == 7 && (!memcmp(data, "Apagado", 7) ||
                                    !memcmp(data, "Apagada", 7)));
}

inline uint16_t decodeIndication(const char *data, unsigned length) {
  while (length && (data[length - 1] == 0 || data[length - 1] == ' ')) --length;
  if (length == 1) {
    char c = data[0];
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    if (c == 'R') return directionalSpeedGlyph(&c, 1);
    return panelGlyphIndex(c) >= 0 ? c : ' ';
  }
  if (length <= 3 && data[0] >= '1' && data[0] <= '9') {
    unsigned number = 0;
    for (unsigned i = 0; i < length; ++i) {
      if (data[i] < '0' || data[i] > '9') return ' ';
      number = number * 10 + data[i] - '0';
    }
    return number <= 199 ? PANEL_NUMBER_BASE + number : ' ';
  }
  const char crossing = crossingGlyph(data, length);
  if (crossing != ' ') return crossing;
  if (data[0] == 'I' || data[0] == 'D' || data[0] == 'R')
    return directionalSpeedGlyph(data, length);
  return ' ';
}
