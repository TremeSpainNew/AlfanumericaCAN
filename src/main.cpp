#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <driver/twai.h>
#include "indication.h"
#include "panel_address.h"

namespace {
uint32_t panelId;
constexpr uint8_t ledPin = 4;
constexpr uint8_t brightness = 32;
constexpr uint32_t amber = 0xFFB000;
Adafruit_NeoPixel matrix(64, ledPin, NEO_GRB + NEO_KHZ800);
uint16_t indication = ' ';

void refresh() {
  static uint16_t previous = ' ';
  const uint16_t glyph = isFlashingCrossingGlyph(indication) && (millis() / 500) % 2
                             ? ' ' : indication;
  if (previous == glyph) return;
  previous = glyph;
  matrix.clear();
  if (glyph != ' ') {
    const uint32_t color = isCrossingGlyph(glyph) ? crossingColor(glyph) : amber;
    for (unsigned y = 0; y < 8; ++y)
      for (unsigned x = 0; x < 8; ++x)
        if (panelDisplayPixel(glyph, 7 - x, 7 - y))
          matrix.setPixelColor(y * 8 + x, color);
  }
  matrix.show();
}
}

void setup() {
  Serial.begin(115200);
  for (int pin = 8; pin <= 11; ++pin) pinMode(pin, INPUT_PULLUP);
  delay(10);
  panelId = panelAddress(digitalRead(8), digitalRead(9), digitalRead(10), digitalRead(11));

  matrix.begin();
  matrix.setBrightness(brightness);
  matrix.clear();
  matrix.show();
  twai_general_config_t general = TWAI_GENERAL_CONFIG_DEFAULT(GPIO_NUM_6, GPIO_NUM_7, TWAI_MODE_NORMAL);
  general.tx_queue_len = 0;
  twai_timing_config_t timing = TWAI_TIMING_CONFIG_500KBITS();
  twai_filter_config_t filter = TWAI_FILTER_CONFIG_ACCEPT_ALL();
  filter.acceptance_code = panelId << 21;
  filter.acceptance_mask = ~(0x7FFu << 21);
  ESP_ERROR_CHECK(twai_driver_install(&general, &timing, &filter));
  ESP_ERROR_CHECK(twai_start());
  Serial.print("CAN 500 kbit/s ID 0x");
  Serial.println(panelId, HEX);
}

void loop() {
  twai_message_t frame{};
  if (twai_receive(&frame, pdMS_TO_TICKS(20)) == ESP_OK &&
      !frame.extd && !frame.rtr && frame.identifier == panelId &&
      frame.data_length_code <= sizeof(frame.data)) {
    indication = decodeIndication(reinterpret_cast<const char *>(frame.data),
                                  frame.data_length_code);
  }
  refresh();
}
