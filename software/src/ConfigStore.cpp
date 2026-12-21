// SPDX-License-Identifier: GPL-3.0-or-later
#include "ConfigStore.h"
#include "Crc16.h"
#include <string.h>

uint16_t ConfigCrcLegacy(const sConfigLegacy_t &cfg) {
  return Crc16((const uint8_t *)&cfg, (uint16_t)(sizeof(cfg) - sizeof(cfg.CRC16)));
}

uint16_t ConfigCrc(const sConfig_t &cfg) {
  return Crc16((const uint8_t *)&cfg, (uint16_t)(sizeof(cfg) - sizeof(cfg.CRC16)));
}

bool ConfigLegacyValid(const sConfigLegacy_t &cfg) {
  return ConfigCrcLegacy(cfg) == cfg.CRC16;
}

bool ConfigValid(const sConfig_t &cfg) {
  if (cfg.magic != CONFIG_MAGIC || cfg.version != CONFIG_VERSION) {
    return false;
  }
  return ConfigCrc(cfg) == cfg.CRC16;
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
