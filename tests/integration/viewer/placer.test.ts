// The core's placer in the viewer (DS-1349): viewer/placer.wasm, the build the page carries, run through the part of
// viewer/scene.html that loads it, taken as it ships, over the measured shop the core describes
// (tests/fixtures/viewer/placed.scene.json). Each ask's answer is held to the native placer's, number for number
// (tests/fixtures/viewer/placed.answers.json; both held equal to what the core writes by
// TestPagePlacer.TheViewerTestsPlacedSceneAndAnswersAreWhatTheCoreWrites). Run by vitest from the viewer-js job and
// ctest: ROOT is the source tree.
// @verifies VER-01733-3
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { gzipSync } from 'node:zlib';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const page = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const from = page.indexOf("// ---- the core's placer (");
const to = page.indexOf("// ---- the core's placer: end ----");
assert.ok(from >= 0 && to > from, "the viewer marks the part that loads the core's placer");
type Box = [number, number, number, number];
type Placed = { world: Box; boxes: (Box | null)[] };
type Placer = { nodes: number; place: (ask: unknown) => Placed };
const part = new Function(`${page.slice(from, to)}\nreturn {placerOf, sizeRules, LAYOUTS};`)() as {
  placerOf: (bytes: Uint8Array, scene: string) => Promise<Placer>;
  sizeRules: (showPriv: boolean, layouts: Map<string, string>) => [string, string, string][];
  LAYOUTS: Record<string, string[]>;
};
const wasm = readFileSync(join(ROOT, 'viewer', 'placer.wasm'));
const fixtures = join(ROOT, 'tests', 'fixtures', 'viewer');
const scene = readFileSync(join(fixtures, 'placed.scene.json'), 'utf8');
const answers = JSON.parse(readFileSync(join(fixtures, 'placed.answers.json'), 'utf8')) as { ask: unknown; result: number[] }[];
// what the page's placer answers of a place, its world and boxes; the looks it resolves beside them are looks.test's
const placed = (p: Placed): Placed => ({ world: p.world, boxes: p.boxes });
const native = (r: number[]): Placed => {
  const boxes: (Box | null)[] = [];
  for (let o = 4; o < r.length; o += 5) boxes.push(r[o] ? [r[o + 1], r[o + 2], r[o + 3], r[o + 4]] : null);
  return { world: [r[0], r[1], r[2], r[3]], boxes };
};

describe("the core's placer, as the page carries it", () => {
  test('places every ask as the native placer does, number for number', async () => {
    const p = await part.placerOf(wasm, scene);
    assert.equal(p.nodes, JSON.parse(scene).nodes.length);
    for (const a of answers) assert.deepEqual(placed(p.place(a.ask)), native(a.result), JSON.stringify(a.ask));
  });

  // @verifies VER-01734-2
  test('isolating leaves only the isolated boxes, together in a world smaller than the page', async () => {
    const p = await part.placerOf(wasm, scene);
    const ids: string[] = JSON.parse(scene).nodes.map((n: unknown[]) => n[0]);
    const all = p.place({}), cut = p.place({ isolated: ['shop.cart::Money', 'shop.pay::Card'] });
    const shown = ids.filter((_, i) => cut.boxes[i]);
    assert.deepEqual(shown, ['shop.cart::Money', 'shop.cart::Money#cents', 'shop.cart::Money#round', 'shop.pay::Card', 'shop.pay::Card#number', 'shop.pay::Card#pin']);
    assert.ok(cut.world[2] * cut.world[3] < all.world[2] * all.world[3] / 4);
    const [money, card] = [cut.boxes[ids.indexOf('shop.cart::Money')]!, cut.boxes[ids.indexOf('shop.pay::Card')]!];
    assert.deepEqual([money[0], money[1]], [cut.world[0], cut.world[1]]);  // the first at the top's corner
    assert.ok(card[1] <= money[1] + money[3] + 80, 'the second right beside or below it');
  });

  test('a broken scene is refused with its reason, and so is a broken ask, the next one placed', async () => {
    await assert.rejects(part.placerOf(wasm, '{"nodes": ['), /placer: the scene is not a JSON object/);
    await assert.rejects(part.placerOf(wasm, '{"fields":{},"nodes":[]}'), /placer: the scene carries no placement/);
    const p = await part.placerOf(wasm, scene);
    assert.throws(() => p.place({ rules: [['*', 'layout']] }), /placer: a rule is not \[selector, property, value\]/);
    assert.throws(() => p.place({ isolated: 'shop' }), /placer: the isolated are not a list/);
    assert.deepEqual(placed(p.place(answers[0].ask)), native(answers[0].result));
  });

  // @verifies VER-01734-2
  test('the size rules: private members hidden first, then each layout set, in the order set', () => {
    assert.deepEqual(part.sizeRules(true, new Map()), []);
    assert.deepEqual(part.sizeRules(false, new Map([['shop.cart', 'collapsed'], ['shop.pay::Card', 'table']])),
      [['*', 'hide-private', 'yes'], ['id shop.cart', 'layout', 'collapsed'], ['id shop.pay::Card', 'layout', 'table']]);
    assert.deepEqual(part.LAYOUTS, { region: ['grid', 'list', 'collapsed'], unit: ['rows', 'list', 'table', 'collapsed'] });
  });

  test('it stands alone and is small: no import but the memory growing, under 100 KB with gzip', () => {
    const m = new WebAssembly.Module(wasm);
    assert.deepEqual(WebAssembly.Module.imports(m).map((i) => `${i.module}.${i.name}`), ['env.emscripten_notify_memory_growth']);
    const exports = WebAssembly.Module.exports(m).map((e) => e.name);
    for (const e of ['placer_input', 'placer_load', 'placer_place', 'placer_result', 'placer_result_size', 'placer_error', 'placer_error_size'])
      assert.ok(exports.includes(e), e);
    assert.ok(gzipSync(wasm, { level: 9 }).length < 100 * 1024);
  });
});
