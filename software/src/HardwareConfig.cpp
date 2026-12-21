// SPDX-License-Identifier: GPL-3.0-or-later
#include "HardwareConfig.h"
#include "Config.h"

void InitPins() {
  pinMode(KEYPIN, INPUT_PULLUP);
  pinMode(RTSPIN, INPUT_PULLUP);
  pinMode(FSPIN, INPUT_PULLUP);  // X6 / PB4, tower preamp fail-safe

  pinMode(LEDPIN, OUTPUT);
  pinMode(CTSPIN, OUTPUT);
  digitalWrite(LEDPIN, HIGH);
  digitalWrite(CTSPIN, CTS_DOWN);

  pinMode(S1T_PIN, OUTPUT);
  pinMode(S2T_PIN, OUTPUT);
  pinMode(S3T_PIN, OUTPUT);
  pinMode(S4T_PIN, OUTPUT);

  pinMode(XTRA1PIN, OUTPUT);
  pinMode(XTRA2PIN, OUTPUT);
  pinMode(XTRA3PIN, OUTPUT);
  pinMode(XTRA4PIN, OUTPUT);
  pinMode(XTRA5PIN, OUTPUT);
  // XTRA6PIN / X6 is the fail-safe input; do not drive it.
}
