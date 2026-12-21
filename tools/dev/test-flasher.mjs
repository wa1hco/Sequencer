#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
import { readFileSync } from 'node:fs';
import { dirname, join } from 'node:path';
import { fileURLToPath } from 'node:url';
import vm from 'node:vm';

const root = join(dirname(fileURLToPath(import.meta.url)), '..', '..');
const html = readFileSync(join(root, 'docs', 'index.html'), 'utf8');
const match = html.match(/<script id="sequencer-core">([\s\S]*?)<\/script>/);
if (!match) {
  console.error('docs/index.html is missing the inlined sequencer-core script');
  process.exit(1);
}
const context = { console, module: { exports: {} } };
vm.createContext(context);
vm.runInContext(match[1], context);
const core = context.module.exports;
if (!core || !core.parseIntelHex) {
  console.error('inlined sequencer core did not export');
  process.exit(1);
}

let fails = 0;
function check(cond, msg) {
  if (cond) console.log('ok', msg);
  else {
    fails++;
    console.error('FAIL', msg);
  }
}

function record(count, addr, type, data) {
  let sum = count + (addr >> 8) + (addr & 0xff) + type;
  let line = ':' + [count, addr >> 8, addr & 0xff, type].map((b) => b.toString(16).padStart(2, '0')).join('');
  for (const b of data) {
    sum += b;
    line += b.toString(16).padStart(2, '0');
  }
  const checksum = ((~sum + 1) & 0xff);
  return line + checksum.toString(16).padStart(2, '0');
}

const good = [
  record(4, 0x200, 0, [0x0c, 0x94, 0x00, 0x00]),
  record(0, 0, 1, []),
].join('\n');
const parsed = core.parseIntelHex(good);
const image = core.validateOptibootImage(parsed);
check(image.start === 0x200, 'optiboot image starts at 0x200');
check(image.size === 4, 'image size is the span from 0x200');

let rejected = false;
try {
  core.validateOptibootImage(core.parseIntelHex([
    record(2, 0x000, 0, [0x01, 0x02]),
    record(0, 0, 1, []),
  ].join('\n')));
} catch (err) {
  rejected = /0x000|0x200/.test(err.message);
}
check(rejected, 'rejects a UPDI image that starts at 0x000');

rejected = false;
try {
  core.parseIntelHex(':040200000C94000000\n:00000001FF\n');
} catch (err) {
  rejected = /checksum/.test(err.message);
}
check(rejected, 'rejects a bad checksum');

const load = core.stkLoadAddress(0x200);
check(load.length === 4 && load[0] === 0x55 && load[1] === 0x00 && load[2] === 0x02 && load[3] === 0x20,
  'LOAD_ADDRESS uses a byte address, little endian, then CRC_EOP');

const page = new Uint8Array(64).fill(0xa5);
const prog = core.stkProgPage(page);
check(prog[0] === 0x64 && prog[1] === 0 && prog[2] === 64 && prog[3] === 0x46 && prog[prog.length - 1] === 0x20,
  'PROG_PAGE is 64 bytes with a big-endian length');
check(core.PAGE_SIZE === 64, 'ATtiny1616 page size is 64');

const read = core.stkReadPage();
check(read[0] === 0x74 && read[2] === 64 && read[3] === 0x46, 'READ_PAGE asks for one 64-byte flash page');

const sim = core.createSimulator();
check(sim.command('V').startsWith('OK STATE=RX'), 'simulator answers V');
sim.command('SET FS ENABLE 1');
sim.keyHigh = false; // active-low KEY asserted
let now = 0;
let sawWait = false;
for (; now < 400; now++) {
  const st = sim.tick(now);
  if (st.STATE === 'WAIT_FS') sawWait = true;
}
check(sawWait, 'simulator enters WAIT_FS when fail-safe is enabled and the contact is open');

if (fails) {
  console.error(fails + ' failed');
  process.exit(1);
}
console.log('flasher tests passed');
