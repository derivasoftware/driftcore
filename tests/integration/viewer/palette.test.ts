// The command palette's match (DS-1162): the part of viewer/scene.html that decides what the palette offers for what is
// typed, taken as it ships. Run by vitest from the viewer-js job: ROOT is the source tree.
// @verifies VER-01700-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const html = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const from = html.indexOf("// ---- the palette's match (");
const to = html.indexOf("// ---- the palette's match: end ----");
assert.ok(from >= 0 && to > from, 'the viewer marks the part that matches');
type Item = { k: string; n: string; w?: string };
const palMatch = new Function(`${html.slice(from, to)}\nreturn palMatch;`)() as (items: Item[], q: string) => Item[];

const items: Item[] = [
  { k: 'level', r: 0, n: 'level · depth 1' },
  { k: 'order', r: 0, n: 'back' },
  { k: 'module', r: 1, n: 'desk', w: 'shop › sales' },
  { k: 'class', r: 2, n: 'Desk', w: 'sales › desk' },
  { k: 'member', r: 5, n: 'Desk.sell()', w: 'sales › desk' },
  { k: 'req', r: 4, n: 'REQ-00001-1 The desk shall refuse an item the warehouse does not hold' },
  { k: 'tour', r: 3, n: 'Counter.take' },
  { k: 'diagram', r: 3, n: 'how-a-desk-sells' },
];
const names = (q: string) => palMatch(items, q).map((x) => x.n);

describe('the command palette', () => {
  test('with nothing typed it offers the orders alone', () => {
    assert.deepEqual(names(''), ['level · depth 1', 'back']);
    assert.deepEqual(names('   '), ['level · depth 1', 'back']);
  });

  test('every word typed is found in the name, where it sits or its kind', () => {
    assert.deepEqual(names('desk sell'), ['Desk.sell()', 'how-a-desk-sells']);
    assert.deepEqual(names('sales member'), ['Desk.sell()']);
    assert.deepEqual(names('nothing like this'), []);
  });

  test('a name starting with the first word comes first, then one where a word of it does, then the rest; a box before what it holds', () => {
    assert.deepEqual(names('desk'), [
      'desk', 'Desk', 'Desk.sell()', 'how-a-desk-sells',
      'REQ-00001-1 The desk shall refuse an item the warehouse does not hold',
    ]);
  });

  test('case does not matter', () => {
    assert.deepEqual(names('COUNTER'), ['Counter.take']);
  });
});
