// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef CONFIGSTORE_H
#define CONFIGSTORE_H

#include "Config.h"

uint16_t ConfigCrcLegacy(const sConfigLegacy_t &cfg);
uint16_t ConfigCrcV2(const sConfigV2_t &cfg);
uint16_t ConfigCrc(const sConfig_t &cfg);
bool ConfigLegacyValid(const sConfigLegacy_t &cfg);
bool ConfigV2Valid(const sConfigV2_t &cfg);
bool ConfigValid(const sConfig_t &cfg);
void ConfigSetDefaults(sConfig_t &cfg);
void ConfigSanitize(sConfig_t &cfg);
void ConfigMigrateLegacy(const sConfigLegacy_t &legacy, sConfig_t &cfg);
void ConfigMigrateV2(const sConfigV2_t &v2, sConfig_t &cfg);
uint8_t InputAsserted(uint8_t pinHigh, uint8_t polarity);

// Decode a raw EEPROM image. Prefers a valid v3 record, then v2, then legacy.
// Migrated records keep the user's existing settings.
// Returns true if the decoded config should be written back (migrate/defaults).
bool ConfigDecodeEeprom(const uint8_t *image, uint16_t length, sConfig_t &out);

#endif
