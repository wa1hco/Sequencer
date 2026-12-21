// SPDX-License-Identifier: GPL-3.0-or-later
// Portable sequencer state machine, including the tower-preamp fail-safe gate.
#include "SequencerCore.h"

static SeqState_t State;
static SeqState_t prevState;
static SeqState_t nextState;
static uint32_t TimeStart;
static uint32_t TimeDelay;
static uint8_t isTimeOut;
static uint8_t isFault;
static uint32_t fsSafeSince;
static uint8_t fsSafeTiming;
static SeqStatus Status;

static uint8_t TxPolarity(const sConfig_t &cfg, uint8_t idx) {
  return cfg.Step[idx].RxPolarity ? OPEN : CLOSED;
}

static uint8_t FsContactSafe(const sConfig_t &cfg, uint8_t fsPinLow) {
  if (cfg.fsPolarity == FS_POLARITY_OPEN_SAFE) {
    return fsPinLow ? 0 : 1;
  }
  return fsPinLow ? 1 : 0;
}

static uint8_t GateIndex(const sConfig_t &cfg) {
  uint8_t step = cfg.fsGateStep;
  if (step < 1 || step > 4) {
    step = FS_DEFAULT_GATE_STEP;
  }
  return (uint8_t)(step - 1);
}

static SeqState_t TxStateForStep(uint8_t idx) {
  return (SeqState_t)(SEQ_S1T + idx);
}

static SeqState_t RxStateForStep(uint8_t idx) {
  return (SeqState_t)(SEQ_S4R + (3 - idx));
}

static uint8_t StepIndexForTxState(SeqState_t state) {
  return (uint8_t)(state - SEQ_S1T);
}

static uint8_t StepIndexForRxState(SeqState_t state) {
  return (uint8_t)(SEQ_S1R - state);
}

static SeqState_t UnwindFrom(SeqState_t state, const sConfig_t &cfg) {
  if (state == SEQ_WAIT_FS) {
    uint8_t gate = GateIndex(cfg);
    if (gate == 0) {
      return SEQ_RX;
    }
    return RxStateForStep((uint8_t)(gate - 1));
  }
  if (state >= SEQ_S1T && state <= SEQ_S4T) {
    return RxStateForStep(StepIndexForTxState(state));
  }
  if (state == SEQ_TX) {
    return SEQ_S4R;
  }
  return SEQ_RX;
}

static void DropGatedStep(const sConfig_t &cfg, SeqOutputs &out) {
  uint8_t idx = GateIndex(cfg);
  out.stepHigh[idx] = cfg.Step[idx].RxPolarity;
}

void SeqApplyRxOutputs(const sConfig_t &cfg, SeqOutputs &out) {
  for (uint8_t i = 0; i < 4; i++) {
    out.stepHigh[i] = cfg.Step[i].RxPolarity;
  }
  out.ctsUp = 0;
}

void SeqInit(const sConfig_t &cfg, SeqOutputs &out) {
  State = SEQ_RX;
  prevState = SEQ_RX;
  nextState = SEQ_RX;
  TimeStart = 0;
  TimeDelay = 0;
  isTimeOut = 0;
  isFault = 0;
  fsSafeSince = 0;
  fsSafeTiming = 0;
  SeqApplyRxOutputs(cfg, out);
  Status.state = SEQ_RX;
  Status.keyed = 0;
  Status.rts = 0;
  Status.cts = 0;
  Status.timeout = 0;
  Status.fault = 0;
  Status.fsSafe = 0;
  Status.fsPinLow = 0;
}

const SeqStatus &SeqGetStatus() {
  return Status;
}

const char *SeqStateName(SeqState_t state) {
  switch (state) {
    case SEQ_RX: return "RX";
    case SEQ_S1T: return "S1T";
    case SEQ_S2T: return "S2T";
    case SEQ_S3T: return "S3T";
    case SEQ_S4T: return "S4T";
    case SEQ_TX: return "TX";
    case SEQ_S4R: return "S4R";
    case SEQ_S3R: return "S3R";
    case SEQ_S2R: return "S2R";
    case SEQ_S1R: return "S1R";
    case SEQ_WAIT_FS: return "WAIT_FS";
    default: return "?";
  }
}

static void EnterTimedTx(const sConfig_t &cfg, SeqState_t state, uint32_t nowMs, SeqOutputs &out) {
  uint8_t idx = StepIndexForTxState(state);
  out.stepHigh[idx] = TxPolarity(cfg, idx);
  TimeStart = nowMs;
  TimeDelay = cfg.Step[idx].Tx_msec;
}

static void EnterTimedRx(const sConfig_t &cfg, SeqState_t state, uint32_t nowMs, SeqOutputs &out) {
  uint8_t idx = StepIndexForRxState(state);
  out.stepHigh[idx] = cfg.Step[idx].RxPolarity;
  TimeStart = nowMs;
  TimeDelay = cfg.Step[idx].Rx_msec;
}

static SeqState_t AfterTxStep(const sConfig_t &cfg, uint8_t idx) {
  if (idx >= 3) {
    return SEQ_TX;
  }
  uint8_t nextIdx = (uint8_t)(idx + 1);
  if (cfg.fsEnable && nextIdx == GateIndex(cfg)) {
    return SEQ_WAIT_FS;
  }
  return TxStateForStep(nextIdx);
}

static SeqState_t FirstTxState(const sConfig_t &cfg) {
  if (cfg.fsEnable && GateIndex(cfg) == 0) {
    return SEQ_WAIT_FS;
  }
  return SEQ_S1T;
}

void SeqTick(const sConfig_t &cfg, const SeqInputs &in, uint32_t nowMs, SeqOutputs &out) {
  uint8_t rts = (cfg.RTSEnable && in.rtsPin) ? 1 : 0;
  uint8_t rawKey = (in.keyPin || rts) ? 1 : 0;
  uint8_t fsSafe = FsContactSafe(cfg, in.fsPinLow);
  uint8_t keyed = (rawKey && !isTimeOut && !isFault) ? 1 : 0;

  Status.fsPinLow = in.fsPinLow;
  Status.fsSafe = fsSafe;
  Status.keyed = rawKey;
  Status.rts = rts;
  Status.cts = out.ctsUp;
  Status.timeout = isTimeOut;
  Status.fault = isFault;

  prevState = State;
  State = nextState;

  uint8_t gateIdx = GateIndex(cfg);
  uint8_t gatedActive = 0;
  if (cfg.fsEnable) {
    if (State == SEQ_TX) {
      gatedActive = 1;
    } else if (State >= SEQ_S1T && State <= SEQ_S4T && StepIndexForTxState(State) >= gateIdx) {
      gatedActive = 1;
    }
  }

  if (gatedActive && !fsSafe) {
    DropGatedStep(cfg, out);
    out.ctsUp = 0;
    isFault = 1;
    nextState = UnwindFrom(State, cfg);
    State = nextState;
    Status.state = State;
    Status.fault = 1;
    if (State >= SEQ_S4R && State <= SEQ_S1R) {
      EnterTimedRx(cfg, State, nowMs, out);
      nextState = State;
    } else if (State == SEQ_RX) {
      SeqApplyRxOutputs(cfg, out);
    }
    return;
  }

  switch (State) {
    case SEQ_RX:
      if (State != prevState) {
        TimeStart = nowMs;
        SeqApplyRxOutputs(cfg, out);
      }
      if (isTimeOut || isFault) {
        if (rawKey) {
          break;
        }
        isTimeOut = 0;
        isFault = 0;
      }
      if (rawKey && !isTimeOut && !isFault) {
        nextState = FirstTxState(cfg);
      }
      break;

    case SEQ_S1T:
    case SEQ_S2T:
    case SEQ_S3T:
    case SEQ_S4T: {
      uint8_t idx = StepIndexForTxState(State);
      if (!keyed) {
        nextState = RxStateForStep(idx);
        break;
      }
      if (prevState != State) {
        EnterTimedTx(cfg, State, nowMs, out);
        break;
      }
      if ((uint32_t)(nowMs - TimeStart) >= TimeDelay) {
        nextState = AfterTxStep(cfg, idx);
      }
      break;
    }

    case SEQ_WAIT_FS:
      if (prevState != State) {
        TimeStart = nowMs;
        fsSafeTiming = 0;
        out.ctsUp = 0;
      }
      if (!keyed) {
        nextState = UnwindFrom(SEQ_WAIT_FS, cfg);
        break;
      }
      if (cfg.fsTimeoutMs > 0 && (uint32_t)(nowMs - TimeStart) >= cfg.fsTimeoutMs) {
        isFault = 1;
        nextState = UnwindFrom(SEQ_WAIT_FS, cfg);
        break;
      }
      if (fsSafe) {
        if (!fsSafeTiming) {
          fsSafeTiming = 1;
          fsSafeSince = nowMs;
        } else if ((uint32_t)(nowMs - fsSafeSince) >= cfg.fsDebounceMs) {
          nextState = TxStateForStep(gateIdx);
        }
      } else {
        fsSafeTiming = 0;
      }
      break;

    case SEQ_TX:
      if (prevState != State) {
        TimeStart = nowMs;
        out.ctsUp = cfg.CTSEnable ? 1 : 0;
      }
      if (cfg.Timeout > 0 && (uint32_t)(nowMs - TimeStart) > ((uint32_t)cfg.Timeout * 1000UL)) {
        isTimeOut = 1;
      }
      if (!keyed) {
        nextState = SEQ_S4R;
        out.ctsUp = 0;
      }
      break;

    case SEQ_S4R:
    case SEQ_S3R:
    case SEQ_S2R:
    case SEQ_S1R: {
      uint8_t idx = StepIndexForRxState(State);
      if (keyed) {
        nextState = TxStateForStep(idx);
        break;
      }
      if (prevState != State) {
        EnterTimedRx(cfg, State, nowMs, out);
        out.ctsUp = 0;
        break;
      }
      if ((uint32_t)(nowMs - TimeStart) >= TimeDelay) {
        nextState = (idx == 0) ? SEQ_RX : RxStateForStep((uint8_t)(idx - 1));
      }
      break;
    }

    default:
      nextState = SEQ_RX;
      break;
  }

  Status.state = State;
  Status.cts = out.ctsUp;
  Status.timeout = isTimeOut;
  Status.fault = isFault;
}
