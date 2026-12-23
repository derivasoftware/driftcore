// The scene the viewer reads, decoded, and the tours it replays from it (DS-1097): the part of viewer/scene.html that
// decodes the scene, taken as it ships, over the shop the core describes (tests/fixtures/viewer/shop.scene.json, held
// equal to what SceneDescription writes by TestViewerPage.TheViewerTestsSceneIsWhatTheCoreWrites). Which behaviour a
// call goes on into is the tool's to say; the viewer only follows it. Run by vitest from the viewer-js job and ctest:
// ROOT is the source tree.
// @verifies VER-01531-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const page = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
const from = page.indexOf('// ---- the scene, decoded (');
const to = page.indexOf('// ---- the scene, decoded: end ----');
assert.ok(from >= 0 && to > from, 'the viewer marks the part that decodes the scene');
// the viewer is plain JavaScript: its scene is read untyped
type Scene = any;
const decode = new Function(`${page.slice(from, to)}\nreturn decode;`)() as (raw: unknown) => Scene;
const raw = (): Scene => JSON.parse(readFileSync(join(ROOT, 'tests', 'fixtures', 'viewer', 'shop.scene.json'), 'utf8'));
const tour = (s: Scene, id: string): Scene => {
  const t = s.tours.find((x: Scene) => x.id === id);
  assert.ok(t, `a tour ${id}`);
  return t;
};

describe('the scene the viewer reads', () => {
  test('its records come back named by their columns, and what an index named by its identity', () => {
    const s = decode(raw());
    assert.deepEqual(s.nodes.slice(0, 2).map((n: Scene) => [n.id, n.kind, n.parent]), [['shop', 'package', ''], ['shop::Cart', 'unit', 'shop']]);
    const { look, ...realises } = s.links.find((l: Scene) => l.kind === 'realises');
    assert.deepEqual(realises, { from: 'shop::Card', to: 'shop::IPayment', kind: 'realises', count: 1, multiplicity: '', sequences: [] });
    assert.equal(typeof look, 'number');  // every relation's look, the core's layer at least (DS-1337)
    assert.deepEqual(s.links.find((l: Scene) => l.from === 'shop::Cart::checkout').sequences, ['shop::Cart::checkout', 'shop::Cart::checkout / declined']);
    assert.deepEqual(s.requirements.map((q: Scene) => [q.id, q.nodes]), [['REQ-1', ['shop::Cart::checkout']]]);
    assert.deepEqual(s.verifications.map((v: Scene) => [v.id, v.requirements]), [['VER-1', ['REQ-1']]]);
  });

  test('each box reads its language by its name, a member row none', () => {
    const s = decode(raw());
    assert.deepEqual(s.nodes.filter((n: Scene) => n.kind !== 'row').map((n: Scene) => [n.id, n.language]), [
      ['shop', 'cpp'], ['shop::Cart', 'cpp'], ['shop::Line', 'cpp'], ['shop::Money', 'cpp'], ['shop::IPayment', 'cpp'], ['shop::Card', 'python'],
    ]);
    assert.ok(s.nodes.filter((n: Scene) => n.kind === 'row').every((n: Scene) => n.language === ''));
  });

  test('a version-2 reader reads a scene with a column appended that it does not know, and one without the language as before', () => {
    // a column is appended, never inserted (DS-1264): what a reader by the fields' names knows keeps its place
    const known = (s: Scene) => s.nodes.map((n: Scene) => [n.id, n.kind, n.parent, n.label, n.stereotype, n.visibility, n.requirements, n.full, n.lean]);
    const wider = raw();
    wider.fields.node = [...wider.fields.node, 'later'];
    wider.nodes = wider.nodes.map((row: Scene[]) => [...row, 'x']);
    assert.equal(wider.version, 2);
    assert.deepEqual(known(decode(wider)), known(decode(raw())));
    const older = raw();
    const at = older.fields.node.indexOf('language');
    older.fields.node = older.fields.node.filter((_: string, i: number) => i !== at);
    older.nodes = older.nodes.map((row: Scene[]) => row.filter((_: Scene, i: number) => i !== at));
    assert.deepEqual(known(decode(older)), known(decode(raw())));
    assert.ok(decode(older).nodes.every((n: Scene) => n.language === undefined));
  });

  test('a scene of another version is read as it comes', () => {
    const other = { version: 1, nodes: [] };
    assert.equal(decode(other), other);
  });
});

describe('the tours the viewer replays', () => {
  test('a call goes on into the behaviour the tool says, one level deeper, and its answer comes back', () => {
    const steps = tour(decode(raw()), 'shop::Cart::checkout').steps;
    assert.deepEqual(steps.map((x: Scene) => [x.f, x.t, x.m, x.d, x.ret]), [
      ['shop::Cart::checkout', 'shop::Line::price', 'price()', 1, undefined],
      ['shop::Cart::checkout', 'shop::IPayment::charge', 'charge(total)', 1, undefined],
      ['shop::IPayment::charge', 'shop::Money::plus', 'plus(fee)', 2, undefined],
      ['shop::IPayment::charge', 'shop::Cart::checkout', 'true', 1, 1],
    ]);
  });

  test('a call that goes on into nothing stops there, and a named path is a tour of its own', () => {
    const declined = tour(decode(raw()), 'shop::Cart::checkout / declined');
    assert.equal(declined.subject, 'shop::Cart::checkout');
    assert.equal(declined.scenario, 'declined');
    assert.deepEqual(declined.steps.map((x: Scene) => [x.t, x.m, x.d]), [['shop::IPayment::charge', 'charge(total)', 1]]);
  });
});
