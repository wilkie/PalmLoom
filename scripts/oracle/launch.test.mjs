// Injection held to account (oracle/README.md, "Getting a probe onto the
// device"). The `launch` probe is recorded twice: launched by the injected
// code's SysUIAppSwitch, as every probe is, and launched by a tap of the pen
// on its icon in the Launcher, as a person's program is. What differs
// between the two recordings is what injection changes, and it is named
// here. A difference that is not named fails.

import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { test } from 'node:test';

const records = (configuration) =>
  JSON.parse(readFileSync(new URL(`../../oracle/recordings/${configuration}/launch.json`, import.meta.url), 'utf8'))
    .observations.records.value;

// What a program launched by a tap finds that an injected one does not.
const NAMED = {
  // The pen lifting from the icon: penUpEvent (2). An injected probe's
  // queue is empty, and its first event is nilEvent (0).
  'EvtGetEvent(first)': { injected: '0', tapped: '2' },
};

test('a probe launched by injection finds what one launched by a tap on its icon finds', () => {
  const injected = records('iii-30');
  const tapped = records('iii-30-tapped');
  assert.equal(injected.length, tapped.length);
  assert.ok(injected.length >= 35);

  const seen = new Set();
  injected.forEach((record, index) => {
    const other = tapped[index];
    const name = `${record.function}(${record.args})`;
    assert.equal(`${other.function}(${other.args})`, name, 'the same records in the same order');
    if (record.result === other.result) return;
    assert.deepEqual({ injected: record.result, tapped: other.result }, NAMED[name], `${name} differs, and is not named`);
    seen.add(name);
  });
  assert.deepEqual([...seen], Object.keys(NAMED), 'every named difference is still there');
});

test('the same case was asked both ways', () => {
  const hash = (configuration) =>
    JSON.parse(readFileSync(new URL(`../../oracle/recordings/${configuration}/launch.json`, import.meta.url), 'utf8'))
      .caseHash;
  assert.equal(hash('iii-30'), hash('iii-30-tapped'));
});
