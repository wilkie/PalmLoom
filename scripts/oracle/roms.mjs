// The ROMs the oracle knows, and how one a person supplies is told apart.
//
// A Palm ROM is the person's own: nothing of Palm's is stored here. What is
// stored is `oracle/media/roms.json`, a table of the known dumps' sizes and
// SHA-1s as MAME's Palm drivers list them (written by mame-roms.mjs), which
// is enough to say which ROM a file is and to refuse one that is none of
// them: a patched or damaged ROM is not an oracle.

import { createHash } from 'node:crypto';

/** The SHA-1 and SHA-256 of a file's bytes, in hex. */
export function hashes(bytes) {
  return {
    sha1: createHash('sha1').update(bytes).digest('hex'),
    sha256: createHash('sha256').update(bytes).digest('hex'),
  };
}

/**
 * Which known ROM these bytes are: the table's entry, with the file's own
 * SHA-256 added for the recordings' provenance; or null where they are none.
 */
export function identify(bytes, table) {
  const { sha1, sha256 } = hashes(bytes);
  const known = table.roms.find((rom) => rom.sha1 === sha1 && rom.size === bytes.length);
  return known ? { ...known, sha256 } : null;
}

/**
 * The table's ROMs a configuration takes: those of its MAME driver and OS
 * version, release or debug.
 */
export function romsFor(table, { driver, os, debug = false }) {
  return table.roms.filter(
    (rom) => rom.drivers.includes(driver) && rom.os === os && rom.debug === debug,
  );
}

/**
 * Reads what MAME's own name for a ROM says of it. `bios` is MAME's short
 * name (`3.0e`, `3.0ed`, `2.0eper`, `3.5eb`): the version, then a letter for
 * the language, then what is particular to the dump.
 */
export function describe(name, bios) {
  const match = /^(\d+\.\d+)([a-z])(.*)$/.exec(bios);
  if (!match) throw new Error(`${name}: MAME's BIOS name "${bios}" is not a version and a language`);
  const [, os, letter, rest] = match;
  const languages = { e: 'en', g: 'de', f: 'fr', s: 'es', j: 'ja', c: 'zh' };
  const language = languages[letter];
  if (!language) throw new Error(`${name}: language "${letter}" of "${bios}" is not one known`);
  return {
    os,
    language,
    debug: /-dbg\.rom$/.test(name),
    beta: /-beta\.rom$/.test(name),
    variant: rest.replace(/d$/, '') || null,
  };
}
