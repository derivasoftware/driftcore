// What a closed block shows of a change (DS-1162): the part of viewer/delta.js that decides how a block the reader's
// level keeps closed shows what changed inside it, taken as it ships. Run by vitest from the viewer-js job: ROOT is the
// source tree.
// @verifies VER-01702-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const js = readFileSync(join(ROOT, 'viewer', 'delta.js'), 'utf8');
const order = js.slice(js.indexOf('const DL_ORDER='), js.indexOf(';', js.indexOf('const DL_ORDER=')) + 1);
const from = js.indexOf('// ---- what a closed block shows of a change (');
const to = js.indexOf('// ---- what a closed block shows of a change: end ----');
assert.ok(order && from >= 0 && to > from, 'the mode marks the part that decides it');
type Counts = Record<string, number>;
const dlBlock = new Function(`${order}\n${js.slice(from, to)}\nreturn dlBlock;`)() as
  (inside: Counts | undefined, own: { mark: string } | undefined) => { mark: string; parts: [string, number][] } | null;

describe('a closed block in the delta mode', () => {
  test('a block nothing touched shows nothing', () => {
    assert.equal(dlBlock(undefined, undefined), null);
    assert.equal(dlBlock({}, undefined), null);
  });

  test('it counts each kind of change inside it, in the mode order, and wears the first', () => {
    assert.deepEqual(dlBlock({ removed: 2, added: 19, changed: 3 }, undefined),
      { mark: 'added', parts: [['added', 19], ['changed', 3], ['removed', 2]] });
  });

  test('a block marked itself wears its own mark, with the counts of what is inside', () => {
    assert.deepEqual(dlBlock({ added: 4 }, { mark: 'moved' }), { mark: 'moved', parts: [['added', 4]] });
    assert.deepEqual(dlBlock(undefined, { mark: 'renamed' }), { mark: 'renamed', parts: [] });
  });
});
