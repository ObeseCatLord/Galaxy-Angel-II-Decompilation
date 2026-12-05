"""Checks for tools/iop (run: python3 -I tools/tests/test_iop.py <MODULES dir>); skips when no module directory is given."""
import os
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from iop import mips                      # noqa: E402
from iop.irx import Irx                    # noqa: E402
from iop.funcs import Module               # noqa: E402


def test_decode():
    assert mips.decode(0x27bdffe8)[1] == 'addiu sp,sp,-24'
    assert mips.decode(0x03e00008)[2] == 'ret'
    assert mips.decode(0x0c0079c6)[2] == 'call'


def test_modules(d):
    rel, dbg = Module(Irx(os.path.join(d, 'SCREAM.IRX')), False), Module(Irx(os.path.join(d, 'SCREAM_D.IRX')), True)
    assert sum(1 for f in dbg.fns if f.name) == 376          # the 376 symbols named in the plan
    # the debug and release builds share data/bss layout and import tables
    assert rel.ro[1] - rel.ro[0] == dbg.ro[1] - dbg.ro[0] and rel.da[1] - rel.da[0] == dbg.da[1] - dbg.da[0]
    assert [(t[1], len(t[3])) for t in rel.tables if t[0] == 'import'] == [(t[1], len(t[3])) for t in dbg.tables if t[0] == 'import']
    # command table: 71 handlers in both
    n = sum(1 for i in range(71) if dbg.irx.relocs.get(dbg.da[0] + 0x3c + 4 * i) == 2 and rel.irx.relocs.get(rel.da[0] + 0x3c + 4 * i) == 2)
    assert n == 71


if __name__ == '__main__':
    test_decode()
    if len(sys.argv) > 1:
        test_modules(sys.argv[1])
    print('ok')
