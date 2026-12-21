// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef PROTOCOL_H
#define PROTOCOL_H

#include "Config.h"
#include "SequencerCore.h"

#define PROTOCOL_VERSION 1
#define PROTOCOL_LINE_MAX 220

enum ProtocolAction {
  PROTO_NONE = 0,
  PROTO_REPLY,
  PROTO_SAVE,
  PROTO_DEFAULTS,
  PROTO_BOOT
};

struct ProtocolResult {
  ProtocolAction action;
  char reply[PROTOCOL_LINE_MAX];
};

// True if the line is a machine command (V, SET, SAVE, DEFAULTS, BOOT, !).
bool ProtocolIsCommand(const char *line);

// Parse and apply one line. SET mutates cfg in RAM. SAVE/DEFAULTS/BOOT set action.
void ProtocolHandle(char *line, sConfig_t &cfg, const SeqStatus &status,
                    const char *rev, ProtocolResult &out);

void ProtocolFormatStatus(const sConfig_t &cfg, const SeqStatus &status,
                          const char *rev, char *out, uint8_t outLen);

#endif
