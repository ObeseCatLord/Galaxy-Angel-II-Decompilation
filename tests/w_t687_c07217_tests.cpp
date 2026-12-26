#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

#if !GA2_DISC_IS(EIGOU_1)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]={0x1e9ef0,0x2026d0,0x1eb998,0,0x203338};
constexpr uint32_t handles[]={0x2b64c0,0x2d29c0,0x2b7fc0,0,0x2d3a40};
constexpr uint32_t interfaces[]={0x2d481c,0x2f0e60,0x2d631c,0,0x2f1f20};
constexpr uint32_t events[]={0x2d4814,0x2f0e68,0x2d6314,0,0x2f1f28};
constexpr uint32_t lists[]={0x2cd9a8,0x2e9fd0,0x2cf4c8,0,0x2eb080};
constexpr uint32_t frameworks[]={0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
void poll687(bool guest,unsigned scenario)
{
    Env e;
    GA2T_CHECK(e.ok);
    if(!e.ok)return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    constexpr uint32_t self=0x980000,table=0x981000,slots=0x982000,gen=0x982100,mgr=0x983000,
        event=0x984000,panel=0x985000,listed=0x986000,owner=0x987000,obj=0x988000,
        source=0x989000,indices=0x989100,fw=0x989200;
    std::memset(mem(self),0,0xa000);
    put32(handles[GA2_DISC],table);put32(interfaces[GA2_DISC],mgr);put32(events[GA2_DISC],event);
    put32(lists[GA2_DISC],listed);put32(frameworks[GA2_DISC],fw);put32(fw+0x24,fw+0x100);
    put32(table+4,slots);put32(table+8,slots+16);put32(table+0x14,gen);
    put32(slots+4,panel);put32(gen+4,1);put32(mgr+4,0x10001);
    put32(event+0x18,0x10001);put32(event+0x28,0x10001);
    put32(listed,owner);put32(listed+4,owner+0x200);
    put32(owner+0x78,owner+0x100);put32(owner+0x100,owner+0x78);
    put32(owner+0x278,owner+0x278);
    put32(owner+0x108,(scenario==1||scenario==2)?1:0);put32(owner+0x10c,scenario==2?1:2);
    put32(self+0x38,obj);put32(obj+0x10,scenario==3?0x20000021:0x21);
    put32(self+0xc8,scenario==4?5:0xffffffffu);
    put32(self+4,scenario==2?0x10004:0x10000);
    put32(panel+0x48,0x10);put32(panel+0x4c,scenario==0?1:0);
    const auto sp=get(e.ctx,29);
    const auto result=invoke<&C07217>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<void>(source),uint64_t(1),int32_t(1),gptr<const int32_t>(indices));
    GA2T_CHECK(result==(scenario>=3?0u:1u));
    GA2T_CHECK(get(e.ctx,29)==sp&&e.preserved());
    GA2T_CHECK(get32(obj+0x10)==((scenario==1||scenario==2)?0x20000021u:0x21u));
    GA2T_CHECK(get32(self+0xc8)==0xffffffffu);
    GA2T_CHECK(get32(self+4)==(scenario==2?0x10004u:0x10000u));
    GA2T_CHECK(get32(owner+0x100)==owner+0x78);
    if(scenario!=4){
        GA2T_CHECK(get64(sp-8)==kReturn);
        GA2T_CHECK(get64(sp-16)==pattern(30));
        GA2T_CHECK(get32(sp-0x60)==source);
    }
}
}
int runW687C07217(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(unsigned i=0;i<5;++i)poll687(guest,i);
    return counters().failures-before;
}
GA2T_REGISTER(runW687C07217);
}
GA2_END_DISC_NS
#endif
