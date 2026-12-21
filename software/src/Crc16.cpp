// SPDX-License-Identifier: GPL-3.0-or-later
#include "Crc16.h"

uint16_t Crc16(const uint8_t *data, uint16_t length) {
  uint16_t crc = 0;
  while (length--) {
    crc ^= (uint16_t)(*data++) << 8;
    for (uint8_t i = 8; i; i--) {
      if (crc & 0x8000) {
        crc = (uint16_t)((crc << 1) ^ 0x8001);
      } else {
        crc = (uint16_t)(crc << 1);
      }
    }
  }
  return crc;
}
