// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef SEQUENCERCORE_H
#define SEQUENCERCORE_H

#include "Config.h"

enum SeqState_t {
  SEQ_RX = 0,
  SEQ_S1T,
  SEQ_S2T,
  SEQ_S3T,
  SEQ_S4T,
  SEQ_TX,
  SEQ_S4R,
  SEQ_S3R,
  SEQ_S2R,
  SEQ_S1R,
  SEQ_WAIT_FS
};

struct SeqInputs {
  uint8_t keyPin;   // 1 = external KEY asserted
  uint8_t rtsPin;   // 1 = RTS asserted (already gated by RTSEnable outside, or raw)
  uint8_t fsPinLow; // 1 = X6/PB4 is LOW
};

struct SeqOutputs {
  uint8_t stepHigh[4];  // MCU pin level for each step
  uint8_t ctsUp;        // 1 = CTS asserted (ready to modulate)
};

struct SeqStatus {
  SeqState_t state;
  uint8_t keyed;
  uint8_t rts;
  uint8_t cts;
  uint8_t timeout;
  uint8_t fault;
  uint8_t fsSafe;
  uint8_t fsPinLow;
};

void SeqInit(const sConfig_t &cfg, SeqOutputs &out);
void SeqTick(const sConfig_t &cfg, const SeqInputs &in, uint32_t nowMs, SeqOutputs &out);
void SeqApplyRxOutputs(const sConfig_t &cfg, SeqOutputs &out);
const SeqStatus &SeqGetStatus();
const char *SeqStateName(SeqState_t state);

#endif
