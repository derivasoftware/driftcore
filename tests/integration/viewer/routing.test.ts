// The viewer's route around the boxes (DS-1249), taken from viewer/scene.html as it ships: its search keeps its cost and
// its step before in arrays reused between routes, and its open steps in a heap, where it kept two Maps and a tree over
// the list. The map must not tell: the lines are the ones route() drew before (pinned from driftcore v0.3.0 over the
// same scene, routing-pinned.json), and a route does not depend on the routes before it.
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

// a viewer of the scene: the part, with what it calls stood in for as the page answers it, and a cache of its own
const viewer = () => {
  const sc = routingScene(), ROUTES = new Map<string, Point[] | null>();
  const keyOf = part('routes outside the frame').match(/function routeKey\(A,B\)\{.*\}/)?.[0];
  assert.ok(keyOf, 'routeKey is in the queue part');
  const { route } = new Function('N', 'BOXES', 'anc', 'obstaclesFor', 'ROUTES', 'showPriv', 'routeMargin',
    `${keyOf}\n${part('a route around the boxes')}; return { route };`)(sc.N, sc.BOXES, sc.anc, sc.obstaclesFor, ROUTES, true, 10) as
    { route: (a: Node, b: Node) => Point[] | null };
  return { route: (a: string, b: string) => route(sc.N[a], sc.N[b]) };
};

describe('a route around the boxes', () => {
  test('every pair is drawn on the line route() drew before its search was kept in arrays and a heap', () => {
    const v = viewer();
    assert.equal(pinned.pairs.length, 42);
    pinned.pairs.forEach(([a, b], k) => assert.deepEqual(v.route(a, b), pinned.routes[k], `${a} to ${b}`));
  });

  test('a route does not depend on the routes before it: routed in the reverse order, each pair is drawn the same', () => {
    const v = viewer();
    const back = [...pinned.pairs.keys()].reverse();
    back.forEach((k) => assert.deepEqual(v.route(...pinned.pairs[k]), pinned.routes[k], pinned.pairs[k].join(' to ')));
  });

  test('a route alone, in a viewer that routed nothing before, is drawn the same as in a busy one', () => {
    pinned.pairs.forEach(([a, b], k) => assert.deepEqual(viewer().route(a, b), pinned.routes[k], `${a} to ${b}`));
  });
});
