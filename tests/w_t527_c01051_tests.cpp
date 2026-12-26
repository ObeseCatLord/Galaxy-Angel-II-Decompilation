#include "ga2gen.h"
#include "w_t115_support.h"

#include <array>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, tail=0x910000u, scene=0x920000u, data=0x930000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t tailSlots[]{0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
constexpr uint32_t settingsOffsets[]{0x8b3cu,0x9d85u,0x8b44u,0xae98u,0x9d89u};
void put8(uint32_t address,uint8_t value) { *mem(address)=value; }

void seed(Env &env,int32_t selected,bool alternate)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(self),0,0x200u);
    std::memset(mem(tail),0,0x8000u);
    std::memset(mem(scene),0,0x40u);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1cu,data);
    put32(tailSlots[GA2_DISC],tail);
#if GA2_DISC_IS(ZETTAI)
    put32(tail+0x7878u,alternate?1u:0u); put32(tail+0x7864u,static_cast<uint32_t>(selected)); put32(tail+0x7840u,static_cast<uint32_t>(selected));
#else
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t base=0x8380u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base=0xd880u;
#else
    constexpr uint32_t base=0xab80u;
#endif
    put32(tail+base+0x38u,alternate?1u:0u); put32(tail+base+0x24u,static_cast<uint32_t>(selected)); put32(tail+base,static_cast<uint32_t>(selected));
#endif
    for(uint32_t i=0;i<0xb0u;++i) put8(data+settingsOffsets[GA2_DISC]+i,static_cast<uint8_t>(i*7u+3u));
    for(uint32_t i=0;i<8u;++i) put8(data+settingsOffsets[GA2_DISC]+i,static_cast<uint8_t>(i+4u));
    for(const uint32_t off:{8u,9u,10u}) put8(data+settingsOffsets[GA2_DISC]+off,static_cast<uint8_t>(0x30u+off));
    put32(self+8u,0x11111111u); put32(self+0xcu,0x22222222u);
    put32(self+0x14u,0x33333333u); put32(self+0x1cu,0x44444444u);
}

void caseRun(bool guest,int32_t selected,bool alternate)
{
    Env env; if(!env.ok) return;
    seed(env,selected,alternate);
    const uint32_t entrySp=static_cast<uint32_t>(get(env.ctx,29u));
    const uint64_t s0=pattern(16u),ra=kReturn;
    invoke<&CConfigWin0_vfn_2>(env,guest,kAddr_CConfigWin0_vfn_2,gptr<void>(self));
    GA2T_CHECK(get32(self+8u)==0u && get32(self+0xcu)==0u && get32(self+0x14u)==0u && get32(self+0x1cu)==0u);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(self+0x158u)==(selected<0?1u:0u));
#else
    GA2T_CHECK(get32(self+0xccu)==(selected<0?1u:0u));
#endif
#if GA2_FAMILY_IS(A)
    for(uint32_t i=0;i<8u;++i) GA2T_CHECK(get32(self+0x130u+4u*i)==(i==2u?0u:i+4u));
    GA2T_CHECK(get32(self+0x12cu)==0u);
#else
    constexpr uint32_t src[]{0u,1u,9u,10u,8u};
    for(uint32_t i=0;i<5u;++i) GA2T_CHECK(get32(self+0xb0u+4u*i)==(src[i]<8u ? 4u+src[i] : 0x30u+src[i]));
    GA2T_CHECK(get32(self+0xacu)==0u);
#endif
    GA2T_CHECK(get(env.ctx,29u)==entrySp);
    GA2T_CHECK(get64(entrySp-0x10u)==s0 && get64(entrySp-8u)==ra);
    GA2T_CHECK(env.preserved());
}
void cases(bool guest) { for(bool alternate:{false,true}) { caseRun(guest,-1,alternate); caseRun(guest,0,alternate); caseRun(guest,0x7fffffff,alternate); } }
}
int runW527C01051(){ const int before=::ga2test::counters().failures; for(bool guest:{false,true}) cases(guest); return ::ga2test::counters().failures-before; }
GA2T_REGISTER(runW527C01051);
}
#endif
GA2_END_DISC_NS
