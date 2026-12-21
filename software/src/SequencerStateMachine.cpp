// SPDX-License-Identifier: GPL-3.0-or-later
#include "SequencerStateMachine.h"
#include "HardwareConfig.h"
#include "ConfigStore.h"
#include "Global.h"

static SeqOutputs Outputs;

static const uint8_t StepPins[4] = {S1T_PIN, S2T_PIN, S3T_PIN, S4T_PIN};
static const uint8_t MirrorPins[4] = {XTRA1PIN, XTRA2PIN, XTRA3PIN, XTRA4PIN};

static void DriveOutputs() {
  for (uint8_t i = 0; i < 4; i++) {
    digitalWrite(StepPins[i], Outputs.stepHigh[i]);
    digitalWrite(MirrorPins[i], Outputs.stepHigh[i]);
  }
  if (Config.CTSEnable && Outputs.ctsUp) {
    digitalWrite(CTSPIN, CTS_UP);
  } else {
    digitalWrite(CTSPIN, CTS_DOWN);
  }
}

void SequencerInit() {
  SeqInit(Config, Outputs);
  DriveOutputs();
}

void SequencerSetOutputs() {
  SeqApplyRxOutputs(Config, Outputs);
  DriveOutputs();
}

void Sequencer() {
  SeqInputs in;
  in.keyPin = InputAsserted(digitalRead(KEYPIN) ? 1 : 0, Config.keyPolarity);
  in.rtsPin = InputAsserted(digitalRead(RTSPIN) ? 1 : 0, Config.rtsPolarity);
  in.fsPinLow = digitalRead(FSPIN) ? 0 : 1;
  SeqTick(Config, in, millis(), Outputs);
  DriveOutputs();
}

const SeqStatus &SequencerStatus() {
  return SeqGetStatus();
}
