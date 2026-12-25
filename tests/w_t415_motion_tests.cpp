#include "ga2gen.h"
#include "w_t115_support.h"
#include "game/w_t415_c07073_motion.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
constexpr uint32_t object = 0x900000u;

void initialMotion415(float delay, float dt, bool waiting, float expectedDelay,
                      float x, float y, float z)
{
    clearArena();
    put32(object + 0x148u, floatBitsOf(delay));
    put32(object + 0xd0u, floatBitsOf(4.f));
    put32(object + 0xc0u, floatBitsOf(2.f));
    put32(object + 0xc4u, floatBitsOf(-1.f));
    put32(object + 0xc8u, floatBitsOf(0.5f));
    put32(object + 0x70u, floatBitsOf(1.f));
    put32(object + 0x74u, floatBitsOf(3.f));
    put32(object + 0x78u, floatBitsOf(-2.f));
    put32(object + 0x7cu, 0x12345678u);
    GA2T_CHECK(t415::advanceInitialMotion(object, dt) == waiting);
    GA2T_CHECK(get32(object + 0x148u) == floatBitsOf(expectedDelay));
    GA2T_CHECK(get32(object + 0x70u) == floatBitsOf(x));
    GA2T_CHECK(get32(object + 0x74u) == floatBitsOf(y));
    GA2T_CHECK(get32(object + 0x78u) == floatBitsOf(z));
    GA2T_CHECK(get32(object + 0x7cu) == 0x12345678u);
}
}
int runW415Motion()
{
    const int before = ::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    installArena();
    // Zettai 0x1b28a4-0x1b292c; Mugen-2 0x1b4344-0x1b43cc.
    initialMotion415(1.f, 0.25f, true, 0.75f, 1.f, 3.f, -2.f);
    initialMotion415(0.125f, 0.25f, true, -0.125f, 1.f, 3.f, -2.f);
    initialMotion415(0.f, 0.25f, false, 0.f, 3.f, 2.f, -1.5f);
    initialMotion415(-1.f, 0.5f, false, 0.f, 5.f, 1.f, -1.f);
#endif
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW415Motion);
}
GA2_END_DISC_NS
