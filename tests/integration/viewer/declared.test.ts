// The reader's page as its tool declares it (REQ-01826-1): the perspectives, the panels, the tabs, the counts and the words
// come from the scene, and a scene that declares none has only what every scene has. These tests run the part of
// viewer/scene.html that decides it and the part that decodes the scene, taken as they ship. Run by vitest from the
// viewer-js job and ctest (DS-1097): ROOT is the source tree.
// @verifies VER-01826-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const read = (...path: string[]) => readFileSync(join(ROOT, ...path), 'utf8');
const page = read('viewer', 'scene.html');
// the viewer is plain JavaScript: its scene is read untyped
type Any = any;
const part = (name: string, gives: string): Any => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return new Function(`${page.slice(from, to)}\nreturn ${gives};`)();
};
const { PLAIN, pageOf, wordOf, holds, panelOf, rulesOf, toldBy } = part('the declared page', '{ PLAIN, pageOf, wordOf, holds, panelOf, rulesOf, toldBy }');
const decode = part('the scene, decoded', 'decode');
const raw = (): Any => JSON.parse(read('tests', 'fixtures', 'viewer', 'shop.scene.json'));

const LIST = ['name', 'title', 'color', 'of', 'kinds', 'note', 'folded', 'opens', 'filters', 'lines', 'sought', 'accent'];
const declared = (): Any => {
  const scene = raw();
  Object.assign(scene.fields, { list: LIST, perspective: ['name', 'title', 'help', 'draws', 'opens'] });
  scene.view = {
    tool: 'Shop', large: 1, links: true, relations: [], words: { boxes: 'goods' }, buttons: [],
    perspectives: [['stock', 'stock', '', 'boxes', ''], ['checks', 'checks', '', 'rules', 'alarms']],
    panels: [['alarms', 'alarms', 'bad', 'rules', ['diagnostic'], '', 'shared:', '', [], true, true, ''],
      ['orders', 'orders', 'ok', 'artefacts', ['order', 'return'], '', '', '', [['all', 'all']], false, true, 'warn']],
    card: [['in', 'inside', 'hue-1', 'contents', [], '', '', '', [], false, true, '']],
    counts: [['goods', 'GOODS', 'hue-1', 'contents', [], '', '', '', [], false, true, ''], ['alarms', 'ALARMS', 'bad', 'rules', [], '', '', 'alarms', [], false, true, '']],
  };
  return pageOf(decode(scene));
};

describe('the declared page', () => {
  test('a scene that declares no page offers only what every scene has', () => {
    const view = pageOf(decode(raw()));
    assert.equal(view, PLAIN);
    assert.deepEqual([view.panels, view.buttons, view.tool, view.links], [[], [], '', false]);
    assert.deepEqual(view.perspectives.map((p: Any) => p.draws), ['boxes']);
    assert.deepEqual(view.card.map((l: Any) => l.of), ['contents', 'relations', 'ports']);
    assert.deepEqual(view.counts.map((l: Any) => l.of), ['contents']);
  });

  test('the perspectives, panels, tabs and counts are the declared ones, in their order', () => {
    const view = declared();
    assert.deepEqual(view.perspectives.map((p: Any) => [p.name, p.draws, p.opens]), [['stock', 'boxes', ''], ['checks', 'rules', 'alarms']]);
    assert.deepEqual(view.panels.map((l: Any) => l.title), ['alarms', 'orders']);
    assert.deepEqual(view.panels.map((l: Any) => l.filters), [[], [{ title: 'all', keep: 'all' }]]);
    assert.deepEqual([view.card, view.counts].map((ls: Any) => ls.map((l: Any) => l.title)), [['inside'], ['GOODS', 'ALARMS']]);
    assert.equal(pageOf({ view: { ...view, perspectives: [] } }).perspectives, PLAIN.perspectives); // the map is always there
  });

  test('a panel lists the rules or the artefacts of the kinds it names', () => {
    const view = declared(), [alarms, orders] = view.panels;
    const rules = [{ id: 'a', kind: 'diagnostic', file: 'stock.x' }, { id: 'b', kind: 'rule', file: 'stock.x' }, { id: 'c', kind: 'diagnostic', file: 'shared:base.x' }];
    const ids = (xs: Any[]) => xs.map((r) => r.id);
    const of = rulesOf(alarms, rules);
    assert.deepEqual([ids(of.shown), ids(of.folded)], [['a'], ['c']]); // those of the root it folds, apart
    assert.deepEqual(ids(rulesOf({ kinds: [], folded: '' }, rules).shown), ['a', 'b', 'c']);
    assert.deepEqual(['order', 'return', 'bill'].map((k) => holds(orders, k)), [true, true, false]);
    assert.deepEqual([panelOf(view, 'return'), panelOf(view, 'bill'), panelOf(view, 'diagnostic')], [orders, undefined, undefined]);
  });

  test('a breach says the text its tool wrote for it, and what is bound when there is none', () => {
    const bindings = [['order', 'o1']], witness = [['bill', 'b1']];
    assert.deepEqual(toldBy({ bindings, witness }), [...bindings, ...witness]);
    assert.deepEqual(toldBy({ bindings, witness: [['', 'o1 was never billed']] }), [['', 'o1 was never billed']]);
  });

  test("a word is the declared one, or the core's own when none is", () => {
    const view = declared();
    assert.deepEqual([wordOf(view, 'boxes'), wordOf(view, 'rows'), wordOf(view, 'proved by column', 'proved by')], ['goods', 'rows', 'proved by']);
    assert.equal(wordOf(PLAIN, 'boxes'), 'boxes');
  });

  test("no word of a tool is in the viewer, the live page or the core's layer", () => {
    const code = (text: string) => text.replace(/\/\*[\s\S]*?\*\//g, '').replace(/^\s*(\/\/|#).*$/gm, '').replace(/([;{}),])\s*\/\/ .*$/gm, '$1');
    // the part that decodes reads the format's records by their names, which no reader sees
    const cut = [page.indexOf('// ---- the scene, decoded ('), page.indexOf('// ---- the scene, decoded: end ----')];
    assert.ok(cut[0] >= 0 && cut[1] > cut[0]);
    const files = { 'scene.html': page.slice(0, cut[0]) + page.slice(cut[1]), 'live_page.py': read('python', 'drift_core', 'live', 'live_page.py'), 'core.style': read('viewer', 'core.style'),
      'live_mcp.py': read('python', 'drift_core', 'live', 'live_mcp.py'), 'live_http.py': read('python', 'drift_core', 'live', 'live_http.py') };
    for (const [name, text] of Object.entries(files))
      for (const word of [/driftspec/i, /use ?cases?/i, /'(requirement|constraint|verification)s?'/, />(requirements|constraints|verifications|tours|rules|coverage)</, /unverified/, /\bREQ-|\bVER-|\bCST-/, /artefact (requirement|constraint|verification)/])
        assert.equal(code(text).match(word)?.[0], undefined, `${name} says ${word}`);
  });
});
