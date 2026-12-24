// Synthetic unit crest, model task, resource request and interface Cg tests.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0x900000, data=0x910000, other=0x920000, list=0x930000,
    table=0x940000, slots=0x950000, gen=0x960000, heap=0x970000;
constexpr uint32_t roots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t managers[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t ifaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
void setup(Env &e) {
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    std::memset(mem(obj),0,0x80000);
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void str(uint32_t p,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)),s); }
void resource(Env &e,bool guest) {
    setup(e);
    t157test::seedStdio();
    constexpr uint32_t recordDb=0xa00000, elements=0xa10000;
    constexpr uint32_t db[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    constexpr uint32_t cache[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    constexpr uint32_t fmt[]{0x2e6870,0x304000,0x2e8510,0x312868,0x305490};
    str(fmt[GA2_DISC],"%s%s");
    put32(db[GA2_DISC],recordDb); str(recordDb+0x14,"abc");
    put32(recordDb+0x40,elements); put32(recordDb+0x44,elements+0x28); str(elements,"def");
    put32(cache[GA2_DISC],table); put32(table+4,heap);
    put32(heap+0x78,other+0x88); put32(heap+0x7c,other+0x88);
    str(other,"abcdef"); put32(other+0x88,heap+0x78); put32(other+0x8c,heap+0x78);
    auto run=[&](int32_t i) { return invoke<&Game_RequestStaffRollResource_C04204>(e,guest,
        kAddr_Game_RequestStaffRollResource_C04204,gptr<void>(0),i,9ull); };
    GA2T_CHECK(run(-1)==0 && get32(other+0x94)==0);
    GA2T_CHECK(run(1)==0 && get32(other+0x94)==0);
    GA2T_CHECK(run(0)==1 && get32(other+0x94)==9 && (get32(other+0x90)&2));
    GA2T_CHECK(!guest || e.preserved());
}
void interfaceCg(Env &e,bool guest) {
    setup(e);
    put32(managers[GA2_DISC],data); put32(data+0xc,list); put32(list,other);
    put32(obj+4,0x80); // skip hit lookup
    put32(obj+0x10,heap); // empty quotient list
    put32(handles[GA2_DISC],table); put32(ifaces[GA2_DISC],data+0x100);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,gen);
    put32(data+0x108,1); put32(slots+4,other+0x100);
    put32(other+0x170,2);
    auto run=[&] { invoke<&Game_UpdateAdvCgFromHit_C03937>(e,guest,kAddr_Game_UpdateAdvCgFromHit_C03937,gptr<void>(obj)); };
    run(); GA2T_CHECK(get32(other+0x170)==0xffffffffu);
    put32(data+0x108,0); put32(other+0x170,2);
    run(); GA2T_CHECK(get32(other+0x170)==2);
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_FAMILY_IS(A)
void unitCrest(Env &e,bool guest) {
    setup(e);
    constexpr uint32_t heaps[]{0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
    seedHeap(heaps[GA2_DISC],0xb00000,0x40000);
    put32(obj+0x970,0xfeed); put32(obj+0x99c,0xfeed);
    for(uint32_t off=0x97c;off<=0x998;off+=4) put32(obj+off,0xfeed);
    invoke<&CUnitCrest_Init_C06860>(e,guest,kAddr_CUnitCrest_Init_C06860,gptr<void>(obj));
    const uint32_t crestTable=GA2_DISC_IS(ZETTAI)?0x2d5260:0x2d6da8;
    GA2T_CHECK(get32(obj+0x24)==crestTable && get32(obj+0x99c)==0);
    for(uint32_t off=0x97c;off<=0x998;off+=4) GA2T_CHECK(get32(obj+off)==0);
    GA2T_CHECK(!guest || e.preserved());
}
void unitTasks(Env &e,bool guest) {
    setup(e);
    put32(obj+0x340,list); put32(list,data); put32(data,3);
    put32(obj+0x168,3);
    auto run=[&](int32_t n) { invoke<&Game_UpdateUnitModelTasks_C06841>(e,guest,
        kAddr_Game_UpdateUnitModelTasks_C06841,gptr<void>(obj),gptr<void>(heap),n); };
    run(0); // terminator, no queue
    constexpr uint32_t queueTable[]{0x2ccb30,0,0x2ce650,0,0};
    put32(roots[GA2_DISC],data+0x100); put32(managers[GA2_DISC],data+0x600);
    put32(data+0x60c,list+0x100); put32(list+0x100,obj);
    put32(queueTable[GA2_DISC]+12*8,0); put32(queueTable[GA2_DISC]+12*8+4,0);
    run(1); // terminator, queue with an empty pair
    GA2T_CHECK(get32(obj+0x168)==3 && get32(data)==3);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW326Resource() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        Env e; if(e.ok) resource(e,guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW326Resource);
int runW326InterfaceCg() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        Env e; if(e.ok) interfaceCg(e,guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW326InterfaceCg);
#if GA2_FAMILY_IS(A)
int runW326UnitCrest() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        Env e; if(e.ok) unitCrest(e,guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW326UnitCrest);
int runW326UnitTasks() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        Env e; if(e.ok) unitTasks(e,guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW326UnitTasks);
#endif
}
GA2_END_DISC_NS
