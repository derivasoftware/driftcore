// A walkthrough step's frame (DS-1162): the part of viewer/scene.html that decides where the drawing sits for a step of
// a walkthrough played in the diagram view, taken as it ships. Run by vitest from the viewer-js job: ROOT is the source
// tree.
// @verifies VER-01701-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const html = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const from = html.indexOf("// ---- a walkthrough step's frame (");
const to = html.indexOf("// ---- a walkthrough step's frame: end ----");
assert.ok(from >= 0 && to > from, 'the viewer marks the part that frames a step');
type R = { x: number; y: number; w: number; h: number };
type V = { W: number; H: number; dw: number; dh: number; seq?: boolean };
const wkFit = new Function(`${html.slice(from, to)}\nreturn wkFit;`)() as (f: R[], h: R[], v: V) => { s: number; x: number; y: number } | null;

const view: V = { W: 1200, H: 500, dw: 1200, dh: 2600 };
const centre = (r: R, v: { s: number; x: number; y: number }) => [v.x + (r.x + r.w / 2) * v.s, v.y + (r.y + r.h / 2) * v.s];

describe('a walkthrough step framed in the diagram view', () => {
  test('a step that points at nothing in the drawing leaves the whole drawing fitted', () => {
    assert.equal(wkFit([], [], view), null);
  });

  test('the focus is framed in the middle of the view, no closer than 1.5', () => {
    const f = { x: 900, y: 60, w: 180, h: 100 };
    const v = wkFit([f], [], view)!;
    assert.equal(v.s, 1.5);
    assert.deepEqual(centre(f, v).map(Math.round), [600, 250]);
  });

  test('what is highlighted joins the frame while the focus keeps more than half its size', () => {
    const f = { x: 400, y: 100, w: 160, h: 80 }, near = { x: 600, y: 120, w: 160, h: 80 };
    const v = wkFit([f], [near], view)!;
    assert.ok(v.x + near.x * v.s >= 0 && v.x + (near.x + near.w) * v.s <= view.W, 'the highlight is in view');
  });

  test('a highlight far from the focus is left out of the frame, which stays on the focus', () => {
    const f = { x: 900, y: 60, w: 180, h: 100 }, far = { x: 100, y: 2400, w: 180, h: 100 };
    const v = wkFit([f], [far], view)!;
    assert.equal(v.s, 1.5);
    assert.deepEqual(centre(f, v).map(Math.round), [600, 250]);
  });

  test('never smaller than the whole drawing fitted', () => {
    const v = wkFit([{ x: 0, y: 0, w: 5000, h: 9000 }], [], view)!;
    assert.ok(Math.abs(v.s - (500 / 2600) * 0.94) < 1e-9);
  });

  test("a sequence's heads sit at the top of the view, its calls under them", () => {
    const head = { x: 300, y: 20, w: 120, h: 38 };
    const v = wkFit([head], [], { ...view, seq: true })!;
    assert.equal(Math.round(v.y + head.y * v.s), 24);
  });
});
