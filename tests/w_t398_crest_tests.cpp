// Synthetic Crest dispatch and animation-query paths.
#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using namespace ::t115test;
using ::ga2::gptr;
void crest398(bool guest)
{
    constexpr uint32_t self=0x900000,table=0x920000,animator=0x930000,animTable=0x940000;
    constexpr uint32_t active=GA2_DISC_IS(EIGOU_1)?0x350u:0x330u;
    constexpr uint32_t state=GA2_DISC_IS(EIGOU_1)?0x354u:0x334u;
    constexpr uint32_t remaining=GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u;
    constexpr uint32_t anim=GA2_DISC_IS(EIGOU_1)?0xb50u:0xa50u;
    constexpr uint32_t animObj=GA2_DISC_IS(EIGOU_1)?0x764u:0x684u;
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    auto update=[&] { env.prepare(); invoke<&CUnitCrest_vfn_4>(env,guest,kAddr_CUnitCrest_vfn_4,gptr<void>(self),0.25f); };
    put32(self+8,table);
    const uint32_t slots[]{GA2_DISC_IS(EIGOU_1)?0x70u:0x60u,GA2_DISC_IS(EIGOU_1)?0x50u:0x48u,GA2_DISC_IS(EIGOU_1)?0x58u:0x50u};
    for(uint32_t slot:slots) { put16(table+slot,4); put32(table+slot+4,stubAddress(0)); }
    put32(self+state,3); update();
    GA2T_CHECK(stubs().seen.empty());
    put32(self+active,1);
    for(uint32_t i=0;i<3;++i) {
        stubs().seen.clear(); put32(self+state,3+i); put32(self+remaining,0);
        update();
        GA2T_CHECK(stubs().seen.size()==1);
        if(stubs().seen.size()==1) {
            GA2T_CHECK(stubs().seen[0].a0==self+4);
            GA2T_CHECK(stubs().seen[0].f12==floatBitsOf(0.25f));
        }
    }
    // State 3 bypasses animation entry changes, but checks whether animation 3 is done.
    stubs().reset(); put32(self+state,3); put32(self+remaining,1);
    put32(self+anim,3); put32(self+animObj,animator);
    vtableSlot(animator,animTable,0x38,8,stubAddress(1));
    stubs().results[1]={1}; update();
    GA2T_CHECK(stubs().seen.size()==2 && stubs().seen[1].a0==animator+8);
    GA2T_CHECK(get32(self+anim)==3 && (!guest || env.preserved()));
    // A completed animation 1 advances to 2 and calls the setter with 2.
    stubs().reset(); put32(self+state,4); put32(self+anim,1);
    put16(animTable+0x28,12); put32(animTable+0x2c,stubAddress(2));
    stubs().results[1]={0}; update();
    GA2T_CHECK(get32(self+anim)==2 && stubs().seen.size()==3);
    if(stubs().seen.size()==3) {
        GA2T_CHECK(stubs().seen[1].a0==animator+8);
        GA2T_CHECK(stubs().seen[2].a0==animator+12 && stubs().seen[2].a1==2);
    }
}
void target398(bool guest)
{
    constexpr uint32_t self=0x900000, other=0x920000;
    constexpr uint32_t target=GA2_DISC_IS(EIGOU_1)?0x360u:0x340u;
    constexpr uint32_t state=GA2_DISC_IS(EIGOU_1)?0x354u:0x334u;
    constexpr uint32_t stateAux=GA2_DISC_IS(EIGOU_1)?0x35cu:0x33cu;
    constexpr uint32_t fallback=GA2_DISC_IS(EIGOU_1)?0xb7cu:0xa7cu;
    constexpr uint32_t auxiliary=GA2_DISC_IS(EIGOU_1)?0x720u:0x648u;
    constexpr uint32_t reset=GA2_DISC_IS(EIGOU_1)?0x240u:0x234u;
    Env env; if(!env.ok) return; clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    auto update=[&] { env.prepare(); invoke<&CUnitCrest_vfn_8>(env,guest,kAddr_CUnitCrest_vfn_8,gptr<void>(self),0.125f); };
    put32(self+state,9); put32(self+stateAux,8); put32(self+auxiliary,7); put32(self+reset,6);
    update();
    GA2T_CHECK(get32(self+state)==0 && get32(self+stateAux)==0 && get32(self+target)==self);
    GA2T_CHECK(get32(self+auxiliary)==0 && get32(self+reset)==0);
    put32(self+target,0); put32(self+target+4,other); put32(self+fallback,1);
    put32(self+auxiliary,7); put32(self+reset,6); put32(self+stateAux,8);
    update();
    GA2T_CHECK(get32(self+state)==4 && get32(self+target)==other);
    GA2T_CHECK(get32(self+auxiliary)==0 && get32(self+reset)==0 && get32(self+stateAux)==8);
    // A valid target reaches the VU distance calculation and the state-3 exit.
    put32(self+fallback,0); put32(self+target,other);
    put32(other+(GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc),1);
    put32(other+(GA2_DISC_IS(EIGOU_1)?0x208:0x204),1);
    if(GA2_DISC_IS(EIGOU_1)) put32(other+0x184,1);
    put32(other+0x16c,GA2_DISC_IS(EIGOU_1)?0x14:0x0a);
    put32(other+(GA2_DISC_IS(EIGOU_1)?0x7c0:0x6e0),floatBitsOf(0.f));
    put32(other+0x190,floatBitsOf(3.f)); put32(other+0x194,floatBitsOf(4.f));
    put32(self+(GA2_DISC_IS(EIGOU_1)?0x21c:0x210),1);
    put32(self+(GA2_DISC_IS(EIGOU_1)?0xb50:0xa50),3);
    put32(self+(GA2_DISC_IS(EIGOU_1)?0x22c:0x220),1);
    put32(self+(GA2_DISC_IS(EIGOU_1)?0x230:0x224),1);
    update();
    GA2T_CHECK(get32(self+state)==3 && get32(self+target)==other);
    GA2T_CHECK(floatBitsOf(env.ctx.vu0_q)==floatBitsOf(5.f));
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW398Crest()
{
    const int before=::ga2test::counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    crest398(false); crest398(true); target398(false); target398(true);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW398Crest);
}
GA2_END_DISC_NS
