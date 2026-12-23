// What the viewer looks up each frame it draws, found once (DS-1281): a node's box, its closed block for as long as the
// closed blocks stay the same, and a label too long for its room cut by halving rather than a character at a time.
// These tests run those parts of the viewer, taken from viewer/scene.html as it ships, and hold each to the answer
// the walk it replaced gives. Run by vitest from the viewer-js job and ctest: ROOT is the source tree.
// @verifies VER-01618-1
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
type Node = { id: string; parent: string; kind: string };

// a tree: a package holding a module holding a class with two rows, an interface, and a class at the top
const nodes: Node[] = [
  { id: 'p', parent: '', kind: 'package' }, { id: 'm', parent: 'p', kind: 'module' }, { id: 'c', parent: 'm', kind: 'unit' },
  { id: 'c.r1', parent: 'c', kind: 'row' }, { id: 'c.r2', parent: 'c', kind: 'row' }, { id: 'i', parent: 'p', kind: 'iface' },
  { id: 'top', parent: '', kind: 'unit' }, { id: 'top.r', parent: 'top', kind: 'row' },
];
const N: Record<string, Node> = Object.fromEntries(nodes.map((n) => [n.id, n]));
const walkBox = (id: string): string | null => { let n = N[id]; while (n && !['module', 'iface', 'package'].includes(n.kind)) n = N[n.parent]; return n ? n.id : null; };
const walkClosed = (closed: Set<string>, id: string): string | null => { let n = N[id]; while (n) { if (closed.has(n.id)) return n.id; n = N[n.parent]; } return null; };

describe("a node's box and closed block, found once", () => {
  test("a node's box is the one the walk up the tree finds, asked once or many times", () => {
    const boxOf = new Function('N', `${part("a node's box")}\nreturn boxOf;`)(N) as (id: string) => string | null;
    for (let round = 0; round < 3; round++) for (const id of [...Object.keys(N), 'missing']) assert.equal(boxOf(id), walkBox(id), `${id}, round ${round}`);
  });

  test('a closed block follows the closed blocks: a new set of them answers anew', () => {
    const { closedOf, close } = new Function('N', `let CLOSED=new Set();\n${part("a node's closed block")}\nreturn {closedOf, close:s=>{CLOSED=s;}};`)(N) as
      { closedOf: (id: string) => string | null; close: (s: Set<string>) => void };
    for (const closed of [new Set<string>(), new Set(['m']), new Set(['p']), new Set(['c', 'i']), new Set<string>()]) {
      close(closed);
      for (let round = 0; round < 2; round++) for (const id of [...Object.keys(N), 'missing']) assert.equal(closedOf(id), walkClosed(closed, id), `${id} with ${[...closed]}`);
    }
  });
});

describe('a label too long for its room', () => {
  // the trim it replaced: a character at a time until the label with '…' fits, one character at least
  const trimmed = (measure: (t: string) => number, t: string, room: number): string => {
    while (t.length > 1 && measure(t + '…') > room) t = t.slice(0, -1);
    return t + '…';
  };
  const fittedWith = (measure: (t: string) => number) => {
    let calls = 0;
    const ctx = { measureText: (t: string) => { calls++; return { width: measure(t) }; } };
    const fitted = new Function('ctx', `${part('a label, fitted')}\nreturn fitted;`)(ctx) as (t: string, room: number) => string;
    return { fitted, calls: () => calls };
  };
  const mono = (t: string) => 7.2 * [...t].length;
  const narrow = 'iljt.:,'; const wide = 'MWmw@';
  const proportional = (t: string) => [...t].reduce((w, c) => w + (narrow.includes(c) ? 3.1 : wide.includes(c) ? 11.4 : c === '…' ? 9 : 6.6), 0);
  const labels = ['x', 'ab', 'drift::core::workspace::Root', 'IncrementalRepository', 'iiiiMMMMllllWWWW', 'route(A, B): Point[] | null', 'π·ñandú'];

  const sameCut = (measure: (t: string) => number) => {
    const { fitted } = fittedWith(measure);
    for (const label of labels) for (let room = -5; room <= measure(label) + 20; room += 0.5)
      if (measure(label) > room) assert.equal(fitted(label, room), trimmed(measure, label, room), `${label} in ${room}`);
  };
  test('cuts at the same place the trim a character at a time does, at every room, in a monospace font', () => sameCut(mono));
  test('cuts at the same place the trim a character at a time does, at every room, in a proportional font', () => sameCut(proportional));

  test('measures a long label a handful of times, not once per character', () => {
    const { fitted, calls } = fittedWith(mono);
    const label = 'a'.repeat(200);
    assert.equal(fitted(label, 7.2 * 20), trimmed(mono, label, 7.2 * 20));
    assert.ok(calls() <= 9, `${calls()} measures`);
  });
});
