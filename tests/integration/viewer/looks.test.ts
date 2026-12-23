// The scene's looks in the viewer (DS-1336): the parts of viewer/scene.html that read what the core resolved of each
// node and relation, lay a relation's look over its notation, write the reader's choices as rules of the reader's layer
// and trace a property to its rule, taken as they ship, over the styled shop the core describes
// (tests/fixtures/viewer/styled.scene.json) and placer.wasm's answers to the reader's and the agent's layers
// (tests/fixtures/viewer/styled.answers.json; both held equal to what the core writes by
// TestPagePlacer.TheViewerTestsStyledSceneAndAnswersAreWhatTheCoreWrites). Run by vitest from the viewer-js job and
// ctest: ROOT is the source tree.
// @verifies VER-01745-2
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
type Value = { v: string; r: number; f: number };
type Look = Record<string, Value>;
type Looks = { rules: { layer: string; file: string; line: number; selector: string }[]; sets: Look[]; problems: unknown[]; unmatched: number[] };
type Style = { dash: number[]; end?: string; start?: string; color?: string; width?: number; muted?: boolean };
const looks = new Function(`${part("the scene's looks")}\nreturn {looksOf, lk, colourOf, linkStyle, drawAtRest, lightsUp, lightOf, readerLayer, traceOf, quoteId, artefactLook, artefactColour};`)() as {
  looksOf: (raw: unknown) => Looks | null;
  lk: (o: { look?: Look | null } | null, p: string, d: unknown) => unknown;
  colourOf: (v: string, token: (t: string) => string) => string;
  linkStyle: (st: Style, look: Look | null | undefined, token: (t: string) => string) => Style;
  drawAtRest: (look: Look | null | undefined, restOn: boolean, rules: Looks['rules']) => boolean;
  lightsUp: (look: Look | null | undefined, kindDraw: string, rules: Looks['rules'], listOn: boolean) => boolean;
  lightOf: (g: string, token: (t: string) => string, fixed: Record<string, string>) => string;
  readerLayer: (showPriv: boolean, layouts: Map<string, string>) => string;
  traceOf: (look: Look, rules: Looks['rules'], name: (i: number) => string) => { property: string; value: string; from: string }[];
  quoteId: (id: string) => string;
  artefactLook: (looks: Looks | null, kind: string) => Look | null;
  artefactColours: (looks: Looks | null) => Record<string, string>;
};
const painter = new Function(`${part("the one painter's style")}\nreturn {styleOf, cornerOf, badgesOf, badgeLine};`)() as {
  styleOf: (look: Look | null | undefined, defaults: Record<string, Record<string, string>>, colour: (v: string) => string) => Record<string, unknown>;
  cornerOf: (shape: string, w: number, h: number, r: number) => number;
  badgesOf: (links: { from: string; to: string; look?: Look | null }[], lkf: (o: unknown, p: string, d: unknown) => unknown,
    boxOf: (id: string) => string, unitOf: (id: string) => string, short: (id: string) => string) => Record<string, { word: string; names: string[] }[]>;
  badgeLine: (gs: { word: string; names: string[] }[] | undefined) => string;
};
const channel = new Function(`${part("the agent's channel")}\nreturn {TONES, agentLayer, hilitesOf, notesOf};`)() as {
  TONES: Record<string, string>;
  agentLayer: (list: { id: string; tone?: string }[], idsOf: (id: string) => string[], tones: Record<string, string>, q: (id: string) => string) => string;
  hilitesOf: (order: string[], first: string[], look: (id: string) => Look | null | undefined, fallback: Map<string, string> | null) => Map<string, string>;
  notesOf: (order: string[], look: (id: string) => Look | null | undefined) => Map<string, string>;
};
const core = new Function(`${part("the core's placer")}\nreturn {placerOf, sizeRules, LAYOUTS};`)() as {
  placerOf: (bytes: Uint8Array, scene: string) => Promise<{ place: (ask: unknown) => { world: number[]; boxes: (number[] | null)[]; looks?: unknown } }>;
  sizeRules: unknown; LAYOUTS: Record<string, string[]>;
};
const wasm = readFileSync(join(ROOT, 'viewer', 'placer.wasm'));
const fixtures = join(ROOT, 'tests', 'fixtures', 'viewer');
const sceneText = readFileSync(join(fixtures, 'styled.scene.json'), 'utf8');
const scene = JSON.parse(sceneText);
const answers = JSON.parse(readFileSync(join(fixtures, 'styled.answers.json'), 'utf8')) as { ask: unknown; result: number[]; looks: { nodes: number[]; links: number[] } }[];
const col = (record: string, name: string) => (scene.fields[record] as string[]).indexOf(name);
const ids: string[] = scene.nodes.map((n: unknown[]) => n[0]);
const at = (id: string) => ids.indexOf(id);
const L = looks.looksOf(scene.looks)!;
const nodeLook = (id: string) => ({ look: L.sets[scene.nodes[at(id)][col('node', 'look')]] });
const linkLook = (i: number) => L.sets[scene.links[i][col('link', 'look')]];

// a viewer of the styled shop, as placedagain.test.ts makes one, with the scene's looks
type Node = { id: string; kind: string; x: number; y: number; w: number; h: number; hidden?: boolean; look?: Look | null };
const viewer = async () => {
  const N: Record<string, Node> = {}, ORDER: string[] = [];
  scene.nodes.forEach((r: unknown[]) => {
    const [x, y, w, h] = (r[7] as number[]) || [0, 0, 0, 0];
    N[r[0] as string] = { id: r[0] as string, kind: r[1] as string, x, y, w, h, look: L.sets[r[col('node', 'look')] as number] };
    ORDER.push(r[0] as string);
  });
  const LINKS = scene.links.map((l: unknown[]) => ({ look: L.sets[l[col('link', 'look')] as number] }));
  const placer = await core.placerOf(wasm, sceneText);
  const LOOKS = looks.looksOf(scene.looks);
  let clock = 0;
  const env: Record<string, unknown> = {
    N, ORDER, ISO: new Set<string>(), showPriv: true, WORLD: { x: 0, y: 0, w: 0, h: 0 }, SEL: null,
    box: (a: number[]) => ({ x: a[0], y: a[1], w: a[2], h: a[3] }), sizeRules: core.sizeRules, LAYOUTS: core.LAYOUTS,
    placerOn: () => true, placer: async () => placer, performance: { now: () => clock }, loop: () => {},
    lanim: null, ROUTES: new Map(), RQ: new Map(), computeClosed: () => {}, select: () => {},
    isRegion: (n: Node) => n.kind === 'module' || n.kind === 'package', console,
    LOOKS, LINKS, looksOf: looks.looksOf, readerLayer: looks.readerLayer, filterNow: () => [],  // no filter on (DS-1377)
    agentRules: () => agent.rules,
  };
  const agent = { rules: '' };
  const names = Object.keys(env);
  const v = new Function(...names, `${part('placed again')}
    return {placeAgain, setLayout, restyle, layersNow, asked: () => PLACED_ASK, run: () => lanim && lanim(), priv: (on) => { showPriv = on; }};`)(
    ...names.map((n) => env[n])) as {
      placeAgain: () => Promise<boolean>; setLayout: (id: string, v: string | null) => boolean; asked: () => string;
      restyle: () => Promise<boolean>; layersNow: () => Record<string, string>;
      run: () => boolean; priv: (on: boolean) => void };
  const settle = () => { clock += 1000; v.run(); };
  return { v, N, ORDER, LINKS, LOOKS, settle, agent };
};
const shown = (r: number[]) => { const out: boolean[] = []; for (let o = 4; o < r.length; o += 5) out.push(!!r[o]); return out; };

describe("the scene's looks in the viewer", () => {
  // @verifies VER-01744-1
  test("hiding private members is a rule of the reader's layer, resolved and placed again by the core", async () => {
    assert.equal(looks.readerLayer(true, new Map()), '');
    assert.equal(looks.readerLayer(false, new Map()), 'node row visibility -: hidden');
    const t = await viewer();
    t.v.priv(false);
    assert.equal(await t.v.placeAgain(), true);
    assert.deepEqual(JSON.parse(t.v.asked()), { layers: { reader: 'node row visibility -: hidden' }, isolated: [], follow: true });
    t.settle();
    const a = answers.find((x) => JSON.stringify(x.ask) === JSON.stringify({ layers: { reader: 'node row visibility -: hidden' } }))!;
    assert.deepEqual(t.ORDER.map((id) => !t.N[id].hidden), shown(a.result));
    assert.equal(t.N['shop.cart::Cart#cache'].hidden, true);
    assert.equal(t.N['shop.cart::Cart#lines'].hidden, false);
    // painted with what the core resolved again: the payments still dimmed by the design
    assert.equal(looks.lk(t.N['shop.pay::Card'], 'dim', 'no'), 'yes');
  });

  // @verifies VER-01744-1
  test("a box's layout from its card is a rule of the reader's layer", async () => {
    const layouts = new Map([['shop.cart::Cart', 'rows'], ['odd: one', 'list']]);
    assert.equal(looks.readerLayer(true, layouts), 'id shop.cart::Cart: layout rows\nid "odd: one": layout list');
    assert.equal(looks.quoteId('driftspec:artefacts.requirement#attr:parent'), 'driftspec:artefacts.requirement#attr:parent');
    const t = await viewer();
    const cart = t.N['shop.cart::Cart'], lines = t.N['shop.cart::Cart#lines'];
    const asTable = lines.y - cart.y;
    t.v.setLayout('shop.cart::Cart', 'rows');
    await new Promise((r) => setTimeout(r, 0));
    assert.deepEqual(JSON.parse(t.v.asked()), { layers: { reader: 'id shop.cart::Cart: layout rows' }, isolated: [], follow: true });
    t.settle();
    assert.ok(lines.y - cart.y < asTable, "the reader's rows win over the design's table");
  });

  test('a node is painted with its look and what no rule sets as before', () => {
    assert.equal(looks.lk(nodeLook('shop.cart::Cart'), 'accent', 'hue-1'), 'hue-1');  // the tool's layer
    assert.equal(looks.lk(nodeLook('shop.cart::Cart'), 'letter', 'X'), 'C');
    assert.equal(looks.lk(nodeLook('shop.pay::Card'), 'dim', 'no'), 'yes');  // inside shop.pay
    assert.equal(looks.lk(nodeLook('shop.pay::Card#number'), 'dim', 'no'), 'yes');  // a row inside it too
    assert.equal(looks.lk(nodeLook('shop.cart'), 'text', 'as today'), 'as today');  // no rule
    assert.equal(looks.lk({ look: null }, 'accent', 'as today'), 'as today');  // a scene without rules
    assert.equal(looks.lk(null, 'accent', 'as today'), 'as today');
    assert.equal(scene.nodes[at('shop.cart::Cart')][7] !== null, true);
  });

  test('a relation is drawn at rest, lit on touch or hidden as its look says', () => {
    const realises = scene.links.findIndex((l: unknown[]) => l[2] === 'realises'), uses = scene.links.findIndex((l: unknown[]) => l[2] === 'uses');
    const design = L.rules.findIndex((r) => r.layer === 'design');
    assert.equal(looks.drawAtRest(linkLook(realises), false, L.rules), true);  // the design's draw arrow
    assert.equal(looks.drawAtRest(linkLook(uses), false, L.rules), false);  // the core's draw touch: the reader's list
    assert.equal(looks.drawAtRest(linkLook(uses), true, L.rules), true);
    assert.equal(looks.drawAtRest({ draw: { v: 'touch', r: design, f: -1 } }, true, L.rules), false);
    assert.equal(looks.drawAtRest({ draw: { v: 'hidden', r: design, f: -1 } }, true, L.rules), false);
    const notation: Style = { dash: [6, 4], end: 'tri' };
    const token = () => '';
    assert.equal(looks.linkStyle(notation, null, token), notation);
    assert.deepEqual(looks.linkStyle(notation, linkLook(realises), token), { dash: [6, 4], end: 'tri', color: '#4f8f7a' });
    const over = { dash: { v: 'none', r: 0, f: -1 }, head: { v: 'open', r: 0, f: -1 }, tail: { v: 'diamond', r: 0, f: -1 }, width: { v: '2', r: 0, f: -1 } };
    assert.deepEqual(looks.linkStyle(notation, over, token), { dash: [], end: 'open', start: 'diamond', width: 2 });
  });

  test('a colour token follows the theme', () => {
    const light = (t: string) => ({ 'hue-1': '#3567a0' }[t] || ''), dark = (t: string) => ({ 'hue-1': '#7aa2d8' }[t] || '');
    assert.equal(looks.colourOf('hue-1', light), '#3567a0');
    assert.equal(looks.colourOf('hue-1', dark), '#7aa2d8');
    assert.equal(looks.colourOf('#4f8f7a', dark), '#4f8f7a');  // written as it is
    assert.equal(looks.colourOf('no-such-token', dark), 'no-such-token');
  });

  test('the hover names the layer and the rule of each property', () => {
    const name = (i: number) => ids[i];
    assert.deepEqual(looks.traceOf(nodeLook('shop.pay::Card#number').look!, L.rules, name),
      [{ property: 'dim', value: 'yes', from: 'design · in shop.pay (design/style.ds:1)' }]);
    assert.deepEqual(looks.traceOf(nodeLook('shop.pay::Card').look!, L.rules, name), [
      { property: 'accent', value: 'hue-1', from: 'tool · kind class' },
      { property: 'chip', value: 'TYP', from: 'core · role type (core.style:5)' },  // the core's layer, by its role (DS-1337)
      { property: 'dim', value: 'yes', from: 'design · in shop.pay (design/style.ds:1)' },
      { property: 'draw', value: 'box', from: 'core · node unit (core.style:16)' },  // the one painter's form (DS-1338)
      { property: 'fill', value: 'panel', from: 'core · node unit (core.style:16)' },
      { property: 'highlight', value: 'ok', from: 'design · id shop.pay::Card (design/style.ds:2)' },  // a design's highlight (DS-1339)
      { property: 'letter', value: 'C', from: 'tool · kind class' },
      { property: 'shape', value: 'round', from: 'core · node unit (core.style:16)' },
      { property: 'stroke', value: 'rule', from: 'core · node unit (core.style:16)' }]);
    const inherited = { text: { v: '#999999', r: 1, f: at('shop.pay') } };
    assert.deepEqual(looks.traceOf(inherited, L.rules, name), [{ property: 'text', value: '#999999', from: 'inherited from shop.pay' }]);
    assert.deepEqual(looks.traceOf(nodeLook('shop.cart::Cart').look!, L.rules, name).find((t) => t.property === 'layout'),
      { property: 'layout', value: 'table', from: 'design · id shop.cart::Cart (design/style.ds:3)' });
    assert.deepEqual(looks.traceOf({}, L.rules, name), []);
  });

  test("a draw from the core's or a tool's layer is the reader's default, a design's decides", () => {
    const core = L.rules.findIndex((r) => r.layer === 'core'), tool = L.rules.findIndex((r) => r.layer === 'tool');
    const design = L.rules.findIndex((r) => r.layer === 'design');
    const by = (v: string, r: number): Look => ({ draw: { v, r, f: -1 } });
    // at rest: the low layers' arrow is the list's default, so the list decides; a design's arrow or hidden decides
    assert.equal(looks.drawAtRest(by('arrow', core), false, L.rules), false);
    assert.equal(looks.drawAtRest(by('arrow', tool), true, L.rules), true);
    assert.equal(looks.drawAtRest(by('arrow', design), false, L.rules), true);
    assert.equal(looks.drawAtRest(by('hidden', design), true, L.rules), false);
    // lit on touch: a kind the low layers draw on touch lights up when the reader's list has it on
    assert.equal(looks.lightsUp(by('touch', core), 'touch', L.rules, true), true);
    assert.equal(looks.lightsUp(by('touch', core), 'touch', L.rules, false), false);
    assert.equal(looks.lightsUp(by('arrow', core), 'arrow', L.rules, true), false);  // inheritance is drawn, not lit
    assert.equal(looks.lightsUp(null, 'touch', L.rules, true), true);  // a kind drawn as one: its kind's draw
    // a design's touch lights a kind up, whatever the list; its hidden never
    assert.equal(looks.lightsUp(by('touch', design), 'arrow', L.rules, false), true);
    assert.equal(looks.lightsUp(by('hidden', design), 'touch', L.rules, true), false);
    // the core's layer draws inheritance at rest and lights the rest up
    const coreStyle = readFileSync(join(ROOT!, 'viewer', 'core.style'), 'utf8');
    for (const k of ['inherits', 'realises']) assert.match(coreStyle, new RegExp(`^link ${k}: .*draw arrow`, 'm'));
    for (const k of ['owns', 'refs', 'shares', 'uses', 'consumes', 'calls']) assert.match(coreStyle, new RegExp(`^link ${k}: .*draw touch`, 'm'));
  });

  test("a touched box lights up in the light token of each relation's kind", () => {
    const palette: Record<string, string> = {};
    for (const m of page.matchAll(/--(light-[a-z]+):(#[0-9a-f]{6})/g)) palette[m[1]] ??= m[2];
    const token = (t: string) => palette[t] || '';
    const coreStyle = readFileSync(join(ROOT!, 'viewer', 'core.style'), 'utf8');
    const lit = [...coreStyle.matchAll(/^link ([a-z]+): .*draw touch/gm)].map((m) => m[1]);
    assert.deepEqual(lit, ['consumes', 'owns', 'shares', 'refs', 'uses', 'calls']);
    for (const k of lit) assert.match(looks.lightOf(k, token, {}), /^#[0-9a-f]{6}$/, `${k} has its light`);
    assert.equal(looks.lightOf('owns', token, {}), '#9a6b00');  // the colour a touched box's compositions lit in before
    assert.equal(looks.lightOf('refs', token, {}), looks.lightOf('shares', token, {}));
    assert.equal(looks.lightOf('req', token, { req: '#c2410c' }), '#c2410c');  // a requirement's, the page's own
    assert.equal(looks.lightOf('inherits', token, {}), '');  // no light: the page's muted
  });

  // REQ-01746-1: what the viewer's tables held is the core's layer now; a tool's word reaches the page only as a rule
  // @verifies VER-01746-1
  test("the page keeps no table of a tool's words", () => {
    for (const table of ['LETTER', 'KCODE', 'KWORD', 'kcol', 'STYLE', 'FAMILY', 'GROUP'])
      assert.doesNotMatch(page, new RegExp(`\\b(const|let|var)\\s+${table}\\s*=`), `${table} is gone`);
    assert.doesNotMatch(page, /\bkc\s*:\s*\{/, 'K.kc is gone');
    for (const word of ['class', 'dataclass', 'enum', 'abstract', 'entity', 'trait'])
      assert.doesNotMatch(page, new RegExp(`['"]${word}['"]\\s*:`), `no table keyed by ${word}`);
    const core = readFileSync(join(ROOT!, 'viewer', 'core.style'), 'utf8');
    assert.match(core, /^role type: /m);
    assert.match(core, /^link inherits: /m);
  });
  // REQ-01756-1: one painter, its form and every property from the look; the node kinds' differences are the core's rules
  // @verifies VER-01756-1
  test("one painter draws every form from its look, an interface's included", () => {
    const forms = { frame: { shape: 'round', fill: 'PKG', stroke: 'LINE', text: 'MUTED', accent: 'MUTED' },
      box: { shape: 'round', fill: 'PANEL', stroke: 'RULE', text: 'FG', accent: 'MUTED' }, port: { shape: 'square', fill: 'PANEL', stroke: 'LINE', text: 'FG', accent: 'MUTED' } };
    const colour = (v: string) => (v[0] === '#' ? v : `token:${v}`);
    const kindOf = (id: string) => scene.nodes[at(id)][1] as string;
    // the core's layer gives each kind its form: the package a frame, the class a box, the interface a port
    const formOf = (id: string) => painter.styleOf(nodeLook(id).look, forms, colour).form;
    for (const id of ids) {
      const k = kindOf(id);
      assert.equal(formOf(id), { package: 'frame', module: 'frame', unit: 'box', interface: 'port', row: '' }[k], `${id} (${k})`);
    }
    const iface = ids.find((id) => kindOf(id) === 'interface')!;
    const port = painter.styleOf(nodeLook(iface).look, forms, colour);
    assert.equal(port.italic, true);
    assert.equal(port.badge, 'none');
    assert.equal(port.shape, 'square');
    // what no rule sets is the form's: a look of a form alone
    const by = (o: Record<string, string>): Look => Object.fromEntries(Object.entries(o).map(([p, v]) => [p, { v, r: 0, f: -1 }]));
    assert.deepEqual(painter.styleOf(by({ draw: 'box' }), forms, colour), { form: 'box', shape: 'round', fill: 'PANEL', stroke: 'RULE', text: 'FG',
      accent: 'MUTED', dash: null, italic: false, bold: null, dim: false, letter: '', badge: 'letter' });
    // every property works on every form, an interface's as a class's
    const all = { fill: '#111111', stroke: 'bad', text: '#222222', accent: 'hue-3', dash: '5 4', italic: 'yes', bold: 'no', dim: 'yes', letter: 'Q', shape: 'pill', badge: 'letter' };
    for (const form of ['frame', 'box', 'port'])
      assert.deepEqual(painter.styleOf(by({ draw: form, ...all }), forms, colour), { form, shape: 'pill', fill: '#111111', stroke: 'token:bad', text: '#222222',
        accent: 'token:hue-3', dash: [5, 4], italic: true, bold: 'no', dim: true, letter: 'Q', badge: 'letter' }, form);
    assert.deepEqual(painter.styleOf(by({ draw: 'port', dash: 'none' }), forms, colour).dash, []);
    // corners: round is the form's radius, square none, a pill as round as the box lets it
    assert.equal(painter.cornerOf('round', 100, 40, 6), 6);
    assert.equal(painter.cornerOf('square', 100, 40, 6), 0);
    assert.equal(painter.cornerOf('pill', 100, 40, 6), 20);
    // the page paints by form, never by the node's kind
    const draw = page.slice(page.indexOf('// ---- the one painter (DS-1338'), page.indexOf('// ---- the one painter: end ----'));
    assert.ok(draw.length > 0, 'the page marks its painter');
    assert.doesNotMatch(draw, /\.kind\s*[!=]==/, 'no branch by node kind');
    assert.match(page, /FORM_ORDER\.forEach\(f=>ORDER\.forEach/);
    assert.doesNotMatch(page, /\bBASE_FAR\b/, 'one mechanism of badges');
  });

  // @verifies VER-01756-1
  test("a relation's badge names its far end on its source's header and draw badge draws no arrow", () => {
    const by = (o: Record<string, string>): Look => Object.fromEntries(Object.entries(o).map(([p, v]) => [p, { v, r: 0, f: -1 }]));
    const box: Record<string, string> = { A: 'm', B: 'm', C: 'n', D: 'n' };
    const links = [{ from: 'A', to: 'C', look: by({ badge: '\u25c1' }) }, { from: 'A', to: 'B', look: by({ badge: '\u25c1' }) },
      { from: 'A', to: 'D', look: by({ badge: '\u25c1' }) }, { from: 'A', to: 'B', look: by({ draw: 'badge' }) },
      { from: 'B', to: 'C', look: by({ badge: 'none' }) }, { from: 'B', to: 'D', look: null }];
    const got = painter.badgesOf(links, looks.lk as never, (id) => box[id], (id) => id, (id) => id.toLowerCase());
    // far ends only, unless drawn as a badge; one word for its names, in the order the relations come
    assert.deepEqual(got, { A: [{ word: '\u25c1', names: ['c', 'd'] }, { word: '\u2192', names: ['b'] }] });
    assert.equal(painter.badgeLine(got.A), ' \u25c1 c, d \u2192 b');
    assert.equal(painter.badgeLine(undefined), '');
    // drawn as its badge: not at rest, never lit
    const design = L.rules.findIndex((r) => r.layer === 'design');
    assert.equal(looks.drawAtRest({ draw: { v: 'badge', r: design, f: -1 } }, true, L.rules), false);
    assert.equal(looks.lightsUp({ draw: { v: 'badge', r: design, f: -1 } }, 'touch', L.rules, true), false);
    // the far inheritance the header named is the core's rule
    const coreStyle = readFileSync(join(ROOT!, 'viewer', 'core.style'), 'utf8');
    assert.match(coreStyle, /^link inherits\|realises: badge \u25c1$/m);
  });
  // DS-1339, REQ-01757-1: the agent's highlights go as rules of its layer, resolved again by the core, the boxes kept
  // @verifies VER-01757-1
  test("the agent's highlights are rules of the agent's layer and win over every other layer", async () => {
    const idsOf = (id: string) => (id === 'REQ-1' ? ['shop.pay::Card', 'shop.cart::Cart'] : [id]);
    const rules = channel.agentLayer([{ id: 'REQ-1', tone: 'set-2' }, { id: 'shop.pay::Card', tone: 'bad' }], idsOf, channel.TONES, looks.quoteId);
    assert.equal(rules, 'id shop.pay::Card: highlight #ffd166\nid shop.cart::Cart: highlight #ffd166\nid shop.pay::Card: highlight bad');
    const t = await viewer();
    const look = (id: string) => t.N[id].look;
    // a highlight the design writes is drawn the same: the card, ok
    assert.deepEqual([...channel.hilitesOf(t.ORDER, [], look, null)], [['shop.pay::Card', 'ok']]);
    const boxes = t.ORDER.map((id) => [t.N[id].x, t.N[id].y, t.N[id].w, t.N[id].h]);
    t.agent.rules = rules;
    assert.deepEqual(t.v.layersNow(), { agent: rules, reader: '' });
    assert.equal(await t.v.restyle(), true);
    // the agent's later rule wins over the design's, and its trace says the agent's layer
    assert.equal(looks.lk(t.N['shop.pay::Card'], 'highlight', ''), 'bad');
    const trace = looks.traceOf(t.N['shop.pay::Card'].look!, t.LOOKS!.rules, () => '');
    assert.deepEqual(trace.find((x) => x.property === 'highlight'),
      { property: 'highlight', value: 'bad', from: 'agent · id shop.pay::Card' });
    // the same looks the native placer resolves for that ask, and the boxes where they were: nothing placed again
    const a = answers.find((x) => JSON.stringify(x.ask) === JSON.stringify({ layers: { agent: rules, reader: '' } }))!;
    const La = looks.looksOf(a.looks);
    t.ORDER.forEach((id, i) => assert.deepEqual(t.N[id].look, La.sets[a.looks.nodes[i]] || null, id));
    assert.deepEqual(t.ORDER.map((id) => [t.N[id].x, t.N[id].y, t.N[id].w, t.N[id].h]), boxes);
    // the agent's first, in the order it named them, then the rest; a page that cannot ask lays the agent's over the looks
    assert.deepEqual([...channel.hilitesOf(t.ORDER, ['shop.pay::Card', 'shop.cart::Cart'], look, null)],
      [['shop.pay::Card', 'bad'], ['shop.cart::Cart', '#ffd166']]);
    const fresh = await viewer();
    assert.deepEqual([...channel.hilitesOf(fresh.ORDER, ['shop.cart::Cart'], (id) => fresh.N[id].look, new Map([['shop.cart::Cart', 'you']]))],
      [['shop.cart::Cart', 'you'], ['shop.pay::Card', 'ok']]);
  });

  // @verifies VER-01757-1
  test("a note of the annotations' list leaves the look as it is", async () => {
    // the live channel tells a page its notes and its highlights together; only the highlights become rules
    const told = { notes: [{ id: 'shop.cart::Cart', text: 'look here', tone: 'info', seen: false }], highlights: [] as { id: string; tone?: string }[] };
    const t = await viewer();
    const before = t.ORDER.map((id) => t.N[id].look);
    t.agent.rules = channel.agentLayer(told.highlights, (id) => [id], channel.TONES, looks.quoteId);
    assert.equal(t.agent.rules, '');
    assert.deepEqual(t.v.layersNow(), { reader: '' });
    assert.equal(await t.v.restyle(), true);
    assert.deepEqual(t.ORDER.map((id) => t.N[id].look), before);
    assert.equal(channel.notesOf(t.ORDER, (id) => t.N[id].look).size, 0);
    // a note of the style, a rule the agent writes, is a look: its text beside its node
    t.agent.rules = 'id shop.cart::Cart: note "look here"';
    assert.equal(await t.v.restyle(), true);
    assert.deepEqual([...channel.notesOf(t.ORDER, (id) => t.N[id].look)], [['shop.cart::Cart', 'look here']]);
  });
  // DS-1355, REQ-01759-2: a panel of artefacts paints each artefact class by the look the core resolved for it
  // @verifies VER-01759-2
  test("a panel's artefacts take the letter, chip and colour of their class's look", () => {
    const order = looks.artefactLook(L, 'order')!;
    // the tool's letter and chip, the design's colour over the tool's
    assert.deepEqual([order.letter.v, order.chip.v, order.accent.v], ['O', 'ORD', '#c0392b']);
    assert.deepEqual(looks.traceOf(order, L.rules, () => '').find((t) => t.property === 'accent'),
      { property: 'accent', value: '#c0392b', from: 'design · kind order (design/style.ds:6)' });
    const panel = { color: 'warn' };
    assert.deepEqual(['order', 'refund', 'receipt'].map((k) => looks.artefactColour(L, k, panel)), ['#c0392b', 'var(--warn)', 'var(--r-uses)']);
    assert.equal(looks.artefactLook(L, 'receipt')!.letter.v, 'T');
    // a scene the core resolved no looks for keeps the page's own colours
    assert.equal(looks.artefactLook(null, 'order'), null);
    assert.equal(looks.artefactColour(null, 'order', panel), 'var(--warn)');
    assert.equal(looks.artefactColour(null, 'order', undefined), '');
  });
});
