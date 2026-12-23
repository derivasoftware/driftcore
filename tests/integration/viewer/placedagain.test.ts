// The viewer placing its scene again (DS-1349): the part of viewer/scene.html that does it, taken as it ships, over the
// measured shop the core describes (tests/fixtures/viewer/placed.scene.json), with viewer/placer.wasm, the build the
// page carries. A change of a size rule (private members, isolating, a box's layout) asks the core's placer, follows
// the page's own placement, glides each box to the place it answers, hides what it does not show, sets the world and
// forgets the routes, so the worker is asked for them again. Run by vitest from the viewer-js job and ctest: ROOT is
// the source tree.
// @verifies VER-01734-2
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const page = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const part = (name: string): string => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return page.slice(from, to);
};
type Box = [number, number, number, number];
type Node = { id: string; kind: string; x: number; y: number; w: number; h: number; hidden?: boolean };
const core = new Function(`${part("the core's placer")}\nreturn {placerOf, sizeRules, LAYOUTS};`)() as {
  placerOf: (bytes: Uint8Array, scene: string) => Promise<{ place: (ask: unknown) => { world: Box; boxes: (Box | null)[] } }>;
  sizeRules: unknown; LAYOUTS: unknown;
};
const wasm = readFileSync(join(ROOT, 'viewer', 'placer.wasm'));
const fixtures = join(ROOT, 'tests', 'fixtures', 'viewer');
const scene = readFileSync(join(fixtures, 'placed.scene.json'), 'utf8');
const answers = JSON.parse(readFileSync(join(fixtures, 'placed.answers.json'), 'utf8')) as { ask: Record<string, unknown>; result: number[] }[];
const answer = (ask: Record<string, unknown>) => {
  const a = answers.find((x) => JSON.stringify(x.ask) === JSON.stringify(ask));
  assert.ok(a, `an answer to ${JSON.stringify(ask)}`);
  return a.result;
};

// a viewer of the measured shop, its boxes where the page wrote them, with the part and a clock the test moves
const viewer = async () => {
  const raw = JSON.parse(scene);
  const N: Record<string, Node> = {}, ORDER: string[] = [];
  raw.nodes.forEach((r: unknown[]) => {
    const [x, y, w, h] = r[7] as Box;
    N[r[0] as string] = { id: r[0] as string, kind: r[1] as string, x, y, w, h };
    ORDER.push(r[0] as string);
  });
  const placer = await core.placerOf(wasm, scene);
  let clock = 0, frames = 0;
  const env: Record<string, unknown> = {
    N, ORDER, ISO: new Set<string>(), showPriv: true, WORLD: { x: 0, y: 0, w: 0, h: 0 }, SEL: null,
    box: (a: Box) => ({ x: a[0], y: a[1], w: a[2], h: a[3] }), sizeRules: core.sizeRules, LAYOUTS: core.LAYOUTS,
    placerOn: () => true, placer: async () => placer, performance: { now: () => clock }, loop: () => { frames++; },
    lanim: null, ROUTES: new Map([['old', 1]]), RQ: new Map([['old', 1]]), computeClosed: () => {}, select: () => {},
    isRegion: (n: Node) => n.kind === 'module' || n.kind === 'package', console,
    LOOKS: null, LINKS: [], looksOf: () => null, readerLayer: () => '', agentRules: () => '',  // a scene without rules (DS-1336)
  };
  const names = Object.keys(env);
  const v = new Function(...names, `${part('placed again')}
    return {placeAgain, setLayout, nextLayout, layouts: () => LAYOUT, asked: () => PLACED_ASK, run: () => lanim && lanim(),
      gliding: () => !!lanim, routes: () => ROUTES, queue: () => RQ, iso: ISO, priv: (on) => { showPriv = on; }, world: WORLD};`)(
    ...names.map((n) => env[n])) as {
      placeAgain: (after?: () => void) => Promise<boolean>; setLayout: (id: string, v: string | null) => boolean;
      nextLayout: (id: string) => string; layouts: () => Map<string, string>; asked: () => string; run: () => boolean;
      gliding: () => boolean; routes: () => Map<string, unknown>; queue: () => Map<string, unknown>; iso: Set<string>;
      priv: (on: boolean) => void; world: { x: number; y: number; w: number; h: number } };
  const settle = () => { clock += 1000; v.run(); };
  const boxes = () => ORDER.map((id) => (N[id].hidden ? null : [N[id].x, N[id].y, N[id].w, N[id].h]));
  return { v, N, ORDER, settle, boxes, frames: () => frames, tick: (ms: number) => { clock += ms; return v.run(); } };
};
const expected = (r: number[]) => {
  const out: (number[] | null)[] = [];
  for (let o = 4; o < r.length; o += 5) out.push(r[o] ? [r[o + 1], r[o + 2], r[o + 3], r[o + 4]] : null);
  return { world: r.slice(0, 4), boxes: out };
};

describe('the viewer placing its scene again', () => {
  test('isolating asks the core for only those boxes, following the page, and they glide there; the rest hides', async () => {
    const t = await viewer();
    ['shop.cart::Money', 'shop.pay::Card'].forEach((id) => t.v.iso.add(id));
    let framed = false;
    assert.equal(await t.v.placeAgain(() => { framed = true; }), true);
    assert.deepEqual(JSON.parse(t.v.asked()), { rules: [], isolated: ['shop.cart::Money', 'shop.pay::Card'], follow: true });
    assert.equal(t.frames(), 1);
    assert.equal(t.tick(225), true, 'half way it is still gliding');
    assert.equal(framed, false);
    t.settle();
    const want = expected(answer({ isolated: ['shop.cart::Money', 'shop.pay::Card'] }));
    assert.deepEqual(t.boxes(), want.boxes);
    assert.deepEqual([t.v.world.x, t.v.world.y, t.v.world.w, t.v.world.h], want.world);
    assert.equal(framed, true, 'framed once the boxes landed');
  });

  test('once placed, the routes are forgotten, so the worker is asked for them again', async () => {
    const t = await viewer();
    t.v.priv(false);
    await t.v.placeAgain();
    assert.ok(t.v.routes().has('old'), 'kept while gliding');
    t.settle();
    assert.equal(t.v.routes().size, 0);
    assert.equal(t.v.queue().size, 0);
    assert.equal(t.v.gliding(), false);
    assert.deepEqual(t.boxes(), expected(answer({ rules: [['*', 'hide-private', 'yes']] })).boxes);
  });

  test("a box's layout is a size rule: folding a module places it as its head, and the layouts cycle back to none", async () => {
    const t = await viewer();
    assert.equal(t.v.setLayout('shop.cart', 'collapsed'), true);
    await new Promise((r) => setTimeout(r, 0));
    assert.deepEqual(JSON.parse(t.v.asked()).rules, [['id shop.cart', 'layout', 'collapsed']]);
    t.settle();
    assert.deepEqual(t.boxes(), expected(answer({ rules: [['id shop.cart', 'layout', 'collapsed']] })).boxes);
    assert.equal(t.N['shop.cart::Cart'].hidden, true);
    assert.deepEqual(['list', 'table', 'collapsed', 'rows'].map(() => t.v.nextLayout('shop.pay::Card')), ['list', 'table', 'collapsed', 'rows']);
    assert.equal(t.v.layouts().has('shop.pay::Card'), false, 'its own layout again: no rule');
    assert.equal(t.v.setLayout('nowhere', 'list'), false);
  });
});
