// The walkthroughs the viewer plays, decoded (DS-1097): the part of viewer/walkplayer.js that decodes them, taken as it
// ships, over the shop the core describes (tests/fixtures/viewer/shop.scene.json). Run by vitest from the viewer-js job
// and ctest: ROOT is the source tree.
// @verifies VER-01533-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';

const ROOT = process.env.ROOT;
assert.ok(ROOT, 'ROOT is set');
const js = readFileSync(join(ROOT, 'viewer', 'walkplayer.js'), 'utf8');
const from = js.indexOf('// ---- the walkthroughs, decoded (');
const to = js.indexOf('// ---- the walkthroughs, decoded: end ----');
assert.ok(from >= 0 && to > from, 'the mode marks the part that decodes the walkthroughs');
type Scene = any;
const walkDecode = new Function(`${js.slice(from, to)}\nreturn walkDecode;`)() as (raw: unknown) => Scene[];
const raw = (): Scene => JSON.parse(readFileSync(join(ROOT, 'tests', 'fixtures', 'viewer', 'shop.scene.json'), 'utf8'));

describe('the walkthroughs the viewer plays', () => {
  test('each step comes with its diagram by name and what it lights by identity, in the order written', () => {
    const walks = walkDecode(raw());
    assert.deepEqual(walks.map((w) => [w.name, w.title]), [['tour', 'The checkout']]);
    const [cart, paying] = walks[0].steps;
    assert.deepEqual([cart.title, cart.diagram, cart.focus, cart.highlight, cart.at, cart.text],
      ['The cart', 'overview', ['shop::Cart'], ['shop::Cart::checkout'], 'shop::Cart', 'A cart holds lines and charges once.']);
    assert.deepEqual([paying.title, paying.focus, paying.highlight, paying.at], ['Paying', [], ['shop::IPayment'], 'shop::IPayment']);
  });

  test('a step that replays a behaviour names it as the tours do; one that replays none names none', () => {
    const [cart, paying] = walkDecode(raw())[0].steps;
    assert.equal(cart.behaviour, '');
    assert.equal(paying.behaviour, 'shop::Cart::checkout');
  });

  test('a scene with no walkthrough has none to play', () => {
    const r = raw();
    delete r.walkthroughs;
    assert.deepEqual(walkDecode(r), []);
    assert.deepEqual(walkDecode(null), []);
  });
});
