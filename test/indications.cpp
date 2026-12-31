#include "panel_address.h"
#include "can_watchdog.h"
#include "indication.h"
#include <assert.h>

int main() {
  CanWatchdog watchdog;
  assert(!watchdog.lost(5000, 3000, false));
  watchdog.received(5000);
  assert(!watchdog.lost(7999, 3000, false));
  watchdog.received(7999);
  assert(!watchdog.lost(8000, 3000, false));
  assert(watchdog.lost(10999, 3000, false));
  assert(!watchdog.lost(11000, 3000, false));
  watchdog.received(11001);
  assert(!watchdog.lost(21001, 0, false));
  assert(watchdog.lost(21002, 0, true));
  watchdog.received(UINT32_MAX - 999);
  assert(!watchdog.lost(1999, 3000, false));
  assert(watchdog.lost(2000, 3000, false));
  assert(isOffCommand("", 0));
  assert(isOffCommand("Apagado ", 8));
  assert(isOffCommand("Apagada\0", 8));
  assert(isOffCommand(" \0", 2));
  assert(!isOffCommand("FF11B", 5) && decodeIndication("FF11B", 5) == ' ');
  assert(!isOffCommand("200", 3));
  for (unsigned id = 0; id < 16; ++id) {
    assert(panelAddress(!(id & 1), !(id & 2), !(id & 4), !(id & 8)) == 0x100 + id);
  }
  assert(decodeIndication("a", 1) == 'A');
  const auto up = decodeIndication("R", 1);
  assert(up == '!' && decodeIndication("r       ", 8) == up);
  assert(up != decodeIndication("R5", 2) && up != decodeIndication("R50", 3));
  for (int y = 0; y < 8; ++y)
    for (int x = 0; x < 8; ++x)
      assert(panelDisplayPixel(up, x, y) == bool(ARROW_UP_FONT[y] & (0x80 >> x)));
  assert(decodeIndication("7       ", 8) == '7');
  assert(decodeIndication("60", 2) == PANEL_NUMBER_BASE + 60);
  assert(decodeIndication("199", 3) == PANEL_NUMBER_BASE + 199);
  assert(decodeIndication("200", 3) == ' ');
  const auto fixed = decodeIndication("FF10A", 5);
  const auto flash = decodeIndication("FF10B", 5);
  const auto cross = decodeIndication("FF11A   ", 8);
  assert(fixed == PN_PROTECTED && !isFlashingCrossingGlyph(fixed));
  assert(flash == PN_PROTECTED_FLASH && isFlashingCrossingGlyph(flash));
  assert(cross == PN_UNPROTECTED && isFlashingCrossingGlyph(cross));
  assert(crossingColor(fixed) == 0xFFFFFF && crossingColor(flash) == 0xFFFFFF);
  assert(crossingColor(cross) == 0xFFD000);
  for (int y = 0; y < 8; ++y) {
    for (int x = 0; x < 8; ++x) {
      assert(panelDisplayPixel(fixed, x, y) == panelDisplayPixel(flash, x, y));
      if (y >= 2 && y <= 5)
        assert(panelDisplayPixel(fixed, x, y) == (x == 3 || x == 4));
      assert(panelDisplayPixel(cross, x, y) == (x == y || x + y == 7));
    }
  }
  for (const char *dir = "IDR"; *dir; ++dir) {
    for (char digit = '1'; digit <= '9'; ++digit) {
      const char command[] = {*dir, digit, '0'};
      const auto single = decodeIndication(command, 2);
      const auto tens = decodeIndication(command, 3);
      assert(single != ' ' && single != tens && tens != ' ');
      for (int y = 0; y < 8; ++y)
        for (int x = 0; x < 8; ++x) {
          const bool expected = y < 3 ? panelDisplayPixel(tens, x, y)
              : x >= 2 && x < 5 && (PANEL_SMALL_DIGITS[digit - '0'][y - 3] & (4 >> (x - 2)));
          assert(panelDisplayPixel(single, x, y) == expected);
        }
    }
  }
  assert(decodeIndication("D5", 2) == decodeIndication("D5      ", 8));
  assert(decodeIndication("D55", 3) == ' ');
  assert(decodeIndication("I30", 3) == 'd');
  assert(decodeIndication("Apagado", 7) == ' ');
  assert(decodeIndication("", 0) == ' ');
}
