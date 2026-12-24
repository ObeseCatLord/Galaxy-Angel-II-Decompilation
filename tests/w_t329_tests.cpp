// Synthetic camera and adventure resource cases for t329.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_wave_t8.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/data_addr_wave_t90.h"
#include "ga2/data_addr_wave_t329.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0x00a00000u, game=0x00910000u, db=0x00920000u,
    header=0x00930000u, treeNode=0x00940000u, res=0x00950000u, entries=0x00960000u,
    cache=0x00970000u, node=0x00980000u, handles=0x00990000u, event=0x009a0000u,
    slots=0x009b0000u, gens=0x009c0000u, target=0x009d0000u;
void setup329(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void str329(uint32_t p,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)),s); }
void camera329(Env &e,bool guest) {
    setup329(e);
    put32(kData_GamePtr_2cca6c,game);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t off=0x448u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off=0x4f0u;
#else
    constexpr uint32_t off=0x450u;
#endif
    constexpr uint32_t pending[]{0x2ccb18u,0x2e9068u,0x2ce638u,0x2f7118u,0x2ea118u};
    put32(pending[GA2_DISC],0u); put32(pending[GA2_DISC]+4u,0u);
    put32(game+off,7u); put32(obj+0x140u,7u);
    put32(obj+0xd0u,0x12345678u);
    invoke<&CSLGCamera_vfn_2>(e,guest,kAddr_CSLGCamera_vfn_2,gptr<void>(obj));
    GA2T_CHECK(get32(obj+0xd0u)==0x12345678u && get32(obj+0x140u)==7u);
    put32(game+off,9u);
    invoke<&CSLGCamera_vfn_2>(e,guest,kAddr_CSLGCamera_vfn_2,gptr<void>(obj));
    GA2T_CHECK(get32(obj+0x140u)==9u && get32(obj+0xd0u)!=0x12345678u);
    GA2T_CHECK(!guest || e.preserved());
}
void cache329() {
    put32(kData_Word_2cd9a8_t90,cache);
    put32(cache,cache); put32(cache+4u,cache);
    put32(cache+0x78u,node+0x88u); put32(cache+0x7cu,node+0x88u);
    put32(node+0x88u,cache+0x78u); put32(node+0x8cu,cache+0x78u);
    put32(node+0x90u,0u); put32(node+0x94u,0u); str329(node,"preitem");
    str329(kData_FmtChange329,"%s%s"); str329(kData_FmtStart329,"%s%s");
    t157test::seedStdio();
}
void change329(Env &e,bool guest) {
    setup329(e); cache329();
    put32(kData_Ptr_2d4820,db);
    put32(db+8u,header); put32(header+4u,treeNode);
    put32(treeNode+8u,0u); put32(treeNode+0xcu,0u);
    put32(treeNode+0x10u,5u); put32(treeNode+0x14u,res);
    put32(res+0x144u,entries); put32(res+0x148u,entries+0x2cu);
    put32(entries,2u); str329(entries+4u,"item");
    str329(kData_DataObj_2e43f0,"pre");
#if GA2_FAMILY_IS(A)
    constexpr uint32_t start=0x80u, n=3u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t start=0xb0u, n=6u;
#else
    constexpr uint32_t start=0x90u, n=4u;
#endif
    for(uint32_t i=0;i<n;++i) { put32(obj+start+8u*i,0xffffffffu); put32(obj+start+8u*i+4u,0u); }
    const uint32_t slot=obj+start+8u*(n-1u);
    put32(slot,5u); put32(slot+4u,1u);
    auto run=[&](int64_t key,int64_t value) {
        invoke<&Game_SetAdvResourceSlot_C03419>(e,guest,kAddr_Game_SetAdvResourceSlot_C03419,gptr<void>(obj),key,value,9ull);
    };
    run(6,2); GA2T_CHECK(get32(slot+4u)==1u && get32(node+0x94u)==0u);
    run(5,1); GA2T_CHECK(get32(slot+4u)==1u && get32(node+0x94u)==0u);
    run(5,2); GA2T_CHECK(get32(slot+4u)==2u && get32(node+0x94u)==9u && (get32(node+0x90u)&2u));
    *mem(entries+4u)=0u;
    // A non-null empty fallback still requests the prefix alone.
    str329(node,"pre"); put32(node+0x94u,0u);
    run(5,3);
    GA2T_CHECK(get32(slot+4u)==3u && get32(node+0x94u)==9u);
    run(0x100000005ll,4); GA2T_CHECK(get32(slot+4u)==3u);
    GA2T_CHECK(!guest || e.preserved());
}
void event329(Env &e,bool guest) {
    setup329(e); cache329();
    put32(kData_Ptr_2d4820,db); str329(db+0x14u,"pre");
    const uint32_t base=db+0x14u;
    put32(base+0x2cu,entries); put32(base+0x30u,entries+0x28u); str329(entries,"item");
    put32(kData_Ptr_HandleTable_t104,handles); put32(kData_Ptr_EventMode_t104,event);
    put32(event+0x18u,0x00010001u);
    put32(handles+4u,slots); put32(handles+8u,slots+8u); put32(handles+0x14u,gens);
    put32(gens+4u,1u); put32(slots+4u,target);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off=0xb0u, n=6u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t off=0x90u, n=4u;
#else
    constexpr uint32_t off=0x80u, n=3u;
#endif
    auto run=[&](int32_t key) {
        invoke<&Game_RequestAdvEventResource_C03374>(e,guest,kAddr_Game_RequestAdvEventResource_C03374,
            gptr<void>(obj),key,11ull);
    };
    run(-1);
    GA2T_CHECK(get32(node+0x94u)==0u);
    for(uint32_t i=0;i<n;++i)
        GA2T_CHECK(get32(target+off+8u*i)==0xffffffffu && get32(target+off+8u*i+4u)==0u);
    run(0);
    GA2T_CHECK(get32(node+0x94u)==11u && (get32(node+0x90u)&2u));
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW329Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) camera329(e,guest); }
        { Env e; if(e.ok) change329(e,guest); }
        { Env e; if(e.ok) event329(e,guest); }
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW329Functions);
}
GA2_END_DISC_NS
