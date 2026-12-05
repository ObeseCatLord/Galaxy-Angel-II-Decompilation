"""dis.py <irx> [function-name-or-hex-address ...] [--debug]: annotated listing (relocs, imports, symbols)."""
import sys
from .irx import Irx, R_MIPS_26, R_MIPS_HI16, R_MIPS_LO16
from .funcs import Module
from . import mips


def listing(mod, f, names=None):
    out = []
    irx = mod.irx
    sym_at = {}
    for n, (v, s, t, b, sh) in irx.symbols.items():
        if sh == 2:
            sym_at.setdefault(v, n)
    for i, w in enumerate(f.words):
        a = f.start + 4 * i
        m, text, kind, tgt = mips.decode(w, a)
        note = ''
        r = irx.relocs.get(a)
        if r == R_MIPS_26:
            t = (w & 0x3ffffff) << 2
            note = mod.stub[t][0] + '#%d' % mod.stub[t][1] if t in mod.stub else (names or sym_at).get(t, 'F_%x' % t)
        elif r in (R_MIPS_HI16, R_MIPS_LO16):
            note = 'reloc%d' % r
        out.append('%06x  %08x  %-34s %s' % (a, w, text, note))
    return out


if __name__ == '__main__':
    path = sys.argv[1]
    debug = '--debug' in sys.argv
    args = [a for a in sys.argv[2:] if not a.startswith('--')]
    mod = Module(Irx(path), debug)
    sym = {f.start: f.name for f in mod.fns if f.name}
    for a in args:
        f = next((f for f in mod.fns if f.name == a), None) or mod.fn_at(int(a, 16))
        print('# %s %x-%x' % (f.name, f.start, f.end))
        print('\n'.join(listing(mod, f, sym)))
