#include <Arduino.h>
#include <Adafruit_NeoPixel.h>
#include <esp_twai.h>
#include <esp_twai_onchip.h>
#include <driver/pulse_cnt.h>
#include <driver/gpio.h>
#include <freertos/queue.h>
#include "config.h"
#include "can_watchdog.h"
#include "indication.h"
#include "panel_address.h"

namespace {
uint32_t panelId;
int rxIdle, rxLow, rxHigh;

// Comprobación breve de continuidad antes de asignar los GPIO a TWAI.
void checkPins() {
  pinMode(Pins::canRx, INPUT_PULLUP);
  pinMode(Pins::canTx, OUTPUT_OPEN_DRAIN);
  digitalWrite(Pins::canTx, HIGH);
  delayMicroseconds(50);
  rxIdle = digitalRead(Pins::canRx);
  digitalWrite(Pins::canTx, LOW);
  delayMicroseconds(20);
  rxLow = digitalRead(Pins::canRx);
  digitalWrite(Pins::canTx, HIGH);
  delayMicroseconds(50);
  rxHigh = digitalRead(Pins::canRx);
  pinMode(Pins::canTx, INPUT_PULLUP);
}
constexpr uint8_t brightness = 32;
constexpr uint32_t amber = 0xFFB000;
Adafruit_NeoPixel matrix(64, Pins::led, NEO_GRB + NEO_KHZ800);
uint16_t indication = ' ';

struct Message {
  uint8_t data[8];
  uint8_t length;
};
QueueHandle_t messages;
QueueHandle_t txResults;
twai_node_handle_t node = nullptr;
struct Diagnostics {
  uint32_t total, matched, lastId;
  uint32_t heartbeats;
  bool extended, remote;
};
Diagnostics stats{};
portMUX_TYPE statsLock = portMUX_INITIALIZER_UNLOCKED;
pcnt_unit_handle_t rxCounter = nullptr;

// Cuenta flancos en RX incluso cuando TWAI no reconoce una trama completa.
void startRxCounter() {
  pcnt_unit_config_t unit{};
  unit.low_limit = -30000;
  unit.high_limit = 30000;
  unit.flags.accum_count = true;
  ESP_ERROR_CHECK(pcnt_new_unit(&unit, &rxCounter));
  pcnt_chan_config_t input{};
  input.edge_gpio_num = Pins::canRx;
  input.level_gpio_num = -1;
  pcnt_channel_handle_t channel = nullptr;
  ESP_ERROR_CHECK(pcnt_new_channel(rxCounter, &input, &channel));
  ESP_ERROR_CHECK(pcnt_channel_set_edge_action(channel, PCNT_CHANNEL_EDGE_ACTION_HOLD,
                                              PCNT_CHANNEL_EDGE_ACTION_INCREASE));
  ESP_ERROR_CHECK(pcnt_unit_add_watch_point(rxCounter, unit.high_limit));
  ESP_ERROR_CHECK(pcnt_unit_enable(rxCounter));
  ESP_ERROR_CHECK(pcnt_unit_clear_count(rxCounter));
  ESP_ERROR_CHECK(pcnt_unit_start(rxCounter));
}

void reportBus() {
  static uint32_t lastReport = 0;
  if (millis() - lastReport < 2000 || !Serial) return;
  lastReport = millis();
  if (canSelfTest) Serial.printf("[GPIO] Arranque TX=101 RX=%d%d%d\n", rxIdle, rxLow, rxHigh);
  portENTER_CRITICAL(&statsLock);
  const Diagnostics snapshot = stats;
  portEXIT_CRITICAL(&statsLock);
  twai_node_status_t status{};
  twai_node_record_t record{};
  const esp_err_t result = twai_node_get_info(node, &status, &record);
  if (result != ESP_OK) {
    Serial.printf("[CAN] Error de estado: %s\n", esp_err_to_name(result));
    return;
  }
  Serial.printf("[CAN] TX=%d RX=%d 500 kbit/s ID=0x%03X | total=%u para_panel=%u ",
                int(Pins::canTx), int(Pins::canRx), unsigned(panelId),
                unsigned(snapshot.total), unsigned(snapshot.matched));
  if (snapshot.total) {
    Serial.printf("ultimo=0x%03X %s%s ", unsigned(snapshot.lastId),
                  snapshot.extended ? "EXT" : "STD", snapshot.remote ? " RTR" : "");
  } else {
    Serial.print("SIN TRAMAS ");
  }
  int edges = 0;
  if (pcnt_unit_get_count(rxCounter, &edges) == ESP_OK) {
    Serial.printf("nivelRX=%d flancosRX=%d ", gpio_get_level(Pins::canRx), edges);
    pcnt_unit_clear_count(rxCounter);
  }
  Serial.printf("latidos=%u errores=%u REC=%u TEC=%u\n", unsigned(snapshot.heartbeats), unsigned(record.bus_err_num),
                unsigned(status.rx_error_count), unsigned(status.tx_error_count));
}

bool IRAM_ATTR receiveFrame(twai_node_handle_t node, const twai_rx_done_event_data_t *, void *) {
  Message message{};
  twai_frame_t frame{};
  frame.buffer = message.data;
  frame.buffer_len = sizeof(message.data);
  if (twai_node_receive_from_isr(node, &frame) != ESP_OK) return false;
  const bool matches = !frame.header.ide && !frame.header.rtr &&
                       frame.header.id == panelId && frame.header.dlc <= sizeof(message.data);
  portENTER_CRITICAL_ISR(&statsLock);
  ++stats.total;
  if (matches) ++stats.matched;
  if (!frame.header.ide && !frame.header.rtr && frame.header.id == canHeartbeatId &&
      frame.header.dlc == 2 && message.data[0] == 'H' && message.data[1] == 'B')
    ++stats.heartbeats;
  stats.lastId = frame.header.id;
  stats.extended = frame.header.ide;
  stats.remote = frame.header.rtr;
  portEXIT_CRITICAL_ISR(&statsLock);
  if (!matches) return false;

  message.length = frame.header.dlc;
  BaseType_t wake = pdFALSE;
  // El panel solo necesita la indicación más reciente.
  xQueueOverwriteFromISR(messages, &message, &wake);
  return wake == pdTRUE;
}

bool IRAM_ATTR testTxDone(twai_node_handle_t, const twai_tx_done_event_data_t *event, void *) {
  const bool success = event->is_tx_success;
  BaseType_t wake = pdFALSE;
  xQueueOverwriteFromISR(txResults, &success, &wake);
  return wake == pdTRUE;
}

void runSelfTest() {
  static uint32_t last = 0;
  if (millis() - last < 1000) {
    delay(10);
    return;
  }
  last = millis();
  // El controlador conserva los punteros hasta completar la transmisión.
  static uint8_t payload = 'A';
  static twai_frame_t frame{};
  if (twai_node_transmit_wait_all_done(node, 20) != ESP_OK) {
    Serial.println("[SELFTEST] ERROR: TX anterior pendiente o bus inactivo");
    return;
  }
  frame.header.id = panelId;
  frame.header.dlc = 1;
  frame.buffer = &payload;
  frame.buffer_len = 1;
  xQueueReset(messages);
  xQueueReset(txResults);
  Serial.printf("[SELFTEST] TX ID=0x%03X DATA=41\n", unsigned(panelId));
  const esp_err_t result = twai_node_transmit(node, &frame, 20);
  if (result != ESP_OK) {
    Serial.printf("[SELFTEST] ERROR TX: %s\n", esp_err_to_name(result));
    return;
  }
  bool sent = false;
  if (xQueueReceive(txResults, &sent, pdMS_TO_TICKS(150)) != pdTRUE || !sent) {
    Serial.println("[SELFTEST] ERROR: TX fallida o sin confirmar");
    return;
  }
  Message echo{};
  if (xQueueReceive(messages, &echo, pdMS_TO_TICKS(150)) != pdTRUE) {
    Serial.println("[SELFTEST] ERROR: sin eco RX del ID enviado");
    return;
  }
  // receiveFrame ya comprueba ID, formato estándar y trama de datos.
  if (echo.length != 1 || echo.data[0] != payload) {
    Serial.println("[SELFTEST] ERROR: datos RX distintos");
    return;
  }
  Serial.printf("[SELFTEST] RX ID=0x%03X DATA=%02X\n", unsigned(panelId), unsigned(echo.data[0]));
  Serial.println("[SELFTEST] RESULTADO OK");
}

void logReception(const Message &message) {
  if (!Serial) return;
  char ascii[9]{};
  char hex[25]{};
  unsigned offset = 0;
  for (unsigned i = 0; i < message.length; ++i) {
    const unsigned byteValue = message.data[i];
    ascii[i] = byteValue >= 32 && byteValue <= 126 ? byteValue : '.';
    offset += snprintf(hex + offset, sizeof(hex) - offset, i ? " %02X" : "%02X", byteValue);
  }
  const char *status = "OK";
  if (indication == ' ') {
    status = isOffCommand(reinterpret_cast<const char *>(message.data), message.length)
                 ? "OK APAGADO" : "ERROR: comando desconocido, panel apagado";
  }
  Serial.printf("[CAN RX] ID=0x%03X DLC=%u HEX=[%s] ASCII=\"%s\" -> %s\n",
                unsigned(panelId), unsigned(message.length), hex, ascii, status);
}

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
  for (uint8_t pin : Pins::dip) pinMode(pin, INPUT_PULLUP);
  delay(10);
  panelId = panelAddress(digitalRead(Pins::dip[0]), digitalRead(Pins::dip[1]),
                         digitalRead(Pins::dip[2]), digitalRead(Pins::dip[3]));

  matrix.begin();
  matrix.setBrightness(brightness);
  matrix.clear();
  matrix.show();
  messages = xQueueCreate(1, sizeof(Message));
  ESP_ERROR_CHECK(messages ? ESP_OK : ESP_ERR_NO_MEM);
  twai_onchip_node_config_t config{};
  config.io_cfg.tx = Pins::canTx;
  config.io_cfg.rx = Pins::canRx;
  config.io_cfg.quanta_clk_out = GPIO_NUM_NC;
  config.io_cfg.bus_off_indicator = GPIO_NUM_NC;
  config.bit_timing.bitrate = 500000;
  config.tx_queue_depth = 1;
  config.flags.enable_self_test = canSelfTest;
  config.flags.enable_loopback = canSelfTest;
  if (canSelfTest) checkPins();
  startRxCounter();
  ESP_ERROR_CHECK(twai_new_node_onchip(&config, &node));

  // Máscara cero para diagnosticar el bus. receiveFrame filtra las órdenes del panel.
  twai_mask_filter_config_t filter{};
  ESP_ERROR_CHECK(twai_node_config_mask_filter(node, 0, &filter));
  twai_event_callbacks_t callbacks{};
  callbacks.on_rx_done = receiveFrame;
  if (canSelfTest) {
    txResults = xQueueCreate(1, sizeof(bool));
    ESP_ERROR_CHECK(txResults ? ESP_OK : ESP_ERR_NO_MEM);
    callbacks.on_tx_done = testTxDone;
  }
  ESP_ERROR_CHECK(twai_node_register_event_callbacks(node, &callbacks, nullptr));
  ESP_ERROR_CHECK(twai_node_enable(node));
  Serial.print("CAN 500 kbit/s ID 0x");
  Serial.println(panelId, HEX);
}

void loop() {
  if (canSelfTest) {
    runSelfTest();
    reportBus();
    return;
  }
  static CanWatchdog watchdog;
  static uint32_t previousBeats = 0;
  static bool recovering = false;
  Message message;
  const bool received = xQueueReceive(messages, &message, pdMS_TO_TICKS(20)) == pdTRUE;
  portENTER_CRITICAL(&statsLock);
  const uint32_t beats = stats.heartbeats;
  portEXIT_CRITICAL(&statsLock);
  twai_node_status_t status{};
  twai_node_record_t record{};
  const bool readable = twai_node_get_info(node, &status, &record) == ESP_OK;
  const bool fault = !readable || status.state == TWAI_ERROR_PASSIVE ||
                     status.state == TWAI_ERROR_BUS_OFF;
  const uint32_t now = millis();
  if (!fault && (received || beats != previousBeats)) watchdog.received(now);
  previousBeats = beats;
  const bool lost = watchdog.lost(now, canTimeoutMs, fault);
  if (lost) {
    indication = ' ';
  } else if (received && !fault) {
    indication = decodeIndication(reinterpret_cast<const char *>(message.data), message.length);
  }
  refresh();
  if (lost) Serial.println(fault ? "[CAN] Fallo del controlador. Panel apagado"
                                 : "[CAN] Sin comunicacion. Panel apagado");
  if (readable && status.state == TWAI_ERROR_BUS_OFF) {
    if (!recovering) recovering = twai_node_recover(node) == ESP_OK;
  } else if (readable) {
    recovering = false;
  }
  if (received && !fault) logReception(message);
  reportBus();
}
