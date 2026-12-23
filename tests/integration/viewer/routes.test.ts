// The viewer's arrows routed outside the frame (DS-496): a pair the map draws before it is routed is drawn as an
// elbow, waits in a queue, and is routed between frames a few milliseconds at a time; route() itself is unchanged, so
// once the queue is empty the map is the one a frame that routed everything would draw. These tests run that part of
// the viewer, taken from viewer/scene.html as it ships, with route(), the clock, the timer and the redraw stood in for.
// Run by vitest from the viewer-js job (DS-1097): ROOT is the source tree.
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
type Box = { id: string; x: number; y: number; w: number; h: number };
type Point = [number, number];
type Queue = {
  routed: (a: Box, b: Box) => Point[] | undefined;
  drainRoutes: () => void;
  frame: () => void;            // a new frame: what it draws is wanted again from nothing, as drawLinks starts
  queued: () => number;
};

// the part, with what it calls stood in for: route() answers a fixed line and keeps it as the viewer's cache does,
// costing `cost` ms of the stood-in clock; setTimeout only records that a drain was asked for
const viewer = (cost = 1) => {
  const ROUTES = new Map<string, Point[]>();
  let clock = 0, timers = 0, redraws = 0;
  const computed: string[] = [];
  const env = {
    ROUTES, showPriv: true,
    route: (a: Box, b: Box): Point[] => {
      const key = q.key(a, b), pts: Point[] = [[a.x, a.y], [b.x, b.y]];
      clock += cost; computed.push(`${a.id}>${b.id}`); ROUTES.set(key, pts); return pts;
    },
    loop: () => { redraws++; },
    setTimeout: () => { timers++; return 1; },
    performance: { now: () => clock },
  };
  const names = Object.keys(env);
  const q = new Function(...names, `${part('routes outside the frame')}
    return { routed, drainRoutes, frame: () => { WANTED = new Set(); }, queued: () => RQ.size, key: routeKey };`)(
    ...names.map((n) => (env as Record<string, unknown>)[n])) as Queue & { key: (a: Box, b: Box) => string };
  return { q, ROUTES, computed, timers: () => timers, redraws: () => redraws };
};
const at = (id: string, x: number, y: number): Box => ({ id, x, y, w: 100, h: 40 });

describe('the arrows routed outside the frame', () => {
  test('a pair not routed yet is not routed in the frame: it answers nothing, so the map draws an elbow, and waits', () => {
    const v = viewer(), a = at('a', 0, 0), b = at('b', 300, 200);
    assert.equal(v.q.routed(a, b), undefined);
    assert.deepEqual(v.computed, [], 'nothing routed inside the frame');
    assert.equal(v.q.queued(), 1);
    assert.equal(v.timers(), 1, 'a drain asked for once');
    v.q.routed(a, b);
    assert.equal(v.q.queued(), 1, 'the same pair waits once');
    assert.equal(v.timers(), 1, 'and no second drain while one is pending');
  });

  test('between frames the queue routes each pair with route() as it is, and the map draws again with its line', () => {
    const v = viewer(), a = at('a', 0, 0), b = at('b', 300, 200);
    v.q.routed(a, b);
    v.q.drainRoutes();
    assert.deepEqual(v.computed, ['a>b']);
    assert.equal(v.redraws(), 1, 'one redraw once something was routed');
    assert.deepEqual(v.q.routed(a, b), [[0, 0], [300, 200]], 'the next frame draws the routed line, from the cache');
    assert.deepEqual(v.computed, ['a>b'], 'and does not route it again');
  });

  test('a drain stops after its slice of a few milliseconds and leaves the rest for the next one', () => {
    const v = viewer(3), boxes = Array.from({ length: 6 }, (_, i) => at(`b${i}`, 200 * i, 100));
    boxes.forEach((b) => v.q.routed(at('a', 0, 0), b));
    v.q.drainRoutes();
    assert.equal(v.computed.length, 3, 'three routes of 3 ms fill an 8 ms slice');
    assert.equal(v.q.queued(), 3);
    assert.equal(v.timers(), 2, 'the rest asked for in another drain');
    v.q.drainRoutes();
    assert.equal(v.q.queued(), 0);
    assert.equal(v.computed.length, 6);
  });

  test('a pair the last frame no longer drew, or one whose boxes moved, is dropped unrouted', () => {
    const v = viewer(), a = at('a', 0, 0), b = at('b', 300, 200), c = at('c', 600, 0);
    v.q.routed(a, b); v.q.routed(a, c);
    v.q.frame(); v.q.routed(a, b);   // the next frame draws a>b only
    b.x = 320;                       // and b has moved since it was asked for
    v.q.drainRoutes();
    assert.deepEqual(v.computed, [], 'neither is routed: a>c is no longer drawn, a>b no longer where it was');
    assert.equal(v.redraws(), 0, 'and nothing to draw again');
  });
});
