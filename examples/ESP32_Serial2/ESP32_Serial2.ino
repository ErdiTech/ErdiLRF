/*
  ESP32_Serial2 - read an ERDI 905 nm laser rangefinder module on an ESP32.

  Tested build target: ESP32 Dev Module (Arduino-ESP32 core 3.x), compiled in CI.
  The sketch uses the ESP32's UART2 with explicit pins, so it does not touch
  the USB console (UART0) or the flash pins.

  Wiring (module -> ESP32 DevKit):
    module TX  -> GPIO16 (RX2)      3.3 V logic only; check your model page
    module RX  -> GPIO17 (TX2)
    module GND -> GND               one common ground
    module VCC -> its own supply    the supply differs by model (see the manual);
                                    never power the module from a GPIO pin

  On ESP32-S3 / C3 / C6 pick two free GPIOs and change the two pin numbers
  below; the UART matrix routes any pin.

  Change ERDI_TARGET_MODEL to your model. The baud rate, framing and the
  centimetre / millimetre scaling come from the model table.

  Hardware and datasheets: https://erdilrf.com/models/?utm_source=github&utm_medium=example&utm_campaign=erdi-lrf-esp32
*/

#include <ErdiLRF.h>

/* --- configure me ------------------------------------------------------ */
static const ErdiModel ERDI_TARGET_MODEL = ERDI_LRF3000A1;
static const int LRF_RX_PIN = 16;   /* ESP32 pin that receives the module TX */
static const int LRF_TX_PIN = 17;   /* ESP32 pin that drives the module RX   */
/* ----------------------------------------------------------------------- */

HardwareSerial lrfSerial(2);
ErdiLRF lrf(lrfSerial, ERDI_TARGET_MODEL);

void setup() {
  Serial.begin(115200);
  uint32_t baud = erdiDefaultBaud(ERDI_TARGET_MODEL);
  if (baud == 0) {
    Serial.println(F("This model has no usable documented default baud rate; see BasicMeasure for BAUD_OVERRIDE."));
    while (true) {
      delay(1000);
    }
  }
  lrfSerial.begin(baud, SERIAL_8N1, LRF_RX_PIN, LRF_TX_PIN);
  lrf.setTimeout(1000);
  Serial.printf("ERDI laser rangefinder on UART2 @ %lu bps\n", (unsigned long)baud);
}

void loop() {
  ErdiMeasurement m;
  ErdiStatus st = lrf.measure(&m);
  if (st == ERDI_OK && !isnan(m.metres)) {
    Serial.printf("%.3f m\n", m.metres);
  } else if (st == ERDI_ERR_OUT_OF_RANGE) {
    Serial.println("out of range");
  } else if (st == ERDI_ERR_TIMEOUT) {
    Serial.println("timeout - check wiring, baud rate and power");
  } else {
    Serial.printf("error %d\n", (int)st);
  }
  delay(200);
}
