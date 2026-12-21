// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef SOFTWARECONFIG_H
#define SOFTWARECONFIG_H

#include <Arduino.h>
#include "Config.h"

sConfig_t InitDefaultConfig();
sConfig_t LoadConfigFromEeprom();
void PutConfig(uint8_t address, sConfig_t Config);
uint16_t CalcCRC(sConfig_t Config);
bool isConfigValid(sConfig_t Config);
void PrintConfig(sConfig_t Config);

#endif
