// The high level's perspectives (DS-952): the parts of viewer/scene.html that pick the perspective, lay several
// workspaces apart or by their source, order a card's doors and route a wire, taken as they ship. Run by vitest from
// the viewer-js job: ROOT is the source tree.
// @verifies VER-01721-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const html = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const part = (name: string, names: string[]) => {
  const from = html.indexOf(`// ---- ${name} (`);
  const to = html.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks ${name}`);
  return new Function(`${html.slice(from, to)}\nreturn {${names.join(',')}};`)();
};

type Box = [number, number, number, number];
type Node = { id: string; parent: string; label: string; kind: string; stereotype?: string; language?: string; full: Box; lean: Box };
type Link = { from: string; to: string; kind: string; count: number };
type Scene = { nodes: Node[]; links: Link[]; diagrams: { nodes: string[] }[]; world: Box; lean_world: Box; specs?: string[] };
type Area = { spec: string; id: string; group: string; kids: string[] };
const { hldOf, apartRoots, bySource } = part("the high level's perspectives", ['hldOf', 'apartRoots', 'bySource']) as {
  hldOf: (stored: string | null, specs: number) => string;
  apartRoots: (scene: Scene) => void;
  bySource: (scene: Scene) => Area[];
};
type Pt = [number, number];
type Rect = { x: number; y: number; w: number; h: number };
const { askedFirst, crossings, wirePath } = part('doors and wires', ['askedFirst', 'crossings', 'wirePath']) as {
  askedFirst: (prov: string[], asked: Set<string>) => string[];
  crossings: (q: Pt[], obst: Rect[]) => number;
  wirePath: (S: Pt, E: Pt, lx: number, step: number, wi: number, obst: Rect[]) => Pt[];
};

const box = (id: string, parent: string, label: string, b: Box, language?: string): Node => ({
  id, parent, label, kind: 'package', full: [...b] as Box, lean: [...b] as Box, ...(language ? { language } : {}),
});
// driftspec and driftcore read together: both write in drift, driftspec also has a grammar
const twoWorkspaces = (languages: boolean): Scene => ({
  nodes: [
    box('ds', '', 'driftspec', [0, 0, 1000, 600]),
    box('dc', '', 'driftcore', [0, 700, 1000, 600]),
    box('ds@drift', 'ds', 'drift', [20, 20, 400, 300], languages ? 'cpp' : undefined),
    box('ds@grammar', 'ds', 'grammar', [500, 20, 40, 30], languages ? 'javascript' : undefined),
    box('dc@drift', 'dc', 'drift', [20, 720, 500, 300], languages ? 'cpp' : undefined),
    box('ds@drift::ds', 'ds@drift', 'ds', [40, 60, 300, 200]),
    box('dc@drift::core', 'dc@drift', 'core', [40, 760, 400, 200]),
  ],
  links: [
    { from: 'ds@drift::ds', to: 'dc@drift::core', kind: 'uses', count: 3 },
    { from: 'ds@drift', to: 'dc@drift', kind: 'uses', count: 1 },
    { from: 'ds@grammar', to: 'ds@drift', kind: 'uses', count: 1 },
    { from: 'ds', to: 'dc', kind: 'uses', count: 1 },
  ],
  diagrams: [{ nodes: ['ds@drift', 'ds@grammar'] }],
  world: [0, 0, 1000, 1300],
  lean_world: [0, 0, 1000, 1300],
  specs: ['ds', 'dc'],
});
const byId = (s: Scene) => Object.fromEntries(s.nodes.map((n) => [n.id, n]));

describe("the high level's perspectives", () => {
  // @verifies VER-01720-1
  test('source is shown until the reader picks another, and the pick is kept', () => {
    assert.equal(hldOf(null, 2), 'source');
    assert.equal(hldOf('workspaces', 2), 'workspaces');
    assert.equal(hldOf('source', 3), 'source');
    assert.equal(hldOf('deploy', 2), 'source');   // offered, not taken
    assert.equal(hldOf('anything', 2), 'source');
  });

  // @verifies VER-01720-1
  test('a single workspace is shown as it is laid out', () => {
    assert.equal(hldOf('source', 1), 'workspaces');
    assert.equal(hldOf(null, 0), 'workspaces');
  });

  // @verifies VER-01720-1
  test('one workspace with two boxes at the top is one workspace: nothing spreads or merges', () => {
    // the shape two workspaces read together have, but the scene names no workspaces (REQ-01724-1)
    const one = twoWorkspaces(false);
    delete one.specs;
    const before = JSON.stringify(one);
    apartRoots(one);
    assert.equal(JSON.stringify(one), before);
    assert.deepEqual(bySource(one), []);
    assert.equal(JSON.stringify(one), before);
  });

  // @verifies VER-01720-1
  test('in workspaces each root lies apart by 8% of the longer side, at least 240', () => {
    const s = twoWorkspaces(false);
    apartRoots(s);
    const n = byId(s);
    // laid one under the other (the map is taller than wide): the second root and all it holds move down by 240
    assert.deepEqual(n['ds'].full, [0, 0, 1000, 600]);
    assert.deepEqual(n['dc'].full, [0, 940, 1000, 600]);
    assert.deepEqual(n['dc@drift::core'].full, [40, 1000, 400, 200]);
    assert.deepEqual(s.world, [0, 0, 1000, 1540]);
    const big = twoWorkspaces(false);
    big.world = [0, 0, 5000, 4000];
    big.lean_world = [0, 0, 5000, 4000];
    apartRoots(big);
    assert.equal(byId(big)['dc'].full[0], 400);   // wider than tall: side by side, 8% of 5000
  });
});

describe('the source perspective', () => {
  test('a namespace two workspaces share is one box holding the part of each, named after its workspace', () => {
    const s = twoWorkspaces(false);
    const areas = bySource(s);
    const n = byId(s);
    const drift = n['code:drift'];
    assert.ok(drift, 'drift is one box');
    assert.equal(drift.stereotype, 'namespace');
    assert.equal(n['ds@drift::ds'].parent, 'code:drift');
    assert.equal(n['dc@drift::core'].parent, 'code:drift');
    assert.equal(n['ds@drift'], undefined);
    assert.equal(n['dc@drift'], undefined);
    assert.deepEqual(areas.map((a) => [a.spec, a.group, a.kids]).sort(), [
      ['driftcore', 'code:drift', ['dc@drift::core']],
      ['driftspec', 'code:drift', ['ds@drift::ds']],
    ]);
  });

  test('a namespace of one workspace stays a box of its own and the roots give way', () => {
    const s = twoWorkspaces(false);
    bySource(s);
    const n = byId(s);
    assert.ok(n['ds@grammar']);
    assert.equal(n['ds@grammar'].parent, '');
    assert.equal(n['ds'], undefined);
    assert.equal(n['dc'], undefined);
  });

  test('a relation to a box merged into another touches the box that holds it', () => {
    const s = twoWorkspaces(false);
    bySource(s);
    assert.deepEqual(s.links.map((l) => [l.from, l.to]), [
      ['ds@drift::ds', 'dc@drift::core'],   // inside the merged box: as it was
      ['ds@grammar', 'code:drift'],         // to a part merged: to the box that holds it
    ]);                                     // drift to drift is now a box to itself, and the roots' own are gone
    assert.deepEqual(s.diagrams[0].nodes, ['code:drift', 'ds@grammar']);
  });

  test('with languages given, a box per language holds its namespaces above them', () => {
    const s = twoWorkspaces(true);
    bySource(s);
    const n = byId(s);
    assert.equal(n['lang:cpp'].stereotype, 'language');
    assert.equal(n['lang:cpp'].label, 'C++');
    assert.equal(n['lang:javascript'].label, 'JavaScript');
    assert.equal(n['code:drift'].parent, 'lang:cpp');
    assert.equal(n['ds@grammar'].parent, 'lang:javascript');
    const inside = (a: Box, b: Box) => a[0] >= b[0] && a[1] >= b[1] && a[0] + a[2] <= b[0] + b[2] && a[1] + a[3] <= b[1] + b[3];
    assert.ok(inside(n['code:drift'].full, n['lang:cpp'].full));
    assert.ok(inside(n['ds@grammar'].full, n['lang:javascript'].full));
  });

  test('with no language given, the namespaces are the top', () => {
    const s = twoWorkspaces(false);
    bySource(s);
    assert.deepEqual(s.nodes.filter((x) => x.stereotype === 'language'), []);
    assert.deepEqual(s.nodes.filter((x) => !x.parent).map((x) => x.id).sort(), ['code:drift', 'ds@grammar']);
  });

  test('a box too small to say anything grows with its inside, one with nothing inside gets the shape of a card', () => {
    const s = twoWorkspaces(false);
    s.nodes.push(box('dc@tools', 'dc', 'tools', [600, 720, 100, 60]), box('dc@tools::run', 'dc@tools', 'run', [610, 730, 40, 20]));
    bySource(s);
    const n = byId(s);
    // the biggest of the namespaces of one workspace is tools at 100 × 60: grammar, with nothing inside, takes half of it
    assert.ok(n['ds@grammar'].full[2] >= 50 && n['ds@grammar'].full[3] >= 30);
    const s2 = twoWorkspaces(false);
    s2.nodes.push(box('dc@big', 'dc', 'big', [600, 720, 1000, 600]), box('dc@big::x', 'dc@big', 'x', [610, 730, 100, 100]),
      box('dc@tools', 'dc', 'tools', [600, 720, 100, 60]), box('dc@tools::run', 'dc@tools', 'run', [610, 730, 40, 20]));
    bySource(s2);
    const m = byId(s2);
    // tools grows towards 70% of big, and what it holds grows with it
    assert.ok(Math.abs(m['dc@tools'].full[2] / 1000 - 0.7) < 1e-9 || Math.abs(m['dc@tools'].full[3] / 600 - 0.7) < 1e-9);
    assert.ok(m['dc@tools::run'].full[2] > 40);
    assert.equal(m['dc@tools::run'].full[2] / m['dc@tools'].full[2], 40 / 100);
  });
});

describe('doors and wires', () => {
  // @verifies VER-01722-1
  test('the doors asked for from outside come first, each group in the written order', () => {
    assert.deepEqual(askedFirst(['a', 'b', 'c', 'd'], new Set(['d', 'b'])), ['b', 'd', 'a', 'c']);
    assert.deepEqual(askedFirst(['a', 'b'], new Set()), ['a', 'b']);
  });

  // @verifies VER-01723-1
  test('a wire with a free way runs straight', () => {
    const path = wirePath([0, 100], [400, 300], 500, 20, 1, []);
    assert.deepEqual(path, [[0, 100], [500, 100], [500, 300], [400, 300]]);
    assert.equal(crossings(path, []), 0);
  });

  // a card in the way of the last leg: the wire reaches the card at 380 from the right, out at 600
  const inTheWay: Rect = { x: 450, y: 250, w: 60, h: 100 };
  // @verifies VER-01723-1
  test('a wire goes over or under the card in its way, its last leg before the card it reaches', () => {
    const path = wirePath([0, 100], [380, 300], 600, 20, 1, [inTheWay]);
    assert.equal(crossings(path, [inTheWay]), 0);
    const last = path[path.length - 2];
    assert.ok(last[0] >= 380 && last[0] < 450, `the last leg at ${last[0]} runs in the gap before the card`);
  });

  // @verifies VER-01723-1
  test('of the ways it tries, a wire takes the one crossing fewest cards, the shortest among equals', () => {
    assert.equal(crossings([[0, 100], [600, 100], [600, 300], [380, 300]], [inTheWay]), 1);   // straight: through it
    const path = wirePath([0, 100], [380, 300], 600, 20, 1, [inTheWay]);
    // over the top (y 220) and under the bottom (y 380) both cross none; over is shorter
    assert.deepEqual(path.map(([x, y]) => [Math.round(x), Math.round(y)]), [[0, 100], [600, 100], [600, 220], [414, 220], [414, 300], [380, 300]]);
  });
});
