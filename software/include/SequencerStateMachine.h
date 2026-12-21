// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef SEQUENCERSTATEMACHINE_H
#define SEQUENCERSTATEMACHINE_H

#include "Config.h"
#include "SequencerCore.h"

void SequencerInit();
void SequencerSetOutputs();
void Sequencer();
const SeqStatus &SequencerStatus();

#endif
