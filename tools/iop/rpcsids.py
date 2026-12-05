"""rpcsids.py <MODULES dir>: for every IRX, the SIF RPC server ids it registers (sceSifRegisterRpc = sifcmd #17) and
the callback entry it passes (a2), from a backward constant walk at each call site, plus its imports/exports."""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from iop.irx import Irx            # noqa: E402
from iop.funcs import Module       # noqa: E402
from iop import mips               # noqa: E402


def scan(path):
    irx = Irx(path)
    mod = Module(irx, False)
    out = []
    for f in mod.fns:
        val = {}
        for i, w in enumerate(f.words):
            a = f.start + 4 * i
            op = w >> 26
            rs, rt = (w >> 21) & 31, (w >> 16) & 31
            if op == 15:
                val[rt] = (w & 0xffff) << 16
            elif op == 13 and rs in val:
                val[rt] = val[rs] | (w & 0xffff)
            elif op == 9 and rs in val:
                val[rt] = (val[rs] + mips.sx16(w & 0xffff)) & 0xffffffff
            elif op == 9 and rs == 0:
                val[rt] = mips.sx16(w & 0xffff) & 0xffffffff
            elif op == 3:
                t = (w & 0x3ffffff) << 2
                if mod.stub.get(t) == ('sifcmd', 17):
                    cb = val.get(6)
                    out.append(dict(site=a, sid=val.get(5), cb_reloc=cb, func=f.start))
                val = {}
            elif op in (0,) and w != 0:
                val.pop((w >> 11) & 31, None)
            elif op in mips.LOADS or op in (8, 10, 11, 12, 14):
                val.pop(rt, None)
    return irx, mod, out


if __name__ == '__main__':
    d = sys.argv[1]
    for n in sorted(os.listdir(d)):
        irx, mod, sites = scan(os.path.join(d, n))
        libs = sorted({t[1] for t in mod.tables if t[0] == 'import'})
        exps = [t[1] for t in mod.tables if t[0] == 'export']
        print('%-14s name=%-16s exports=%s sifcmd_register_sites=%s' % (
            n, irx.mod_name or '-', exps, ['sid=%s@%x' % (('0x%08x' % s['sid']) if s['sid'] is not None else '?', s['site']) for s in sites]))
