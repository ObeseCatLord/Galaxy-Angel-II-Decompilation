"""Small MIPS-I (R3000, as used by the PS2 IOP) decoder: enough for control-flow, data references and listings."""
import struct

REG = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
       's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
SPECIAL = {0: 'sll', 2: 'srl', 3: 'sra', 4: 'sllv', 6: 'srlv', 7: 'srav', 8: 'jr', 9: 'jalr', 12: 'syscall',
           13: 'break', 16: 'mfhi', 17: 'mthi', 18: 'mflo', 19: 'mtlo', 24: 'mult', 25: 'multu', 26: 'div',
           27: 'divu', 32: 'add', 33: 'addu', 34: 'sub', 35: 'subu', 36: 'and', 37: 'or', 38: 'xor', 39: 'nor',
           42: 'slt', 43: 'sltu'}
OPS = {2: 'j', 3: 'jal', 4: 'beq', 5: 'bne', 6: 'blez', 7: 'bgtz', 8: 'addi', 9: 'addiu', 10: 'slti', 11: 'sltiu',
       12: 'andi', 13: 'ori', 14: 'xori', 15: 'lui', 32: 'lb', 33: 'lh', 34: 'lwl', 35: 'lw', 36: 'lbu', 37: 'lhu',
       38: 'lwr', 40: 'sb', 41: 'sh', 42: 'swl', 43: 'sw', 46: 'swr'}
LOADS = frozenset((32, 33, 34, 35, 36, 37, 38))
STORES = frozenset((40, 41, 42, 43, 46))


def sx16(v):
    return v - 0x10000 if v & 0x8000 else v


def decode(w, pc=0):
    """-> (mnemonic, text, kind, target); kind in '', 'call', 'jump', 'branch', 'ret', 'jr', 'callr'."""
    op = w >> 26
    rs, rt, rd = (w >> 21) & 31, (w >> 16) & 31, (w >> 11) & 31
    sh, fn, imm = (w >> 6) & 31, w & 63, w & 0xffff
    if op == 0:
        m = SPECIAL.get(fn)
        if w == 0:
            return 'nop', 'nop', '', None
        if m is None:
            return '.word', '.word 0x%08x' % w, '', None
        if fn == 8:
            return m, 'jr %s' % REG[rs], ('ret' if rs == 31 else 'jr'), None
        if fn == 9:
            return m, 'jalr %s,%s' % (REG[rd], REG[rs]), 'callr', None
        if fn in (0, 2, 3):
            return m, '%s %s,%s,%d' % (m, REG[rd], REG[rt], sh), '', None
        if fn in (12, 13):
            return m, m, '', None
        if fn in (16, 18):
            return m, '%s %s' % (m, REG[rd]), '', None
        if fn in (17, 19):
            return m, '%s %s' % (m, REG[rs]), '', None
        if fn in (24, 25, 26, 27):
            return m, '%s %s,%s' % (m, REG[rs], REG[rt]), '', None
        if fn in (4, 6, 7):
            return m, '%s %s,%s,%s' % (m, REG[rd], REG[rt], REG[rs]), '', None
        return m, '%s %s,%s,%s' % (m, REG[rd], REG[rs], REG[rt]), '', None
    if op == 1:
        t = pc + 4 + (sx16(imm) << 2)
        names = {0: 'bltz', 1: 'bgez', 16: 'bltzal', 17: 'bgezal'}
        m = names.get(rt, '.regimm')
        return m, '%s %s,0x%x' % (m, REG[rs], t & 0xffffffff), ('call' if rt >= 16 else 'branch'), t
    if op in (2, 3):
        t = ((w & 0x3ffffff) << 2)
        return OPS[op], '%s 0x%x' % (OPS[op], t), ('call' if op == 3 else 'jump'), t
    if op in (4, 5):
        t = pc + 4 + (sx16(imm) << 2)
        return OPS[op], '%s %s,%s,0x%x' % (OPS[op], REG[rs], REG[rt], t & 0xffffffff), 'branch', t
    if op in (6, 7):
        t = pc + 4 + (sx16(imm) << 2)
        return OPS[op], '%s %s,0x%x' % (OPS[op], REG[rs], t & 0xffffffff), 'branch', t
    if op == 15:
        return 'lui', 'lui %s,0x%x' % (REG[rt], imm), '', None
    if op in (8, 9, 10, 11):
        return OPS[op], '%s %s,%s,%d' % (OPS[op], REG[rt], REG[rs], sx16(imm)), '', None
    if op in (12, 13, 14):
        return OPS[op], '%s %s,%s,0x%x' % (OPS[op], REG[rt], REG[rs], imm), '', None
    if op in LOADS or op in STORES:
        return OPS[op], '%s %s,%d(%s)' % (OPS[op], REG[rt], sx16(imm), REG[rs]), '', None
    if op == 16:
        return 'cop0', 'cop0 0x%08x' % w, '', None
    return '.word', '.word 0x%08x' % w, '', None
