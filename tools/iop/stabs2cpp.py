"""stabs2cpp.py <module.irx> <out.h> [--exclude NAME,...] [--list]

Turns the stabs type records of a debug IRX (.mdebug, read by mdebug.py) into layout-checked C++ structures:
every struct/union that the module's own source files define (the kernel and SIF types of the SDK headers are left
out), with `static_assert`s on the size and on every field offset exactly as the stabs give them. Pointers become
`IopPtr<T>` (a 32-bit IOP address; the host keeps the sound heap in one arena so these stay valid), function pointers
`IopFn`. Enums that belong to the sound driver are emitted as C++ enums.

Reads only the module's type information. Writes no code and no data from the module."""
import os
import re
import sys
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
from iop.mdebug import read_stabs, Types   # noqa: E402

BUILTIN = {1: 'int32_t', 2: 'char', 3: 'int32_t', 4: 'uint32_t', 5: 'uint32_t', 6: 'int64_t', 7: 'uint64_t',
           8: 'int16_t', 9: 'uint16_t', 10: 'int8_t', 11: 'uint8_t', 12: 'float', 13: 'double', 14: 'double', 19: 'void'}
SIZE = {'int32_t': 4, 'char': 1, 'uint32_t': 4, 'int64_t': 8, 'uint64_t': 8, 'int16_t': 2, 'uint16_t': 2, 'int8_t': 1,
        'uint8_t': 1, 'float': 4, 'double': 8}

# SDK types that every SCREAM source file pulls in through its headers: not part of the sound driver
SDK = set('''_libhead _libcaller _moduleinfo _libinfo _modulestatus _ldfilefunc _lmwooption SysClock ThreadParam ThreadInfo
ThreadRunStatus SemaParam SemaInfo EventFlagParam EventFlagInfo MbxParam MbxInfo MsgPacket VplParam VplInfo FplParam FplInfo
SystemStatus _sif_rpc_data _sif_client_data _sif_receive_data _sif_serve_data _sif_queue_data sceSifCmdHdr sceSifDmaData'''.split())
SDK_ENUMS = set('KernelErrorCode EXCEP INUM IdListType'.split())


def is_sdk(n):
    return n in SDK or n.startswith('sce') or n == 'complex int'


class TypesX(Types):
    """mdebug.Types plus 'typedef to another type number' (name:t140=4, name:t153=154=s24...)"""

    def parse_typeinfo(self, s, i, table):
        if s[i].isdigit() or s[i] == '-':
            node, i = self.parse_type(s, i, table)
            return node, i
        return Types.parse_typeinfo(self, s, i, table)

    def parse_type(self, s, i, table):
        node, i2 = Types.parse_type(self, s, i, table)
        if node[0] == 'ref' and table.get(node[1]) == node:        # 'void:t19=19'
            del table[node[1]]
        return node, i2


def deref(table, d):
    for _ in range(50):
        if d is not None and d[0] == 'ref' and d[1] in table:
            d = table[d[1]]
        else:
            break
    return d


class Reg:
    def __init__(self):
        self.structs = {}       # name -> dict(kind, size, fields[(name, canon, off, bits)], file)
        self.enums = {}         # name -> items
        self.anon_enums = []    # (file, items)
        self.errors = []

    def canon(self, node, table, names, ctx, depth=0):
        """node -> canonical type: ('b', 'uint32_t') ('p', t) ('a', n, t) ('s', name) ('e', name) ('fn',) ('v',)"""
        if depth > 40:
            raise ValueError('deep')
        k = node[0]
        if k == 'ref':
            n = node[1]
            if n in BUILTIN and n not in names and (n not in table or table[n][0] == 'range'):
                return ('v',) if n == 19 else ('b', BUILTIN[n])
            if n in names and names[n][0] == 's':
                return ('s', names[n][1])
            if n in names and names[n][0] == 'e':
                return ('e', names[n][1])
            d = table.get(n)
            if d is None:
                raise ValueError('unresolved type %d' % n)
            return self.canon(d, table, names, ctx, depth + 1)
        if k == 'ptr':
            tgt = node[1]
            d = table.get(tgt[1]) if tgt[0] == 'ref' else tgt
            if d is not None and d[0] == 'func':
                return ('fn',)
            if tgt[0] == 'ref' and tgt[1] in BUILTIN and tgt[1] not in table:
                return ('p', ('v',) if tgt[1] == 19 else ('b', BUILTIN[tgt[1]]))
            try:
                return ('p', self.canon(tgt, table, names, ctx, depth + 1))
            except ValueError:
                return ('p', ('v',))
        if k == 'array':
            idx = node[1]
            while idx[0] == 'ref' and idx[1] in table:
                idx = table[idx[1]]
            hi = int(idx[3]) if idx[0] == 'range' else 0
            return ('a', hi + 1, self.canon(node[2], table, names, ctx, depth + 1))
        if k == 'func':
            return ('fn',)
        if k == 'range':
            return ('b', 'int32_t')
        if k == 'xref':
            return ('s', node[2]) if node[1] in 'su' else ('e', node[2])
        if k in ('struct', 'union'):
            nm = '%s_%s' % (ctx[0], ctx[1])
            self.define(nm, node, table, names, ctx[2])
            return ('s', nm)
        if k == 'enum':
            return ('b', 'int32_t')
        if k in ('const', 'volatile'):
            return self.canon(node[1], table, names, ctx, depth + 1)
        raise ValueError('node %r' % (k,))

    def define(self, name, d, table, names, fname):
        if name in self.structs:
            return
        fields = []
        for fn, ft, off, bits in d[2]:
            try:
                c = self.canon(ft, table, names, (name, fn, fname))
            except ValueError as e:
                self.errors.append('%s.%s: %s' % (name, fn, e))
                c = ('v',)
            fields.append((fn, c, off, bits))
        self.structs[name] = dict(kind=d[0], size=d[1], fields=fields, file=fname)


def build(path):
    stabs, files = read_stabs(path)
    reg = Reg()
    for fname in files:
        T = TypesX()
        table = {}
        recs = []
        for s in stabs:
            if s.file != fname or s.code != 0x80:
                continue
            m = re.match(r'^([^:]*):([Tt])(\d+)(.*)$', s.text, re.S)
            if not m:
                m2 = re.match(r'^([^:]*):(\d+)(.*)$', s.text, re.S)      # untagged (anonymous enums etc.)
                continue
            name, cls, num, rest = m.groups()
            try:
                node, _ = T.parse_type(num + rest, 0, table)
            except (ValueError, IndexError, AttributeError):
                continue
            recs.append((name, cls, int(num)))
        names = {}
        for name, cls, n in recs:            # tags
            d = table.get(n)
            if d is None:
                continue
            if d[0] in ('struct', 'union') and cls == 'T':
                names[n] = ('s', name)
            elif d[0] == 'enum' and name.strip():
                names[n] = ('e', name)
        for _ in range(3):                    # typedefs: inline anonymous structs, and aliases of named ones
            for name, cls, n in recs:
                if cls != 't':
                    continue
                d = table.get(n)
                if d is None:
                    continue
                if d[0] in ('struct', 'union'):
                    names.setdefault(n, ('s', name))
                elif d[0] == 'ref':
                    m = d[1]
                    t = table.get(m)
                    if t is not None and t[0] in ('struct', 'union'):
                        names.setdefault(m, ('s', name))
                    if m in names:
                        names.setdefault(n, names[m])
        # define
        done = set()
        for n, (kind, nm) in list(names.items()):
            if kind != 's' or nm in done:
                continue
            d = table.get(n)
            d = deref(table, d)
            if d is None or d[0] not in ('struct', 'union'):
                continue
            done.add(nm)
            reg.define(nm, d, table, names, fname)
        for name, cls, n in recs:
            d = table.get(n)
            if d is not None and d[0] == 'enum' and name not in SDK_ENUMS:
                if name.strip():
                    reg.enums.setdefault(name, d[1])
                else:
                    reg.anon_enums.append((fname, d[1]))
    return reg


def ctype(c):
    k = c[0]
    if k == 'b':
        return c[1]
    if k == 's':
        return 'scream::' + c[1]        # qualified: a field may have the name of its own type (VoiceAttributes::Tone)
    if k == 'e':
        return 'int32_t'
    if k == 'v':
        return 'void'
    if k == 'p':
        return 'IopPtr<%s>' % ctype(c[1])
    if k == 'fn':
        return 'IopFn'
    raise ValueError(c)


def size_of(reg, c):
    k = c[0]
    if k == 'b':
        return SIZE[c[1]]
    if k in ('p', 'fn', 'e'):
        return 4
    if k == 'a':
        return c[1] * size_of(reg, c[2])
    if k == 's':
        return reg.structs[c[1]]['size']
    return 0


def deps(c):
    if c[0] == 's':
        return [c[1]]
    if c[0] == 'a':
        return deps(c[2])
    return []


def emit_decl(c, name):
    if c[0] == 'a':
        inner = c
        dims = ''
        while inner[0] == 'a':
            dims += '[%d]' % inner[1]
            inner = inner[2]
        return '%s %s%s' % (ctype(inner), name, dims)
    return '%s %s' % (ctype(c), name)


def fwd_names(c, acc):
    if c[0] == 'p':
        t = c[1]
        while t[0] in ('p', 'a'):
            t = t[1] if t[0] == 'p' else t[2]
        if t[0] == 's':
            acc.add(t[1])
    elif c[0] == 'a':
        fwd_names(c[2], acc)


def render(reg, selected=None):
    names = sorted(n for n in reg.structs if not is_sdk(n) and (selected is None or n in selected))
    lines = []
    order, seen = [], set()

    def visit(n):
        if n in seen or n not in reg.structs:
            return
        seen.add(n)
        for fn, c, off, bits in reg.structs[n]['fields']:
            for d in deps(c):
                visit(d)
        order.append(n)
    for n in names:
        visit(n)
    fwd = set()
    for n in order:
        for fn, c, off, bits in reg.structs[n]['fields']:
            fwd_names(c, fwd)
    for f in sorted(fwd - set(order)):
        pass
    lines.append('// forward declarations (pointer targets)')
    for n in sorted(set(order)):
        lines.append('%s %s;' % (reg.structs[n]['kind'], n))
    lines.append('')
    for n in order:
        s = reg.structs[n]
        lines.append('%s %s   // %d bytes' % (s['kind'], n, s['size']))
        lines.append('{')
        for fn, c, off, bits in s['fields']:
            lines.append('    %s;   // +0x%02x' % (emit_decl(c, fn), off // 8))
        lines.append('};')
        lines.append('static_assert(sizeof(%s) == %d, "%s size");' % (n, s['size'], n))
        for fn, c, off, bits in s['fields']:
            if off % 8 or bits != size_of(reg, c) * 8:
                lines.append('// WARNING: field %s is not byte-aligned or its size (%d bits) differs from its type' % (fn, bits))
                reg.errors.append('%s.%s bits %d at bit %d' % (n, fn, bits, off))
                continue
            lines.append('static_assert(offsetof(%s, %s) == 0x%x, "%s.%s");' % (n, fn, off // 8, n, fn))
        lines.append('')
    return lines, order


PREAMBLE = """#pragma once
// SCREAM (989snd) data structures, layout-checked.
//
// GENERATED by tools/iop/stabs2cpp.py from the type information (.mdebug stabs) of the sound driver's own debug build
// (the SCREAM_D module on the discs). Types, field names, sizes and offsets are exactly the module's; nothing here is
// code or data from the game. Do not edit: change the tool and regenerate. Hand-written layouts that are inferred
// from code (the RPC wire format) are in scream_rpc.h.
//
// Layout model: the sound driver ran on the 32-bit IOP (little-endian, o32). Every pointer of those structures is a
// 32-bit address in the driver's own memory; here it is IopPtr<T> (4 bytes, no dereference), so sizeof/offsetof are
// the IOP's on a 64-bit host. The host keeps all driver memory (bank images, handler tables) in one arena addressed by
// these 32-bit values. Floating members do not occur.
#include <cstddef>
#include <cstdint>

namespace ga2::snd::scream
{
    template <class T>
    struct IopPtr
    {
        uint32_t addr;
    };
    static_assert(sizeof(IopPtr<void>) == 4 && alignof(IopPtr<void>) == 4);
    // pointer to a function of the IOP driver (never called on the host)
    struct IopFn
    {
        uint32_t addr;
    };
    static_assert(sizeof(IopFn) == 4 && alignof(IopFn) == 4);

"""

EPILOGUE = """}   // namespace ga2::snd::scream
"""


def emit_enums(reg):
    out = []
    for fname, items in reg.anon_enums:
        if items and items[0][0] == 'SL_INIT':
            out.append('    // command ids of the EE->IOP command RPC (the stabs enumeration of the module)')
            out.append('    enum SlCommand : int32_t')
            out.append('    {')
            for n, v in items:
                out.append('        %s = %d,' % (n, v))
            out.append('    };')
            out.append('')
            break
    for name, items in sorted(reg.enums.items()):
        out.append('    enum %s : int32_t' % name)
        out.append('    {')
        for n, v in items:
            out.append('        %s = %d,' % (n, v))
        out.append('    };')
        out.append('')
    return out


def main(argv):
    path, out = argv[1], argv[2]
    reg = build(path)
    lines, order = render(reg)
    body = ['    ' + l if l else l for l in lines]
    # asserts inside the namespace
    with open(out, 'w') as f:
        f.write(PREAMBLE)
        f.write('\n'.join(emit_enums(reg) + body) + '\n')
        f.write(EPILOGUE)
    nfields = sum(len(reg.structs[n]['fields']) for n in order)
    sys.stderr.write('%d structs/unions, %d fields, %d enums, %d anonymous enums, %d problems\n' % (
        len(order), nfields, len(reg.enums), len(reg.anon_enums), len(reg.errors)))
    for e in reg.errors:
        sys.stderr.write('  ' + e + '\n')


if __name__ == '__main__':
    main(sys.argv)
