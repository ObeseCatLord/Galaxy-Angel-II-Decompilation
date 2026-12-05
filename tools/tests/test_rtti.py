#!/usr/bin/env python3
"""test_rtti.py: checks of tools/rtti.py against hand-verified facts of the zettai ELF (exit 0 = pass)."""
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.dirname(HERE))
import rtti  # noqa: E402

DB = os.path.join(os.path.dirname(os.path.dirname(HERE)), 'db')
fails = []


def check(c, msg):
    print(('ok   ' if c else 'FAIL ') + msg)
    if not c:
        fails.append(msg)


rt = rtti.extract_all(DB)
z = rt['zettai']
check({'user', 'si', 'class'} == set(z.ctors.values()), 'three type_info constructors on zettai')
check(sorted(z.ctors) == [0x262f08, 0x262f30, 0x262f50], 'constructor addresses 262f08/262f30/262f50')
check(z.tfs.get(0x27d9a8) == (0x4e6488, '6CScene'), '__tf6CScene at 27d9a8 builds node 4e6488')
sc = [v for v in z.vtables if v['cls'] == '6CScene']
check(len(sc) == 1 and sc[0]['vptr'] == 0x2d3c68 and len(sc[0]['entries']) == 7, '6CScene vtable at 2d3c68 with 7 slots')
tb = [v for v in z.vtables if v['cls'] == '9CTaskBase']
check(sorted(v['delta'] for v in tb) == [-40, -28, 0], '9CTaskBase has primary and two subobject vtables (-28, -40)')
m = rtti.ClassModel(rt)
b = {x[0]: x[1:] for x in m.names['9CTaskBase']['zettai']['bases']}
check(b.get('t13CListItemBase1Z11tagPRI_EXEC') == (28, 0, 2), 'CTaskBase base at offset 28')
check(any(x[0] == '8CObjBase' for x in m.names['10CObj3dBase']['zettai']['bases']), '10CObj3dBase derives from 8CObjBase')
check(all(not R.problems for R in rt.values()), 'no extraction problems on any disc')
check(all(v['entries'] for R in rt.values() for v in R.vtables if v['cls'] == '6CScene'), 'CScene vtable non-empty everywhere')
check(rtti.demangle('Q27AdvMode11CResourceDB') == 'AdvMode::CResourceDB', 'demangle qualified')
check(rtti.demangle('t10CSingleton1Z10CFramework') == 'CSingleton<CFramework>', 'demangle template')
counts = rtti.classes_per_disc(m)
check(counts == {'zettai': 187, 'mugen-1': 191, 'mugen-2': 188, 'eigou-1': 193, 'eigou-2': 191}, f'class counts {counts}')
sys.exit(1 if fails else 0)
