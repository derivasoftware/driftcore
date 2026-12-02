#!/usr/bin/env python3
"""Writes the seed corpus of the memory module's libFuzzer targets (MEMORY-TEST-CATALOGUE.md section 8, P2).

Each seed is a scenario written as steps a reader can follow, encoded as the targets read them
(tests/support/Property.hpp, fuzz()): seven bytes a step, the kind and three 16-bit little-endian numbers; the kind
byte's top two bits, when set, make that step's first, second or third block request fail (none here). A kind is
its index in the driver's Kind enum, so the names below follow each driver's enum in order; a driver that gains a kind
adds it last and this file with it, and the seeds are written again (python3 make_corpus.py).

The scenarios start the fuzzer where the defects hide: an argument of the type's own (rows, text, itself) at the
relocation edge, the word edges of a set, a refused build after a good one, copies and moves between operations.
"""
import os
import struct
import sys

KINDS = {
    "column": ["push", "push-own", "fill", "fill-own", "append", "append-own", "write", "reset", "copy", "move",
               "fresh", "reserve", "truncate"],
    "strings": ["intern-new", "intern-known", "intern-own", "find", "reset", "absorb", "absorb-self", "move", "fresh",
                "copy"],
    "csr": ["build", "build-reversed", "reset", "fresh", "bad-pair", "one-column", "two-lengths", "copy", "move"],
    "bitset": ["set", "clear", "test", "resize", "unite", "intersect", "subtract", "self", "equal", "copy", "move"],
}


def steps(*items):
    """(kind, a, b, c) tuples, a step each; ("repeat", n, [steps]) repeats a block."""
    out = []
    for item in items:
        if item[0] == "repeat":
            out += item[2] * item[1]
        else:
            out.append(item)
    return out


def s(kind, a=0, b=0, c=0):
    return (kind, a, b, c)


SEEDS = {
    "column": {
        # a block of one row, then its own rows pushed and appended as it fills: every push-own meets the edge
        "own-rows-at-the-edge": steps(s("fresh", 0), s("push", 1), ("repeat", 12, [s("push-own", 0), s("push-own", 7)]),
                                      s("append-own", 0, 400), s("fill-own", 3, 39)),
        # n copies of its own row, many times: a fill grows the block several times in one call
        "fill-own-many": steps(s("fresh", 1), s("push", 9), ("repeat", 10, [s("fill-own", 5, 39)])),
        # the whole column appended to itself, doubling it, again and again
        "append-whole-self": steps(s("fresh", 0), s("push", 3), ("repeat", 9, [s("append-own", 0, 65535)])),
        # truncate, grow again from its own rows, reserve, truncate to zero, write
        "truncate-and-regrow": steps(("repeat", 5, [s("fill", 11, 39)]), s("truncate", 10), s("append-own", 0, 9),
                                     s("reserve", 0, 150), s("truncate", 0), s("push", 2), s("push-own", 0),
                                     s("write", 0, 5)),
        # copies and moves between growths: the moved-from column is used again at once
        "copy-and-move": steps(s("fill", 1, 20), s("copy"), s("push-own", 3), s("move", 0, 4), s("push-own", 19),
                               s("copy"), s("move", 0, 8), s("append-own", 2, 30), s("reset"), s("push-own", 0)),
    },
    "strings": {
        # parts of its own texts interned while the blob grows
        "own-text-while-the-blob-grows": steps(("repeat", 8, [s("intern-new", 6, 0x3141)]),
                                               ("repeat", 30, [s("intern-own", 1, 2), s("intern-new", 5, 0x2718)])),
        # absorbs of another table half known, then of itself, then a reset and the same names again
        "absorb-and-reset": steps(("repeat", 6, [s("intern-new", 4, 0x1234)]), s("absorb", 3, 23, 0x77),
                                  s("absorb-self"), s("reset"), s("absorb", 1, 23, 0x77), s("absorb-self"),
                                  s("find", 2, 0, 0), s("find", 9, 9, 1)),
        # the empty text and texts with zero bytes and shared prefixes in a table of few slots
        "small-alphabet-collisions": steps(s("fresh", 0, 0), ("repeat", 40, [s("intern-new", 0, 0), s("intern-new", 1, 1),
                                                                            s("intern-new", 2, 0x11),
                                                                            s("intern-known", 3)])),
        # moves and copies between interns: the moved-from table interns again from id 0
        "copy-and-move": steps(("repeat", 5, [s("intern-new", 3, 0x55)]), s("copy", 1, 2), s("move"),
                               s("intern-own", 0, 1), s("copy", 2, 0), s("move"), s("intern-known", 2)),
    },
    "csr": {
        # every shape once, forward and reversed: no nodes, one node, all to one, self-loops, one node with many
        "every-shape": steps(*[s("build", shape + 16 * 7, 40, shape) for shape in range(16)],
                             *[s("build-reversed", shape + 16 * 3, 1500, shape) for shape in range(16)]),
        # a good build, then refused ones (a pair past the nodes, two lengths): the good one stays
        "refused-after-good": steps(s("build", 5 + 16 * 40, 300, 9), s("bad-pair", 30, 12, 1), s("two-lengths", 0, 3, 2),
                                    s("bad-pair", 0, 0, 2), s("build-reversed", 6 + 16 * 2, 3, 4), s("bad-pair", 49, 19, 0)),
        # one column as both ends, rebuilds smaller and larger, copies and moves between
        "one-column-copy-move": steps(s("one-column", 99, 299, 3), s("copy"), s("one-column", 0, 0, 1), s("move"),
                                      s("build", 7 + 16 * 299, 1999, 5), s("copy"), s("reset"), s("move"),
                                      s("one-column", 10, 40, 8)),
        "fresh-and-reset": steps(s("fresh", 0, 0), s("build", 1, 3, 0), s("reset"), s("build", 0, 0, 0), s("fresh", 7, 15),
                                 s("build-reversed", 4 + 16 * 100, 1999, 6)),
    },
    "bitset": {
        # sizes at the word edges (63, 64, 65, then larger), ids at the edges, algebra between the two sets
        "word-edges": steps(s("resize", 0, 3), s("set", 0, 2), s("set", 0, 4), s("set", 0, 0), s("set", 1, 6),
                            s("unite", 0), s("intersect", 1), s("subtract", 0), s("resize", 1, 2), s("set", 1, 2),
                            s("unite", 1), s("equal"), s("resize", 0, 1), s("set", 0, 2), s("self", 0, 0),
                            s("self", 0, 1), s("self", 0, 2), s("equal")),
        # a full set shrunk to a size inside a word, then filled again: no member may survive past the size
        "shrink-into-a-word": steps(s("resize", 0, 8 * 130 + 4), *[s("set", 0, 1 + 2 * i) for i in range(130)], s("resize", 0, 3),
                                    *[s("set", 0, 1 + 2 * i) for i in range(65)], s("equal")),
        # copies and moves between the two sets, by construction and by assignment, with changes after each
        "copy-and-move": steps(s("resize", 0, 8 * 200 + 4), s("set", 0, 5), s("copy", 0, 0), s("set", 1, 7),
                               s("equal"), s("copy", 1, 1), s("move", 0, 0), s("set", 0, 9), s("resize", 0, 2),
                               s("move", 1, 1), s("unite", 0), s("equal")),
        "size-zero": steps(s("resize", 0, 0), s("resize", 1, 0), s("unite", 0), s("self", 1, 2), s("equal"),
                           s("copy", 0), s("move", 1)),
    },
}


def encode(kinds, scenario):
    out = bytearray()
    for kind, a, b, c in scenario:
        out += struct.pack("<BHHH", kinds.index(kind), a & 0xFFFF, b & 0xFFFF, c & 0xFFFF)
    return bytes(out)


def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "corpus")
    for target, scenarios in SEEDS.items():
        folder = os.path.join(root, target)
        os.makedirs(folder, exist_ok=True)
        for name, scenario in scenarios.items():
            with open(os.path.join(folder, name), "wb") as f:
                f.write(encode(KINDS[target], scenario))
        with open(os.path.join(folder, "empty"), "wb"):
            pass  # no steps at all: a new object verified as it is
        # every kind once, in order: the decoder's whole range
        with open(os.path.join(folder, "every-kind"), "wb") as f:
            f.write(encode(KINDS[target], [(k, 3, 5, 7) for k in KINDS[target]]))
    return 0


if __name__ == "__main__":
    sys.exit(main())
