// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef CRC16_PORTABLE_H
#define CRC16_PORTABLE_H

#include <stdint.h>

// Same CRC-16 as robtillaart/CRC calcCRC16() defaults:
// poly 0x8001, init 0, xorOut 0, reverseIn false, reverseOut false.
uint16_t Crc16(const uint8_t *data, uint16_t length);

#endif
