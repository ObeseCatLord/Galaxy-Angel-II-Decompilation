"""ee_scream_emitters.py <disc> <enqueue-addr> <sync-addr> <out.tsv>: static count of the game's SCREAM client call sites per command id.

The EE side of SCREAM (scream.c in the game ELF) queues commands through one function (a0 = command id, constant at the call
site) and runs synchronous ones through another; both addresses are given on the command line (zettai: 0x25c990 and
0x25c7f0, found from the batch flush that calls sceSifCallRpc(fno 50), see docs).  Also lists direct sceSifCallRpc sites whose a1
(function number) is a constant.  Uses T1's ELF loader read-only."""
import collections
import json
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
import ga2bin   # noqa: E402


def const_of(w, i, reg, n=14):
    d = w[i + 1]
    if (d >> 26) in (9, 13) and ((d >> 16) & 31) == reg and ((d >> 21) & 31) == 0:
        return d & 0xffff
    for j in range(i - 1, max(0, i - n), -1):
        x = w[j]
        op, rt, rs = x >> 26, (x >> 16) & 31, (x >> 21) & 31
        if op in (9, 13) and rt == reg and rs == 0:
            return x & 0xffff
        if op in (9, 13, 15) and rt == reg:
            return None
        if op == 0 and (x & 63) in (33, 37, 45) and ((x >> 11) & 31) == reg:
            return None
    return None


def main():
    disc, enq, syn, out = sys.argv[1:5]
    enq, syn = int(enq, 16), int(syn, 16)
    e = ga2bin.Elf(disc)
    w, ta = e.words, e.ta
    cnt = collections.defaultdict(lambda: [0, 0, 0])
    sites = collections.defaultdict(list)
    call = None
    for b in json.load(open(os.path.join(ga2bin.S, 'configs', 'sdk-bindings.json' if disc == 'zettai' else 'sdk-bindings-%s.json' % disc)))['bindings']:
        if b['name'] == 'sceSifCallRpc':
            call = int(b['address'], 16)
    for i in range(len(w) - 1):
        x = w[i]
        if x >> 26 != 3:
            continue
        t = (x & 0x3ffffff) << 2
        if t in (enq, syn):
            c = const_of(w, i, 4)
            if c is not None and c < 71:
                cnt[c][0 if t == enq else 1] += 1
                sites[c].append('%x' % (ta + 4 * i))
        elif t == call:
            c = const_of(w, i, 5)
            if c is not None and c < 71:
                cnt[c][2] += 1
                sites[c].append('%x(rpc)' % (ta + 4 * i))
    # wrapper = function containing the site (nearest preceding 'addiu sp,sp,-N'); external callers = jal sites elsewhere
    jal_to = collections.defaultdict(list)
    for i in range(len(w)):
        if w[i] >> 26 == 3:
            jal_to[(w[i] & 0x3ffffff) << 2].append(ta + 4 * i)

    def func_start(a):
        i = (a - ta) // 4
        while i > 0 and not ((w[i] >> 16) == 0x27bd and (w[i] & 0x8000)):
            i -= 1
        return ta + 4 * i
    lib = (min(func_start(int(x.split('(')[0], 16)) for c in sites for x in sites[c]) if sites else 0,
           max(int(x.split('(')[0], 16) for c in sites for x in sites[c]) + 0x400 if sites else 0)
    with open(out, 'w') as f:
        f.write('cmd\tqueued_sites\tsync_sites\tdirect_rpc_sites_with_that_fno\twrapper\tcallers_outside_client\tsites\n')
        for c in range(71):
            ws = sorted({func_start(int(x.split('(')[0], 16)) for x in sites[c] if not x.endswith('(rpc)')})
            ext = sorted({a for wf in ws for a in jal_to.get(wf, []) if not lib[0] <= a < lib[1]})
            f.write('%d\t%d\t%d\t%d\t%s\t%d\t%s\n' % (c, cnt[c][0], cnt[c][1], cnt[c][2], ','.join('%x' % x for x in ws[:3]), len(ext),
                                                       ' '.join(sites[c][:6])))


if __name__ == '__main__':
    main()
