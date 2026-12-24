// Synthetic scene flags, timing, and constructor fixtures.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t173.h"
#include "w_t115_support.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t slots391[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t frameworkSlots391[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t blends391[]{0x2b68f4,0x2d2df4,0x2b83f4,0x2e0e74,0x2d3e74};
constexpr uint32_t scene391=0x940000, child391=0xa00000, self391=0x950000;
void setup391(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(slots391[GA2_DISC],scene391); put32(scene391+0x1c,child391);
}
void bits391(bool guest) {
    Env e; if(!e.ok) return; setup391(e);
    constexpr uint32_t tableOff[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t flagOff=4, first=5, count=5, mask=0x80;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t flagOff=0xc, first=5, count=5, mask=0x80;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t flagOff=0x10, first=6, count=6, mask=0x100;
#else
    constexpr uint32_t flagOff=0xc, first=6, count=6, mask=0x100;
#endif
    put32(child391+flagOff,0x40000000u); put32(child391+tableOff[GA2_DISC]+0x100,(1u<<first)|(1u<<(first+count-1)));
    invoke<&C01345>(e,guest,kAddr_C01345);
    GA2T_CHECK(get32(child391+flagOff)==(0x40000000u|mask|(mask<<(count-1))));
    put32(child391+tableOff[GA2_DISC]+0x100,0); e.prepare();
    invoke<&C01345>(e,guest,kAddr_C01345);
    GA2T_CHECK(get32(child391+flagOff)==(0x40000000u|mask|(mask<<(count-1))));
    GA2T_CHECK(!guest || e.preserved());
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t args=0x980000; put32(args,4); put32(args+4,2);
    auto run=[&](int64_t n) { e.prepare(); return invoke<&C03825>(e,guest,kAddr_C03825,0ull,0ull,0ull,n,gptr<uint32_t>(args)); };
    const uint32_t before=get32(child391+0xc);
    GA2T_CHECK(run(1)==4 && get32(child391+0xc)==before);
    GA2T_CHECK(run(2)==0 && get32(child391+0xc)==(before|0x04000000u|0x80000000u));
    put32(args+4,1); GA2T_CHECK(run(2)==0 && (get32(child391+0xc)&0x84000000u)==0x04000000u);
    put32(args+4,0); GA2T_CHECK(run(2)==0 && (get32(child391+0xc)&0x84000000u)==0);
    put32(args,5); GA2T_CHECK(run(2)==4);
    put32(args,0); put32(args+4,3); GA2T_CHECK(run(2)==4);
    GA2T_CHECK(!guest || e.preserved());
#endif
}
#if !GA2_DISC_IS(EIGOU_1)
void fade391(bool guest) {
    Env e; if(!e.ok) return; setup391(e);
    constexpr uint32_t fw=0x960000, controls=0x970000, blend=0x980000;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t timer=0x4c,state=0x6c;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t timer=0x50,state=0x6c;
#else
    constexpr uint32_t timer=0x88,state=0xa4;
#endif
    put32(frameworkSlots391[GA2_DISC],fw); put32(fw+0x24,controls); put32(blends391[GA2_DISC],blend);
    put32(self391+timer,floatBitsOf(4.f));
    invoke<&C06722>(e,guest,kAddr_C06722,gptr<void>(self391),0.5f);
    GA2T_CHECK(get32(self391+timer)==floatBitsOf(4.5f) && get32(self391+state)==0);
    e.prepare(); invoke<&C06722>(e,guest,kAddr_C06722,gptr<void>(self391),0.5f);
    GA2T_CHECK(get32(self391+timer)==floatBitsOf(5.f) && get32(self391+state)==1);
    GA2T_CHECK(get32(blend)==2 && get32(blend+8)==0x80000000u);
    put32(blend+4,1); e.prepare();
    invoke<&C06722>(e,guest,kAddr_C06722,gptr<void>(self391),0.5f);
    GA2T_CHECK(get32(self391+timer)==floatBitsOf(5.5f) && get32(self391+state)==1);
    // A second input button can start the fade before the timeout.
    constexpr uint32_t input=0x9a0000, vtable=0x9b0000;
    put32(controls,input); vtableSlot(input,vtable,0x10,0,stubAddress(0));
    stubs().reset(); stubs().results[0]={0,1}; put32(self391+state,0);
    put32(self391+timer,floatBitsOf(1.f)); e.prepare();
    invoke<&C06722>(e,guest,kAddr_C06722,gptr<void>(self391),0.25f);
    GA2T_CHECK(get32(self391+state)==1 && stubs().seen.size()==2);
    if(stubs().seen.size()==2) GA2T_CHECK(stubs().seen[0].a1==0x800 && stubs().seen[1].a1==0x20);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
void constructor391(bool guest) {
    Env e; if(!e.ok) return; setup391(e);
    constexpr uint32_t pool=0xb00000,root=0x970000,color=0x971000,fw=0x980000,resource=0x990000;
    constexpr uint32_t roots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t resources[]{0x2b68e0,0x2c2de0,0x2b83e0,0x2e0e60,0x2d3e60};
    constexpr uint32_t tables[]{0x2d47c8,0x2f0e18,0x2d62c8,0x2fefa8,0x2f1ed8};
    seedHeap(kData_Heap_Default,pool,0x40000); put32(roots[GA2_DISC],root); put32(root+4,color);
    put32(frameworkSlots391[GA2_DISC],fw); put32(resources[GA2_DISC],resource); put32(resource+0xa4,1);
    put32(kData_Word_FontRefs_t173,1);
    invoke<&C01233>(e,guest,kAddr_C01233,gptr<void>(self391));
    const uint32_t holder=get32(self391+8);
    GA2T_CHECK(get32(self391+4)==tables[GA2_DISC]);
    GA2T_CHECK(holder>=pool && holder<pool+0x40000u);
    if(holder>=pool && holder<pool+0x40000u) {
        const uint32_t manager=get32(holder), list=get32(holder+4);
        GA2T_CHECK(manager>=pool && manager<pool+0x40000u);
        GA2T_CHECK(list>=pool && list<pool+0x40000u && get32(list)==list && get32(list+4)==list);
        GA2T_CHECK(get32(holder+0x24)==(GA2_FAMILY_IS(A)?1u:3u));
    }
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW391Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { bits391(guest); constructor391(guest);
#if !GA2_DISC_IS(EIGOU_1)
        fade391(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW391Functions);
}
GA2_END_DISC_NS
