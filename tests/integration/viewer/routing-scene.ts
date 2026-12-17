// The scene the routing tests route over (DS-1249), the same for the test and for the script that pinned its routes:
// a package holding two modules of boxes laid on a jittered grid (seeded), so that hardly two box edges share a line,
// as in a laid-out design; and the pairs routed, inside one module and across the two.
export type Node = { id: string; kind: string; parent: string | null; x: number; y: number; w: number; h: number; hidden?: boolean };

export const routingScene = () => {
  let seed = 7;
  const rnd = () => ((seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648);
  const N: Record<string, Node> = { p: { id: 'p', kind: 'package', parent: null, x: 0, y: 0, w: 2600, h: 1200 } };
  const module = (id: string, x0: number, count: number, side: number) => {
    N[id] = { id, kind: 'module', parent: 'p', x: x0, y: 20, w: 40 + side * 230, h: 40 + Math.ceil(count / side) * 170 };
    for (let k = 0; k < count; k++) {
      N[`${id}${k}`] = { id: `${id}${k}`, kind: 'unit', parent: id, x: x0 + 20 + (k % side) * 230 + Math.round(rnd() * 40),
        y: 40 + Math.floor(k / side) * 170 + Math.round(rnd() * 40), w: 110 + Math.round(rnd() * 60), h: 60 + Math.round(rnd() * 40) };
    }
  };
  module('a', 20, 24, 5);
  module('b', 1300, 12, 4);
  const pairs: [string, string][] = [];
  for (let k = 0; k < 24; k++) pairs.push([`a${k}`, `a${(k * 7 + 5) % 24}`]);
  for (let k = 0; k < 12; k++) pairs.push([`a${(k * 5) % 24}`, `b${(k * 7) % 12}`]);
  for (let k = 0; k < 6; k++) pairs.push([`b${k}`, `b${11 - k}`]);
  const BOXES = Object.keys(N);
  const anc = (id: string) => { const a: string[] = []; let n: Node | undefined = N[id]; while (n) { a.push(n.id); n = n.parent ? N[n.parent] : undefined; } return a; };
  // what route() asks for its obstacles, as the viewer answers it: every box shown that is not on either chain and
  // sits in one of them (or at the top)
  const obstaclesFor = (A: Node, B: Node) => { const chain = new Set([...anc(A.id), ...anc(B.id)]);
    return BOXES.map((id) => N[id]).filter((o) => !o.hidden && !chain.has(o.id) && (!o.parent || chain.has(o.parent))); };
  return { N, BOXES, anc, obstaclesFor, pairs: pairs.filter(([x, y]) => x !== y) };
};
