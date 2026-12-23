// The trunk the viewer's map joins a class to a base above it with (DS-1090): up from the class, across, up into the
// base, unless that runs through a box in between; then the line goes round the boxes as every other line does. These
// tests run the part of the viewer that decides it, taken from viewer/scene.html as it ships, over hand-placed boxes;
// driftspec checks it over its own design. Run by vitest from the viewer-js job and ctest (DS-1097): ROOT is the source
// tree.
// @verifies VER-01539-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const env = (name: string): string => {
  const value = process.env[name];
  assert.ok(value, `${name} is set`);
  return value;
};
const page = readFileSync(join(env('ROOT'), 'viewer', 'scene.html'), 'utf8');
const part = (name: string): string => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return page.slice(from, to);
};
type Box = { id: string; parent: string; kind: string; x: number; y: number; w: number; h: number };
type Point = [number, number];
const trunkPath = new Function(`${part('a trunk, decided')}\nreturn trunkPath;`)() as (a: Box, b: Box, boxes: Box[]) => Point[] | null;

const at = (id: string, x: number, y: number, w: number, h: number): Box => ({ id, parent: '', kind: 'unit', x, y, w, h });

describe('the trunk from a class to a base above it', () => {
  test('with nothing between them, the line is the trunk: up, across at most half the gap, up into the base', () => {
    const base = at('base', 0, 0, 100, 40), child = at('child', 200, 200, 100, 40);
    assert.deepEqual(trunkPath(child, base, []), [[250, 200], [250, 62], [50, 62], [50, 40]]);
  });

  test('a box in its way, on any of its three legs, leaves no trunk: the line is routed round the boxes', () => {
    const base = at('base', 0, 0, 100, 40), child = at('child', 200, 200, 100, 40);
    assert.equal(trunkPath(child, base, [at('below the child', 220, 100, 60, 40)]), null, 'on the leg up from the class');
    assert.equal(trunkPath(child, base, [at('in the corridor', 120, 50, 40, 30)]), null, 'on the leg across');
    assert.equal(trunkPath(child, base, [at('under the base', 20, 45, 60, 10)]), null, 'on the leg into the base');
  });

  test('a box beside the trunk, or one it only touches, leaves it a trunk', () => {
    const base = at('base', 0, 0, 100, 40), child = at('child', 200, 200, 100, 40);
    assert.ok(trunkPath(child, base, [at('beside', 300, 80, 60, 40)]));
    assert.ok(trunkPath(child, base, [at('touching', 250, 100, 60, 40)]), 'its border on the leg');
  });
});
