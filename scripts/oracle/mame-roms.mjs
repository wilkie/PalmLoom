#!/usr/bin/env node
// Writes oracle/media/roms.json from MAME's own list of Palm ROMs.
//
//   node scripts/oracle/mame-roms.mjs
//
// MAME's Palm drivers name every dump they accept, with its size, CRC-32 and
// SHA-1 (`mame -listxml <driver>`). That list is public and holds nothing of
// Palm's, so it is committed, and a person's own ROM is told apart by it
// (check-roms.mjs). Run again when MAME is updated: the diff is the record
// of what MAME changed.

import { execFileSync } from 'node:child_process';
import { writeFileSync } from 'node:fs';
import { fileURLToPath } from 'node:url';

import { describe } from './roms.mjs';

// The drivers MAME 0.264 marks as working, and what each is. The Palm V,
// Vx, m505 and m515 drivers are preliminary and are left out
// (oracle/README.md, "Hosts").
const DRIVERS = ['pilot1k', 'pilot5k', 'palmpers', 'palmpro', 'palmiii', 'palmiiic', 'palmm100'];

const out = fileURLToPath(new URL('../../oracle/media/roms.json', import.meta.url));

function listxml(driver) {
  return execFileSync('mame', ['-listxml', driver], { encoding: 'utf8', maxBuffer: 64 << 20 });
}

function attribute(tag, name) {
  const match = new RegExp(`\\b${name}="([^"]*)"`).exec(tag);
  return match ? match[1] : null;
}

const version = execFileSync('mame', ['-version'], { encoding: 'utf8' }).trim();
const drivers = {};
const roms = new Map();

for (const driver of DRIVERS) {
  const xml = listxml(driver);
  // -listxml gives the driver's devices too; the driver's own element is the
  // one of its name.
  const start = xml.indexOf(`<machine name="${driver}"`);
  if (start < 0) throw new Error(`MAME has no driver "${driver}"`);
  const machine = xml.slice(start, xml.indexOf('</machine>', start));

  const status = /<driver\b[^>]*>/.exec(machine)?.[0] ?? '';
  const cpu = /<chip type="cpu"[^>]*>/.exec(machine)?.[0] ?? '';
  drivers[driver] = {
    description: /<description>([^<]*)<\/description>/.exec(machine)?.[1] ?? null,
    cpu: attribute(cpu, 'name'),
    status: attribute(status, 'status'),
    savestate: attribute(status, 'savestate'),
    ram: [...machine.matchAll(/<ramoption\b[^>]*>(\d+)<\/ramoption>/g)].map((m) => Number(m[1])).sort((a, b) => a - b),
    defaultRam: Number(/<ramoption\b[^>]*default="yes"[^>]*>(\d+)</.exec(machine)?.[1] ?? 0),
  };

  for (const [tag] of machine.matchAll(/<rom\b[^>]*>/g)) {
    const name = attribute(tag, 'name');
    const bios = attribute(tag, 'bios');
    const sha1 = attribute(tag, 'sha1');
    if (!bios || !sha1) continue;
    const known = roms.get(sha1) ?? {
      name,
      bios,
      ...describe(name, bios),
      size: Number(attribute(tag, 'size')),
      crc32: attribute(tag, 'crc'),
      sha1,
      drivers: [],
    };
    known.drivers.push(driver);
    roms.set(sha1, known);
  }
}

const table = {
  about:
    "The Palm ROM dumps MAME's working drivers accept, by size and hash: written by scripts/oracle/mame-roms.mjs, never by hand. Nothing of Palm's is here.",
  mame: version,
  drivers,
  roms: [...roms.values()].sort((a, b) => a.name.localeCompare(b.name)),
};

writeFileSync(out, `${JSON.stringify(table, null, 2)}\n`);
console.log(`${table.roms.length} ROMs of ${DRIVERS.length} drivers, from MAME ${version}: ${out}`);
