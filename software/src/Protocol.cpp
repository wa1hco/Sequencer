// SPDX-License-Identifier: GPL-3.0-or-later
#include "Protocol.h"
#include "ConfigStore.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>

static void Append(char *out, uint8_t outLen, uint8_t *used, const char *text) {
  while (*text && *used + 1 < outLen) {
    out[(*used)++] = *text++;
  }
  out[*used] = 0;
}

static void AppendU(char *out, uint8_t outLen, uint8_t *used, uint16_t value) {
  char buf[6];
  uint8_t n = 0;
  if (value == 0) {
    buf[n++] = '0';
  } else {
    char tmp[6];
    uint8_t t = 0;
    while (value > 0 && t < 5) {
      tmp[t++] = (char)('0' + (value % 10));
      value = (uint16_t)(value / 10);
    }
    while (t > 0) {
      buf[n++] = tmp[--t];
    }
  }
  buf[n] = 0;
  Append(out, outLen, used, buf);
}

static void AppendKV(char *out, uint8_t outLen, uint8_t *used, const char *key, uint16_t value) {
  Append(out, outLen, used, key);
  AppendU(out, outLen, used, value);
}

static void Trim(char *s) {
  char *start = s;
  while (*start && isspace((unsigned char)*start)) {
    start++;
  }
  if (start != s) {
    memmove(s, start, strlen(start) + 1);
  }
  size_t n = strlen(s);
  while (n > 0 && isspace((unsigned char)s[n - 1])) {
    s[--n] = 0;
  }
}

static int TokenEq(const char *a, const char *b) {
  return strcmp(a, b) == 0;
}

bool ProtocolIsCommand(const char *line) {
  if (line == 0 || line[0] == 0) {
    return false;
  }
  if (TokenEq(line, "V") || TokenEq(line, "SAVE") || TokenEq(line, "DEFAULTS") ||
      TokenEq(line, "BOOT") || TokenEq(line, "!")) {
    return true;
  }
  return strncmp(line, "SET ", 4) == 0;
}

void ProtocolFormatStatus(const sConfig_t &cfg, const SeqStatus &status,
                          const char *rev, char *out, uint8_t outLen) {
  uint8_t used = 0;
  out[0] = 0;
  Append(out, outLen, &used, "OK STATE=");
  Append(out, outLen, &used, SeqStateName(status.state));
  AppendKV(out, outLen, &used, " KEY=", status.keyed);
  AppendKV(out, outLen, &used, " RTS=", status.rts);
  AppendKV(out, outLen, &used, " CTS=", status.cts);
  AppendKV(out, outLen, &used, " FS=", status.fsPinLow);
  AppendKV(out, outLen, &used, " FSAFE=", status.fsSafe);
  AppendKV(out, outLen, &used, " FAULT=", status.fault);
  for (uint8_t i = 0; i < 4; i++) {
    Append(out, outLen, &used, " S");
    AppendU(out, outLen, &used, i);
    Append(out, outLen, &used, "=");
    AppendU(out, outLen, &used, cfg.Step[i].Tx_msec);
    Append(out, outLen, &used, ",");
    AppendU(out, outLen, &used, cfg.Step[i].Rx_msec);
    Append(out, outLen, &used, ",");
    AppendU(out, outLen, &used, cfg.Step[i].RxPolarity);
  }
  AppendKV(out, outLen, &used, " RTSEN=", cfg.RTSEnable);
  AppendKV(out, outLen, &used, " CTSEN=", cfg.CTSEnable);
  AppendKV(out, outLen, &used, " TO=", cfg.Timeout);
  AppendKV(out, outLen, &used, " FSEN=", cfg.fsEnable);
  AppendKV(out, outLen, &used, " FSPOL=", cfg.fsPolarity);
  AppendKV(out, outLen, &used, " FSGATE=", cfg.fsGateStep);
  AppendKV(out, outLen, &used, " FSDEB=", cfg.fsDebounceMs);
  AppendKV(out, outLen, &used, " FSTO=", cfg.fsTimeoutMs);
  AppendKV(out, outLen, &used, " KEYPOL=", cfg.keyPolarity);
  AppendKV(out, outLen, &used, " RTSPOL=", cfg.rtsPolarity);
  AppendKV(out, outLen, &used, " PROTO=", PROTOCOL_VERSION);
  Append(out, outLen, &used, " REV=");
  Append(out, outLen, &used, rev ? rev : "unknown");
}

static void ReplyErr(ProtocolResult &out, const char *reason) {
  uint8_t used = 0;
  out.action = PROTO_REPLY;
  out.reply[0] = 0;
  Append(out.reply, sizeof(out.reply), &used, "ERR ");
  Append(out.reply, sizeof(out.reply), &used, reason);
}

static void ReplyOkStatus(const sConfig_t &cfg, const SeqStatus &status,
                          const char *rev, ProtocolResult &out) {
  out.action = PROTO_REPLY;
  ProtocolFormatStatus(cfg, status, rev, out.reply, sizeof(out.reply));
}

static int ParseU16(const char *text, uint16_t *value, uint16_t maxValue) {
  if (text == 0 || *text == 0) {
    return 0;
  }
  char *end = 0;
  unsigned long v = strtoul(text, &end, 10);
  if (end == text || *end != 0 || v > maxValue) {
    return 0;
  }
  *value = (uint16_t)v;
  return 1;
}

void ProtocolHandle(char *line, sConfig_t &cfg, const SeqStatus &status,
                    const char *rev, ProtocolResult &out) {
  out.action = PROTO_NONE;
  out.reply[0] = 0;
  if (line == 0) {
    ReplyErr(out, "empty");
    return;
  }
  Trim(line);
  if (TokenEq(line, "V")) {
    ReplyOkStatus(cfg, status, rev, out);
    return;
  }
  if (TokenEq(line, "SAVE")) {
    out.action = PROTO_SAVE;
    return;
  }
  if (TokenEq(line, "DEFAULTS")) {
    out.action = PROTO_DEFAULTS;
    return;
  }
  if (TokenEq(line, "BOOT") || TokenEq(line, "!")) {
    out.action = PROTO_BOOT;
    return;
  }
  if (strncmp(line, "SET ", 4) != 0) {
    ReplyErr(out, "unknown command");
    return;
  }

  char *tok[6];
  uint8_t n = 0;
  char *p = line + 4;
  while (*p && n < 6) {
    while (*p == ' ') {
      p++;
    }
    if (*p == 0) {
      break;
    }
    tok[n++] = p;
    while (*p && *p != ' ') {
      p++;
    }
    if (*p) {
      *p++ = 0;
    }
  }

  if (n < 2) {
    ReplyErr(out, "syntax, SET ...");
    return;
  }

  uint16_t value = 0;
  if (TokenEq(tok[0], "STEP")) {
    if (n < 4) {
      ReplyErr(out, "syntax, SET STEP n TX|RX|POL v");
      return;
    }
    uint16_t idx = 0;
    if (!ParseU16(tok[1], &idx, 3)) {
      ReplyErr(out, "range, step 0 to 3");
      return;
    }
    if (TokenEq(tok[2], "TX") || TokenEq(tok[2], "RX")) {
      if (!ParseU16(tok[3], &value, 255)) {
        ReplyErr(out, "range, 0 to 255");
        return;
      }
      if (TokenEq(tok[2], "TX")) {
        cfg.Step[idx].Tx_msec = (uint8_t)value;
      } else {
        cfg.Step[idx].Rx_msec = (uint8_t)value;
      }
    } else if (TokenEq(tok[2], "POL")) {
      if (TokenEq(tok[3], "OPEN") || TokenEq(tok[3], "0")) {
        cfg.Step[idx].RxPolarity = OPEN;
      } else if (TokenEq(tok[3], "CLOSED") || TokenEq(tok[3], "1")) {
        cfg.Step[idx].RxPolarity = CLOSED;
      } else {
        ReplyErr(out, "syntax, POL OPEN|CLOSED");
        return;
      }
    } else {
      ReplyErr(out, "syntax, SET STEP n TX|RX|POL v");
      return;
    }
  } else if (TokenEq(tok[0], "RTS") || TokenEq(tok[0], "CTS") || TokenEq(tok[0], "KEY")) {
    if (TokenEq(tok[0], "KEY") || (n >= 3 && TokenEq(tok[1], "POL"))) {
      if (n < 3 || !TokenEq(tok[1], "POL") || !ParseU16(tok[2], &value, 1)) {
        ReplyErr(out, "syntax, SET KEY|RTS POL 0|1");
        return;
      }
      if (TokenEq(tok[0], "KEY")) {
        cfg.keyPolarity = (uint8_t)value;
      } else if (TokenEq(tok[0], "RTS")) {
        cfg.rtsPolarity = (uint8_t)value;
      } else {
        ReplyErr(out, "syntax, SET KEY|RTS POL 0|1");
        return;
      }
    } else {
      if (!ParseU16(tok[1], &value, 1)) {
        ReplyErr(out, "range, 0 or 1");
        return;
      }
      if (TokenEq(tok[0], "RTS")) {
        cfg.RTSEnable = (uint8_t)value;
      } else {
        cfg.CTSEnable = (uint8_t)value;
      }
    }
  } else if (TokenEq(tok[0], "TIMEOUT")) {
    if (!ParseU16(tok[1], &value, 255)) {
      ReplyErr(out, "range, 0 to 255");
      return;
    }
    cfg.Timeout = value;
  } else if (TokenEq(tok[0], "FS")) {
    if (n < 3) {
      ReplyErr(out, "syntax, SET FS ENABLE|POL|STEP|DEB|TO v");
      return;
    }
    if (TokenEq(tok[1], "ENABLE")) {
      if (!ParseU16(tok[2], &value, 1)) {
        ReplyErr(out, "range, 0 or 1");
        return;
      }
      cfg.fsEnable = (uint8_t)value;
    } else if (TokenEq(tok[1], "POL")) {
      if (!ParseU16(tok[2], &value, 1)) {
        ReplyErr(out, "range, 0 or 1");
        return;
      }
      cfg.fsPolarity = (uint8_t)value;
    } else if (TokenEq(tok[1], "STEP")) {
      if (!ParseU16(tok[2], &value, 4) || value < 1) {
        ReplyErr(out, "range, 1 to 4");
        return;
      }
      cfg.fsGateStep = (uint8_t)value;
    } else if (TokenEq(tok[1], "DEB")) {
      if (!ParseU16(tok[2], &value, 255)) {
        ReplyErr(out, "range, 0 to 255");
        return;
      }
      cfg.fsDebounceMs = (uint8_t)value;
    } else if (TokenEq(tok[1], "TO")) {
      if (!ParseU16(tok[2], &value, 65535)) {
        ReplyErr(out, "range, 0 to 65535");
        return;
      }
      cfg.fsTimeoutMs = value;
    } else {
      ReplyErr(out, "syntax, SET FS ENABLE|POL|STEP|DEB|TO v");
      return;
    }
  } else {
    ReplyErr(out, "unknown SET");
    return;
  }

  ConfigSanitize(cfg);
  ReplyOkStatus(cfg, status, rev, out);
}
