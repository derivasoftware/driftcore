// The reader's filters (DS-1377): the boxes a scene's tags keep, what goes with those left out, and the rules of the
// reader's layer that say it, resolved by placer.wasm over the styled shop with tags put on it. These tests run the
// parts of viewer/scene.html that decide it, taken as they ship. Run by vitest from the viewer-js job and ctest
// (DS-1097): ROOT is the source tree.
// @verifies VER-01796-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const page = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
// the viewer is plain JavaScript: its scene is read untyped
type Any = any;
const text = (name: string): string => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return page.slice(from, to);
};
const { groupHues, leftOut, filterRules, readerLayer } = new Function(
  `${text("the scene's looks")}\n${text('the filters, decided')}\nreturn { groupHues, leftOut, filterRules, readerLayer };`)() as Any;
const decode = new Function(`${text('the scene, decoded')}\nreturn decode;`)() as Any;
const placerOf = new Function(`${text("the core's placer")}\nreturn placerOf;`)() as Any;
const fixture = (name: string): Any => JSON.parse(readFileSync(join(ROOT, 'tests', 'fixtures', 'viewer', name), 'utf8'));

// a package with a module of one main box and one support box, and a module of support boxes alone
const N: Any = {
  p: { kind: 'package', parent: null }, m: { kind: 'module', parent: 'p' }, u: { kind: 'module', parent: 'p' },
  cat: { kind: 'unit', parent: 'm', tags: ['main', 'pets', 'home'] }, vet: { kind: 'unit', parent: 'm', tags: ['main', 'jobs'] },
  animal: { kind: 'unit', parent: 'u', tags: ['pets', 'perspective static'] }, named: { kind: 'iface', parent: 'u' },
  'cat#name': { kind: 'row', parent: 'cat' },
};
const left = (marks: string[], groups: string[]) => [...leftOut(Object.keys(N), N, marks, groups)].sort();

describe("the reader's filters", () => {
  test('a scene that declares no filter has none, and nothing is left out', () => {
    assert.equal(decode(fixture('shop.scene.json')).filters, undefined);
    assert.deepEqual(left([], []), []);
    assert.deepEqual(filterRules([], [], ['p'], '', ''), []);
    assert.equal(readerLayer(true, new Map(), []), '');
  });

  test('the mark and the groups keep the boxes that have them, and a module left empty goes with its boxes', () => {
    assert.deepEqual(left(['main'], []), ['animal', 'named', 'u']);
    assert.deepEqual(left([], ['pets']), ['named', 'vet']);
    assert.deepEqual(left([], ['pets', 'jobs']), ['named']);  // any of the groups
    assert.deepEqual(left(['main'], ['pets']), ['animal', 'named', 'u', 'vet']);  // and the mark
    assert.deepEqual(left([], ['perspective']), ['cat', 'm', 'named', 'vet']);  // a tag with a value, by its word
  });

  test('a filter is written as rules by tag, and what the scene hides stays hidden', () => {
    assert.deepEqual(filterRules(['main'], ['pets', 'jobs'], ['u', 'odd: one'], '', ''), ['node unit|interface: hidden',
      'node unit|interface tag main tag pets|jobs: hidden no', 'id u|"odd: one": hidden']);
    assert.deepEqual(filterRules([], [], [], 'pets', 'hue-7'), ['node unit|interface tag pets: highlight hue-7']);
    assert.equal(readerLayer(false, new Map([['cat', 'rows']]), ['node unit: hidden']),
      'node unit: hidden\nnode row visibility -: hidden\nid cat: layout rows');
  });

  test("the core's placer hides what the rules leave out and lights a group", async () => {
    const scene = fixture('styled.scene.json');
    const id = (n: Any) => n[0] as string, tagged = 'shop.cart::Cart';
    let tags = scene.fields.node.indexOf('tags');
    if (tags < 0) { tags = scene.fields.node.push('tags') - 1; scene.nodes.forEach((n: Any) => n.push([])); }
    scene.nodes.find((n: Any) => id(n) === tagged)[tags] = ['main', 'sales'];
    const placer = await placerOf(readFileSync(join(ROOT, 'viewer', 'placer.wasm')), JSON.stringify(scene));
    const asked = (rules: string[]) => placer.place({ layers: { reader: rules.join('\n') }, isolated: [], follow: true });
    const at = asked(filterRules(['main'], ['sales'], [], 'sales', 'hue-7'));
    const shown = scene.nodes.filter((_: Any, i: number) => at.boxes[i]).map((n: Any) => [n[1], id(n)]);
    assert.deepEqual(shown.filter(([k]: Any) => k === 'unit' || k === 'interface').map((x: Any) => x[1]), [tagged]);
    const lit = scene.nodes.filter((_: Any, i: number) => (at.looks.sets[at.looks.nodes[i]] || []).some((p: Any) => p[0] === 'highlight')
      && at.boxes[i]).map(id);
    assert.ok(lit.includes(tagged));
    const none = asked(filterRules(['main'], [], [scene.nodes[0][0]], '', ''));
    assert.ok(none.boxes.every((b: Any) => !b), 'a package hidden takes all it holds');
  });

  test('each group has a colour of its own, in the order declared', () => {
    const hues = groupHues([{ word: 'main', mark: true }, { word: 'a' }, { word: 'b' }, { word: 'c' }]);
    assert.deepEqual(Object.keys(hues), ['a', 'b', 'c']);
    assert.equal(new Set(Object.values(hues)).size, 3);
  });

  // @verifies VER-01797-1
  test("a row's box of origin is read by its identity", () => {
    const raw = fixture('shop.scene.json');
    raw.fields.node.push('from');
    raw.nodes.forEach((n: Any, i: number) => n.push(i === raw.nodes.length - 1 ? 1 : -1));
    raw.fields.filter = ['word', 'title', 'mark'];
    raw.filters = [['main', 'main types', true]];
    const scene = decode(raw);
    assert.equal(scene.nodes[scene.nodes.length - 1].from, raw.nodes[1][0]);
    assert.equal(scene.nodes[0].from, '');
    assert.deepEqual(scene.filters, [{ word: 'main', title: 'main types', mark: true }]);
  });
});
