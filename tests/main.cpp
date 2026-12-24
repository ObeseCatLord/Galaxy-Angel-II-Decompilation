// ga2d_tests: runs the art-free tests of the decompiled tree for every disc variant that is linked in.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#if defined(__unix__)
#include <sys/resource.h>
#endif

namespace ga2d_zettai::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_mugen_1::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_mugen_2::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_eigou_1::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_eigou_2::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
#include "test_support.h"

// GA2T_ONLY=<substring>: run only the registered suites whose name contains it (a translator's quick loop, e.g.
// GA2T_ONLY=W136). The fixed suites are skipped too. Unset, everything runs (the gate and final runs always do).
// GA2T_DISC=<disc>: run only that disc's suites (zettai, mugen-1, mugen-2, eigou-1, eigou-2). The discs do not depend on
// each other, so tools/run_tests.sh runs the five as parallel processes; together they are exactly the full suite.
namespace
{
    const char *const kDiscs[] = {"zettai", "mugen-1", "mugen-2", "eigou-1", "eigou-2"};
}

int main()
{
#if defined(__unix__)
    // No crash dumps: the guest memory makes each one several GB, and five discs crashing at once filled the disk.
    // The stack trace still reaches the journal. GA2T_CORE=1 keeps the dump.
    if (!std::getenv("GA2T_CORE"))
    {
        const rlimit none{0, 0};
        (void)setrlimit(RLIMIT_CORE, &none);
    }
#endif
    int failed = 0;
    const char *disc = std::getenv("GA2T_DISC");
    if (disc && !*disc)
        disc = nullptr;
    if (disc)
    {
        bool known = false;
        for (const char *d : kDiscs)
            known = known || !std::strcmp(d, disc);
        if (!known)
        {
            std::fprintf(stderr, "ga2d_tests: unknown GA2T_DISC=%s\n", disc);
            return 2;
        }
    }
    const auto wanted = [disc](const char *d) { return !disc || !std::strcmp(d, disc); };
    const char *only = std::getenv("GA2T_ONLY");
    if (only && !*only)
        only = nullptr;
    if (!only)
    {
        if (wanted("zettai"))
        {
            failed += ga2d_zettai::tests::run();
            failed += ga2d_zettai::tests::runN1();
            failed += ga2d_zettai::tests::runN4S();
            failed += ga2d_zettai::tests::runN4A();
            failed += ga2d_zettai::tests::runN4B();
            failed += ga2d_zettai::tests::runN4C();
            failed += ga2d_zettai::tests::runN5K();
            failed += ga2d_zettai::tests::runN5V();
            failed += ga2d_zettai::tests::runN5A();
            failed += ga2d_zettai::tests::runN5B();
            failed += ga2d_zettai::tests::runN5C();
            failed += ga2d_zettai::tests::runN5D();
            failed += ga2d_zettai::tests::runN6A();
            failed += ga2d_zettai::tests::runN6B();
            failed += ga2d_zettai::tests::runN6F();
            failed += ga2d_zettai::tests::runN6P();
        }
        if (wanted("mugen-1"))
        {
            failed += ga2d_mugen_1::tests::run();
            failed += ga2d_mugen_1::tests::runN1();
            failed += ga2d_mugen_1::tests::runN4S();
            failed += ga2d_mugen_1::tests::runN4A();
            failed += ga2d_mugen_1::tests::runN4B();
            failed += ga2d_mugen_1::tests::runN4C();
            failed += ga2d_mugen_1::tests::runN5K();
            failed += ga2d_mugen_1::tests::runN5V();
            failed += ga2d_mugen_1::tests::runN5A();
            failed += ga2d_mugen_1::tests::runN5B();
            failed += ga2d_mugen_1::tests::runN5C();
            failed += ga2d_mugen_1::tests::runN5D();
            failed += ga2d_mugen_1::tests::runN6A();
            failed += ga2d_mugen_1::tests::runN6B();
            failed += ga2d_mugen_1::tests::runN6F();
            failed += ga2d_mugen_1::tests::runN6P();
        }
        if (wanted("mugen-2"))
        {
            failed += ga2d_mugen_2::tests::run();
            failed += ga2d_mugen_2::tests::runN1();
            failed += ga2d_mugen_2::tests::runN4S();
            failed += ga2d_mugen_2::tests::runN4A();
            failed += ga2d_mugen_2::tests::runN4B();
            failed += ga2d_mugen_2::tests::runN4C();
            failed += ga2d_mugen_2::tests::runN5K();
            failed += ga2d_mugen_2::tests::runN5V();
            failed += ga2d_mugen_2::tests::runN5A();
            failed += ga2d_mugen_2::tests::runN5B();
            failed += ga2d_mugen_2::tests::runN5C();
            failed += ga2d_mugen_2::tests::runN5D();
            failed += ga2d_mugen_2::tests::runN6A();
            failed += ga2d_mugen_2::tests::runN6B();
            failed += ga2d_mugen_2::tests::runN6F();
            failed += ga2d_mugen_2::tests::runN6P();
        }
        if (wanted("eigou-1"))
        {
            failed += ga2d_eigou_1::tests::run();
            failed += ga2d_eigou_1::tests::runN1();
            failed += ga2d_eigou_1::tests::runN4S();
            failed += ga2d_eigou_1::tests::runN4A();
            failed += ga2d_eigou_1::tests::runN4B();
            failed += ga2d_eigou_1::tests::runN4C();
            failed += ga2d_eigou_1::tests::runN5K();
            failed += ga2d_eigou_1::tests::runN5V();
            failed += ga2d_eigou_1::tests::runN5A();
            failed += ga2d_eigou_1::tests::runN5B();
            failed += ga2d_eigou_1::tests::runN5C();
            failed += ga2d_eigou_1::tests::runN5D();
            failed += ga2d_eigou_1::tests::runN6A();
            failed += ga2d_eigou_1::tests::runN6B();
            failed += ga2d_eigou_1::tests::runN6F();
            failed += ga2d_eigou_1::tests::runN6P();
        }
        if (wanted("eigou-2"))
        {
            failed += ga2d_eigou_2::tests::run();
            failed += ga2d_eigou_2::tests::runN1();
            failed += ga2d_eigou_2::tests::runN4S();
            failed += ga2d_eigou_2::tests::runN4A();
            failed += ga2d_eigou_2::tests::runN4B();
            failed += ga2d_eigou_2::tests::runN4C();
            failed += ga2d_eigou_2::tests::runN5K();
            failed += ga2d_eigou_2::tests::runN5V();
            failed += ga2d_eigou_2::tests::runN5A();
            failed += ga2d_eigou_2::tests::runN5B();
            failed += ga2d_eigou_2::tests::runN5C();
            failed += ga2d_eigou_2::tests::runN5D();
            failed += ga2d_eigou_2::tests::runN6A();
            failed += ga2d_eigou_2::tests::runN6B();
            failed += ga2d_eigou_2::tests::runN6F();
            failed += ga2d_eigou_2::tests::runN6P();
        }
    }
    for (const auto &t : ga2test::registered())
    {
        if ((only && !std::strstr(t.name, only)) || !wanted(t.disc))
            continue;
        const int f = t.fn();
        if (f)
            std::fprintf(stderr, "FAIL [%s] %s: %d\n", t.disc, t.name, f);
        failed += f;
    }
    if (disc)
        std::printf("ga2d_tests: GA2T_DISC=%s (one disc)\n", disc);
    if (only)
        std::printf("ga2d_tests: GA2T_ONLY=%s (partial run)\n", only);
    std::printf("ga2d_tests: %d checks, %d failed\n", ga2test::counters().checks, ga2test::counters().failures);
    // Some registered suites report failures through GA2T_CHECK alone.
    if (ga2test::counters().failures)
        return 1;
    return failed ? 1 : 0;
}
