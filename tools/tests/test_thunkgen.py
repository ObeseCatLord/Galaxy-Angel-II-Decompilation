#!/usr/bin/env python3
"""test_thunkgen.py: unit tests of tools/thunkgen.py (task T4). No game data: a synthetic clusters/names database.

    python3 -I tools/tests/test_thunkgen.py

If GA2_RUNTIME_INCLUDES is set (include directories of the runtime, os.pathsep separated; `cxx` from GA2_CXX or clang++),
the generated glue for a synthetic function set is also compiled (syntax only, C++20, all five discs) together with a
hand-written implementation, which instantiates every call-in thunk and call-out stub.
"""
import os
import shutil
import subprocess
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
D = os.path.dirname(os.path.dirname(HERE))
sys.path.insert(0, os.path.join(D, 'tools'))
import thunkgen as T  # noqa: E402

CLUSTERS = """cluster\tname_hint\tname_src\towner\towner_src\tndiscs\tzettai\tmugen-1\tmugen-2\teigou-1\teigou-2\tsize_max\tmatch\tmin_score
C00001\t\t\tgame\t\t5\t100000\t100010\t100020\t100030\t100040\t64\traw\t1.0
C00002\t\t\tgame\t\t5\t100100\t100110\t100120\t100130\t100140\t64\traw\t1.0
C00003\t\t\tgame\t\t3\t100200\t-\t100220\t-\t100240\t64\tnorm1\t1.0
C00004\t\t\tgame\t\t1\t-\t-\t-\t100330\t-\t64\tsingle\t0
"""

NAMES = """name\tcluster\tsignature\tsrc\tnotes
CIdxRead::Find\tC00001\ti32(gptr<CIdxRead> self, gptr<const char> key, f32 scale, i64 big, u8 flag)\tgame/idx.cpp\t
CIdxRead::Hash\tC00002\tu32(gptr<const char> s)\t\tstill recompiled
Odd::Thing\tC00003\tvoid()\tgame/odd.cpp\t
OnlyEigou1\tC00004\tgptr<void>(gptr<gptr<CIdxRead>> pp)\t\t
"""

IDX = """#include "ga2gen.h"
GA2_BEGIN_DISC_NS
i32 dummy;
int32_t CIdxRead_Find(::ga2::gptr<::ga2::types::CIdxRead> self, ::ga2::gptr<const char> key, float scale, int64_t big, uint8_t flag)
{
    // CIdxRead_Hash mentioned only in a comment is not a call
    return int32_t(CIdxRead_Hash(key)) + int32_t(scale) + int32_t(big) + flag;
}
GA2_END_DISC_NS
"""
ODD = """#include "ga2gen.h"
GA2_BEGIN_DISC_NS
void Odd_Thing() { }
GA2_END_DISC_NS
"""


def read(path):
    with open(path) as f:
        return f.read()


def write(path, text):
    os.makedirs(os.path.dirname(path), exist_ok=True)
    with open(path, 'w') as f:
        f.write(text)


class Tmp(unittest.TestCase):
    def setUp(self):
        self.d = tempfile.mkdtemp(prefix='thunkgen-test-')
        write(self.d + '/db/clusters.tsv', CLUSTERS)
        write(self.d + '/db/names.tsv', NAMES)
        write(self.d + '/src/game/idx.cpp', IDX.replace('i32 dummy;', ''))
        write(self.d + '/src/game/odd.cpp', ODD)

    def tearDown(self):
        shutil.rmtree(self.d)

    def run_gen(self, *extra):
        return T.main(['generate', '--db', self.d + '/db', '--src', self.d + '/src', '--out', self.d + '/out', *extra])


class SignatureTests(unittest.TestCase):
    def test_accepts(self):
        r, p = T.parse_signature('i32(gptr<CIdxRead> self, gptr<const char> key)')
        self.assertEqual(r.cxx(), 'int32_t')
        self.assertEqual([x[0].cxx() for x in p], ['::ga2::gptr<::ga2::types::CIdxRead>', '::ga2::gptr<const char>'])
        self.assertEqual([x[1] for x in p], ['self', 'key'])
        r, p = T.parse_signature('void()')
        self.assertEqual((r.kind, p), ('void', []))
        r, p = T.parse_signature('gptr<void>(gptr<gptr<X>>, f32, u64)')
        self.assertEqual(r.cxx(), '::ga2::gptr<void>')
        self.assertEqual(p[0][0].cxx(), '::ga2::gptr<::ga2::gptr<::ga2::types::X>>')
        self.assertEqual([x[1] for x in p], [None, None, None])

    def test_rejects_types_without_a_verified_rule(self):
        for bad in ('bool(i32 a)', 'f64(i32 a)', 'i32(f64 a)', 'u128()', 'i32(Foo x)', 'i32(int a)', 'void(void a)',
                    'i32(i32 a, i32 a)', 'i32(i32', 'i32 (i32) x', 'Foo()', 'i32(gptr<const> p)', 'i32(gptr p)'):
            with self.assertRaises(T.SigError, msg=bad):
                T.parse_signature(bad)

    def test_mangle(self):
        self.assertEqual(T.mangle('CIdxRead::Find'), 'CIdxRead_Find')
        self.assertEqual(T.mangle('A::~A'), 'A_d_A')


class DatabaseTests(Tmp):
    def load(self):
        errors = []
        c = T.load_clusters(self.d + '/db')
        rows = T.load_names(self.d + '/db', c, self.d + '/src', errors)
        return rows, errors

    def test_loads(self):
        rows, errors = self.load()
        self.assertEqual(errors, [])
        self.assertEqual([r.name for r in rows], ['CIdxRead::Find', 'CIdxRead::Hash', 'Odd::Thing', 'OnlyEigou1'])
        self.assertEqual([r.implemented for r in rows], [True, False, True, False])

    def test_errors(self):
        write(self.d + '/db/names.tsv', NAMES + 'CIdxRead::Find\tC00002\tvoid()\t\t\n'      # duplicate name
              + 'Other\tC00001\tvoid()\t\t\n'                                              # duplicate cluster
              + 'Ghost\tC09999\tvoid()\t\t\n'                                              # unknown cluster
              + 'Bad Name\tC00002\tvoid()\t\t\n'
              + 'NoSrc\tC00002\tvoid()\tgame/missing.cpp\t\n'
              + 'Esc\tC00002\tvoid()\t../x.cpp\t\n'
              + 'BoolFn\tC00002\tbool()\t\t\n')
        rows, errors = self.load()
        text = '\n'.join(errors)
        for needle in ('name CIdxRead::Find already used', 'cluster C00001 already used', 'C09999', "bad name 'Bad Name'",
                       'does not exist', 'relative path', "type 'bool'"):
            self.assertIn(needle, text)

    def test_generate_refuses_a_bad_database(self):
        write(self.d + '/db/names.tsv', NAMES + 'X\tC09999\tvoid()\t\t\n')
        self.assertEqual(self.run_gen(), 1)
        self.assertFalse(os.path.exists(self.d + '/out/zettai/ga2gen.h'))


class CalloutTests(Tmp):
    def callouts(self):
        errors = []
        rows = T.load_names(self.d + '/db', T.load_clusters(self.d + '/db'), self.d + '/src', errors)
        self.assertEqual(errors, [])
        T.analyse_callouts(rows, self.d + '/src')
        return {r.name: r.callouts for r in rows}

    def test_direct_use_of_a_recompiled_name(self):
        c = self.callouts()
        self.assertEqual(c['CIdxRead::Find'], ['CIdxRead::Hash'])  # the comment mention does not count; the call does
        self.assertEqual(c['Odd::Thing'], [])

    def test_through_a_native_callee_and_markers(self):
        write(self.d + '/src/game/odd.cpp', ODD.replace('void Odd_Thing() { }', 'void Odd_Thing() { CIdxRead_Find(0, 0, 0, 0, 0); }'))
        self.assertEqual(self.callouts()['Odd::Thing'], ['CIdxRead::Hash'])  # inherited through the native callee
        write(self.d + '/src/game/odd.cpp', ODD.replace('void Odd_Thing() { }', 'void Odd_Thing() { ga2::call<void()>(0x100000); }'))
        self.assertEqual(self.callouts()['Odd::Thing'], ['<indirect call: ga2::call>'])

    def test_a_callee_that_becomes_native_is_no_callout(self):
        write(self.d + '/db/names.tsv', NAMES.replace('CIdxRead::Hash\tC00002\tu32(gptr<const char> s)\t\t',
                                                      'CIdxRead::Hash\tC00002\tu32(gptr<const char> s)\tgame/hash.cpp\t'))
        write(self.d + '/src/game/hash.cpp', '#include "ga2gen.h"\nGA2_BEGIN_DISC_NS\nuint32_t CIdxRead_Hash(::ga2::gptr<const char>) { return 0; }\nGA2_END_DISC_NS\n')
        self.assertEqual(self.callouts()['CIdxRead::Find'], [])


class GenerationTests(Tmp):
    def test_fragments_on_a_disc_with_the_native(self):
        header, *rows = NAMES.splitlines()
        flags = ['', '', 'selftimed,fragments', '']
        names = [header + '\tflags', *(row + '\t' + flag for row, flag in zip(rows, flags, strict=True))]
        write(self.d + '/db/names.tsv', '\n'.join(names) + '\n')
        self.assertEqual(self.run_gen(), 0)
        zettai = read(self.d + '/out/zettai/ga2gen.cpp')
        self.assertIn('std::span<const ::ga2::native::Fragment> Odd_Thing_Fragments();', zettai)
        self.assertIn('reinterpret_cast<void *>(&Odd_Thing), "", true, &Odd_Thing_Fragments, &::ga2::abi::runNative<&Odd_Thing>, ::ga2::abi::argRegistersOf<&Odd_Thing>()}', zettai)
        self.assertNotIn('Odd_Thing_Fragments', read(self.d + '/out/mugen-1/ga2gen.cpp'))

    def test_generate(self):
        builds = self.d + '/builds.json'
        write(builds, '{"builds": [{"disc_id": "zettai", "serial": "SLXX_000.01", "entry": 1048584}]}')
        self.assertEqual(self.run_gen('--builds', builds), 0)
        h = read(self.d + '/out/zettai/ga2gen.h')
        c = read(self.d + '/out/zettai/ga2gen.cpp')
        self.assertIn('int32_t CIdxRead_Find(::ga2::gptr<::ga2::types::CIdxRead> self, ::ga2::gptr<const char> key, float scale, int64_t big, uint8_t flag);', h)
        self.assertIn('inline uint32_t CIdxRead_Hash(::ga2::gptr<const char> s) { return ::ga2::abi::callout<uint32_t>(0x00100100u, s); }', h)
        self.assertIn('kAddr_Odd_Thing = 0x00100200u', h)
        self.assertIn('struct CIdxRead;', h)
        self.assertIn('&::ga2::abi::callin<&CIdxRead_Find, 16u>', c)           # no profile: the default charge
        self.assertIn('"CIdxRead::Hash", false, nullptr, &::ga2::abi::runNative<&CIdxRead_Find>, ::ga2::abi::argRegistersOf<&CIdxRead_Find>()}', c)                                   # the callouts string of Find
        self.assertIn('{"zettai", "SLXX_000.01", 0x00100008u, kEntries, 2u}', c)
        # a function that does not exist on a disc: no entry, a loud stub
        h2 = read(self.d + '/out/mugen-1/ga2gen.h')
        c2 = read(self.d + '/out/mugen-1/ga2gen.cpp')
        self.assertIn('kOnDisc_Odd_Thing = false', h2)
        self.assertNotIn('"Odd::Thing"', c2)
        self.assertIn('{"mugen-1", "", 0x00000000u, kEntries, 1u}', c2)
        self.assertIn('does not exist on mugen-1', h2)
        # rerun: nothing is rewritten
        self.assertEqual(self.run_gen('--builds', builds), 0)

    def test_opaque_flag(self):
        write(self.d + '/db/names.tsv', NAMES.replace('name\tcluster\tsignature\tsrc\tnotes', 'name\tcluster\tsignature\tsrc\tnotes\tflags')
              .replace('still recompiled', 'still recompiled\topaque')
              .replace('game/idx.cpp\t\n', 'game/idx.cpp\t\t\n').replace('game/odd.cpp\t\n', 'game/odd.cpp\t\t\n')
              .replace('gptr<gptr<CIdxRead>> pp)\t\t\n', 'gptr<gptr<CIdxRead>> pp)\t\t\t\n'))
        self.assertEqual(self.run_gen(), 0)
        c = read(self.d + '/out/zettai/ga2gen.cpp')
        self.assertIn('const ::ga2::diff::OpaqueFn kOpaque[] = {', c)
        self.assertIn('{"CIdxRead::Hash", 0x00100100u, "w(w)"},', c)       # gptr arguments are 32-bit
        self.assertIn('kEntries, 2u, kOpaque, 1u};', c)
        # mugen-1 has Hash at 100110: the same row, its own address
        self.assertIn('{"CIdxRead::Hash", 0x00100110u, "w(w)"},', read(self.d + '/out/mugen-1/ga2gen.cpp'))
        self.assertEqual(T.opaque_signature(T.Row('X', 'C00001', 'f32(i8 a, u16 b, i64 c, f32 d, gptr<void> e)', '', '', 1)), 'f(bhdfw)')
        self.assertEqual(T.opaque_signature(T.Row('X', 'C00001', 'void()', '', '', 1)), 'v()')
        # an opaque function with a src is an error; an unknown flag is an error
        write(self.d + '/db/names.tsv', 'name\tcluster\tsignature\tsrc\tnotes\tflags\n'
              'CIdxRead::Hash\tC00002\tu32(gptr<const char> s)\tgame/odd.cpp\t\topaque\n'
              'Odd::Thing\tC00003\tvoid()\t\t\tbogus\n')
        rows, errors = DatabaseTests.load(self)
        text = '\n'.join(errors)
        self.assertIn('cannot have a src', text)
        self.assertIn("unknown flag 'bogus'", text)

    def test_replaced_flag(self):
        # a native the port replaces: it keeps its entry and is in the opaque table too; without a src it is an error
        write(self.d + '/db/names.tsv', 'name\tcluster\tsignature\tsrc\tnotes\tflags\n'
              'CIdxRead::Hash\tC00002\tu32(gptr<const char> s)\tgame/odd.cpp\t\treplaced\n')
        self.assertEqual(self.run_gen(), 0)
        c = read(self.d + '/out/zettai/ga2gen.cpp')
        self.assertIn('{"CIdxRead::Hash", 0x00100100u, "w(w)"},', c)
        self.assertIn('callin<&CIdxRead_Hash', c)
        self.assertIn('kEntries, 1u, kOpaque, 1u};', c)
        write(self.d + '/db/names.tsv', 'name\tcluster\tsignature\tsrc\tnotes\tflags\n'
              'CIdxRead::Hash\tC00002\tu32(gptr<const char> s)\t\t\treplaced\n')
        rows, errors = DatabaseTests.load(self)
        self.assertIn('needs a src', '\n'.join(errors))

    def test_cycles_are_used(self):
        write(self.d + '/db/cycles.tsv', 'cluster\tdisc\taddress\tentries\tmean_cycles\nC00001\tzettai\t100000\t7\t123.4\n')
        self.assertEqual(self.run_gen(), 0)
        self.assertIn('callin<&CIdxRead_Find, 123u>', read(self.d + '/out/zettai/ga2gen.cpp'))
        self.assertIn('callin<&CIdxRead_Find, 16u>', read(self.d + '/out/mugen-1/ga2gen.cpp'))

    def test_empty_names(self):
        write(self.d + '/db/names.tsv', 'name\tcluster\tsignature\tsrc\tnotes\n')
        self.assertEqual(self.run_gen(), 0)
        c = read(self.d + '/out/zettai/ga2gen.cpp')
        self.assertIn('nullptr, 0u}', c)

    def test_import_cycles(self):
        prof = self.d + '/profile.tsv'
        write(prof, '100000\t10\t42.500\t425\n100001\t1\t1.0\t1\n')
        self.assertEqual(T.main(['import-cycles', '--db', self.d + '/db', '--disc', 'zettai', prof]), 0)
        rows = T.read_tsv(self.d + '/db/cycles.tsv')
        self.assertEqual([(r['cluster'], r['disc'], r['mean_cycles']) for r in rows], [('C00001', 'zettai', '42.500')])
        self.assertEqual(T.load_cycles(self.d + '/db')[('C00001', 'zettai')], 42)

    @unittest.skipUnless(os.environ.get('GA2_RUNTIME_INCLUDES'), 'GA2_RUNTIME_INCLUDES not set')
    def test_generated_glue_compiles(self):
        """Syntax-check (and instantiate every thunk and stub of) the generated glue for all five discs."""
        cxx = os.environ.get('GA2_CXX', 'clang++')
        self.assertEqual(self.run_gen(), 0)
        write(self.d + '/src/game/idx.cpp', IDX.replace('i32 dummy;', ''))
        incs = []
        for p in os.environ['GA2_RUNTIME_INCLUDES'].split(os.pathsep):
            incs += ['-isystem', p]
        for di, disc in enumerate(T.DISC_ORDER):
            for f in (self.d + '/out/%s/ga2gen.cpp' % disc, self.d + '/src/game/idx.cpp', self.d + '/src/game/odd.cpp'):
                cmd = [cxx, '-std=c++20', '-fsyntax-only', '-msse4.1', '-fno-strict-aliasing', '-fwrapv', '-ffp-contract=off',
                       '-fsigned-char', '-DGA2_DISC=%d' % di, '-I' + D + '/include', '-I' + self.d + '/out/' + disc, *incs, f]
                r = subprocess.run(cmd, capture_output=True, text=True)
                self.assertEqual(r.returncode, 0, '%s: %s\n%s' % (disc, f, r.stderr[-3000:]))


if __name__ == '__main__':
    unittest.main()
