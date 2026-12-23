// The viewer's routes in a Worker (DS-1216), taken from viewer/scene.html as it ships: the queue that routes outside the
// frame (DS-496) hands each pair to a Worker when the page can start one, and draws again as the answers come, so no
// route runs on the page's thread. The Worker is the page's own: routeWorkerSource() is the route's functions as their
// source, and a stand-in Worker here runs exactly that text, answering when the test lets it.
// Run by vitest from the viewer-js job (DS-1097): ROOT is the source tree.
// @verifies VER-01618-1
import { describe, test } from 'vitest';
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { join } from 'node:path';
import { routingScene, type Node } from './routing-scene';

const root = process.env.ROOT;
assert.ok(root, 'ROOT is set');
const page = readFileSync(join(root, 'viewer', 'scene.html'), 'utf8');
const part = (name: string): string => {
  const from = page.indexOf(`// ---- ${name} (`);
  const to = page.indexOf(`// ---- ${name}: end ----`);
  assert.ok(from >= 0 && to > from, `the viewer marks the part: ${name}`);
  return page.slice(from, to);
};
type Point = [number, number];
const pinned = JSON.parse(readFileSync(join(__dirname, 'routing-pinned.json'), 'utf8')) as { pairs: [string, string][]; routes: (Point[] | null)[] };

// a stand-in Worker: it keeps what it is sent and, when the test lets it, runs the page's worker source over it
class StandIn {
  static made: StandIn[] = [];
  inbox: unknown[] = []; dead = false; onmessage: ((e: { data: unknown }) => void) | null = null; onerror: (() => void) | null = null;
  private handle: (e: { data: unknown }) => void;
  constructor(url: string) {
    const out: unknown[] = [];
    this.handle = new Function('postMessage', `let onmessage; ${blobs.get(url)}; return onmessage;`)((m: unknown) => out.push(m));
    this.answer = () => { const asks = this.inbox.splice(0); asks.forEach((m) => this.handle({ data: m })); out.splice(0).forEach((m) => this.onmessage!({ data: m })); return asks.length; };
    StandIn.made.push(this);
  }
  answer: () => number;
  postMessage(m: unknown) { this.inbox.push(structuredClone(m)); }
  terminate() { this.dead = true; }
}
const blobs = new Map<string, string>();
class StandInBlob { text: string; constructor(parts: string[]) { this.text = parts.join(''); } }
const StandInURL = { createObjectURL: (b: StandInBlob) => { const u = `blob:${blobs.size + 1}`; blobs.set(u, b.text); return u; } };

// a viewer of the routing scene with both parts; worker: a Worker the page can start, or none
const viewer = (worker: boolean, now: () => number = () => 0) => {
  StandIn.made = [];
  const sc = routingScene();
  let redraws = 0, timers: (() => void)[] = [];
  const env: Record<string, unknown> = {
    N: sc.N, BOXES: sc.BOXES, anc: sc.anc, obstaclesFor: sc.obstaclesFor, ROUTES: new Map(), showPriv: true, routeMargin: 10,
    loop: () => { redraws++; }, setTimeout: (f: () => void) => { timers.push(f); return timers.length; },
    performance: { now }, Worker: worker ? StandIn : undefined, Blob: StandInBlob, URL: StandInURL,
  };
  const names = Object.keys(env);
  const v = new Function(...names, `${part('routes outside the frame')}\n${part('a route around the boxes')}
    return { routed, drainRoutes, frame: () => { WANTED = new Set(); }, forget: () => { ROUTES = new Map(); }, cache: () => ROUTES };`)(
    ...names.map((n) => env[n])) as {
      routed: (a: Node, b: Node) => Point[] | null | undefined; drainRoutes: () => void; frame: () => void; forget: () => void; cache: () => Map<string, unknown> };
  const ask = (k: number) => v.routed(sc.N[pinned.pairs[k][0]], sc.N[pinned.pairs[k][1]]);
  const timer = () => { const t = timers; timers = []; t.forEach((f) => f()); };
  return { v, ask, timer, sc, redraws: () => redraws, worker: () => StandIn.made[0] };
};

describe('the routes in a Worker', () => {
  test('with a Worker the drain routes nothing on the page: each pair goes to the Worker once, and an answer draws again', () => {
    const t = viewer(true);
    pinned.pairs.forEach((_, k) => assert.equal(t.ask(k), undefined, 'not routed in the frame'));
    t.ask(0);
    t.timer();
    assert.equal(t.v.cache().size, 0, 'nothing routed on the page');
    assert.equal(t.worker().inbox.length, pinned.pairs.length, 'every pair asked once');
    t.v.drainRoutes();
    assert.equal(t.worker().inbox.length, pinned.pairs.length, 'a pair waiting for its answer is not asked again');
    assert.equal(t.worker().answer(), pinned.pairs.length);
    assert.equal(t.redraws(), pinned.pairs.length, 'each answer draws again');
  });

  test('the lines the Worker draws are the ones route() draws on the page', () => {
    const t = viewer(true);
    pinned.pairs.forEach((_, k) => t.ask(k));
    t.timer(); t.worker().answer();
    pinned.pairs.forEach((p, k) => assert.deepEqual(t.ask(k), pinned.routes[k], p.join(' to ')));
  });

  test('an answer for a cache the page has since forgotten is dropped, and the pair asked again is answered anew', () => {
    // the boxes in the way are hidden while the Worker routes: the pair keeps its key, its route changes
    const hideOthers = (sc: ReturnType<typeof routingScene>) => {
      const [a, b] = pinned.pairs[0];
      Object.values(sc.N).forEach((n) => { if (n.kind === 'unit' && n.id !== a && n.id !== b) n.hidden = true; });
    };
    const bare = viewer(false); hideOthers(bare.sc);
    bare.ask(0); bare.timer();
    const after = bare.ask(0);
    assert.notDeepEqual(after, pinned.routes[0], 'with the boxes hidden the pair is routed otherwise');
    const t = viewer(true);
    t.ask(0); t.timer();
    hideOthers(t.sc); t.v.forget();     // the layout changed while the Worker was routing
    t.v.frame(); t.ask(0); t.timer();   // the next frame draws the pair again: asked anew, not held by the old ask
    assert.equal(t.worker().inbox.length, 2);
    t.worker().answer();
    assert.equal(t.redraws(), 1, 'only the new answer draws');
    assert.deepEqual(t.ask(0), after, 'the line of the layout as it is now');
  });

  test('a Worker that fails hands its pairs back, and the page routes them a slice at a time as it does without one', () => {
    const t = viewer(true);
    pinned.pairs.forEach((_, k) => t.ask(k));
    t.timer();
    t.worker().onerror!();
    assert.ok(t.worker().dead, 'the failed Worker is ended');
    while (t.v.cache().size < pinned.pairs.length) t.timer();
    pinned.pairs.forEach((p, k) => assert.deepEqual(t.ask(k), pinned.routes[k], p.join(' to ')));
  });

  test('asking the Worker is sliced too: a drain asks for a few milliseconds and leaves the rest to the next', () => {
    let clock = 0;
    const t = viewer(true, () => (clock += 3));   // every look at the clock costs 3 ms
    pinned.pairs.forEach((_, k) => t.ask(k));
    t.timer();
    const first = t.worker().inbox.length;
    assert.ok(first > 0 && first < pinned.pairs.length, `one drain asked ${first} of ${pinned.pairs.length}`);
    while (t.worker().inbox.length < pinned.pairs.length) t.timer();
    assert.equal(t.worker().inbox.length, pinned.pairs.length, 'the next drains ask the rest, each once');
  });

  test('without a Worker the page routes the pairs itself, the same lines', () => {
    const t = viewer(false);
    pinned.pairs.forEach((_, k) => t.ask(k));
    while (t.v.cache().size < pinned.pairs.length) t.timer();
    pinned.pairs.forEach((p, k) => assert.deepEqual(t.ask(k), pinned.routes[k], p.join(' to ')));
  });
});
