// SPDX-License-Identifier: GPL-3.0-or-later
// Host unit tests for the sequencer state machine, EEPROM migration, and protocol.
#include "Config.h"
#include "ConfigStore.h"
#include "Crc16.h"
#include "Protocol.h"
#include "SequencerCore.h"

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static int g_fails = 0;
static int g_passes = 0;

#define CHECK(cond)                                                                      \
  do {                                                                                   \
    if (cond) {                                                                          \
      g_passes++;                                                                        \
    } else {                                                                             \
      g_fails++;                                                                         \
      fprintf(stderr, "FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);                     \
    }                                                                                    \
  } while (0)

static sConfig_t Cfg;
static SeqOutputs Out;

static void ResetRig(uint8_t fsEnable) {
  ConfigSetDefaults(Cfg);
  Cfg.CTSEnable = 1;
  Cfg.Timeout = 0;
  Cfg.fsEnable = fsEnable;
  Cfg.fsDebounceMs = 8;
  Cfg.fsTimeoutMs = 1000;
  Cfg.fsGateStep = 4;
  Cfg.fsPolarity = FS_POLARITY_CLOSED_SAFE;
  for (uint8_t i = 0; i < 4; i++) {
    Cfg.Step[i].Tx_msec = 10;
    Cfg.Step[i].Rx_msec = 10;
  }
  ConfigSanitize(Cfg);
  SeqInit(Cfg, Out);
}

// fsSafe=1 means the contact is in the safe state (closed to ground, pin LOW).
static SeqInputs In(uint8_t key, uint8_t fsSafe) {
  SeqInputs in;
  in.keyPin = key;
  in.rtsPin = 0;
  in.fsPinLow = fsSafe ? 1 : 0;
  return in;
}

static void Tick(uint32_t now, uint8_t key, uint8_t fsSafe) {
  SeqTick(Cfg, In(key, fsSafe), now, Out);
}

static void RunUntil(uint32_t *now, uint32_t until, uint8_t key, uint8_t fsSafe) {
  while (*now < until) {
    Tick(*now, key, fsSafe);
    (*now)++;
  }
}

static bool WaitState(uint32_t *now, SeqState_t want, uint8_t key, uint8_t fsSafe, uint32_t limitMs) {
  uint32_t start = *now;
  while ((*now - start) <= limitMs) {
    Tick(*now, key, fsSafe);
    if (SeqGetStatus().state == want) {
      (*now)++;
      return true;
    }
    (*now)++;
  }
  return false;
}

static void TestCrcKnownVector() {
  const uint8_t data[] = {'1', '2', '3', '4', '5', '6', '7', '8', '9'};
  // CRC-16 poly 0x8001, init 0, no reverse, of "123456789" is 0xA829.
  CHECK(Crc16(data, 9) == 0xA829);
}

static void TestNormalTxRx() {
  ResetRig(0);
  uint32_t t = 0;
  Tick(t, 0, 1);
  CHECK(SeqGetStatus().state == SEQ_RX);
  CHECK(Out.ctsUp == 0);
  CHECK(Out.stepHigh[0] == OPEN);

  CHECK(WaitState(&t, SEQ_S1T, 1, 1, 5));
  CHECK(Out.stepHigh[0] == CLOSED);
  CHECK(Out.ctsUp == 0);

  CHECK(WaitState(&t, SEQ_S2T, 1, 1, 20));
  CHECK(WaitState(&t, SEQ_S3T, 1, 1, 20));
  CHECK(WaitState(&t, SEQ_S4T, 1, 1, 20));
  CHECK(Out.ctsUp == 0);
  CHECK(WaitState(&t, SEQ_TX, 1, 1, 20));
  CHECK(Out.ctsUp == 1);
  CHECK(Out.stepHigh[3] == CLOSED);

  CHECK(WaitState(&t, SEQ_S4R, 0, 1, 5));
  CHECK(Out.ctsUp == 0);
  CHECK(Out.stepHigh[3] == OPEN);
  CHECK(WaitState(&t, SEQ_S3R, 0, 1, 20));
  CHECK(WaitState(&t, SEQ_S2R, 0, 1, 20));
  CHECK(WaitState(&t, SEQ_S1R, 0, 1, 20));
  CHECK(WaitState(&t, SEQ_RX, 0, 1, 20));
}

static void TestTimeout() {
  ResetRig(0);
  Cfg.Timeout = 1;
  uint32_t t = 0;
  CHECK(WaitState(&t, SEQ_TX, 1, 1, 80));
  uint32_t txStart = t;
  RunUntil(&t, txStart + 1001, 1, 1);
  CHECK(SeqGetStatus().timeout == 1);
  CHECK(WaitState(&t, SEQ_S4R, 1, 1, 5));
  CHECK(Out.ctsUp == 0);
  // Still keyed: stay out of TX until unkey.
  RunUntil(&t, t + 50, 1, 1);
  CHECK(SeqGetStatus().state == SEQ_RX);
  Tick(t++, 0, 1);
  CHECK(SeqGetStatus().timeout == 0);
}

static void ReachWaitFs(uint32_t *t) {
  CHECK(WaitState(t, SEQ_S1T, 1, 0, 5));
  CHECK(WaitState(t, SEQ_S2T, 1, 0, 20));
  CHECK(WaitState(t, SEQ_S3T, 1, 0, 20));
  CHECK(WaitState(t, SEQ_WAIT_FS, 1, 0, 20));
  CHECK(Out.stepHigh[3] == OPEN);
  CHECK(Out.ctsUp == 0);
}

static void TestFailSafeGating() {
  ResetRig(1);
  uint32_t t = 0;
  ReachWaitFs(&t);
  // Contact still open: stay in WAIT_FS, CTS down.
  RunUntil(&t, t + 20, 1, 0);
  CHECK(SeqGetStatus().state == SEQ_WAIT_FS);
  CHECK(Out.ctsUp == 0);

  // Close contact. Debounce 8 ms.
  Tick(t, 1, 1);
  RunUntil(&t, t + 7, 1, 1);
  CHECK(SeqGetStatus().state == SEQ_WAIT_FS);
  CHECK(WaitState(&t, SEQ_S4T, 1, 1, 10));
  CHECK(Out.stepHigh[3] == CLOSED);
  CHECK(Out.ctsUp == 0);
  CHECK(WaitState(&t, SEQ_TX, 1, 1, 20));
  CHECK(Out.ctsUp == 1);
}

static void TestFailSafeWaitTimeout() {
  ResetRig(1);
  uint32_t t = 0;
  ReachWaitFs(&t);
  uint32_t start = t;
  RunUntil(&t, start + 1000, 1, 0);
  CHECK(WaitState(&t, SEQ_S3R, 1, 0, 5));
  CHECK(SeqGetStatus().fault == 1);
  CHECK(Out.stepHigh[3] == OPEN);
  CHECK(Out.ctsUp == 0);
  RunUntil(&t, t + 50, 1, 0);
  CHECK(SeqGetStatus().state == SEQ_RX);
  CHECK(SeqGetStatus().fault == 1);
  Tick(t++, 0, 0);
  CHECK(SeqGetStatus().fault == 0);
}

static void TestMidTxFailSafeLoss() {
  ResetRig(1);
  uint32_t t = 0;
  ReachWaitFs(&t);
  CHECK(WaitState(&t, SEQ_S4T, 1, 1, 20));
  CHECK(WaitState(&t, SEQ_TX, 1, 1, 20));
  CHECK(Out.ctsUp == 1);

  Tick(t++, 1, 0);  // contact opens during TX
  CHECK(SeqGetStatus().fault == 1);
  CHECK(Out.stepHigh[3] == OPEN);
  CHECK(Out.ctsUp == 0);
  CHECK(SeqGetStatus().state == SEQ_S4R);
}

static void TestKeyDropDuringWait() {
  ResetRig(1);
  uint32_t t = 0;
  ReachWaitFs(&t);
  CHECK(WaitState(&t, SEQ_S3R, 0, 0, 5));
  CHECK(SeqGetStatus().fault == 0);
  CHECK(Out.ctsUp == 0);
  RunUntil(&t, t + 40, 0, 0);
  CHECK(SeqGetStatus().state == SEQ_RX);
}

static void TestEepromLegacyMigration() {
  sConfigLegacy_t legacy;
  memset(&legacy, 0, sizeof(legacy));
  for (uint8_t i = 0; i < 4; i++) {
    legacy.Step[i].RxPolarity = (i == 1) ? CLOSED : OPEN;
    legacy.Step[i].Tx_msec = (uint8_t)(40 + i);
    legacy.Step[i].Rx_msec = (uint8_t)(50 + i);
  }
  legacy.RTSEnable = 1;
  legacy.CTSEnable = 1;
  legacy.Timeout = 90;
  legacy.CRC16 = ConfigCrcLegacy(legacy);

  uint8_t image[sizeof(sConfig_t)];
  memset(image, 0xFF, sizeof(image));
  memcpy(image, &legacy, sizeof(legacy));

  sConfig_t out;
  bool rewrite = ConfigDecodeEeprom(image, sizeof(image), out);
  CHECK(rewrite);
  CHECK(ConfigValid(out));
  CHECK(out.Step[1].RxPolarity == CLOSED);
  CHECK(out.Step[2].Tx_msec == 42);
  CHECK(out.Step[3].Rx_msec == 53);
  CHECK(out.RTSEnable == 1);
  CHECK(out.CTSEnable == 1);
  CHECK(out.Timeout == 90);
  CHECK(out.fsEnable == 0);
  CHECK(out.fsGateStep == 4);
  CHECK(out.fsDebounceMs == 8);
  CHECK(out.fsTimeoutMs == 1000);
  CHECK(out.keyPolarity == POLARITY_ACTIVE_LOW);
  CHECK(out.rtsPolarity == POLARITY_ACTIVE_LOW);
}

static void TestEepromV2Migration() {
  sConfigV2_t v2;
  memset(&v2, 0, sizeof(v2));
  v2.magic = CONFIG_MAGIC;
  v2.version = CONFIG_VERSION_V2;
  v2.Step[0].Tx_msec = 22;
  v2.RTSEnable = 1;
  v2.fsEnable = 1;
  v2.fsGateStep = 3;
  v2.CRC16 = ConfigCrcV2(v2);

  uint8_t image[sizeof(sConfig_t)];
  memset(image, 0xFF, sizeof(image));
  memcpy(image, &v2, sizeof(v2));

  sConfig_t out;
  CHECK(ConfigDecodeEeprom(image, sizeof(image), out));
  CHECK(ConfigValid(out));
  CHECK(out.Step[0].Tx_msec == 22);
  CHECK(out.RTSEnable == 1);
  CHECK(out.fsEnable == 1);
  CHECK(out.fsGateStep == 3);
  CHECK(out.keyPolarity == POLARITY_ACTIVE_LOW);
  CHECK(out.rtsPolarity == POLARITY_ACTIVE_LOW);
}

static void TestInputPolarity() {
  CHECK(InputAsserted(0, POLARITY_ACTIVE_LOW) == 1);
  CHECK(InputAsserted(1, POLARITY_ACTIVE_LOW) == 0);
  CHECK(InputAsserted(1, POLARITY_ACTIVE_HIGH) == 1);
  CHECK(InputAsserted(0, POLARITY_ACTIVE_HIGH) == 0);
}

static void TestEepromCurrentAndBlank() {
  sConfig_t saved;
  ConfigSetDefaults(saved);
  saved.Step[0].Tx_msec = 12;
  saved.fsEnable = 1;
  ConfigSanitize(saved);

  sConfig_t out;
  CHECK(!ConfigDecodeEeprom((const uint8_t *)&saved, sizeof(saved), out));
  CHECK(out.Step[0].Tx_msec == 12);
  CHECK(out.fsEnable == 1);

  uint8_t blank[sizeof(sConfig_t)];
  memset(blank, 0xFF, sizeof(blank));
  CHECK(ConfigDecodeEeprom(blank, sizeof(blank), out));
  CHECK(out.fsEnable == 0);
  CHECK(out.Timeout == 120);
  CHECK(out.Step[0].Tx_msec == 75);
}

static void TestProtocol() {
  sConfig_t cfg;
  ConfigSetDefaults(cfg);
  SeqOutputs out;
  SeqInit(cfg, out);
  ProtocolResult result;
  char line[80];

  strcpy(line, "V");
  CHECK(ProtocolIsCommand(line));
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(strncmp(result.reply, "OK STATE=RX", 11) == 0);
  CHECK(strstr(result.reply, "PROTO=1") != 0);
  CHECK(strstr(result.reply, "REV=abc1234") != 0);
  CHECK(strstr(result.reply, "FSEN=0") != 0);

  strcpy(line, "SET STEP 0 TX 33");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(cfg.Step[0].Tx_msec == 33);
  CHECK(strncmp(result.reply, "OK ", 3) == 0);

  strcpy(line, "SET FS ENABLE 1");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(cfg.fsEnable == 1);

  strcpy(line, "SET FS STEP 2");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(cfg.fsGateStep == 2);

  strcpy(line, "SET FS TO 2500");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(cfg.fsTimeoutMs == 2500);

  strcpy(line, "SET KEY POL 1");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(cfg.keyPolarity == POLARITY_ACTIVE_HIGH);
  CHECK(strstr(result.reply, "KEYPOL=1") != 0);

  strcpy(line, "SET RTS POL 1");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(cfg.rtsPolarity == POLARITY_ACTIVE_HIGH);

  strcpy(line, "SAVE");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(result.action == PROTO_SAVE);

  strcpy(line, "DEFAULTS");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(result.action == PROTO_DEFAULTS);

  strcpy(line, "SET STEP 9 TX 1");
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(strncmp(result.reply, "ERR ", 4) == 0);

  strcpy(line, "s 0 t 10");
  CHECK(!ProtocolIsCommand(line));

  strcpy(line, "!");
  CHECK(ProtocolIsCommand(line));
  ProtocolHandle(line, cfg, SeqGetStatus(), "abc1234", result);
  CHECK(result.action == PROTO_BOOT);
}

int main() {
  CHECK(sizeof(sConfigLegacy_t) == 18);
  CHECK(sizeof(sConfigV2_t) > sizeof(sConfigLegacy_t));
  CHECK(sizeof(sConfig_t) > sizeof(sConfigV2_t));
  TestCrcKnownVector();
  TestNormalTxRx();
  TestTimeout();
  TestFailSafeGating();
  TestFailSafeWaitTimeout();
  TestMidTxFailSafeLoss();
  TestKeyDropDuringWait();
  TestEepromLegacyMigration();
  TestEepromV2Migration();
  TestEepromCurrentAndBlank();
  TestInputPolarity();
  TestProtocol();

  printf("%d passed, %d failed\n", g_passes, g_fails);
  return g_fails ? 1 : 0;
}
