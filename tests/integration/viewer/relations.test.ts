// The relations the viewer's map draws at rest (DS-504): inheritance alone unless the reader turns a kind on, from a
// list of every kind, the choice kept. These tests run the part of the viewer that decides it, taken from
// viewer/scene.html as it ships. Run by vitest from the viewer-js job and ctest (DS-1097): ROOT is the source tree.
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const page = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const from = page.indexOf('// ---- relations at rest, decided (');
const to = page.indexOf('// ---- relations at rest, decided: end ----');
assert.ok(from >= 0 && to > from, 'the viewer marks the part that decides the relations at rest');
const decided = new Function(`${page.slice(from, to)}\nreturn { REL_KINDS, relationsOn, restKindOf, linkWanted };`)() as {
  REL_KINDS: string[];
  relationsOn: (saved: string | null, atRest: (kind: string) => boolean) => Record<string, boolean>;
  restKindOf: (kind: string, perspective: string, inOneBox: boolean) => string;
  linkWanted: (touched: boolean, lit: boolean, ownOn: boolean, restOn: boolean) => boolean;
};
// the kinds the core's layer draws at rest by default (draw arrow), as the page reads them from the scene's looks
const coreAtRest = (kind: string) => new RegExp(`^link ${kind}: .*draw arrow`, 'm').test(readFileSync(join(ROOT!, 'viewer', 'core.style'), 'utf8'));
const on = (saved: string | null): string[] => Object.entries(decided.relationsOn(saved, coreAtRest)).filter(([, v]) => v).map(([k]) => k);

describe('the relations the map draws at rest', () => {
  // @verifies VER-01535-1
  test('inheritance alone until the reader turns a kind on', () => {
    assert.deepEqual(on(null), ['inherits', 'realises']);
    assert.deepEqual(on('not json'), ['inherits', 'realises'], 'a choice that cannot be read is no choice');
    assert.deepEqual(on('{"calls":true}'), ['inherits', 'realises'], 'nor one that is not a list of kinds');
  });

  // @verifies VER-01535-1
  test('a choice is kept as the list of the kinds on, inheritance included', () => {
    assert.deepEqual(on('["calls","depends"]'), ['depends', 'calls']);
    assert.deepEqual(on('[]'), [], 'inheritance turned off stays off');
    assert.deepEqual(on('["inherits","nonsense"]'), ['inherits'], 'a name that is no kind is left out');
  });

  // @verifies VER-01535-1
  test('every relation the map can draw is in the list, each drawn in a style of its own', () => {
    assert.deepEqual(decided.REL_KINDS, ['inherits', 'realises', 'depends', 'owns', 'shares', 'refs', 'uses', 'calls', 'consumes', 'breaks']);
    // each kind's stroke is a rule of the core's layer, which every scene carries (DS-1337)
    const core = readFileSync(join(ROOT!, 'viewer', 'core.style'), 'utf8');
    const strokes = decided.REL_KINDS.map((k) => new RegExp(`^link ${k}: (.*)$`, 'm').exec(core)?.[1]);
    decided.REL_KINDS.forEach((k, i) => assert.ok(strokes[i], `${k} has its stroke`));
  });

  // @verifies VER-01535-1
  test('across two boxes in structure a relation is drawn as their dependency, unless it inherits; elsewhere as itself', () => {
    assert.equal(decided.restKindOf('calls', 'boxes', false), 'depends');
    assert.equal(decided.restKindOf('owns', 'boxes', false), 'depends');
    assert.equal(decided.restKindOf('inherits', 'boxes', false), 'inherits');
    assert.equal(decided.restKindOf('realises', 'boxes', false), 'realises');
    assert.equal(decided.restKindOf('owns', 'boxes', true), 'owns');
    assert.equal(decided.restKindOf('calls', 'calls', false), 'calls');
    assert.equal(decided.restKindOf('breaks', 'rules', false), 'breaks');
  });
});

describe('the relations a selection lights (DS-1162)', () => {
  test('a kind the reader turned off stays off on what the selection touches', () => {
    assert.equal(decided.linkWanted(true, true, false, true), false, 'uses off: a selected module shows no uses arrows');
    assert.equal(decided.linkWanted(true, true, true, false), true, 'uses on: they light though uses is off at rest elsewhere');
    assert.equal(decided.linkWanted(true, false, true, true), false, 'what the perspective does not draw stays undrawn');
  });

  test('what the selection does not touch follows the kinds at rest', () => {
    assert.equal(decided.linkWanted(false, true, true, false), false);
    assert.equal(decided.linkWanted(false, false, false, true), true);
  });
});
