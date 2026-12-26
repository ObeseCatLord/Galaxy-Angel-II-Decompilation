#include "ga2gen.h"
#include "ga2/vu0.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
namespace vu = ::ga2::vu0;

constexpr uint32_t selfAddr = 0x00900000u;
constexpr uint32_t otherAddr = 0x00910000u;
constexpr uint32_t inputAddr = 0x00920000u;
constexpr uint32_t matrixAddr = 0x00930000u;
constexpr uint32_t paramsAddr = 0x00940000u;

void putFloat(uint32_t address, float value)
{
    put32(address, floatBitsOf(value));
}

void boot(Env &env, bool hasMatrix, float dotAxis, float timer, float upper, float lower)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    vu::set(0u, _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f));

    putFloat(otherAddr + 0x190u, 1.0f);
    putFloat(otherAddr + 0x194u, 0.0f);
    putFloat(otherAddr + 0x198u, 0.0f);
    putFloat(otherAddr + 0x19cu, 0.0f);
    put32(inputAddr + 4u, hasMatrix ? matrixAddr : 0u);
    putFloat(inputAddr + 0x10u, timer);
    putFloat(matrixAddr + 0x20u, dotAxis);
    putFloat(matrixAddr + 0x24u, 0.0f);
    putFloat(matrixAddr + 0x28u, 0.0f);
    putFloat(matrixAddr + 0x2cu, 1.0f);
    putFloat(matrixAddr + 0x30u, 0.0f);
    putFloat(matrixAddr + 0x34u, 0.0f);
    putFloat(matrixAddr + 0x38u, 0.0f);
    putFloat(matrixAddr + 0x3cu, 0.0f);
    putFloat(paramsAddr + 8u, 2.0f); // cone angle
    putFloat(paramsAddr + 0x10u, upper);
    putFloat(paramsAddr + 0x0cu, 3.0f); // emission interval
    putFloat(paramsAddr + 0x14u, lower);
}

void caseC02188(bool guest, bool hasMatrix, float distance, float timer, float upper, float lower,
                float dotAxis, float expectedTimer)
{
    Env env;
    if (!env.ok)
        return;
    boot(env, hasMatrix, dotAxis, timer, upper, lower);
    const uint32_t f20 = floatBitsOf(env.ctx.f[20]);
    const uint32_t f21 = floatBitsOf(env.ctx.f[21]);
    const uint32_t f22 = floatBitsOf(env.ctx.f[22]);

    invoke<&C02188>(env, guest, kAddr_C02188, distance, 0.25f, gptr<void>(selfAddr), gptr<void>(otherAddr),
                    gptr<void>(inputAddr), gptr<void>(paramsAddr));

    GA2T_CHECK(get32(inputAddr + 0x10u) == floatBitsOf(expectedTimer));
    GA2T_CHECK(floatBitsOf(env.ctx.f[20]) == f20);
    GA2T_CHECK(floatBitsOf(env.ctx.f[21]) == f21);
    GA2T_CHECK(floatBitsOf(env.ctx.f[22]) == f22);
    GA2T_CHECK(get32(kStack - 0x10u) == f20);
    GA2T_CHECK(get32(kStack - 0x08u) == f21);
    GA2T_CHECK(get64(kStack - 0x18u) == kReturn);
    if (distance == 1.0f && upper == 2.0f && lower == 0.0f)
    {
        GA2T_CHECK(vu::q() == 1.0f);
        GA2T_CHECK(vu::lane<vu::x>(vu::reg(6u)) == 1.0f);
        GA2T_CHECK(vu::lane<vu::w>(vu::reg(6u)) == 0.0f);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}

int runW453C02188()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        caseC02188(guest, true, 1.0f, 0.5f, 2.0f, 0.0f, 1.0f, 0.25f);  // in-range matching angle, timer counts down
        caseC02188(guest, true, 1.0f, 0.5f, 1.0f, 1.0f, 1.0f, 0.25f);  // both range comparisons include equality
        caseC02188(guest, true, 2.5f, 0.5f, 2.0f, 0.0f, 1.0f, 0.5f);   // above upper distance bound
        caseC02188(guest, true, 1.0f, 0.5f, 2.0f, 1.25f, 1.0f, 0.5f);  // below lower distance bound
        caseC02188(guest, true, 1.0f, 0.5f, 2.0f, 0.0f, -1.0f, 0.5f); // cosine gate misses
        caseC02188(guest, false, 1.0f, 0.0f, 2.0f, 0.0f, 0.0f, -0.25f); // expired timer, null matrix takes delay path
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW453C02188);
}
#endif
GA2_END_DISC_NS
