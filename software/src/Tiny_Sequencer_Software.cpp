// SPDX-License-Identifier: GPL-3.0-or-later
// Tiny Sequencer firmware for ATtiny1616.

#include "HardwareConfig.h"
#include "SoftwareConfig.h"
#include "Config.h"
#include "SequencerStateMachine.h"
#include "UserInterface.h"
#include "Global.h"

#include <EEPROM.h>

sConfig_t Config;
char Msg[80];

void setup() {
  Serial.begin(57600);
  InitPins();

  digitalWrite(LEDPIN, HIGH);
  delay(100);
  digitalWrite(LEDPIN, LOW);
  delay(100);
  digitalWrite(LEDPIN, HIGH);
  delay(100);
  digitalWrite(LEDPIN, LOW);
  delay(100);
  digitalWrite(LEDPIN, HIGH);
  delay(100);
  digitalWrite(LEDPIN, LOW);
  delay(100);
  digitalWrite(LEDPIN, HIGH);

  Config = LoadConfigFromEeprom();
  SequencerInit();
}

void loop() {
  Sequencer();
  UserConfig();
}
