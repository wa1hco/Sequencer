// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigStore.h"
#include "Crc16.h"
#include <string.h>

uint16_t ConfigCrcLegacy(const sConfigLegacy_t &cfg) {
  return Crc16((const uint8_t *)&cfg, (uint16_t)(sizeof(cfg) - sizeof(cfg.CRC16)));
}

uint16_t ConfigCrcV2(const sConfigV2_t &cfg) {
  return Crc16((const uint8_t *)&cfg, (uint16_t)(sizeof(cfg) - sizeof(cfg.CRC16)));
}

uint16_t ConfigCrc(const sConfig_t &cfg) {
  return Crc16((const uint8_t *)&cfg, (uint16_t)(sizeof(cfg) - sizeof(cfg.CRC16)));
}

bool ConfigLegacyValid(const sConfigLegacy_t &cfg) {
  return ConfigCrcLegacy(cfg) == cfg.CRC16;
}

bool ConfigV2Valid(const sConfigV2_t &cfg) {
  if (cfg.magic != CONFIG_MAGIC || cfg.version != CONFIG_VERSION_V2) {
    return false;
  }
  return ConfigCrcV2(cfg) == cfg.CRC16;
}

bool ConfigValid(const sConfig_t &cfg) {
  if (cfg.magic != CONFIG_MAGIC || cfg.version != CONFIG_VERSION) {
    return false;
  }
  return ConfigCrc(cfg) == cfg.CRC16;
}

uint8_t InputAsserted(uint8_t pinHigh, uint8_t polarity) {
  if (polarity == POLARITY_ACTIVE_HIGH) {
    return pinHigh ? 1 : 0;
  }
  return pinHigh ? 0 : 1;
}

void ConfigSetDefaults(sConfig_t &cfg) {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = CONFIG_MAGIC;
  cfg.version = CONFIG_VERSION;
  for (uint8_t i = 0; i < 4; i++) {
    cfg.Step[i].RxPolarity = OPEN;
    cfg.Step[i].Tx_msec = 75;
    cfg.Step[i].Rx_msec = 75;
  }
  cfg.RTSEnable = 0;
  cfg.CTSEnable = 0;
  cfg.Timeout = 120;
  cfg.fsEnable = 0;
  cfg.fsPolarity = FS_POLARITY_CLOSED_SAFE;
  cfg.fsGateStep = FS_DEFAULT_GATE_STEP;
  cfg.fsDebounceMs = FS_DEFAULT_DEBOUNCE_MS;
  cfg.fsTimeoutMs = FS_DEFAULT_TIMEOUT_MS;
  cfg.keyPolarity = POLARITY_ACTIVE_LOW;
  cfg.rtsPolarity = POLARITY_ACTIVE_LOW;
  cfg.CRC16 = ConfigCrc(cfg);
}

void ConfigSanitize(sConfig_t &cfg) {
  cfg.magic = CONFIG_MAGIC;
  cfg.version = CONFIG_VERSION;
  cfg.RTSEnable = cfg.RTSEnable ? 1 : 0;
  cfg.CTSEnable = cfg.CTSEnable ? 1 : 0;
  if (cfg.Timeout > 255) {
    cfg.Timeout = 255;
  }
  cfg.fsEnable = cfg.fsEnable ? 1 : 0;
  cfg.fsPolarity = cfg.fsPolarity ? FS_POLARITY_OPEN_SAFE : FS_POLARITY_CLOSED_SAFE;
  cfg.keyPolarity = cfg.keyPolarity ? POLARITY_ACTIVE_HIGH : POLARITY_ACTIVE_LOW;
  cfg.rtsPolarity = cfg.rtsPolarity ? POLARITY_ACTIVE_HIGH : POLARITY_ACTIVE_LOW;
  if (cfg.fsGateStep < 1 || cfg.fsGateStep > 4) {
    cfg.fsGateStep = FS_DEFAULT_GATE_STEP;
  }
  for (uint8_t i = 0; i < 4; i++) {
    cfg.Step[i].RxPolarity = cfg.Step[i].RxPolarity ? CLOSED : OPEN;
  }
  cfg.CRC16 = ConfigCrc(cfg);
}

void ConfigMigrateLegacy(const sConfigLegacy_t &legacy, sConfig_t &cfg) {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = CONFIG_MAGIC;
  cfg.version = CONFIG_VERSION;
  memcpy(cfg.Step, legacy.Step, sizeof(cfg.Step));
  cfg.RTSEnable = legacy.RTSEnable ? 1 : 0;
  cfg.CTSEnable = legacy.CTSEnable ? 1 : 0;
  cfg.Timeout = legacy.Timeout;
  cfg.fsEnable = 0;
  cfg.fsPolarity = FS_POLARITY_CLOSED_SAFE;
  cfg.fsGateStep = FS_DEFAULT_GATE_STEP;
  cfg.fsDebounceMs = FS_DEFAULT_DEBOUNCE_MS;
  cfg.fsTimeoutMs = FS_DEFAULT_TIMEOUT_MS;
  cfg.keyPolarity = POLARITY_ACTIVE_LOW;
  cfg.rtsPolarity = POLARITY_ACTIVE_LOW;
  ConfigSanitize(cfg);
}

void ConfigMigrateV2(const sConfigV2_t &v2, sConfig_t &cfg) {
  memset(&cfg, 0, sizeof(cfg));
  cfg.magic = CONFIG_MAGIC;
  cfg.version = CONFIG_VERSION;
  memcpy(cfg.Step, v2.Step, sizeof(cfg.Step));
  cfg.RTSEnable = v2.RTSEnable ? 1 : 0;
  cfg.CTSEnable = v2.CTSEnable ? 1 : 0;
  cfg.Timeout = v2.Timeout;
  cfg.fsEnable = v2.fsEnable;
  cfg.fsPolarity = v2.fsPolarity;
  cfg.fsGateStep = v2.fsGateStep;
  cfg.fsDebounceMs = v2.fsDebounceMs;
  cfg.fsTimeoutMs = v2.fsTimeoutMs;
  cfg.keyPolarity = POLARITY_ACTIVE_LOW;
  cfg.rtsPolarity = POLARITY_ACTIVE_LOW;
  ConfigSanitize(cfg);
}

bool ConfigDecodeEeprom(const uint8_t *image, uint16_t length, sConfig_t &out) {
  if (image != 0 && length >= sizeof(sConfig_t)) {
    sConfig_t current;
    memcpy(&current, image, sizeof(current));
    if (ConfigValid(current)) {
      out = current;
      ConfigSanitize(out);
      return false;
    }
  }
  if (image != 0 && length >= sizeof(sConfigV2_t)) {
    sConfigV2_t v2;
    memcpy(&v2, image, sizeof(v2));
    if (ConfigV2Valid(v2)) {
      ConfigMigrateV2(v2, out);
      return true;
    }
  }
  if (image != 0 && length >= sizeof(sConfigLegacy_t)) {
    sConfigLegacy_t legacy;
    memcpy(&legacy, image, sizeof(legacy));
    if (ConfigLegacyValid(legacy)) {
      ConfigMigrateLegacy(legacy, out);
      return true;
    }
  }
  ConfigSetDefaults(out);
  return true;
}
