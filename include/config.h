#pragma once
#include <Arduino.h>

// Solo en banco, con el panel aislado del resto del bus. false = receptor normal.
constexpr bool canSelfTest = false;
constexpr uint32_t canTimeoutMs = 1000;  // 0 desactiva solo la vigilancia por silencio.
constexpr uint32_t canHeartbeatId = 0x110;

namespace Pins {
constexpr uint8_t led = 13;  // DIN de la matriz. En el esquema original es GPIO4.
constexpr uint8_t swf = 5;   // Reservado, sin uso.
constexpr gpio_num_t canTx = GPIO_NUM_12;
constexpr gpio_num_t canRx = GPIO_NUM_11;

// DIP 1 a 4 en orden de peso (1, 2, 4, 8). ON conecta a GND.
constexpr uint8_t dip[4] = {1, 2, 3, 4};
}
