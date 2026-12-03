import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

import { describe, hashes, identify, romsFor } from './roms.mjs';

const table = JSON.parse(readFileSync(new URL('../../oracle/media/roms.json', import.meta.url), 'utf8'));

test("MAME's names are read", () => {
  assert.deepEqual(describe('palmos30-en.rom', '3.0e'), {
    os: '3.0',
    language: 'en',
    debug: false,
    beta: false,
    variant: null,
  });
  assert.deepEqual(describe('palmos30-en-dbg.rom', '3.0ed'), {
    os: '3.0',
    language: 'en',
    debug: true,
    beta: false,
    variant: null,
  });
  assert.equal(describe('palmos20-en-pers.rom', '2.0eper').variant, 'per');
  assert.equal(describe('palmiiic350-en-beta.rom', '3.5eb').beta, true);
  assert.equal(describe('palmos30-de.rom', '3.0g').language, 'de');
  assert.throws(() => describe('x.rom', 'three'));
  assert.throws(() => describe('x.rom', '3.0z'));
});

test('a ROM is known by its size and SHA-1 together', () => {
  const bytes = Buffer.from('not a ROM, but it has a hash');
  const { sha1, sha256 } = hashes(bytes);
  const made = { roms: [{ name: 'made.rom', os: '3.0', size: bytes.length, sha1, drivers: ['palmiii'] }] };

  assert.deepEqual(identify(bytes, made), { ...made.roms[0], sha256 });
  assert.equal(identify(Buffer.concat([bytes, Buffer.from([0])]), made), null, 'a byte more is another file');
  assert.equal(identify(bytes, { roms: [{ ...made.roms[0], size: 1 }] }), null);
  assert.equal(identify(bytes, table), null, 'and it is none of the real ones');
});

test("the table holds the reference's ROM", () => {
  const [reference] = romsFor(table, { driver: 'palmiii', os: '3.0' }).filter((rom) => rom.language === 'en');
  assert.equal(reference.name, 'palmos30-en.rom');
  assert.equal(reference.size, 2 * 1024 * 1024);
  assert.match(reference.sha1, /^[0-9a-f]{40}$/);

  const [debug] = romsFor(table, { driver: 'palmiii', os: '3.0', debug: true });
  assert.equal(debug.name, 'palmos30-en-dbg.rom');
});

test('the table is whole', () => {
  assert.ok(table.roms.length > 0);
  const seen = new Set();
  for (const rom of table.roms) {
    assert.ok(!seen.has(rom.sha1), `${rom.name} is listed once`);
    seen.add(rom.sha1);
    assert.ok(rom.drivers.length > 0);
    for (const driver of rom.drivers) assert.ok(table.drivers[driver], `${driver} is described`);
  }
  assert.equal(table.drivers.palmiii.status, 'good');
  assert.equal(table.drivers.palmiii.savestate, 'supported');
});
