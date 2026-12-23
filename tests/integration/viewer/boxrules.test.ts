// The rules of each box in the logic perspective (DS-1375): a scene whose tool says which boxes a rule applies to lists
// them on the box in place of its members, its own first and then those it inherits; a scene that says nothing keeps its
// members. These tests run the part of viewer/scene.html that decides it, and the part that decodes the scene, taken as
// they ship. Run by vitest from the viewer-js job and ctest (DS-1097): ROOT is the source tree.
// @verifies VER-01778-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const page = readFileSync(join(ROOT, 'viewer', 'scene.html'), 'utf8');
// the viewer is plain JavaScript: its scene is read untyped
type Any = any;
const part = (name: string, gives: string): Any => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return new Function(`${page.slice(from, to)}\nreturn ${gives};`)();
};
const { rulesByBox, ruleRowH, levelTone, rulesFirst, saidOfRule, signOf, countOfRules, breachesOn } = part('the rules of a box, decided', '{ rulesByBox, ruleRowH, levelTone, rulesFirst, saidOfRule, signOf, countOfRules, breachesOn }');
const decode = part('the scene, decoded', 'decode');
const raw = (): Any => JSON.parse(readFileSync(join(ROOT, 'tests', 'fixtures', 'viewer', 'shop.scene.json'), 'utf8'));
const rule = (id: string, ...applies: [string, string][]): Any => ({ id, applies: applies.map(([node, from]) => ({ node, from })) });
const listed = (by: Any, box: string) => (by.get(box) || []).map((x: Any) => [x.rule.id, x.from]);

describe('the rules a box lists in the logic perspective', () => {
  test('a scene that says no box of any rule lists none, so every box keeps its members', () => {
    assert.equal(rulesByBox([]), null);
    assert.equal(rulesByBox([{ id: 'a' }, { id: 'b', applies: [] }]), null);
    assert.ok(decode(raw()).rules.every((r: Any) => r.applies === undefined));
  });

  test('a box lists its own rules first, then those of each box it inherits from, together and in the order written', () => {
    const by = rulesByBox([rule('A', ['cat', 'animal'], ['animal', '']), rule('B', ['cat', 'named']), rule('C', ['cat', '']), rule('D', ['cat', 'animal'])]);
    assert.deepEqual(listed(by, 'cat'), [['C', ''], ['A', 'animal'], ['D', 'animal'], ['B', 'named']]);
    assert.deepEqual(listed(by, 'animal'), [['A', '']]);
    assert.deepEqual(listed(by, 'pen'), []);
  });

  test('a rule is a row as high as a member, or lower so that every rule of the box has its row', () => {
    assert.equal(ruleRowH(2, 100, 11), 11);
    assert.equal(ruleRowH(20, 100, 11), 5);
    assert.equal(ruleRowH(0, 100, 11), 11);
  });

  test('an error, a warning and the rest are told apart by their colour', () => {
    assert.deepEqual(['error', 'warning', 'information', ''].map(levelTone), ['bad', 'warn', 'muted', 'muted']);
  });

  // @verifies VER-01789-1
  test('a rule holds or is broken, and a diagnostic found something, nothing, or was not run: it never holds', () => {
    const [r, d] = [{ kind: 'rule' }, { kind: 'diagnostic', diagnostic: true, decided: true }];
    assert.deepEqual([saidOfRule(r, 0), saidOfRule(r, 2)], [{ text: 'holds', tone: 'ok' }, { text: '2 broken', tone: 'bad' }]);
    assert.deepEqual([saidOfRule(d, 0), saidOfRule(d, 2)], [{ text: 'none found', tone: 'muted' }, { text: '2 found', tone: 'bad' }]);
    assert.equal(saidOfRule({ ...d, decided: false }, 0).text, 'not run');
    assert.deepEqual([saidOfRule({ ...r, decided: false }, 0).text, signOf({ ...r, decided: false }, false)], ['not decided', '']);
    assert.deepEqual([signOf(r, false), signOf(r, true), signOf(d, false), signOf(d, true)], ['✓ ', '✗ ', '', '✗ ']);
  });

  // @verifies VER-01789-1
  test('a box lists its rules before its diagnostics and counts them apart', () => {
    const d = { ...rule('D', ['cat', '']), kind: 'diagnostic', diagnostic: true };
    assert.deepEqual(listed(rulesByBox([d, rule('A', ['cat', 'animal'])]), 'cat'), [['A', 'animal'], ['D', '']]);
    assert.deepEqual(rulesFirst([d, { id: 'A' }], (x: Any) => x).map((x: Any) => x.id), ['A', 'D']);
    assert.deepEqual([countOfRules(1, 2), countOfRules(3, 0), countOfRules(0, 1), countOfRules(0, 0)], ['1 rule · 2 diagnostics', '3 rules', '1 diagnostic', 'no rules']);
    // its card counts the breaches on it, where the tool says the boxes of a rule: the rule speaks of others too
    const breaches = [{ node: 'cat' }, { node: 'dog' }, { node: '' }];
    const onCat = (x: string) => x === 'cat';
    assert.deepEqual(breachesOn({ applies: [], breaches }, onCat).map((b: Any) => b.node), ['cat', '']);
    assert.equal(breachesOn({ breaches }, onCat).length, 3);
  });

  test('the boxes a rule applies to are read by their identity, with the box each has it from', () => {
    const scene = raw();
    scene.fields.rule = ['id', 'scope', 'covers', 'breaches', 'level', 'held', 'applies'];
    const at = (box: string): number => scene.nodes.findIndex((n: Any) => n[0] === box);
    scene.rules = [['R', 0, [1], [], 'warning', true, [[at('shop::Cart'), -1], [at('shop::Line'), at('shop::Cart')]]]];
    const [read] = decode(scene).rules;
    assert.deepEqual(read.applies, [{ node: 'shop::Cart', from: '' }, { node: 'shop::Line', from: 'shop::Cart' }]);
    assert.equal(read.level, 'warning');
    assert.equal(read.held, true);
    assert.equal(read.diagnostic, undefined);
    scene.fields.rule.push('kind', 'decided');
    scene.rules[0].push('diagnostic', false);
    assert.deepEqual([decode(scene).rules[0].diagnostic, decode(scene).rules[0].decided], [true, false]);
  });
});
