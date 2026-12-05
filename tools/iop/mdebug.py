"""mdebug.py <module.irx> <out-dir>: read the stabs-in-ECOFF debug info (.mdebug) of a non-stripped IRX module.

SCREAM_D.IRX was built with gcc -gstabs for mipsel-ecoff: every stab is an ECOFF local symbol whose name is the stab
string and whose index field is 0x8f300 + the stab code (N_GSYM 0x20, N_FUN 0x24, N_PSYM 0xa0, N_LSYM 0x80 ...).
Long strings continue in the next symbol after a trailing backslash.  Output (text, for the private root):
  <out>/types.h      struct/union/enum/typedef definitions and function prototypes rendered as C
  <out>/stabs.txt    the raw stab records per source file (file, code, value, string)
"""
import os
import re
import struct
import sys


class Stab:
    __slots__ = ('code', 'value', 'text', 'file')

    def __init__(self, code, value, text, file):
        self.code, self.value, self.text, self.file = code, value, text, file


def read_stabs(path):
    b = open(path, 'rb').read()
    shoff, = struct.unpack_from('<I', b, 0x20)
    shentsize, shnum, shstr = struct.unpack_from('<HHH', b, 0x2e)
    so = struct.unpack_from('<IIIIII', b, shoff + shstr * shentsize)[4]
    off = None
    for i in range(shnum):
        n, t, f, a, o, s = struct.unpack_from('<IIIIII', b, shoff + i * shentsize)
        if b[so + n:b.index(b'\0', so + n)] == b'.mdebug':
            off = o
    h = struct.unpack_from('<HHIIIIIIIIIIIIIIIIIIIIIII', b, off)
    isym, cbSym, ss, ifd, cbFd = h[9], h[10], h[16], h[19], h[20]
    stabs, files = [], []
    for k in range(ifd):
        f = struct.unpack_from('<IIIIIIIIIIHHIIIIIII', b, cbFd + 72 * k)
        rss, issBase, isymBase, csym = f[1], f[2], f[4], f[5]

        def string(i):
            o = ss + issBase + i
            return b[o:b.index(b'\0', o)].decode('latin1')
        fname = string(rss)
        files.append(fname)
        pend = None
        for j in range(csym):
            iss, val, bf = struct.unpack_from('<III', b, cbSym + 12 * (isymBase + j))
            idx = bf >> 12
            if not (0x8f300 <= idx < 0x8f400):
                continue
            code = idx - 0x8f300
            if code == 0 and ((bf >> 6) & 31) == 11:        # the '@stabs' marker
                continue
            s = string(iss)
            if pend is not None:
                s = pend.text[:-1] + s
                pend.text = s
                if not s.endswith('\\'):
                    stabs.append(pend)
                    pend = None
                continue
            if s.endswith('\\'):
                pend = Stab(code, val, s, fname)
            else:
                stabs.append(Stab(code, val, s, fname))
    return stabs, files


class Types:
    """Per-file stab type table -> C declarations."""

    def __init__(self):
        self.defs = {}       # number -> parsed
        self.names = {}      # number -> C name

    # ---- parser over one stab string
    def parse_type(self, s, i, table):
        """parse a type reference/definition at s[i:], returns (node, i). node is a tuple."""
        m = re.compile(r'-?\d+').match(s, i)
        if m:
            n = int(m.group())
            i = m.end()
            if i < len(s) and s[i] == '=':
                node, i = self.parse_typeinfo(s, i + 1, table)
                table[n] = node
            return ('ref', n), i
        node, i = self.parse_typeinfo(s, i, table)
        return node, i

    def parse_typeinfo(self, s, i, table):
        c = s[i]
        if c in 'su':
            m = re.compile(r'(\d+)').match(s, i + 1)
            size = int(m.group())
            i = m.end()
            fields = []
            while s[i] != ';':
                j = s.index(':', i)
                name = s[i:j]
                t, i = self.parse_type(s, j + 1, table)
                m = re.compile(r',(-?\d+),(\d+);').match(s, i)
                if not m:
                    raise ValueError('field tail at %d in %s' % (i, s[:100]))
                fields.append((name, t, int(m.group(1)), int(m.group(2))))
                i = m.end()
            return ('struct' if c == 's' else 'union', size, fields), i + 1
        if c == 'e':
            i += 1
            items = []
            while s[i] != ';':
                j = s.index(':', i)
                k = s.index(',', j)
                items.append((s[i:j], int(s[j + 1:k])))
                i = k + 1
            return ('enum', items), i + 1
        if c == 'r':
            t, i = self.parse_type(s, i + 1, table)
            m = re.compile(r';(-?[0-9]+);(-?[0-9]+);').match(s, i)
            return ('range', t, m.group(1), m.group(2)), m.end()
        if c == '*':
            t, i = self.parse_type(s, i + 1, table)
            return ('ptr', t), i
        if c == 'a':
            idx, i = self.parse_type(s, i + 1, table)
            t, i = self.parse_type(s, i, table)
            return ('array', idx, t), i
        if c == 'f':
            t, i = self.parse_type(s, i + 1, table)
            return ('func', t), i
        if c == 'k' or c == 'B':
            t, i = self.parse_type(s, i + 1, table)
            return ('const' if c == 'k' else 'volatile', t), i
        if c == 'x':
            kind = s[i + 1]
            j = s.index(':', i)
            return ('xref', kind, s[i + 2:j]), j + 1
        if c == '(':
            raise ValueError('typeref tuple')
        raise ValueError('typeinfo %r at %d in %s' % (c, i, s[:100]))


def render(stabs, files):
    out = []
    structs = {}                  # tag -> rendered body (first definition wins)
    order = []
    lines = []
    for fname in files:
        fs = [s for s in stabs if s.file == fname]
        T = Types()
        table = {}
        texts = []
        for s in fs:
            if s.code in (0x80, 0x20, 0x24, 0xa0, 0x26, 0x28, 0x40, 0xc0, 0xe0, 0x64):
                texts.append(s)
        # pass 1: build the type table
        recs = []
        for s in texts:
            if s.code == 0x64:
                continue
            m = re.match(r'^([^:]*):([A-Za-z]?)(.*)$', s.text, re.S)
            if not m:
                continue
            name, cls, rest = m.groups()
            if s.code in (0x80,) and cls in ('t', 'T', ''):
                try:
                    node, _ = T.parse_type(rest, 0, table)
                    recs.append((s, name, cls, node))
                except (ValueError, AttributeError, IndexError) as e:
                    recs.append((s, name, cls, ('error', str(e), rest[:60])))
                continue
            try:
                node, _ = T.parse_type(rest, 0, table) if rest and (rest[0].isdigit() or rest[0] in '*(-') else (('raw', rest), 0)
            except (ValueError, AttributeError, IndexError) as e:
                node = ('error', str(e), rest[:60])
            recs.append((s, name, cls, node))
        # naming
        names = {}

        def cname(n, depth=0):
            if depth > 12:
                return 'T%d' % n
            if n in names:
                return names[n]
            return 'T%d' % n

        def typestr(node, depth=0):
            k = node[0]
            if depth > 12:
                return '/*deep*/'
            if k == 'ref':
                n = node[1]
                d = table.get(n)
                if n in names:
                    return names[n]
                if d is None:
                    return {1: 'int', 2: 'char', 3: 'long', 4: 'unsigned int', 5: 'unsigned long', 6: 'long long', 7: 'unsigned long long',
                            8: 'short', 9: 'unsigned short', 10: 'signed char', 11: 'unsigned char', 12: 'float', 13: 'double', 19: 'void'}.get(n, 'T%d' % n)
                return typestr(d, depth + 1)
            if k == 'ptr':
                return typestr(node[1], depth + 1) + '*'
            if k == 'array':
                return typestr(node[2], depth + 1) + '[]'
            if k == 'func':
                return typestr(node[1], depth + 1) + '(*)()'
            if k in ('const', 'volatile'):
                return k + ' ' + typestr(node[1], depth + 1)
            if k == 'xref':
                return {'s': 'struct ', 'u': 'union ', 'e': 'enum '}[node[1]] + node[2]
            if k == 'range':
                return 'int'
            if k in ('struct', 'union', 'enum'):
                return '%s /*anon*/' % k
            return '/*?*/'
        def dims(node, depth=0):
            idx = node[1]
            while idx[0] == 'ref' and idx[1] in table:
                idx = table[idx[1]]
            return '[%d]' % (int(idx[3]) + 1) if idx[0] == 'range' and idx[3].lstrip('-').isdigit() else '[]'

        def decl(node, name):
            k = node[0]
            if k == 'ref' and node[1] in table and node[1] not in names and table[node[1]][0] == 'array':
                node = table[node[1]]
                k = 'array'
            if k == 'array':
                inner = node[2]
                return decl(inner, name + dims(node))
            return '%s %s' % (typestr(node), name)
        # register named types first (T tags and typedefs), so references print by name
        for s, name, cls, node in recs:
            if cls in ('T', 't') and node[0] == 'ref':
                pass
        # numbers bound to names: re-parse top-level 'name:T12=...' / 'name:t12=...'
        for s, name, cls, node in recs:
            if cls in ('T', 't') and s.code == 0x80:
                m = re.match(r'^[^:]*:[Tt](\d+)', s.text)
                if m:
                    n = int(m.group(1))
                    d = table.get(n)
                    if cls == 'T' and d is not None and d[0] in ('struct', 'union', 'enum'):
                        names[n] = '%s %s' % (d[0], name)
                    elif cls == 't' and n not in names:
                        names[n] = name
        lines.append('/* ===== %s ===== */' % fname)
        for s, name, cls, node in recs:
            if s.code != 0x80 or cls not in ('T', 't'):
                continue
            m = re.match(r'^[^:]*:[Tt](\d+)', s.text)
            n = int(m.group(1)) if m else None
            d = table.get(n)
            if cls == 'T' and d is not None and d[0] in ('struct', 'union'):
                tag = '%s %s' % (d[0], name)
                if tag in structs:
                    continue
                body = ['%s %s { /* %d bytes */' % (d[0], name, d[1])]
                for fn, ft, off, size in d[2]:
                    body.append('    %s; /* +%d bits %d */' % (decl(ft, fn), off, size))
                body.append('};')
                structs[tag] = body
                lines.extend(body)
            elif cls == 'T' and d is not None and d[0] == 'enum':
                tag = 'enum ' + name
                if tag in structs:
                    continue
                body = ['enum %s { %s };' % (name, ', '.join('%s = %d' % kv for kv in d[1]))]
                structs[tag] = body
                lines.extend(body)
            elif cls == 't' and d is not None and (d[0] == 'range' or name in ('void',) or ' ' in name):
                continue
            elif cls == 't' and d is not None:
                line = 'typedef %s %s;' % (typestr(d) if d[0] not in ('struct', 'union', 'enum') else typestr(('ref', n)) if False else typestr(d), name)
                if d[0] in ('struct', 'union', 'enum'):
                    line = 'typedef %s %s; /* anonymous body: %s */' % (d[0], name, ('%d bytes, %d fields' % (d[1], len(d[2]))) if d[0] != 'enum' else '%d items' % len(d[1]))
                    if d[0] in ('struct', 'union'):
                        lines.append('%s %s { /* %d bytes (typedef) */' % (d[0], name, d[1]))
                        for fn, ft, off, size in d[2]:
                            lines.append('    %s; /* +%d bits %d */' % (decl(ft, fn), off, size))
                        lines.append('};')
                    else:
                        lines.append('enum %s { %s };' % (name, ', '.join('%s = %d' % kv for kv in d[1])))
                lines.append(line)
        # globals and functions
        cur = None
        for s, name, cls, node in recs:
            if s.code == 0x20:
                lines.append('/* global */ %s; /* %s */' % (decl(node, name), s.text.split(':', 1)[1][:40]))
            elif s.code == 0x24:
                ret = s.text.split(':', 1)[1]
                lines.append('/* func @%x */ %s %s(...); /* %s */' % (s.value, typestr(node) if node[0] != 'raw' else ret, name, ret[:40]))
            elif s.code == 0xa0:
                lines.append('    /* param %s: %s fp+%d */' % (name, typestr(node) if node[0] != 'raw' else node[1], s.value))
        lines.append('')
    return lines


def dump(path, outdir):
    stabs, files = read_stabs(path)
    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, 'stabs.txt'), 'w') as f:
        for s in stabs:
            f.write('%s\t0x%02x\t0x%x\t%s\n' % (s.file, s.code, s.value, s.text))
    lines = render(stabs, files)
    with open(os.path.join(outdir, 'types.h'), 'w') as f:
        f.write('/* generated from the .mdebug (stabs) of a debug IRX; private, do not publish */\n')
        f.write('\n'.join(lines) + '\n')
    return stabs, files, lines


if __name__ == '__main__':
    st, fl, ln = dump(sys.argv[1], sys.argv[2])
    print(len(st), 'stabs in', len(fl), 'files;', len(ln), 'lines')
