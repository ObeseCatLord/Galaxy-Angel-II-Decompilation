// ga2d_tests: runs the art-free tests of the decompiled tree for every disc variant that is linked in.
#include <cstdio>

namespace ga2d_zettai::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_mugen_1::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_mugen_2::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_eigou_1::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
namespace ga2d_eigou_2::tests { int run(); int runN1(); int runN4S(); int runN4A(); int runN4B(); int runN4C(); int runN5K(); int runN5V(); int runN5A(); int runN5B(); int runN5C(); int runN5D(); int runN6A(); int runN6B(); int runN6F(); int runN6P(); }
#include "test_support.h"

int main()
{
    int failed = 0;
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
    for (const auto &t : ga2test::registered())
    {
        const int f = t.fn();
        if (f)
            std::fprintf(stderr, "FAIL [%s] %s: %d\n", t.disc, t.name, f);
        failed += f;
    }
    std::printf("ga2d_tests: %d checks, %d failed\n", ga2test::counters().checks, ga2test::counters().failures);
    return failed ? 1 : 0;
}
