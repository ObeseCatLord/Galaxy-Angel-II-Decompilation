#include "ga2/data_addr_wave_t232.h"
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>


GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entries[]={0x1ea330,0x202b70,0x1ebdd8,0x20e310,0x2037d8};
constexpr uint32_t handles[]={0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t interfaces[]={0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
constexpr uint32_t events[]={0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t lists[]={0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
constexpr uint32_t frameworks[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t dispatchTables[]={0x2e5f88u,0x303718u,0x2e7c28u,0x311f58u,0x304b98u};
void poll688(bool guest,unsigned scenario)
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
        source=0x989000,indices=0x989100,fw=0x989200,scene=0x98a000,sceneChild=0x98b000,
        history=0x98c000,ring=0x98d000,list=0x98e000,base=0x98f000;
    std::memset(mem(self),0,0xa000);
    put32(handles[GA2_DISC],table);put32(interfaces[GA2_DISC],mgr);put32(events[GA2_DISC],event);
    put32(lists[GA2_DISC],listed);put32(frameworks[GA2_DISC],fw);put32(fw+0x24,fw+0x100);
    // C04027 action 1 reaches C03975; seed its scene so this fixture does not enter scene initialization.
    put32(sceneSlots[GA2_DISC],scene);put32(scene+0x1cu,sceneChild);
    // C04027 action 1 uses the history manager as its render owner; seed the same ring/list shape as its native fixture.
    put32(kData_Ptr_HistoryMgr_t232,history);put32(history+4u,ring);put32(history+0x10u,0x12345678u);
    put32(ring+0x20u,ring);put32(ring+0x28u,base);put32(ring+0x2cu,0x1000u);put32(ring+0x30u,base);put32(ring+0x34u,base+0x800u);
    put32(list+0x10u,list+0x10u);put32(list+0x14u,list+0x10u);
    constexpr uint32_t renderSelectors[]={5u,11u,10u,6u,7u,8u,9u,4u};
    for(uint32_t i=0;i<8u;++i){put32(dispatchTables[GA2_DISC]+8u*i,renderSelectors[i]);put32(dispatchTables[GA2_DISC]+8u*i+4u,3u);}
    put32(table+4,slots);put32(table+8,slots+16);put32(table+0x14,gen);
    put32(slots+4,panel);put32(gen+4,1);put32(mgr+4,0x10001);
    put32(event+0x18,0x10001);put32(event+0x28,0x10001);
    put32(listed,owner);put32(listed+4,owner+0x200);
    put32(owner+0x78,owner+0x100);put32(owner+0x100,owner+0x78);
    put32(owner+0x278,owner+0x278);
    constexpr uint32_t io[]={0x98,0x9c,0x98,0xc4,0x9c};
    constexpr uint32_t values[]={0x65a,0x65e,0x65a,0x686,0x65e};
    constexpr uint32_t out=indices+0x40;
    put32(panel+io[GA2_DISC],scenario==6?2:1);
    put32(panel+io[GA2_DISC]+4,2);
    put16(panel+values[GA2_DISC]+2,0xffd6);
    put32(out,0xbadcafe);
    put32(owner+0x108,(scenario==2||scenario==4)?1:0);put32(owner+0x10c,scenario==2?1:2);
    put32(self+0x38,obj);put32(obj+0x10,scenario>=5?0x20000021:0x21);
    const uint32_t flags=0x10000u|(scenario==2?4:scenario>=3?2:0);
    put32(self+4,flags);
    put32(panel+0x48,scenario==3?0x10:0);put32(panel+0x4c,1);
    const auto sp=get(e.ctx,29);
    const auto result=invoke<&C03754>(e,guest,entries[GA2_DISC],gptr<void>(self),gptr<void>(source),
        uint64_t(scenario<2?0:1),int32_t(3),int32_t(scenario==0?0:scenario==1?7:2),
        gptr<const int32_t>(indices),gptr<int32_t>(out));
    GA2T_CHECK(result==(scenario<2?4u:scenario>=5?0u:1u));
    GA2T_CHECK(get(e.ctx,29)==sp&&e.preserved());
    GA2T_CHECK(get32(obj+0x10)==((scenario==2||scenario==4)?0x20000021u:0x21u));
    GA2T_CHECK(get32(out)==(scenario==6?0xffffffffu:scenario==5?0xffffffd6u:0xbadcafeu));
    GA2T_CHECK(get32(self+4)==(scenario>=5?flags&~2u:flags));
    GA2T_CHECK(get32(sceneSlots[GA2_DISC])==scene&&get32(scene+0x1cu)==sceneChild);
    GA2T_CHECK(get64(sp-8)==kReturn&&get64(sp-16)==pattern(30));
    GA2T_CHECK(get32(sp-0x60)==source&&get32(sp-0x5c)==3u);
    GA2T_CHECK(get32(sp-0x58)==indices&&get32(sp-0x54)==out);
}
}
int runW688C03754(){
    const int before=counters().failures;
    for(bool guest:{false,true})for(unsigned i=0;i<7;++i)poll688(guest,i);
    return counters().failures-before;
}
GA2T_REGISTER(runW688C03754);
}
GA2_END_DISC_NS
