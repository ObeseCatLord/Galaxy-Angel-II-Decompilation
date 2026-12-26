#include "ga2gen.h"
#include "w_t115_support.h"

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kAddr[]{0x1478b8u,0x14a630u,0x148160u,0x14b960u,0x14b1f8u};
constexpr uint32_t kSelf=0x00900000u, kScene=0x00910000u, kData=0x00920000u;
constexpr uint32_t kObject[]{0x00930000u,0x00930100u,0x00930200u};
constexpr uint32_t kInputSlot[]{0u,0x2d93b4u,0u,0x2e7434u,0x2da45cu};
constexpr uint32_t kSceneSlot[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t kDataOffset[]{0u,0x9d98u,0u,0xaeacu,0x9d9cu};

void seed(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf),0,0x40u);
    put32(kSelf+4u,0x008f0000u);
    for (uint32_t i=0;i<3u;++i) {
        put32(kSelf+0x28u+4u*i,kObject[i]);
        put32(kObject[i]+0x10u,0x01234567u+i);
    }
    put32(kSceneSlot[GA2_DISC],kScene);
    put32(kScene+0x1cu,kData);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    put32(kInputSlot[GA2_DISC],2u);
#endif
}

void checkFrame(Env &env, uint32_t entrySp)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get64(entrySp-0x10u)==kReturn);
#else
    GA2T_CHECK(get64(entrySp-0x30u)==pattern(16u));
    GA2T_CHECK(get64(entrySp-0x28u)==pattern(17u));
    GA2T_CHECK(get64(entrySp-0x20u)==pattern(18u));
    GA2T_CHECK(get64(entrySp-0x18u)==pattern(19u));
    GA2T_CHECK(get64(entrySp-0x10u)==pattern(20u));
    GA2T_CHECK(get64(entrySp-8u)==kReturn);
#endif
    GA2T_CHECK(::t115test::get(env.ctx,29u)==entrySp);
    GA2T_CHECK(env.preserved());
}

void runCase(bool guest, int32_t mode, uint32_t value)
{
    Env env;
    if (!env.ok) return;
    seed(env);
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    invoke<&COmakeScoreAttackPage_vfn_4>(env,guest,kAddr[GA2_DISC],gptr<void>(kSelf),mode,value);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)value;
#else
    if (mode==1) {
        GA2T_CHECK(get32(kInputSlot[GA2_DISC])==value);
        GA2T_CHECK(get32(kData+kDataOffset[GA2_DISC])==value);
        for(uint32_t i=0;i<3u;++i) {
            const uint32_t initial=0x01234567u+i;
            GA2T_CHECK(get32(kObject[i]+0x10u)==(i==value?(initial|0x40000000u):(initial&0xbfffffffu)));
        }
    } else {
        for(uint32_t i=0;i<3u;++i) {
            const uint32_t initial=0x01234567u+i;
            GA2T_CHECK(get32(kObject[i]+0x10u)==(i==2u?(initial|0x40000000u):(initial&0xbfffffffu)));
        }
    }
#endif
    checkFrame(env,entrySp);
}

void cases(bool guest)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    runCase(guest,10,0u);
    runCase(guest,11,0u);
#else
    runCase(guest,0,0u); // Generic path runs the loop from the seeded global value.
    runCase(guest,1,1u); // Stores the input and selects exactly the second object.
#if GA2_DISC_IS(EIGOU_1)
    runCase(guest,10,0u);
#else
    runCase(guest,11,0u);
#endif
#endif
}
}

int runW490C01217()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) cases(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW490C01217);
}
GA2_END_DISC_NS
#endif
