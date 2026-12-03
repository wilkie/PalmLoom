#!/usr/bin/env node
// Says which Palm ROMs are in oracle/roms/, and which configurations they
// make possible.
//
//   node scripts/oracle/check-roms.mjs [DIRECTORY]
//
// The ROMs are the person's own, from their own devices; they go in
// oracle/roms/ (never committed) under any name. Each is told apart by its
// size and SHA-1 against oracle/media/roms.json. A file that is none of the
// known dumps is named and not used: a patched or damaged ROM is not an
// oracle.

import { existsSync, readdirSync, readFileSync, statSync } from 'node:fs';
import { join } from 'node:path';
import { fileURLToPath } from 'node:url';

import { identify, romsFor } from './roms.mjs';

const root = fileURLToPath(new URL('../../', import.meta.url));
const directory = process.argv[2] ?? join(root, 'oracle/roms');
const table = JSON.parse(readFileSync(join(root, 'oracle/media/roms.json'), 'utf8'));

// The configurations of oracle/README.md, and the ROM each takes.
export const CONFIGURATIONS = {
  'iii-30': { driver: 'palmiii', os: '3.0', language: 'en' },
  'iii-30-debug': { driver: 'palmiii', os: '3.0', language: 'en', debug: true },
  'iii-33': { driver: 'palmiii', os: '3.3', language: 'en' },
  'iii-20': { driver: 'palmiii', os: '2.0', language: 'en' },
  'iii-10': { driver: 'palmiii', os: '1.0', language: 'en' },
  'iiic-40': { driver: 'palmiiic', os: '4.0', language: 'en' },
};

if (!existsSync(directory)) {
  console.log(`No ROMs: ${directory} is not there. Put your own Palm ROM dumps in it.`);
  process.exit(1);
}

const found = [];
for (const name of readdirSync(directory).sort()) {
  const path = join(directory, name);
  if (!statSync(path).isFile()) continue;
  const rom = identify(readFileSync(path), table);
  if (rom) {
    found.push(rom);
    const kind = [rom.debug && 'debug', rom.beta && 'beta', rom.variant].filter(Boolean).join(', ');
    console.log(`${name}: Palm OS ${rom.os} (${rom.language}${kind ? `, ${kind}` : ''}), MAME's ${rom.name}`);
  } else {
    console.log(`${name}: not a ROM the oracle knows; not used`);
  }
}

console.log('');
let possible = 0;
for (const [id, wanted] of Object.entries(CONFIGURATIONS)) {
  const takes = romsFor(table, wanted).filter((rom) => rom.language === wanted.language);
  const has = takes.find((rom) => found.some((f) => f.sha1 === rom.sha1));
  if (has) possible += 1;
  console.log(`${id}: ${has ? `ready (${has.name})` : `needs ${takes.map((rom) => rom.name).join(' or ') || 'a ROM MAME does not list'}`}`);
}
process.exit(possible ? 0 : 1);
