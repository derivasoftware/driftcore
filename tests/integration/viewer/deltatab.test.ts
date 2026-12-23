// The Delta tab's line, decided (DS-1153): the part of viewer/deltatab.js that decides what the tab draws from the
// line's index and a step's record, taken as it ships. Run by vitest from the viewer-js job and ctest: ROOT is the
// source tree.
// @verifies VER-01612-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const js = readFileSync(join(ROOT, 'viewer', 'deltatab.js'), 'utf8');
const from = js.indexOf('// ---- the line, decided (');
const to = js.indexOf('// ---- the line, decided: end ----');
assert.ok(from >= 0 && to > from, 'the script marks the part that decides the line');
type Entry = { revision: string; mr: number; step: number; counts: Record<string, number>; read?: string };
type Bar = { x: number; gap: boolean; flat: boolean; rects: { kind: string; y: number; h: number }[] };
type Item = { key: string; was?: string[]; fields?: Record<string, unknown> };
const decided = new Function(`${js.slice(from, to)}\nreturn { dtTotal, dtNamed, dtRead, dtBars, dtValues };`)() as {
  dtTotal: (c: Record<string, number>) => number;
  dtNamed: (e: Entry) => string;
  dtRead: (e: Entry) => string;
  dtBars: (entries: Entry[], W: number, H: number) => { bw: number; bars: Bar[] };
  dtValues: (items: Item[], side: string) => Record<string, string[]>;
};
const entry = (step: number, counts: Record<string, number>, mr = 0): Entry => ({ revision: 'abcdef0123456789', mr, step, counts });

describe("the Delta tab's line, decided", () => {
  test('a version is named by its merge request when it names one, and by its revision', () => {
    assert.equal(decided.dtNamed(entry(0, {}, 42)), '!42 abcdef012');
    assert.equal(decided.dtNamed(entry(0, {})), 'abcdef012');
  });

  test('a version read without a retired construct says so; one read as written or that does not read, nothing', () => {
    assert.equal(decided.dtRead({ ...entry(3, {}), read: 'without extern (DS-18)' }), 'read without extern (DS-18)');
    assert.equal(decided.dtRead(entry(3, {})), '');
    assert.equal(decided.dtRead({ ...entry(-1, {}), read: 'without extern (DS-18)' }), '');
  });

  test('each version is a bar stacked by kind in the kinds order, a version that does not read a gap, one that changed nothing flat', () => {
    const { bw, bars } = decided.dtBars([entry(0, { removed: 1, added: 3 }), entry(-1, {}), entry(1, {})], 200, 132);
    assert.equal(bw, 28);  // as wide as fits, at most 28
    assert.equal(bars.length, 3);
    assert.deepEqual(bars[0].rects.map(r => r.kind), ['added', 'removed']);  // from the bottom, in the kinds' order
    assert.ok(bars[0].rects[0].y > bars[0].rects[1].y, 'the first kind sits lowest');
    assert.ok(Math.abs(bars[0].rects[0].h - 3 * bars[0].rects[1].h) < 1e-9, 'each kind as tall as its share');
    assert.equal(bars[1].gap, true);
    assert.equal(bars[1].rects.length, 0);
    assert.equal(bars[2].flat, true);
    assert.equal(bars[2].x - bars[1].x, bw);
  });

  test('the version that changed most is the tallest, by the log of its count', () => {
    const { bars } = decided.dtBars([entry(0, { changed: 1 }), entry(1, { changed: 100 })], 200, 132);
    const height = (b: Bar) => b.rects.reduce((n, r) => n + r.h, 0);
    assert.ok(Math.abs(height(bars[1]) - (132 - 22)) < 1e-9);
    assert.ok(height(bars[0]) < height(bars[1]) / 4);
  });

  test("an enum's values are lit by their text: after, the ones it gained; before, the ones it lost, under its key then", () => {
    const items: Item[] = [
      { key: 's@m::Colour', was: ['s@m::Hue'], fields: { values: { minus: ['Red'], of: 3, plus: ['White'] } } },
      { key: 's@m::Till', fields: { doc: ['old', 'new'] } },  // a field that does not list lights nothing
    ];
    assert.deepEqual(decided.dtValues(items, 'after'), { 's@m::Colour': ['White'] });
    assert.deepEqual(decided.dtValues(items, 'before'), { 's@m::Hue': ['Red'] });
  });
});
