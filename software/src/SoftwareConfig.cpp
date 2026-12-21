// SPDX-License-Identifier: GPL-3.0-or-later
#include <Arduino.h>
#include <EEPROM.h>

#include "Config.h"
#include "ConfigStore.h"
#include "SoftwareConfig.h"
#include "HardwareConfig.h"
#include "Global.h"

sConfig_t LoadConfigFromEeprom() {
  uint8_t image[sizeof(sConfig_t)];
  for (uint8_t i = 0; i < sizeof(image); i++) {
    image[i] = EEPROM.read(i);
  }
  sConfig_t cfg;
  bool rewrite = ConfigDecodeEeprom(image, sizeof(image), cfg);
  if (rewrite) {
    PutConfig(0, cfg);
  }
  return cfg;
}

sConfig_t GetConfig(uint8_t address) {
  (void)address;
  return LoadConfigFromEeprom();
}

void PutConfig(uint8_t address, sConfig_t EEConf) {
  ConfigSanitize(EEConf);
  EEPROM.put(address, EEConf);
}

bool isConfigValid(sConfig_t Config) {
  return ConfigValid(Config);
}

uint16_t CalcCRC(sConfig_t Config) {
  return ConfigCrc(Config);
}

sConfig_t InitDefaultConfig() {
  sConfig_t cfg;
  ConfigSetDefaults(cfg);
  PrintConfig(cfg);
  return cfg;
}

void PrintConfig(sConfig_t Config) {
  Serial.print(F("\nTiny Sequencer, (c) wa1hco, V0.6, REV="));
#ifdef GIT_REV
  Serial.print(F(GIT_REV));
#if GIT_DIRTY
  Serial.print(F("-dirty"));
#endif
#else
  Serial.print(F("unknown"));
#endif
  Serial.println();

  for (int ii = 0; ii < 4; ii++) {
    Serial.print(F("Step "));
    Serial.print(ii);
    Serial.print(F(", Contacts "));
    Serial.print(Config.Step[ii].RxPolarity == OPEN ? F("OPEN on RX") : F("CLOSED on RX"));
    Serial.print(F(", TX delay "));
    Serial.print(Config.Step[ii].Tx_msec);
    Serial.print(F(", RX delay "));
    Serial.println(Config.Step[ii].Rx_msec);
  }

  Serial.print(F("KEY   "));
  Serial.println(Config.keyPolarity == POLARITY_ACTIVE_HIGH ? F("active high") : F("active low"));
  Serial.print(F("RTS   "));
  Serial.print(Config.RTSEnable ? F("Enabled, ") : F("Disabled, "));
  Serial.println(Config.rtsPolarity == POLARITY_ACTIVE_HIGH ? F("active high") : F("active low"));
  Serial.print(F("CTS   "));
  Serial.println(Config.CTSEnable ? F("Enabled") : F("Disabled"));
  Serial.print(F("Tx Timer "));
  if (Config.Timeout == 0) {
    Serial.println(F("Disabled"));
  } else {
    Serial.print(Config.Timeout);
    Serial.println(F(" sec"));
  }

  Serial.print(F("Fail-safe "));
  Serial.println(Config.fsEnable ? F("Enabled") : F("Disabled"));
  Serial.print(F("FS polarity "));
  Serial.println(Config.fsPolarity == FS_POLARITY_OPEN_SAFE ? F("active high") : F("active low"));
  Serial.print(F("FS gate step "));
  Serial.println(Config.fsGateStep);
  Serial.print(F("FS debounce ms "));
  Serial.println(Config.fsDebounceMs);
  Serial.print(F("FS wait ms "));
  Serial.println(Config.fsTimeoutMs);
}
