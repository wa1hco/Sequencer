// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef Config_h
#define Config_h

#include <stdint.h>

// OPEN/CLOSED pin levels for the GAQY212G2S SSRs: drive HIGH to close.
#ifndef OPEN
#define OPEN 0
#endif
#ifndef CLOSED
#define CLOSED 1
#endif

#define CONFIG_MAGIC 0xA5
#define CONFIG_VERSION 3
#define CONFIG_VERSION_V2 2

#define POLARITY_ACTIVE_LOW 0   // asserted when the MCU pin is LOW
#define POLARITY_ACTIVE_HIGH 1  // asserted when the MCU pin is HIGH

#define FS_POLARITY_CLOSED_SAFE 0  // contact closed to ground is safe (pin LOW)
#define FS_POLARITY_OPEN_SAFE 1    // contact open is safe (pin HIGH)

#define FS_DEFAULT_GATE_STEP 4
#define FS_DEFAULT_DEBOUNCE_MS 8
#define FS_DEFAULT_TIMEOUT_MS 1000

// One sequencer step. Packed so EEPROM layout is stable on AVR and host.
struct __attribute__((packed)) sStep {
  uint8_t RxPolarity;  // Rx state, OPEN or CLOSED
  uint8_t Tx_msec;
  uint8_t Rx_msec;
};

// Legacy EEPROM image written by firmware before the fail-safe fields.
// No magic or version; validity is the CRC of the preceding bytes.
struct __attribute__((packed)) sConfigLegacy_t {
  sStep Step[4];
  uint8_t RTSEnable;
  uint8_t CTSEnable;
  uint16_t Timeout;
  uint16_t CRC16;
};

// Version 2 EEPROM image: fail-safe fields, no KEY/RTS polarity.
struct __attribute__((packed)) sConfigV2_t {
  uint8_t magic;
  uint8_t version;
  sStep Step[4];
  uint8_t RTSEnable;
  uint8_t CTSEnable;
  uint16_t Timeout;
  uint8_t fsEnable;
  uint8_t fsPolarity;
  uint8_t fsGateStep;
  uint8_t fsDebounceMs;
  uint16_t fsTimeoutMs;
  uint16_t CRC16;
};

// Current working configuration and EEPROM image.
// Step RxPolarity is the contact state on RX: OPEN or CLOSED.
// TX drives the opposite contact state.
struct __attribute__((packed)) sConfig_t {
  uint8_t magic;
  uint8_t version;
  sStep Step[4];
  uint8_t RTSEnable;
  uint8_t CTSEnable;
  uint16_t Timeout;       // seconds, 0 disables TX timeout
  uint8_t fsEnable;       // 0 = disabled (legacy behaviour)
  uint8_t fsPolarity;     // FS_POLARITY_*
  uint8_t fsGateStep;     // TX step 1..4 that waits for the fail-safe contact
  uint8_t fsDebounceMs;
  uint16_t fsTimeoutMs;   // 0 = wait while keyed
  uint8_t keyPolarity;    // POLARITY_ACTIVE_LOW default, matches existing KEY wiring
  uint8_t rtsPolarity;    // POLARITY_ACTIVE_LOW default, matches existing RTS wiring
  uint16_t CRC16;
};

#endif
