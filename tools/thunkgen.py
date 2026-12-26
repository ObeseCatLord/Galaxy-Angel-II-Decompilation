#!/usr/bin/env python3
"""thunkgen.py: from db/names.tsv, db/clusters.tsv and db/cycles.tsv, the glue between the decompiled source and the
recompiled program (task T4).

    python3 -I thunkgen.py generate --out <dir> [--db D/db] [--src D/src] [--builds <verified-builds.json>] [--discs a,b]
    python3 -I thunkgen.py check    [--db D/db] [--src D/src]          # validate names.tsv only, write nothing
    python3 -I thunkgen.py import-cycles --disc <disc> <profile file>   # GA2_CYCLE_PROFILE output -> db/cycles.tsv

names.tsv (tab separated, header line, '#' lines ignored):
    name        qualified C++-style name, unique ("CIdxRead::Find")
    cluster     T1 cluster id ("C01234"); the per-disc addresses come from clusters.tsv, never from this file
    signature   "i32(gptr<CIdxRead> self, gptr<const char> key)": return type, then typed parameters
    src         path under D/src of the file that defines the function; empty while it is only declared (still
                recompiled: calls to it go through a call-out stub)
    notes       free text
    flags       optional column, comma separated: `opaque` marks a recompiled (or host-implemented) function whose
                calls the differential harness logs and replays instead of re-executing (kernel and SDK calls,
                anything with an effect outside guest memory; it must have no src). `fastpath` marks a native that may
                decline a call (ga2::decline(): the recompiled original then serves it; N6): its thunk is
                abi::callinFast, it is charged the original's mean over accepted calls (db/cycles_accepted.tsv when
                recorded), its registry entry has no function pointer, and no other source file may name it (a direct
                C++ call could not fall back); every function defined in a file that calls ga2::decline must be fastpath.
                `replaced` marks a native the port replaces at run time with its own code (SDK calls served by the host):
                the harness logs and replays the replacement like an opaque function when it is in place.
                `selftimed` marks a native charging all of its EE cycles at explicit checkpoints. Its thunk adds no cycles.
                `zero-cycles` marks a native whose stock body has no cycle-charging instruction or call.
                `fragments` registers the native's scheduler continuation owners. The implementation defines
                <identifier>_Fragments() returning std::span<const ::ga2::native::Fragment>.

For every disc it writes <out>/<disc>/ga2gen.h (declarations of the named functions in namespace ga2d_<disc>, call-out
stubs for the ones that are still recompiled, address constants) and <out>/<disc>/ga2gen.cpp (the registration table:
one call-in thunk per implemented function that exists on that disc). Nothing is written into the source tree.

The signature language has only the types whose calling rule was measured on the recompiled program (see
include/ga2/abi.h): i8 u8 i16 u16 i32 u32 i64 u64 f32 void and gptr<T>. Anything else is an error, not a guess.
"""
import argparse
import csv
import json
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
D = os.path.dirname(HERE)
DISC_ORDER = ['zettai', 'mugen-1', 'mugen-2', 'eigou-1', 'eigou-2']
DEFAULT_CYCLES = 16  # charged when no profile is recorded for a function (status.py lists those)

SCALARS = {'i8': 'int8_t', 'u8': 'uint8_t', 'i16': 'int16_t', 'u16': 'uint16_t', 'i32': 'int32_t', 'u32': 'uint32_t',
           'i64': 'int64_t', 'u64': 'uint64_t', 'f32': 'float'}
POINTEE_EXTRA = {'void': 'void', 'char': 'char'}
NAME_RE = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*(::[A-Za-z_~][A-Za-z0-9_]*)*$')
IDENT_RE = re.compile(r'^[A-Za-z_][A-Za-z0-9_]*$')


KNOWN_FLAGS = {'opaque', 'replaced', 'fastpath', 'selftimed', 'zero-cycles', 'fragments'}


class SigError(Exception):
    pass


# ------------------------------------------------------------------ signature language

class Type:
    """kind: 'void' | 'scalar' | 'gptr'; for gptr: const flag and pointee (Type or builtin name or struct name)."""

    def __init__(self, kind, name=None, const=False, pointee=None):
        self.kind, self.name, self.const, self.pointee = kind, name, const, pointee

    def cxx(self):
        if self.kind == 'void':
            return 'void'
        if self.kind == 'scalar':
            return SCALARS[self.name]
        return '::ga2::gptr<%s%s>' % ('const ' if self.const else '', self.pointee_cxx())

    def pointee_cxx(self):
        p = self.pointee
        if isinstance(p, Type):
            return p.cxx()
        if p in SCALARS:
            return SCALARS[p]
        if p in POINTEE_EXTRA:
            return POINTEE_EXTRA[p]
        return '::ga2::types::' + p

    def structs(self, out):
        if self.kind == 'gptr':
            p = self.pointee
            if isinstance(p, Type):
                p.structs(out)
            elif p not in SCALARS and p not in POINTEE_EXTRA:
                out.add(p)


def _tokenize(text):
    return re.findall(r'[A-Za-z_][A-Za-z0-9_]*|[<>(),]|\S', text)


def parse_type(tokens, pos, in_pointer=False):
    if pos >= len(tokens):
        raise SigError('type expected at end of signature')
    t = tokens[pos]
    if t == 'void':
        if not in_pointer:
            return Type('void'), pos + 1
        return 'void', pos + 1
    if t in SCALARS:
        return (Type('scalar', t) if not in_pointer else t), pos + 1
    if t == 'gptr':
        if pos + 1 >= len(tokens) or tokens[pos + 1] != '<':
            raise SigError("'<' expected after gptr")
        pos += 2
        const = False
        if tokens[pos] == 'const':
            const = True
            pos += 1
        pointee, pos = parse_type(tokens, pos, in_pointer=True)
        if pos >= len(tokens) or tokens[pos] != '>':
            raise SigError("'>' expected closing gptr<")
        return Type('gptr', const=const, pointee=pointee), pos + 1
    if in_pointer and (t == 'char' or IDENT_RE.match(t)) and t not in ('const', 'gptr'):
        return t, pos + 1
    if t in ('f64', 'double', 'u128', 'i128', 'bool', 'float', 'int', 'long', 'short', 'unsigned', 'signed'):
        raise SigError("type '%s' has no verified calling rule (use i8 u8 i16 u16 i32 u32 i64 u64 f32 gptr<T>)" % t)
    raise SigError("unknown type '%s'" % t)


def parse_signature(text):
    """-> (ret Type, [(Type, name)])"""
    tokens = _tokenize(text)
    ret, pos = parse_type(tokens, 0)
    if pos >= len(tokens) or tokens[pos] != '(':
        raise SigError("'(' expected after the return type")
    pos += 1
    params = []
    if tokens[pos] == ')':
        pos += 1
    else:
        while True:
            ty, pos = parse_type(tokens, pos)
            if ty.kind == 'void':
                raise SigError('a parameter cannot be void (write () for none)')
            pname = None
            if pos < len(tokens) and IDENT_RE.match(tokens[pos]) and tokens[pos] not in SCALARS:
                pname = tokens[pos]
                pos += 1
            params.append((ty, pname))
            if pos >= len(tokens):
                raise SigError("')' expected")
            if tokens[pos] == ',':
                pos += 1
                continue
            if tokens[pos] == ')':
                pos += 1
                break
            raise SigError("',' or ')' expected, found '%s'" % tokens[pos])
    if pos != len(tokens):
        raise SigError("unexpected '%s' after the signature" % tokens[pos])
    names = [p[1] for p in params if p[1]]
    if len(set(names)) != len(names):
        raise SigError('duplicate parameter name')
    return ret, params


def mangle(name):
    return name.replace('::', '_').replace('~', 'd_')


# ------------------------------------------------------------------ database

class Row:
    def __init__(self, name, cluster, signature, src, notes, line, flags=()):
        self.name, self.cluster, self.signature, self.src, self.notes, self.line = name, cluster, signature, src, notes, line
        self.flags = tuple(flags)
        self.ident = mangle(name)
        self.ret, self.params = parse_signature(signature)
        self.callouts = []
        self.checkpoint_fibers = False

    @property
    def implemented(self):
        return bool(self.src)


def read_tsv(path):
    if not os.path.exists(path):
        return []
    with open(path, newline='') as f:
        lines = [ln for ln in f.read().splitlines() if ln.strip() and not ln.startswith('#')]
    if not lines:
        return []
    return list(csv.DictReader(lines, delimiter='\t'))


def load_clusters(db):
    out = {}
    for r in read_tsv(os.path.join(db, 'clusters.tsv')):
        out[r['cluster']] = {d: _addr(r.get(d)) for d in DISC_ORDER}
    return out


def _addr(s):
    if s is None or s in ('', '-'):
        return None
    return int(s, 16)


def load_names(db, clusters, src_root, errors):
    rows = []
    seen_name, seen_ident, seen_cluster = {}, {}, {}
    for i, r in enumerate(read_tsv(os.path.join(db, 'names.tsv')), start=2):
        name = (r.get('name') or '').strip()
        where = 'names.tsv row %d (%s)' % (i, name or '?')
        try:
            if not NAME_RE.match(name):
                raise SigError("bad name '%s'" % name)
            cluster = (r.get('cluster') or '').strip()
            if cluster not in clusters:
                raise SigError("cluster '%s' is not in clusters.tsv" % cluster)
            src = (r.get('src') or '').strip()
            if src:
                if os.path.isabs(src) or '..' in src.split('/'):
                    raise SigError("src '%s' must be a relative path under src/" % src)
                if src_root and not os.path.exists(os.path.join(src_root, src)):
                    raise SigError("src '%s' does not exist under %s" % (src, src_root))
            flags = [f.strip() for f in (r.get('flags') or '').split(',') if f.strip()]
            for f in flags:
                if f not in KNOWN_FLAGS:
                    raise SigError("unknown flag '%s' (known: %s)" % (f, ', '.join(sorted(KNOWN_FLAGS))))
            if 'opaque' in flags and src:
                raise SigError("an opaque function is recompiled or host code: it cannot have a src")
            if 'replaced' in flags and not src:
                raise SigError("a replaced function is a native the port replaces: it needs a src (else use opaque)")
            if 'fastpath' in flags and not src:
                raise SigError("a fastpath function is a native: it needs a src")
            if 'selftimed' in flags and (not src or 'fastpath' in flags):
                raise SigError("a selftimed function must be a native without a fastpath")
            if 'fragments' in flags and (not src or 'fastpath' in flags):
                raise SigError("a function with fragments must be a native without a fastpath")
            row = Row(name, cluster, (r.get('signature') or '').strip(), src, (r.get('notes') or '').strip(), i, flags)
        except SigError as e:
            errors.append('%s: %s' % (where, e))
            continue
        for table, key, what in ((seen_name, name, 'name'), (seen_ident, row.ident, 'C++ identifier'),
                                 (seen_cluster, cluster, 'cluster')):
            if key in table:
                errors.append('%s: %s %s already used by row %d' % (where, what, key, table[key]))
        seen_name[name] = seen_ident[row.ident] = seen_cluster[cluster] = i
        rows.append(row)
    return rows


def load_cycles(db):
    """(cluster, disc) -> cycles a native's call-in thunk charges: the original's mean inclusive cycles (callees and their
    dispatch included: a native runs its callees natively, without dispatch, so its own charge must cover them) from
    db/cycles_inclusive.tsv where recorded, else the mean exclusive cycles of db/cycles.tsv."""
    out = {}
    inc_path = os.path.join(db, 'cycles_inclusive.tsv')
    inclusive = {}
    if os.path.exists(inc_path):
        for r in read_tsv(inc_path):
            try:
                inclusive[(r['cluster'], r['disc'])] = max(0, int(round(float(r['mean_inclusive']))))
            except (KeyError, ValueError):
                pass
    accepted = {}
    acc_path = os.path.join(db, 'cycles_accepted.tsv')
    if os.path.exists(acc_path):
        for r in read_tsv(acc_path):
            try:
                accepted[(r['cluster'], r['disc'])] = max(0, int(round(float(r['mean_accepted']))))
            except (KeyError, ValueError):
                pass
    for r in read_tsv(os.path.join(db, 'cycles.tsv')):
        try:
            # 0 is kept: a leaf whose recompiled body charges nothing (no back edge taken) is charged nothing (the
            # runtime's call-in thunk skips the charge for 0; older runtimes charge 1 for it, as before)
            out[(r['cluster'], r['disc'])] = max(0, int(round(float(r['mean_cycles']))))
        except (KeyError, ValueError):
            pass
    out.update(inclusive)
    out.update(accepted)  # fastpath natives: the original's mean over the calls the native accepts (N6)
    return out


# ------------------------------------------------------------------ call-out analysis

def strip_comments(text):
    text = re.sub(r'/\*.*?\*/', ' ', text, flags=re.S)
    text = re.sub(r'//[^\n]*', ' ', text)
    return text


# N7: these are informational. A native with call-outs or indirect calls is accepted: the registry starts EE fibers by
# themselves for it (unless GA2_EE_FIBERS=0), and the thunk charges the original's mean minus what the callees charged live.
INDIRECT_MARKERS = (('ga2::call<', '<indirect call: ga2::call>'), ('abi::callout', '<explicit abi::callout>'),
                    ('GuestBranchKind::IndirectCall', '<guest indirect branch>'),
                    ('GA2_CALLOUT', '<explicit GA2_CALLOUT>'))


def analyse_callouts(rows, src_root):
    """Per implemented row, the recompiled functions it can reach. Conservative: a source file counts for every
    function it defines, and a name mentioned in it counts as a call. Unknown targets of ga2::call<> (virtual calls and
    function pointers) are recompiled until proven otherwise. The same dependency graph propagates native
    checkpoint parks, which also require EE fibers."""
    by_ident = {r.ident: r for r in rows}
    by_file = {}
    for r in rows:
        if r.implemented:
            by_file.setdefault(r.src, []).append(r)
    mentions = {}   # file -> set of identifiers of rows it mentions (excluding its own rows) + markers
    checkpoint_sources = set()
    for src, defs in by_file.items():
        with open(os.path.join(src_root, src)) as f:
            text = strip_comments(f.read())
        ids = set(re.findall(r'[A-Za-z_][A-Za-z0-9_]*', text))
        own = {d.ident for d in defs}
        refs = {i for i in ids if i in by_ident and i not in own}
        marks = {label for needle, label in INDIRECT_MARKERS if needle in text}
        mentions[src] = (refs, marks)
        if (re.search(r'\bga2::abi::spin\s*\(', text)
                or re.search(r'\bhandleNativeSchedulerSyscall\s*\(', text)):
            checkpoint_sources.add(src)
    # fixpoint: a file's callouts = unimplemented rows it mentions + marks + callouts of implemented rows it mentions
    result = {src: set() for src in by_file}
    changed = True
    while changed:
        changed = False
        for src, (refs, marks) in mentions.items():
            acc = set(marks)
            for ident in refs:
                tgt = by_ident[ident]
                if not tgt.implemented:
                    acc.add(tgt.name)
                elif tgt.src != src:
                    acc |= result[tgt.src]
                    if tgt.src in checkpoint_sources and src not in checkpoint_sources:
                        checkpoint_sources.add(src)
                        changed = True
            if acc != result[src]:
                result[src] = acc
                changed = True
    for r in rows:
        if r.implemented:
            r.callouts = sorted(result[r.src])
            r.checkpoint_fibers = r.src in checkpoint_sources

def check_fastpath(rows, src_root, errors):
    """A fastpath native is entered only through its thunk: no other source file names it, and a file that calls
    ga2::decline defines only fastpath functions."""
    fast = {r.ident: r for r in rows if 'fastpath' in r.flags}
    files = sorted({r.src for r in rows if r.implemented})
    for src in files:
        with open(os.path.join(src_root, src)) as f:
            text = strip_comments(f.read())
        ids = set(re.findall(r'[A-Za-z_][A-Za-z0-9_]*', text))
        for ident, r in fast.items():
            if r.src != src and ident in ids:
                errors.append('%s: names the fastpath native %s (only its thunk may enter it: a direct call cannot fall back)'
                              % (src, r.name))
        if re.search(r'\bdecline\s*\(', text):
            for r in rows:
                if r.src == src and 'fastpath' not in r.flags:
                    errors.append('%s calls ga2::decline but defines %s, which is not flagged fastpath' % (src, r.name))


# ------------------------------------------------------------------ generation

_OPAQUE_LETTER = {'i8': 'b', 'u8': 'b', 'i16': 'h', 'u16': 'h', 'i32': 'w', 'u32': 'w', 'i64': 'd', 'u64': 'd', 'f32': 'f'}


def opaque_signature(row):
    """The harness's one-letter-per-type form of a signature: "w(wwdf)" (b h w d = 1/2/4/8 byte integer, f = float,
    pointers are w, v = void return)."""
    def letter(ty):
        if ty.kind == 'void':
            return 'v'
        if ty.kind == 'gptr':
            return 'w'
        return _OPAQUE_LETTER[ty.name]
    return '%s(%s)' % (letter(row.ret), ''.join(letter(ty) for ty, _ in row.params))

def c_string(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'


def param_decl(row, with_names=True):
    out = []
    for i, (ty, name) in enumerate(row.params):
        out.append('%s %s' % (ty.cxx(), name or 'a%d' % i) if with_names else ty.cxx())
    return ', '.join(out)


def arg_names(row):
    return ', '.join(name or 'a%d' % i for i, (ty, name) in enumerate(row.params))


def gen_header(disc, di, rows, clusters, slice_of=None, parent="ga2gen.h"):
    structs = set()
    for r in rows:
        r.ret.structs(structs)
        for ty, _ in r.params:
            ty.structs(structs)
    o = []
    if slice_of is None:
        o.append('// Generated by tools/thunkgen.py from db/names.tsv and db/clusters.tsv for disc %s. Do not edit.' % disc)
        o.append('#pragma once')
        o.append('#include "ga2/guest.h"')
        o.append('#include "ga2/disc.h"')
    else:
        # --base: the names rows added since the base revision. ga2gen.h then holds only the base's rows, byte for
        # byte what the base revision generates, so files that already existed there keep their compiler cache
        # entries; the build force-includes this header into the files that are new since the base.
        o.append('// Generated by tools/thunkgen.py for disc %s: the %d names rows added since %s. Do not edit.' %
                 (disc, len(rows), slice_of))
        o.append('#pragma once')
        o.append('#include "%s"' % parent)
    o.append('')
    if structs:
        o.append('namespace ga2::types {')
        for s in sorted(structs):
            o.append('struct %s;' % s)
        o.append('}')
        o.append('')
    o.append('GA2_BEGIN_DISC_NS')
    for r in rows:
        addr = clusters[r.cluster][disc]
        o.append('')
        o.append('// %s  (cluster %s, %s)' % (r.name, r.cluster, ('src/' + r.src) if r.implemented else 'recompiled'))
        if addr is None:
            o.append('inline constexpr bool kOnDisc_%s = false;' % r.ident)
        else:
            o.append('inline constexpr bool kOnDisc_%s = true;' % r.ident)
            o.append('inline constexpr uint32_t kAddr_%s = 0x%08xu;' % (r.ident, addr))
        decl = '%s %s(%s)' % (r.ret.cxx(), r.ident, param_decl(r))
        if r.implemented:
            o.append(decl + ';')
        elif addr is not None:
            body = ('::ga2::abi::callout<%s>(0x%08xu%s)' % (r.ret.cxx(), addr, (', ' + arg_names(r)) if r.params else ''))
            o.append('inline %s { %s%s; }' % (decl, '' if r.ret.kind == 'void' else 'return ', body))
        else:
            o.append('[[noreturn]] inline %s { ::ga2::fatal("%s does not exist on %s"); }' % (decl, r.name, disc))
    o.append('')
    o.append('GA2_END_DISC_NS')
    return '\n'.join(o) + '\n'


def gen_source(disc, di, rows, clusters, cycles, ident, batch=False):
    o = []
    o.append('// Generated by tools/thunkgen.py for disc %s. Do not edit.' % disc)
    o.append('#include "ga2gen.h"')
    o.append('#include "ga2gen_batch.h"' if batch else '#include "ga2gen_slice.h"')
    o.append('')
    o.append('GA2_BEGIN_DISC_NS')
    entries = [r for r in rows if r.implemented and clusters[r.cluster][disc] is not None]
    for r in entries:
        if 'fragments' in r.flags:
            o.append('std::span<const ::ga2::native::Fragment> %s_Fragments();' % r.ident)
    o.append('namespace {')
    if entries:
        o.append('const ::ga2::native::Entry kEntries[] = {')
        for r in entries:
            addr = clusters[r.cluster][disc]
            cyc = 0 if 'selftimed' in r.flags or 'zero-cycles' in r.flags else cycles.get((r.cluster, disc), DEFAULT_CYCLES)
            fast = 'fastpath' in r.flags
            o.append('    {%s, %du, 0x%08xu, %du, &::ga2::abi::%s<&%s, %du>,' %
                     (c_string(r.name), int(r.cluster[1:]), addr, cyc, 'callinFast' if fast else 'callin', r.ident, cyc))
            ptr = 'nullptr' if fast else 'reinterpret_cast<void *>(&%s)' % r.ident
            callouts = c_string(','.join(r.callouts))
            if 'fragments' in r.flags:
                scheduler = ', true, &%s_Fragments' % r.ident
            else:
                scheduler = ', %s, nullptr' % ('true' if r.checkpoint_fibers else 'false')
            run = 'nullptr, 0u' if fast else '&::ga2::abi::runNative<&%s>, ::ga2::abi::argRegistersOf<&%s>()' % (r.ident, r.ident)
            o.append('     %s, %s%s, %s},' % (ptr, callouts, scheduler, run))
        o.append('};')
    n = len(entries)
    opaques = [r for r in rows if ('opaque' in r.flags or 'replaced' in r.flags) and clusters[r.cluster][disc] is not None]
    if opaques:
        o.append('const ::ga2::diff::OpaqueFn kOpaque[] = {')
        for r in opaques:
            o.append('    {%s, 0x%08xu, %s},' % (c_string(r.name), clusters[r.cluster][disc], c_string(opaque_signature(r))))
        o.append('};')
    tail = (', kOpaque, %du' % len(opaques)) if opaques else ''
    o.append('const ::ga2::native::Table kTable{%s, %s, 0x%08xu, %s, %du%s};' %
             (c_string(disc), c_string(ident.get('elf', '')), ident.get('entry', 0), 'kEntries' if n else 'nullptr', n, tail))
    o.append('const ::ga2::native::TableRegistrar kRegistrar(kTable);')
    o.append('} // namespace')
    o.append('GA2_END_DISC_NS')
    return '\n'.join(o) + '\n'


def write_if_changed(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if os.path.exists(path):
        with open(path) as f:
            if f.read() == text:
                return False
    with open(path, 'w') as f:
        f.write(text)
    return True


def disc_identities(builds_path):
    out = {}
    if builds_path and os.path.exists(builds_path):
        with open(builds_path) as f:
            for b in json.load(f)['builds']:
                out[b['disc_id']] = {'elf': b['serial'], 'entry': b['entry']}
    return out


def names_lines(path):
    """The data lines of a names.tsv, filtered as read_tsv filters them (one row per line)."""
    with open(path, newline='') as f:
        ls = [ln for ln in f.read().splitlines() if ln.strip() and not ln.startswith('#')]
    return ls[1:]


def split_base(rows, db, base_path, label):
    """(rows for ga2gen.h, rows for ga2gen_slice.h, label). Without --base every row goes to ga2gen.h.

    A row is a base row when its name, cluster, signature and source (all the header depends on: notes and flags do not
    appear in it) equal those of a line of the base names.tsv, so its declaration is the one the base revision generates;
    ga2gen.h then lists the base rows in the base's order and equals the base revision's ga2gen.h. If any base row is
    missing (one of those columns changed or the row was removed since the base), the split is refused and every row goes
    to ga2gen.h: still correct, only slower to build."""
    label = label or 'the base'
    if not base_path:
        return rows, [], label
    cur_lines = names_lines(os.path.join(db, 'names.tsv'))
    if len(cur_lines) != len(rows):
        print('thunkgen: --base: names.tsv lines do not map one to one onto rows; not splitting', file=sys.stderr)
        return rows, [], label

    def key(line):
        return tuple(line.split('\t')[:4])
    base_keys = [key(l) for l in names_lines(base_path)]
    cur_keys = [key(l) for l in cur_lines]
    cur = dict(zip(cur_keys, rows))
    missing = [k for k in base_keys if k not in cur]
    if missing or len(set(base_keys)) != len(base_keys):
        print('thunkgen: --base: %d base rows changed or removed (first: %s); not splitting the header' %
              (len(missing), (missing or base_keys)[0][0]), file=sys.stderr)
        return rows, [], label
    in_base = set(base_keys)
    return [cur[k] for k in base_keys], [r for r, k in zip(rows, cur_keys) if k not in in_base], label


def split_batch(a, rows, clusters):
    """Freeze the two existing headers at a cutoff, or reject the entire generation."""
    if not a.base:
        raise ValueError('--batch-base requires --base')

    def keys(path):
        lines = names_lines(path)
        result = [tuple(line.split('\t')[:4]) for line in lines]
        if not result or any(len(key) != 4 for key in result) or len(set(result)) != len(result):
            raise ValueError('invalid or duplicate header keys in %s' % path)
        return result

    base = keys(a.base)
    cutoff = keys(os.path.join(a.batch_base, 'names.tsv'))
    current = keys(os.path.join(a.db, 'names.tsv'))
    if len(current) != len(rows) or cutoff[:len(base)] != base:
        raise ValueError('batch cutoff does not match the slice base')
    if current[:len(cutoff)] != cutoff:
        raise ValueError('batch cutoff rows changed, moved or disappeared')
    frozen_clusters = load_clusters(a.batch_base)
    for _, cluster, _, _ in cutoff:
        if frozen_clusters.get(cluster) != clusters[cluster]:
            raise ValueError('batch cutoff addresses changed for %s' % cluster)
    return rows[:len(base)], rows[len(base):len(cutoff)], rows[len(cutoff):]


def cmd_generate(a):
    db, src_root = a.db, a.src
    errors = []
    clusters = load_clusters(db)
    rows = load_names(db, clusters, src_root, errors)
    if not errors:
        analyse_callouts(rows, src_root)
        check_fastpath(rows, src_root, errors)
    if errors:
        for e in errors:
            print('thunkgen: ' + e, file=sys.stderr)
        return 1
    cycles = load_cycles(db)
    idents = disc_identities(a.builds)
    discs = a.discs.split(',') if a.discs else DISC_ORDER
    if a.batch_base:
        try:
            base_rows, slice_rows, batch_rows = split_batch(a, rows, clusters)
        except (OSError, ValueError, KeyError) as e:
            print('thunkgen: --batch-base: %s' % e, file=sys.stderr)
            return 1
        base_label = a.base_label or 'the base'
    else:
        base_rows, slice_rows, base_label = split_base(rows, db, a.base, a.base_label)
    changed = 0
    for di, disc in enumerate(DISC_ORDER):
        if disc not in discs:
            continue
        changed += write_if_changed(os.path.join(a.out, disc, 'ga2gen.h'), gen_header(disc, di, base_rows, clusters))
        changed += write_if_changed(os.path.join(a.out, disc, 'ga2gen_slice.h'),
                                    gen_header(disc, di, slice_rows, clusters, slice_of=base_label))
        if a.batch_base:
            changed += write_if_changed(os.path.join(a.out, disc, 'ga2gen_batch.h'),
                                        gen_header(disc, di, batch_rows, clusters, a.batch_label or 'the batch base',
                                                   parent='ga2gen_slice.h'))
        changed += write_if_changed(os.path.join(a.out, disc, 'ga2gen.cpp'),
                                    gen_source(disc, di, rows, clusters, cycles, idents.get(disc, {}),
                                               batch=bool(a.batch_base)))
    # a stamp the build can depend on
    write_if_changed(os.path.join(a.out, 'thunkgen.stamp'), 'rows %d\n' % len(rows))
    print('thunkgen: %d names, %d implemented, %d files written' % (len(rows), sum(r.implemented for r in rows), changed))
    return 0


def cmd_check(a):
    errors = []
    clusters = load_clusters(a.db)
    rows = load_names(a.db, clusters, a.src, errors)
    if not errors:
        analyse_callouts(rows, a.src)
        check_fastpath(rows, a.src, errors)
    for e in errors:
        print('thunkgen: ' + e, file=sys.stderr)
    if not errors:
        for r in rows:
            if r.implemented and r.callouts:
                print('%s: call-outs (served on EE fibers, which start by themselves): %s' % (r.name, ', '.join(r.callouts)))
        print('thunkgen: %d names OK' % len(rows))
    return 1 if errors else 0


def cmd_import_inclusive(a):
    """GA2_CYCLE_PROFILE lines with a fifth column (mean inclusive cycles): db/cycles_inclusive.tsv rows for the disc
    (replaced). Only clusters that have a native function (names.tsv src) are kept: the file is the thunks' charge."""
    if a.disc not in DISC_ORDER:
        print('thunkgen: unknown disc', file=sys.stderr)
        return 1
    clusters = load_clusters(a.db)
    native = {r['cluster'] for r in read_tsv(os.path.join(a.db, 'names.tsv')) if r.get('src')}
    by_addr = {addrs[a.disc]: cid for cid, addrs in clusters.items() if addrs[a.disc] is not None}
    new = {}
    with open(a.profile) as f:
        for line in f:
            parts = line.rstrip('\n').split('\t')
            if len(parts) != 5:
                continue
            cid = by_addr.get(int(parts[0], 16))
            if cid in native:
                new[cid] = (int(parts[0], 16), int(parts[1]), float(parts[4]))
    path = os.path.join(a.db, 'cycles_inclusive.tsv')
    keep = [r for r in read_tsv(path) if r['disc'] != a.disc] if os.path.exists(path) else []
    rows = keep + [{'cluster': c, 'disc': a.disc, 'address': '%x' % v[0], 'entries': str(v[1]), 'mean_inclusive': '%.3f' % v[2]}
                   for c, v in sorted(new.items())]
    rows.sort(key=lambda r: (r['cluster'], DISC_ORDER.index(r['disc'])))
    with open(path, 'w') as f:
        f.write('cluster\tdisc\taddress\tentries\tmean_inclusive\n')
        for r in rows:
            f.write('\t'.join(r[k] for k in ('cluster', 'disc', 'address', 'entries', 'mean_inclusive')) + '\n')
    print('thunkgen: %d native clusters with inclusive cycles for %s' % (len(new), a.disc))
    return 0


def cmd_import_cycles(a):
    """GA2_CYCLE_PROFILE lines are '<address hex>\\t<entries>\\t<mean>\\t<total>'. Replaces the disc's rows."""
    if a.disc not in DISC_ORDER:
        print('thunkgen: unknown disc', file=sys.stderr)
        return 1
    clusters = load_clusters(a.db)
    by_addr = {}
    for cid, addrs in clusters.items():
        if addrs[a.disc] is not None:
            by_addr[addrs[a.disc]] = cid
    new = {}
    skipped = 0
    with open(a.profile) as f:
        for line in f:
            parts = line.rstrip('\n').split('\t')
            if len(parts) != 4:
                continue
            addr = int(parts[0], 16)
            cid = by_addr.get(addr)
            if cid is None:
                skipped += 1
                continue
            new[cid] = (addr, int(parts[1]), float(parts[2]))
    path = os.path.join(a.db, 'cycles.tsv')
    keep = [r for r in read_tsv(path) if r['disc'] != a.disc]
    rows = keep + [{'cluster': c, 'disc': a.disc, 'address': '%x' % v[0], 'entries': str(v[1]), 'mean_cycles': '%.3f' % v[2]}
                   for c, v in sorted(new.items())]
    rows.sort(key=lambda r: (r['cluster'], DISC_ORDER.index(r['disc'])))
    with open(path, 'w') as f:
        f.write('cluster\tdisc\taddress\tentries\tmean_cycles\n')
        for r in rows:
            f.write('\t'.join(r[k] for k in ('cluster', 'disc', 'address', 'entries', 'mean_cycles')) + '\n')
    print('thunkgen: %d clusters recorded for %s (%d profile addresses not at a cluster start)' % (len(new), a.disc, skipped))
    return 0


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    sub = ap.add_subparsers(dest='cmd', required=True)
    for name in ('generate', 'check', 'import-cycles', 'import-inclusive'):
        p = sub.add_parser(name)
        p.add_argument('--db', default=os.path.join(D, 'db'))
        p.add_argument('--src', default=os.path.join(D, 'src'))
        if name == 'generate':
            p.add_argument('--out', required=True)
            p.add_argument('--builds', default=None, help='configs/verified-builds.json (disc -> program file name and entry)')
            p.add_argument('--discs', default=None)
            p.add_argument('--base', default=None,
                           help='names.tsv of a base revision: ga2gen.h keeps only its rows, ga2gen_slice.h the rest')
            p.add_argument('--base-label', default=None, help='how ga2gen_slice.h names the base (e.g. a commit)')
            p.add_argument('--batch-base', help='cutoff db directory with names.tsv and clusters.tsv (requires --base)')
            p.add_argument('--batch-label', help='how ga2gen_batch.h names the cutoff')
        if name in ('import-cycles', 'import-inclusive'):
            p.add_argument('--disc', required=True)
            p.add_argument('profile')
    a = ap.parse_args(argv)
    return {'generate': cmd_generate, 'check': cmd_check, 'import-cycles': cmd_import_cycles,
            'import-inclusive': cmd_import_inclusive}[a.cmd](a)


if __name__ == '__main__':
    sys.exit(main())
