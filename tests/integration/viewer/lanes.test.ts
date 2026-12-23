// The lanes of a shared corridor (DS-1112): lines that run along the same line are drawn side by side, 2 to 7 px apart,
// and the outermost lane never leaves the margin route() keeps clear of every box. Before, a 2 px floor pushed the
// outer lanes of a busy corridor into the box beside it when zoomed out (6 lanes at a scale of 0.311: 5 px out against
// a margin of 3.1 px). These tests run laneGap(), taken from viewer/scene.html as it ships, with routeMargin as the
// viewer sets it. Run by vitest from the viewer-js job (DS-1097): ROOT is the source tree.
// @verifies VER-01619-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const root = process.env.ROOT;
assert.ok(root, 'ROOT is set');
const page = readFileSync(join(root, 'viewer', 'scene.html'), 'utf8');
const part = (name: string): string => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return page.slice(from, to);
};
const margin = Number(/const routeMargin=(\d+(?:\.\d+)?);/.exec(page)?.[1]);
type Lane = { i: number; n: number; v: boolean } | null;
const laneGap = new Function('routeMargin', `${part('lane gap')}\nreturn laneGap;`)(margin) as (l: Lane, s: number) => number;
// the lanes of a corridor of n, centred on it as spreadLanes numbers them
const lanes = (n: number): Lane[] => Array.from({ length: n }, (_, k) => ({ i: k - (n - 1) / 2, n, v: false }));
const outermost = (n: number, s: number) => Math.max(...lanes(n).map((l) => Math.abs(laneGap(l, s))));

describe('the lanes of a shared corridor', () => {
  test('the outermost lane stays inside the margin route() keeps from every box, however far out the map is zoomed', () => {
    assert.equal(margin, 10);
    for (const s of [0.05, 0.175, 0.233, 0.311, 0.414, 0.6])
      for (const n of [2, 3, 4, 6, 8, 12]) assert.ok(outermost(n, s) <= margin * s - 0.5 + 1e-9 || outermost(n, s) === 0, `${n} lanes at ${s}`);
    assert.ok(outermost(6, 0.311) < 5, 'the case that crossed: 6 lanes at 0.311 no longer reach 5 px');
  });

  test('where they fit, lanes are drawn as before: at least 2 px apart, at most 7', () => {
    const before = (l: Lane, s: number) => (l ? l.i * Math.max(2, Math.min(7, (margin * s * 1.7) / Math.max(1, l.n))) : 0);
    for (const [n, s] of [[2, 1], [3, 1], [6, 1], [4, 0.414], [3, 0.311], [2, 0.6], [12, 2]] as const)
      for (const l of lanes(n)) assert.equal(laneGap(l, s), before(l, s), `${n} lanes at ${s}`);
  });

  test('a lane alone, or a segment in no corridor, is drawn on its line', () => {
    assert.equal(laneGap({ i: 0, n: 1, v: true }, 0.3), 0);
    assert.equal(laneGap(null, 1), 0);
  });

  test('zoomed out past the margin, every lane of the corridor is drawn on the line itself, never on the far side', () => {
    for (const l of lanes(6)) assert.equal(Math.abs(laneGap(l, 0.04)), 0);
  });
});
