#!/usr/bin/env python3
"""heldout.py: how good is the fuzzy stage at finding functions it was not told about?

Runs the hash passes, hides a random fraction of the clusters that span all five discs (their members become
unmatched), runs the fuzzy propagation and compares with the hidden truth.  The hidden bodies are identical across
discs (that is why the hash passes found them), so the body features are optimistic; the callee/caller/neighbour
context is what is being tested.  A second variant ("context only") blanks every body feature (strings, constants,
opcode grams, hash class, size, stack) to measure how far the call graph, link order and tables alone go.

    python3 -I D/tools/tests/heldout.py [--fraction 0.10] [--seed 1] [--thresholds 0.5 0.6 0.7] [--json out.json]
"""
import argparse
import json
import os
import random
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import match as M  # noqa: E402


def run(world, base_edges, hidden, thresh, margin, ctx, blind):
    cl = M.Clusters(world)
    for a, b, kind, sc in base_edges:
        if a in hidden or b in hidden:
            continue
        cl.link(a, b, kind, sc)
    saved = dict(M.Scorer.W)
    if blind:
        for k in ('strs', 'const', 'gram', 'hashed', 'size', 'stack'):
            M.Scorer.W[k] = 0.0
    try:
        tabs = M.Tables(world, cl)
        hist = M.propagate(world, cl, thresh, margin, ctx, tables=tabs)
    finally:
        M.Scorer.W.update(saved)
    return cl, hist


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--fraction', type=float, default=0.10)
    ap.add_argument('--seed', type=int, default=1)
    ap.add_argument('--thresholds', type=float, nargs='+', default=[0.5, 0.6, 0.7])
    ap.add_argument('--margin', type=float, default=0.06)
    ap.add_argument('--ctx', type=float, default=0.40)
    ap.add_argument('--json', default=None)
    ap.add_argument('--blind', action='store_true', help='context-only scoring')
    args = ap.parse_args()
    world = M.World(quiet=True)
    cl0 = M.Clusters(world)
    for attr, kind in (('raw', 'raw'), ('norm2', 'norm2'), ('norm1', 'norm1')):
        M.hash_pass(world, cl0, attr, kind)
    full = [r for r in cl0.mem if len(cl0.mem[r]) == 5 and world.all[cl0.mem[r]['zettai']].ninstr >= 6]
    rnd = random.Random(args.seed)
    rnd.shuffle(full)
    test = full[:int(len(full) * args.fraction)]
    truth = {}
    hidden = set()
    for r in test:
        for d, g in cl0.mem[r].items():
            truth[g] = r
            hidden.add(g)
    print(f'{len(full)} five-disc clusters (>= 6 instructions); hiding {len(test)} ({len(hidden)} functions)', flush=True)
    res = {'hidden_clusters': len(test), 'hidden_functions': len(hidden), 'seed': args.seed, 'runs': []}
    for th in args.thresholds:
        cl, hist = run(world, cl0.edges, hidden, th, args.margin, args.ctx, args.blind)
        good = bad = 0
        for a, b, kind, sc in cl.edges:
            if kind != 'fuzzy' or not (a in hidden or b in hidden):
                continue
            if a in hidden and b in hidden and truth[a] == truth[b]:
                good += 1
            else:
                bad += 1
        pairs = rec = 0
        for r in test:
            m = list(cl0.mem[r].values())
            for i in range(len(m)):
                for j in range(i + 1, len(m)):
                    pairs += 1
                    if cl.find(m[i]) == cl.find(m[j]):
                        rec += 1
        full_rec = sum(1 for r in test if len({cl.find(g) for g in cl0.mem[r].values()}) == 1)
        row = dict(thresh=th, margin=args.margin, ctx=args.ctx, blind=args.blind, rounds=hist, links_touching_hidden=good + bad,
                   correct=good, wrong=bad, precision=round(good / max(1, good + bad), 4),
                   pair_recall=round(rec / pairs, 4), clusters_fully_recovered=round(full_rec / len(test), 4))
        print(json.dumps(row), flush=True)
        res['runs'].append(row)
    if args.json:
        with open(args.json, 'w') as f:
            json.dump(res, f, indent=1)


if __name__ == '__main__':
    main()
