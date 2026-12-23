// A drawing at rest, the same on every page (DS-1097): the part of viewer/drawings.js that decides how a drawing rests,
// taken as it ships, over the classes a drawing's edges and boxes carry. driftspec checks it over the drawings ds
// writes. Run by vitest from the viewer-js job and ctest: ROOT is the source tree.
// @verifies VER-01537-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const js = readFileSync(join(ROOT, 'viewer', 'drawings.js'), 'utf8');
const from = js.indexOf('// ---- a drawing at rest, decided (');
const to = js.indexOf('// ---- a drawing at rest, decided: end ----');
assert.ok(from >= 0 && to > from, 'the script marks the part that decides a drawing at rest');
type Rest = { rk: string; quiet: boolean };
const decided = new Function(`${js.slice(from, to)}\nreturn { relationAtRest, colourOfCard, tipSize };`)() as {
  relationAtRest: (edgeClasses: string[], fromClass: string | null, toClass: string | null) => Rest;
  colourOfCard: (cardClass: string | null) => string | null;
  tipSize: (written: string | null) => number;
};
const cls = 'pr-box pr-classifier-class';

describe('a drawing at rest, the same on every page', () => {
  test('each relation says its kind, and one that touches a class waits to be asked unless it inherits', () => {
    const rest = (kind: string) => decided.relationAtRest(['pr-edge', `pr-edge-${kind}`], cls, cls);
    assert.deepEqual(rest('inheritance'), { rk: 'inherits', quiet: false });
    assert.deepEqual(rest('realization'), { rk: 'inherits', quiet: false });
    assert.deepEqual(rest('composition'), { rk: 'has', quiet: true });
    assert.deepEqual(rest('aggregation'), { rk: 'refers', quiet: true });
    assert.deepEqual(rest('dependency'), { rk: 'uses', quiet: true });
    // between two interfaces, or ends the drawing does not hold, a relation stays; an edge of no kind is a use
    assert.deepEqual(decided.relationAtRest(['pr-edge', 'pr-edge-dependency'], 'pr-box pr-classifier-interface', null), { rk: 'uses', quiet: false });
    assert.deepEqual(decided.relationAtRest([], null, null), { rk: 'uses', quiet: false });
  });

  test('a tip wears the colour of the kind of card it touches and is drawn at three quarters of its size', () => {
    assert.equal(decided.colourOfCard(cls), '--hue-1');
    assert.equal(decided.colourOfCard('pr-box pr-classifier-enum pr-stereotype-enum'), '--hue-4');
    assert.equal(decided.colourOfCard('pr-box pr-classifier-package'), undefined);  // a package keeps the tip as drawn
    assert.equal(decided.colourOfCard(null), null);
    assert.equal(decided.tipSize('16'), 12);
    assert.equal(decided.tipSize(null), 9);  // a tip with no width written is a 12 drawn at 9
  });
});
