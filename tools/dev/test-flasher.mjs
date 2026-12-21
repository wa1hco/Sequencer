#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-or-later
import { readFileSync } from 'node:fs';
import { webcrypto } from 'node:crypto';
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
const context = {
  console,
  crypto: webcrypto,
  TextDecoder,
  TextEncoder,
  Uint8Array,
  module: { exports: {} },
};
context.globalThis = context;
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

const manifestPath = join(root, 'docs', 'firmware', 'manifest.json');
const published = core.parseManifest(readFileSync(manifestPath, 'utf8'));
check(Array.isArray(published), 'committed firmware catalog parses');

const sample = {
  tag: 'v1.0.0',
  rev: 'b100000',
  date: '2026-06-15',
  file: 'sequencer-v1.0.0-optiboot.hex',
  sha256: core.DEMO_RELEASES[1].sha256,
  bytes: 32,
  notes: 'First USB build.',
};
const catalogOne = core.parseManifest(JSON.stringify({ releases: [sample] }));
check(catalogOne.length === 1 && catalogOne[0].tag === 'v1.0.0' && catalogOne[0].rev === 'b100000',
  'parses one catalog release');
check(core.parseManifest('{"releases":[]}').length === 0, 'empty catalog has no releases');

rejected = false;
try {
  core.parseManifest('{"releases":[{"tag":"nope"}]}');
} catch (err) {
  rejected = /tag/.test(err.message);
}
check(rejected, 'rejects a release with a bad tag');

rejected = false;
try {
  core.parseManifest('{"nope":true}');
} catch (err) {
  rejected = /release list/.test(err.message);
}
check(rejected, 'rejects a catalog with no release list');

rejected = false;
try {
  core.parseManifest(JSON.stringify({ releases: [Object.assign({}, sample, { sha256: 'abcd' })] }));
} catch (err) {
  rejected = /SHA-256/.test(err.message);
}
check(rejected, 'rejects a release with a short SHA-256');

const view = core.classifyReleases(core.DEMO_RELEASES, 'b100000');
check(view.rows.map((row) => row.tag + '=' + row.status).join(',') ===
  'v1.1.0=available,v1.0.0=this copy,v0.9.0=older',
  'REV match marks newer available, this copy, and older');
check(view.matched && view.connected, 'a matching REV is connected');
const dirty = core.classifyReleases(core.DEMO_RELEASES, 'B100000-dirty');
check(dirty.rows[1].status === 'this copy', 'a dirty REV still matches this copy');
const disconnected = core.classifyReleases(core.DEMO_RELEASES, '');
check(!disconnected.connected && disconnected.rows.every((row) => row.status === 'available'),
  'a disconnected board marks every version available');
const unknown = core.classifyReleases(core.DEMO_RELEASES, 'abcdef0');
check(unknown.connected && !unknown.matched && unknown.rows.every((row) => row.status === 'available'),
  'an unknown REV marks every version available');
const flipped = [core.DEMO_RELEASES[2], core.DEMO_RELEASES[0], core.DEMO_RELEASES[1]];
check(core.classifyReleases(flipped, 'b100000').rows.map((row) => row.tag).join(',') ===
  'v1.1.0,v1.0.0,v0.9.0', 'versions are listed newest first');
check(core.describeSelection('this copy', true, true).includes('already'), 'current status line');
check(core.describeSelection('older', true, true).includes('older'), 'older status line');
check(core.describeSelection('available', true, true).includes('newer'), 'newer status line');
check(core.describeSelection('available', false, false).includes('Not connected'), 'disconnected status line');
check(core.describeSelection('available', true, false).includes('not in the list'), 'unknown REV status line');

const httpsUrls = core.catalogUrls('manifest.json', 'https:');
check(httpsUrls[0] === './firmware/manifest.json' &&
  httpsUrls[1] === 'https://raw.githubusercontent.com/wa1hco/Sequencer/main/docs/firmware/manifest.json',
  'an https page tries the local catalog, then GitHub');
const fileUrls = core.catalogUrls('sequencer-v1.0.0-optiboot.hex', 'file:');
check(fileUrls.length === 1 && fileUrls[0].endsWith('/docs/firmware/sequencer-v1.0.0-optiboot.hex'),
  'a local file page loads the HEX from GitHub');

const current = core.DEMO_RELEASES[1];
const bytes = new TextEncoder().encode(current.hex);
const digest = await core.sha256Hex(bytes);
check(core.sha256Matches(digest, current.sha256), 'SHA-256 of the demo HEX matches the catalog');
check(!core.sha256Matches(digest, core.DEMO_RELEASES[0].sha256), 'a different release does not match');
const verified = await core.verifyFirmwareBytes(bytes, current.sha256);
check(verified.start === 0x200 && verified.size === 4, 'a matching SHA-256 still has to be an Optiboot image');
rejected = false;
try {
  await core.verifyFirmwareBytes(bytes, core.DEMO_RELEASES[0].sha256);
} catch (err) {
  rejected = /SHA-256/.test(err.message);
}
check(rejected, 'a mismatched SHA-256 is not flashed');

if (fails) {
  console.error(fails + ' failed');
  process.exit(1);
}
console.log('flasher tests passed');
