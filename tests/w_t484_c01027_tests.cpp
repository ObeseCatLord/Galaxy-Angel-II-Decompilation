#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, other=0x910000u;
constexpr uint32_t firstOffsets[]{0x1f0u,0x1f4u,0x1f0u,0x254u,0x1f4u};
constexpr uint32_t secondOffsets[]{0x1f4u,0x1f8u,0x1f4u,0x258u,0x1f8u};

void seed(Env &env, uint32_t active, uint32_t first, int32_t second)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self),0,0x80u);
    std::memset(mem(other),0,0x300u);
    put32(self+0x08u,active);
    put32(self+0x0cu,0xabcdef01u);
    put32(other+firstOffsets[GA2_DISC],first);
    put32(other+secondOffsets[GA2_DISC],static_cast<uint32_t>(second));
}

void runCase(bool guest, uint32_t active, uint32_t first, int32_t second, int64_t mode,
             uint32_t expectedActive, uint32_t expectedState)
{
    Env env;
    if (!env.ok) return;
    seed(env,active,first,second);
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t s0=pattern(16u), s1=pattern(17u), s2=pattern(18u), s3=pattern(19u), ra=kReturn;
    invoke<&CConfigWin0_vfn_8>(env,guest,kAddr_CConfigWin0_vfn_8,gptr<void>(self),gptr<void>(other),mode);
    GA2T_CHECK(get32(self+0x08u)==expectedActive);
    GA2T_CHECK(get32(self+0x0cu)==expectedState);
    GA2T_CHECK(get64(entrySp-0x30u)==s0);
    GA2T_CHECK(get64(entrySp-0x28u)==s1);
    GA2T_CHECK(get64(entrySp-0x20u)==s2);
    GA2T_CHECK(get64(entrySp-0x18u)==s3);
    GA2T_CHECK(get64(entrySp-0x10u)==ra);
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(env.preserved());
}

void cases(bool guest)
{
    // The inactive guard returns before either getter, even with a mode that would otherwise dispatch.
    runCase(guest,0u,0x1fu,0,0,0u,0xabcdef01u);
    // Mode 1 closes the active window without reading the second word.
    runCase(guest,1u,0x1fu,0,1,0u,0xabcdef01u);
    // Other nonzero modes call the first getter but preserve the active window.
    runCase(guest,1u,0x1fu,0,2,1u,0xabcdef01u);
    // Mode 0's likely delay slot clears active when C01540 is nonzero.
    runCase(guest,1u,0x1fu,7,0,0u,0xabcdef01u);
    // A zero second word and first word 30 selects state 2, then clears active.
    runCase(guest,1u,0x1eu,0,0,0u,2u);
    // Other first words clear active without changing the state word.
    runCase(guest,1u,0x12345678u,0,0,0u,0xabcdef01u);
}
}

int runW484C01027()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) cases(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW484C01027);
}
#endif
GA2_END_DISC_NS
