#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t6.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, ramps=0x910000u, records=0x920000u, slotNode=0x930000u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
constexpr uint32_t secondOff=0x88u, copySize=0x14u, valueOff=0xa4u, clearOff=0x9cu, twiceOff=0xa0u, clockOff=0x9cu, limitOff=0xa0u;
#else
constexpr uint32_t secondOff=0x90u, copySize=0x1cu, valueOff=0xb4u, clearOff=0xacu, twiceOff=0xb0u, clockOff=0xacu, limitOff=0xb0u;
#endif
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t dbgA=0x2b6610u,dbgB=0x2b6614u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t dbgA=0x2d2b10u,dbgB=0x2d2b14u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t dbgA=0x2b8110u,dbgB=0x2b8114u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t dbgA=0x2e0b90u,dbgB=0x2e0b94u;
#else
constexpr uint32_t dbgA=0x2d3b90u,dbgB=0x2d3b94u;
#endif
void setup(Env &e,uint32_t count=0u) {
    clearArena(); e.prepare();
    put32(self+0x48u,2u); put32(self+0x54u,ramps); put32(self+0x58u,records);
    put32(self+0x60u,count); put32(self+0x64u,0u); put32(self+0x68u,0u);
    put32(self+0x70u,floatBitsOf(249.0f));
    put32(self+clockOff,floatBitsOf(0.0f)); put32(self+limitOff,floatBitsOf(0.0f));
    put32(ramps+0x10u,0xffffffffu); put32(ramps+0x30u,0xffffffffu);
    put32(kData_AxlBss+0x25c8u,1000u); put32(kData_AxlBss+0x25ccu,0u);
    put32(kData_Float_2ceef0,floatBitsOf(4.0f));
    put32(dbgA,1u); put32(dbgB,2u);
}
void checkFrame(Env &e,uint32_t sp,float f20,float f21) {
    GA2T_CHECK(get(e.ctx,29u)==sp);
    GA2T_CHECK(e.preserved());
    GA2T_CHECK(get64(sp-0x30u)==pattern(16u));
    GA2T_CHECK(get64(sp-0x28u)==pattern(17u));
    GA2T_CHECK(get64(sp-0x20u)==pattern(18u));
    GA2T_CHECK(get64(sp-0x18u)==kReturn);
    GA2T_CHECK(get32(sp-0x10u)==floatBitsOf(f20));
    GA2T_CHECK(get32(sp-8u)==floatBitsOf(f21));
}
void disabled(bool guest) {
    Env e; if(!e.ok)return; setup(e); put32(self+0x48u,0u);
    const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));
    const float f20=e.ctx.f[20],f21=e.ctx.f[21];
    invoke<&AdvMode_CEndingMgr_vfn_2_C04202>(e,guest,kAddr_AdvMode_CEndingMgr_vfn_2_C04202,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70u)==floatBitsOf(249.0f));
    checkFrame(e,sp,f20,f21);
}
void advanceNoEvent(bool guest) {
    Env e; if(!e.ok)return; setup(e);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(self+0x9cu,floatBitsOf(1.0f)); put32(self+0xa0u,floatBitsOf(1.0f));
#else
    put32(self+0x90u,0u); put32(self+0x74u,0u);
    put32(self+0xacu,floatBitsOf(1.0f)); put32(self+0xb0u,floatBitsOf(1.0f));
#endif
    const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));
    const float f20=e.ctx.f[20],f21=e.ctx.f[21];
    invoke<&AdvMode_CEndingMgr_vfn_2_C04202>(e,guest,kAddr_AdvMode_CEndingMgr_vfn_2_C04202,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x70u)==floatBitsOf(250.0f));
    GA2T_CHECK(get32(self+0x64u)==0u);
    checkFrame(e,sp,f20,f21);
}
void dueSlotEvent(bool guest,uint32_t kind) {
    Env e; if(!e.ok)return; setup(e,1u);
    put32(self+0x64u,0xffffffffu);
    put32(records,kind); put32(records+4u,floatBitsOf(250.0f)); put32(records+8u,0x1234u);
    put32(records+0x28u,floatBitsOf(1.5f));
    for(uint32_t i=0;i<copySize;i+=4u) put32(self+0x74u+i,0x51000000u+i);
    put32(self+0x74u,slotNode); put32(self+secondOff,0u);
    put32(self+clockOff,floatBitsOf(1.0f)); put32(self+limitOff,floatBitsOf(1.0f));
    const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));
    const float f20=e.ctx.f[20],f21=e.ctx.f[21];
    invoke<&AdvMode_CEndingMgr_vfn_2_C04202>(e,guest,kAddr_AdvMode_CEndingMgr_vfn_2_C04202,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x64u)==0u);
    GA2T_CHECK(get32(self+0x70u)==floatBitsOf(250.0f));
    GA2T_CHECK(get32(self+0x74u)==0u);
    GA2T_CHECK(get32(self+secondOff)==slotNode);
    GA2T_CHECK(get32(self+valueOff)==(kind==4u?1u:0u));
    GA2T_CHECK(get32(self+twiceOff)==floatBitsOf(3.0f));
    GA2T_CHECK(get32(self+clearOff)==0u);
    checkFrame(e,sp,f20,f21);
}
void notDue(bool guest) {
    Env e; if(!e.ok)return; setup(e,1u);
    put32(self+0x64u,0xffffffffu);
    put32(records,2u); put32(records+4u,floatBitsOf(251.0f));
    put32(records+0x28u,floatBitsOf(1.5f));
    const uint32_t sp=static_cast<uint32_t>(get(e.ctx,29u));
    const float f20=e.ctx.f[20],f21=e.ctx.f[21];
    invoke<&AdvMode_CEndingMgr_vfn_2_C04202>(e,guest,kAddr_AdvMode_CEndingMgr_vfn_2_C04202,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x64u)==0xffffffffu);
    GA2T_CHECK(get32(self+0x70u)==floatBitsOf(250.0f));
    checkFrame(e,sp,f20,f21);
}
}
int runW554C04202() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        disabled(guest); advanceNoEvent(guest); notDue(guest); dueSlotEvent(guest,2u); dueSlotEvent(guest,4u);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW554C04202);
}
GA2_END_DISC_NS
