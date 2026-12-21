// SPDX-License-Identifier: GPL-3.0-or-later
// User Interface: miniterm commands plus the uppercase line protocol.

#include "UserInterface.h"
#include "HardwareConfig.h"
#include "SoftwareConfig.h"
#include "SequencerStateMachine.h"
#include "Protocol.h"
#include "ConfigStore.h"
#include "Global.h"
#include <SerialReadLine.h>
#include <stdlib.h>
#include <errno.h>
#include <EEPROM.h>
#include <string.h>
#include <ctype.h>

#define LINELEN 80
char Line[LINELEN + 1];

bool StepCmd();
bool RTScmd();
bool CTScmd();
bool TimeoutCmd();
bool FailSafeCmd();
bool KeyPolarityCmd();
bool InitCmd(char *Token);
int Get_msec(char *Token);

bool BootCmd();
void UpdateConfig();
void FlushLines();
void PrintHelp();
void PrintLiveStatus();
void HandleProtocol(char *line);
const char *FirmwareRev();

#define MAX_TOKENS_PER_LINE 6
static char *Tokens[MAX_TOKENS_PER_LINE];
static bool needCmdPrompt = true;

const char *FirmwareRev() {
#ifdef GIT_REV
#if GIT_DIRTY
  return GIT_REV "-dirty";
#else
  return GIT_REV;
#endif
#else
  return "unknown";
#endif
}

static void EnterBootloader() {
  Serial.println(F("reset"));
  Serial.flush();
  _PROTECTED_WRITE(RSTCTRL.SWRR, 1);
}

void UserConfig() {
  static char *Token;
  uint8_t TokenCnt;
  static char CmdChar;

  // Bare '!' restarts into Optiboot. The upload launcher sends this byte
  // with no newline, so catch it before the line reader consumes it.
  if (Serial.available() && Serial.peek() == '!') {
    Serial.read();
    EnterBootloader();
    return;
  }

  if (needCmdPrompt) {
    PrintConfig(Config);
    FlushLines();
    needCmdPrompt = false;
    Serial.println(F("Command list: Step, RTS, CTS, Timeout, Failsafe, Display, Init, Boot, Help"));
  }

  reader.poll();
  if (!reader.available()) {
    needCmdPrompt = false;
    return;
  }

  if (reader.len() > LINELEN) {
    FlushLines();
    needCmdPrompt = true;
    return;
  }
  reader.read(Line);
  // serial-readline splits on \n; drop a leftover CR from CR LF terminals.
  size_t n = strlen(Line);
  while (n > 0 && (Line[n - 1] == '\r' || Line[n - 1] == ' ')) {
    Line[--n] = 0;
  }
  if (n == 0) {
    return;
  }

  if (Line[0] == '!' && Line[1] == 0) {
    EnterBootloader();
    return;
  }

  if (ProtocolIsCommand(Line)) {
    HandleProtocol(Line);
    return;
  }

  Tokens[0] = strtok(Line, " ");
  for (TokenCnt = 1; TokenCnt < MAX_TOKENS_PER_LINE; TokenCnt++) {
    Tokens[TokenCnt] = strtok(NULL, " ");
  }

  Token = Tokens[0];
  CmdChar = (char)tolower(Token[0]);
  if (CmdChar == 's') {
    if (StepCmd()) UpdateConfig();
  } else if (CmdChar == 'r') {
    if (RTScmd()) UpdateConfig();
  } else if (CmdChar == 'c') {
    if (CTScmd()) UpdateConfig();
  } else if (CmdChar == 't') {
    if (TimeoutCmd()) UpdateConfig();
  } else if (CmdChar == 'f') {
    if (FailSafeCmd()) UpdateConfig();
  } else if (CmdChar == 'k') {
    if (KeyPolarityCmd()) UpdateConfig();
  } else if (CmdChar == 'd') {
    PrintConfig(Config);
    PrintLiveStatus();
  } else if (CmdChar == 'i') {
    if (InitCmd(Tokens[0])) UpdateConfig();
  } else if (CmdChar == 'b') {
    BootCmd();
  } else if (CmdChar == 'h') {
    PrintHelp();
  } else {
    Serial.println(F("invalid command"));
  }
}

void HandleProtocol(char *line) {
  ProtocolResult result;
  ProtocolHandle(line, Config, SequencerStatus(), FirmwareRev(), result);
  if (result.action == PROTO_SAVE) {
    PutConfig(0, Config);
    ProtocolFormatStatus(Config, SequencerStatus(), FirmwareRev(), result.reply, sizeof(result.reply));
    Serial.println(result.reply);
    return;
  }
  if (result.action == PROTO_DEFAULTS) {
    ConfigSetDefaults(Config);
    PutConfig(0, Config);
    SequencerSetOutputs();
    ProtocolFormatStatus(Config, SequencerStatus(), FirmwareRev(), result.reply, sizeof(result.reply));
    Serial.println(result.reply);
    return;
  }
  if (result.action == PROTO_BOOT) {
    Serial.println(F("OK BOOT"));
    Serial.flush();
    _PROTECTED_WRITE(RSTCTRL.SWRR, 1);
    return;
  }
  if (result.reply[0]) {
    Serial.println(result.reply);
  }
  if (result.action == PROTO_REPLY && strncmp(line, "SET ", 4) == 0 &&
      strncmp(result.reply, "OK ", 3) == 0) {
    SequencerSetOutputs();
  }
}

bool StepCmd() {
  char *endptr;
  int msec;
  uint8_t StepIdx;
  char *Token;

  Token = Tokens[1];
  if (Token == NULL) {
    Serial.println(F("incomplete command"));
    return false;
  }
  long lStepIdx = strtol(Token, &endptr, 10);
  if (endptr == Token || *endptr != '\0' || lStepIdx < 0 || lStepIdx > 3) {
    Serial.println(F("step: StepIdx out of range 0:3"));
    return false;
  }
  StepIdx = (uint8_t)lStepIdx;

  Token = Tokens[2];
  if (Token == NULL) {
    Serial.println(F("step: missing step argument {r, t, o, c}"));
    return false;
  }
  char StepArg = (char)tolower(Token[0]);
  if (StepArg == 't') {
    msec = Get_msec(Tokens[3]);
    if (msec < 0) return false;
    Config.Step[StepIdx].Tx_msec = (uint8_t)msec;
    return true;
  }
  if (StepArg == 'r') {
    msec = Get_msec(Tokens[3]);
    if (msec < 0) return false;
    Config.Step[StepIdx].Rx_msec = (uint8_t)msec;
    return true;
  }
  if (StepArg == 'o') {
    Config.Step[StepIdx].RxPolarity = OPEN;
    return true;
  }
  if (StepArg == 'c') {
    Config.Step[StepIdx].RxPolarity = CLOSED;
    return true;
  }
  Serial.println(F("no valid argument"));
  return false;
}

int Get_msec(char *Token) {
  char *endptr;
  if (Token == NULL) {
    Serial.println(F("msec: missing delay value"));
    return -1;
  }
  long lmsec = strtol(Token, &endptr, 10);
  if (endptr == Token || (lmsec < 0) || (lmsec > 255)) {
    Serial.println(F("msec: out of range"));
    return -1;
  }
  return (int)lmsec;
}

bool RTScmd() {
  char *Token = Tokens[1];
  if (Token == NULL) {
    Serial.println(F("rts: incomplete command"));
    return false;
  }
  char ArgChar = (char)tolower(Token[0]);
  if (ArgChar == 'e') {
    Config.RTSEnable = 1;
    return true;
  }
  if (ArgChar == 'd') {
    Config.RTSEnable = 0;
    return true;
  }
  if (ArgChar == 'p') {
    if (Tokens[2] == NULL) {
      Serial.println(F("rts polarity: l|h"));
      return false;
    }
    char p = (char)tolower(Tokens[2][0]);
    if (p == 'l' || Tokens[2][0] == '0') {
      Config.rtsPolarity = POLARITY_ACTIVE_LOW;
      return true;
    }
    if (p == 'h' || Tokens[2][0] == '1') {
      Config.rtsPolarity = POLARITY_ACTIVE_HIGH;
      return true;
    }
    Serial.println(F("rts polarity: l|h"));
    return false;
  }
  return false;
}

bool KeyPolarityCmd() {
  char *Token = Tokens[1];
  if (Token == NULL) {
    Serial.println(F("key polarity: l|h"));
    return false;
  }
  char p = (char)tolower(Token[0]);
  if (p == 'l' || Token[0] == '0') {
    Config.keyPolarity = POLARITY_ACTIVE_LOW;
    return true;
  }
  if (p == 'h' || Token[0] == '1') {
    Config.keyPolarity = POLARITY_ACTIVE_HIGH;
    return true;
  }
  Serial.println(F("key polarity: l|h"));
  return false;
}

bool CTScmd() {
  char *Token = Tokens[1];
  if (Token == NULL) {
    Serial.println(F("cts: incomplete command"));
    return false;
  }
  char ArgChar = (char)tolower(Token[0]);
  if (ArgChar == 'e') {
    Config.CTSEnable = 1;
    return true;
  }
  if (ArgChar == 'd') {
    Config.CTSEnable = 0;
    return true;
  }
  return false;
}

bool TimeoutCmd() {
  char *endptr;
  char *Token = Tokens[1];
  if (Token == NULL) {
    Serial.println(F("timeout: incomplete command"));
    return false;
  }
  unsigned long ulTimeout = strtoul(Token, &endptr, 10);
  if (endptr == Token || ulTimeout > 255) {
    Serial.println(F("timeout: 0 to 255"));
    return false;
  }
  Config.Timeout = (uint16_t)ulTimeout;
  needCmdPrompt = true;
  return true;
}

bool FailSafeCmd() {
  char *Token = Tokens[1];
  if (Token == NULL) {
    Serial.println(F("failsafe: e|d|p|s|b|w"));
    return false;
  }
  char Arg = (char)tolower(Token[0]);
  if (Arg == 'e') {
    Config.fsEnable = 1;
    return true;
  }
  if (Arg == 'd') {
    Config.fsEnable = 0;
    return true;
  }
  if (Tokens[2] == NULL) {
    Serial.println(F("failsafe: missing value"));
    return false;
  }
  char *endptr;
  unsigned long v = strtoul(Tokens[2], &endptr, 10);
  if (Arg == 'p') {
    char p = (char)tolower(Tokens[2][0]);
    if (p == 'c' || v == 0) {
      Config.fsPolarity = FS_POLARITY_CLOSED_SAFE;
      return true;
    }
    if (p == 'o' || v == 1) {
      Config.fsPolarity = FS_POLARITY_OPEN_SAFE;
      return true;
    }
    Serial.println(F("failsafe polarity: c|o"));
    return false;
  }
  if (endptr == Tokens[2]) {
    Serial.println(F("failsafe: number expected"));
    return false;
  }
  if (Arg == 's') {
    if (v < 1 || v > 4) {
      Serial.println(F("failsafe step: 1 to 4"));
      return false;
    }
    Config.fsGateStep = (uint8_t)v;
    return true;
  }
  if (Arg == 'b') {
    if (v > 255) {
      Serial.println(F("failsafe debounce: 0 to 255"));
      return false;
    }
    Config.fsDebounceMs = (uint8_t)v;
    return true;
  }
  if (Arg == 'w') {
    if (v > 65535UL) {
      Serial.println(F("failsafe wait: 0 to 65535"));
      return false;
    }
    Config.fsTimeoutMs = (uint16_t)v;
    return true;
  }
  Serial.println(F("failsafe: e|d|p|s|b|w"));
  return false;
}

bool BootCmd() {
  if (strcmp(Tokens[0], "Boot") == 0) {
    EnterBootloader();
    Serial.println(F("reboot failed"));
    return false;
  }
  Serial.println(F("'Boot' type full command, case sensitive"));
  return false;
}

void FlushLines() {
  while (reader.available()) {
    char dump[LINELEN + 1];
    if (reader.len() > LINELEN) {
      char *tmp = Line;
      reader.read(tmp);
    } else {
      reader.read(dump);
    }
  }
}

void UpdateConfig() {
  ConfigSanitize(Config);
  PutConfig(0, Config);
  SequencerSetOutputs();
  needCmdPrompt = true;
}

bool InitCmd(char *Token) {
  if (strcmp(Token, "Init") == 0) {
    Config = InitDefaultConfig();
    return true;
  }
  Serial.println(F("'Init' command entry error"));
  return false;
}

void PrintLiveStatus() {
  const SeqStatus &st = SequencerStatus();
  Serial.print(F("State "));
  Serial.print(SeqStateName(st.state));
  Serial.print(F(" KEY "));
  Serial.print(st.keyed);
  Serial.print(F(" RTS "));
  Serial.print(st.rts);
  Serial.print(F(" CTS "));
  Serial.print(st.cts);
  Serial.print(F(" FS pin "));
  Serial.print(st.fsPinLow ? F("LOW") : F("HIGH"));
  Serial.print(F(" safe "));
  Serial.print(st.fsSafe);
  Serial.print(F(" fault "));
  Serial.println(st.fault);
}

void PrintHelp() {
  Serial.println(F("Commands: s(tep), r(ts), c(ts), t(imeout), f(ailsafe), d(isplay), h(elp)"));
  Serial.println(F("  step {0-3} {T(x) delay, R(x) delay, O(pen) on rx, C(losed) on rx}"));
  Serial.println(F("  o/c set the RX contact; TX drives the opposite contact"));
  Serial.println(F("  rts/cts {e(nable), d(isable)}; timeout 0-255 sec, 0=off"));
  Serial.println(F("  key l|h; rts p l|h  (active low default)"));
  Serial.println(F("  failsafe e|d; f p c|o; f s 1-4; f b msec; f w msec (0=wait while keyed)"));
  Serial.println(F("  display; Init; Boot; ! resets into Optiboot"));
  Serial.println(F("  protocol: V, SET ..., SAVE, DEFAULTS, BOOT, !"));
  Serial.println(F("Changes from the miniterm are written to EEPROM"));
}
