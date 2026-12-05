// Smoke test of the self-registering test hook (GA2T_REGISTER, test_support.h): proves that a tests/w_*.cpp file is
// compiled for every disc and its function runs from main.cpp without editing a shared file. Template for wave tests.
#include "ga2gen.h"

#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

    int runRegistrySelftest()
    {
        installArena();
        const int before = counters().failures;
        GA2T_CHECK(registered().size() >= 1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runRegistrySelftest);
} // namespace tests
GA2_END_DISC_NS
