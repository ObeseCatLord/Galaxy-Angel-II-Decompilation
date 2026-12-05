#!/usr/bin/env python3
"""Unit tests for the per-function scanner (synthetic instruction words, no ELF needed).  python3 -I test_ga2bin.py"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import ga2bin as G  # noqa: E402


class FakeElf:
    disc = 'fake'
    ta = 0x100000
    gp = 0x4ee3f0

    def __init__(self):
        self.mem = {0x2d7180: b'common/memmgr.c\0', 0x2d71a0: b'AxlThing\0', 0x400000: struct.pack('<I', 0x3f800000)}

    def section_of(self, a):
        if 0x100000 <= a < 0x298e70:
            return '.text'
        if 0x2d7180 <= a < 0x2d8000:
            return '.rodata'
        if 0x400000 <= a < 0x400010:
            return '.rodata'
        if 0x4e6480 <= a < 0x840000:
            return '.bss'
        return None

    def cstring(self, a):
        s = self.mem.get(a)
        return s[:-1].decode() if s and a < 0x300000 else None

    def read_bytes(self, a, n):
        return self.mem.get(a)


def lui(rt, imm):
    return 0x3c000000 | rt << 16 | imm


def addiu(rt, rs, imm):
    return 0x24000000 | rs << 21 | rt << 16 | (imm & 0xffff)


def ori(rt, rs, imm):
    return 0x34000000 | rs << 21 | rt << 16 | imm


def lw(rt, rs, imm):
    return 0x8c000000 | rs << 21 | rt << 16 | (imm & 0xffff)


def lwc1(ft, rs, imm):
    return 0xc4000000 | rs << 21 | ft << 16 | (imm & 0xffff)


JR_RA = 0x03e00008


def scan(words, addr=0x101000):
    f = G.Func('fake', 0, addr)
    f.size = len(words) * 4
    calls, tails, ptrs = G.scan_function(FakeElf(), f, list(words), 0)
    return f, calls, tails, ptrs


def test_address_forms():
    f, *_ = scan([lui(2, 0x4e), addiu(2, 2, 0x6480), lw(3, 2, 8), JR_RA, 0])
    assert f.data == [0x4e6480, 0x4e6488], [hex(a) for a in f.data]   # the base and the field the lw reads
    # norm2 hash is independent of the address
    g, *_ = scan([lui(2, 0x50), addiu(2, 2, 0x1000), lw(3, 2, 8), JR_RA, 0])
    assert f.norm2 == g.norm2 and f.raw != g.raw
    # but a struct offset (register not address-formed) stays in the hash
    h, *_ = scan([lw(3, 4, 8), JR_RA, 0])
    k, *_ = scan([lw(3, 4, 12), JR_RA, 0])
    assert h.norm2 != k.norm2


def test_ori_is_constant():
    f, *_ = scan([lui(2, 0x4e), ori(2, 2, 0x6480), JR_RA, 0])
    assert f.data == [] and 0x4e6480 in f.consts


def test_string_and_assert_site():
    # a1 = file, a3 = name (delay slot of the jal sets a3)
    w = [lui(5, 0x2d), addiu(5, 5, 0x7180), lui(7, 0x2d), 0x0c000000 | (0x102000 >> 2), addiu(7, 7, 0x71a0), JR_RA, 0]
    f, calls, _, _ = scan(w)
    assert calls == [0x102000]
    assert f.sites == [(None, 'common/memmgr.c', None, 'AxlThing')], f.sites
    assert f.strs == [0x2d7180, 0x2d71a0] or len(f.strs) == 2


def test_float_literal_and_load():
    f, *_ = scan([lui(1, 0x3f80), 0x44810000, JR_RA, 0])           # lui at,0x3f80 ; mtc1 at,f0
    assert 0x3f800000 in f.floats
    g, *_ = scan([lui(2, 0x40), lwc1(1, 2, 0), JR_RA, 0])           # lwc1 f1,0(0x400000)
    assert 0x3f800000 in g.floats


def test_gp_relative():
    f, *_ = scan([lw(2, 28, -0x7ff0 + 0x6480 - 0x6400 + 0x10), JR_RA, 0])
    assert len(f.data) == 1
    assert f.norm2 == scan([lw(2, 28, 0x20), JR_RA, 0])[0].norm2  # gp offsets are masked


def test_tail_and_bal():
    w = [0x08000000 | (0x105000 >> 2), 0]
    f, calls, tails, _ = scan(w)
    assert tails == [0x105000] and not calls


if __name__ == '__main__':
    n = 0
    for k, v in sorted(globals().items()):
        if k.startswith('test_'):
            v()
            n += 1
            print('ok', k)
    print(n, 'tests passed')
