// C03193 selection acceptance, scrolling and group transitions.
#include "ga2gen.h"
#include "w_t115_support.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, game=0x910000, controls=0x920000, manager=0x930000;
constexpr uint32_t flags=0x940000, keys=0x960000, child=0x970000, childTable=0x980000;
constexpr uint32_t voice=0x990000, voiceEntry=0x9a0000, owner=0x9b0000, holder=0x9c0000;
constexpr uint32_t scene=0x9d0000, camera=0x9e0000, map=0x9f0000, unitBase=0xa00000;
constexpr uint32_t callback=0xb00000, callbackTable=0xb01000, iconBase=0xc00000, listBase=0xd00000;
constexpr uint32_t games[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t opened[]{0,0x2e9f84,0,0x2f8074,0x2eb034};
constexpr uint32_t owners[]{0,0x2d2b40,0,0x2e0bc0,0x2d3bc0};
constexpr uint32_t voices[]{0,0x2d2e50,0,0x2e0ed0,0x2d3ed0};
constexpr bool eigou=GA2_DISC_IS(EIGOU_1);
constexpr uint32_t mode=eigou?0x4f0:0x450, flagOff=eigou?0x5e0:0x540;
constexpr uint32_t mapOff=eigou?0x5c4:0x524, callbackOff=eigou?0x5d0:0x530;
constexpr uint32_t selectedOff=eigou?0x5fc:0x554, keyOff=eigou?0xdac:0xbc0;
constexpr uint32_t listOff=eigou?0x998:0x890;
uint32_t unit(unsigned n) { return unitBase+n*0x2000; }
uint32_t icon(unsigned n) { return iconBase+n*0x100; }
void seed(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(games[GA2_DISC],game); put32(game+mode,3); put32(game+flagOff,flags);
    put32(game+mapOff,map); put32(game+selectedOff,0x777);
    put32(opened[GA2_DISC],1); put32(self+0x48,manager); put32(self+0x4c,controls);
    put32(owners[GA2_DISC],owner); put32(owner+0xc,holder);
    put32(holder,camera); put32(holder+12,scene); put32(scene+0x184,1);
    put32(controls+0x48,keys); put32(controls+0x4c,1); put32(controls,child);
    vtableSlot(child,childTable,8,8,stubAddress(1));
    vtableSlot(child,childTable,0x10,8,stubAddress(0));
    vtableSlot(child,childTable,0x20,8,stubAddress(0));
    put32(game+callbackOff,callback); vtableSlot(callback,callbackTable,0x18,12,stubAddress(2));
    // Keep the 24 voice slots busy so UI navigation does not need a sound pool.
    put32(voices[GA2_DISC],voice); put32(voiceEntry+8,1);
    for(uint32_t i=0;i<24;++i) put32(voice+8+4*i,voiceEntry);
    for(uint32_t i=0;i<9;++i) put32(self+0x50+4*i,0xe00000+i*0x100);
}
void key(unsigned number,uint32_t value)
{
    put32(game+keyOff+4*number,1); put32(keys+4*number,value);
}
void seedUnit(unsigned n)
{
    const uint32_t object=unit(n), image=icon(n), list=listBase+n*0x100;
    put32(object+(eigou?0x184:0x180),1);
    put32(object+(eigou?0x3ec:0x3bc),1);
    put32(object+(eigou?0x208:0x204),1);
    put32(object+0x168,0x100+n);
    put32(object+listOff+4,list); put32(object+listOff+8,list+4);
    put32(list,image); put32(image+0x10,0x20000000);
}
void groupZero(unsigned count)
{
    put32(self+0x13f8,count);
    put32(self+0x1678,count);
    // Also provide backing rows beyond the count for the indicator callee.
    for(unsigned i=0;i<(count?count*2-1:0);++i) {
        seedUnit(i); put32(self+0x78+0x20*i,unit(i));
    }
    for(unsigned i=0;i<count;++i) put32(self+0x1408+4*i,i);
    put32(self+0x168c,0xffffffffu); put32(self+0x1690,0xffffffffu);
}
void enter(Env &env,bool guest)
{
    env.prepare();
    invoke<&CSlgAdvanced_vfn_2>(env,guest,kAddr_CSlgAdvanced_vfn_2,gptr<void>(self));
    GA2T_CHECK(!guest || env.preserved());
}
void acceptance(bool guest,bool alreadySelected)
{
    Env env; if(!env.ok) return; seed(env); groupZero(1);
    put32(self+0x16b0,1); put32(self+0x16b4,1);
    put32(map+0x28,alreadySelected?unit(0):0xaf0000);
    put32(map+0x20,0x12345678); put32(camera+0x150,0);
    put32(scene+0x184,alreadySelected?0:1);
    put32(scene+0x160,0x3f800000); put32(scene+0x164,0x40000000); put32(scene+0x170,0x40400000);
    key(9,0x12345678); stubs().results[0]={1}; stubs().results[1]={0};
    enter(env,guest);
    GA2T_CHECK(get32(self+0x16a8)==0 && get32(self+0x74)==0);
    GA2T_CHECK(get32(map+0x28)==unit(0));
    if(alreadySelected) {
        GA2T_CHECK(get32(map+0x20)==0x12345678 && get32(camera+0x150)==0);
        GA2T_CHECK(stubs().seen.size()==2);
    } else {
        GA2T_CHECK(get32(scene+0x184)==0);
        GA2T_CHECK(get32(scene+0x178)==0x3f800000 && get32(scene+0x17c)==0x40000000);
        GA2T_CHECK(get32(scene+0x180)==0x40400000);
        GA2T_CHECK(get32(map+0x20)==unit(0) && get32(map+0x24)==1);
        GA2T_CHECK(get32(camera+0x150)==3 && get32(camera+0x170)==unit(0));
        GA2T_CHECK(stubs().seen.size()==3);
        if(stubs().seen.size()==3) {
            GA2T_CHECK(stubs().seen[2].stub==2 && stubs().seen[2].a0==callback+12);
            GA2T_CHECK(stubs().seen[2].f12==floatBitsOf(0.f));
        }
    }
    if(stubs().seen.size()>=2) {
        GA2T_CHECK(stubs().seen[0].stub==0 && stubs().seen[0].a1==0x12345678);
        GA2T_CHECK(stubs().seen[1].stub==1 && stubs().seen[1].a1==0x12345678);
    }
}
void wrap(bool guest,bool upward)
{
    Env env; if(!env.ok) return; seed(env); groupZero(10);
    put32(self+0x16b0,1); put32(self+0x16a8,1);
    put32(self+0x74,upward?0:9); put32(self+0x16a4,upward?0:3);
    put32(self+0x169c,static_cast<uint32_t>(upward?0:-126));
    key(9,0x1111); key(upward?1:2,0x2222);
    stubs().results[1]={1}; stubs().results[0]={1};
    enter(env,guest);
    GA2T_CHECK(get32(self+0x74)==(upward?9u:0u));
    GA2T_CHECK(get32(self+0x16a4)==(upward?3u:0u));
    GA2T_CHECK(get32(self+0x16a0)==static_cast<uint32_t>(upward?-31:31));
    GA2T_CHECK(stubs().seen.size()==2);
    if(stubs().seen.size()==2) {
        GA2T_CHECK(stubs().seen[0].stub==1 && stubs().seen[0].a1==0x1111);
        GA2T_CHECK(stubs().seen[1].stub==0 && stubs().seen[1].a1==0x2222);
    }
    // Disable input to observe the animation settle at the new first row.
    put32(self+0x16b0,0);
    for(unsigned frame=0;frame<5;++frame) enter(env,guest);
    GA2T_CHECK(get32(self+0x169c)==static_cast<uint32_t>(upward?-126:0));
    GA2T_CHECK(get32(self+0x16a0)==0);
}
void seedTwoGroups()
{
    seedUnit(0); seedUnit(1);
    put32(self+0x13f8,1); put32(self+0x13fc,1);
    put32(self+0x1678,1); put32(self+0x167c,1);
    put32(self+0x78,unit(0)); put32(self+0x78+39*0x20,unit(1));
    // Both possible row addresses name the same record; the first index is
    // also used by the already-native indicator callee's row lookup.
    put32(self+0x78+23*0x20,unit(1));
    put32(self+0x1408,0); put32(self+0x1408+39*4,0); put32(self+0x1408+23*4,0);
    put32(self+0x168c,1); put32(self+0x1690,1);
}
void adjacent(bool guest)
{
    Env env; if(!env.ok) return; seed(env); seedTwoGroups();
    put32(self+0x16ac,1); put32(self+0x1694,static_cast<uint32_t>(-64)); put32(self+0x1698,24);
    enter(env,guest);
    GA2T_CHECK(get32(self+0x1694)==static_cast<uint32_t>(-40));
    GA2T_CHECK(get32(icon(0)+0x3c)==floatBitsOf(-8.f));
    GA2T_CHECK(get32(icon(0)+0x40)==floatBitsOf(72.f));
    GA2T_CHECK(get32(icon(1)+0x3c)==floatBitsOf(88.f));
    GA2T_CHECK(get32(icon(1)+0x40)==floatBitsOf(72.f));
}
void boundary(bool guest,bool positive)
{
    Env env; if(!env.ok) return; seed(env); seedTwoGroups();
    put32(self+0x1694,static_cast<uint32_t>(positive?72:-72));
    put32(self+0x1698,static_cast<uint32_t>(positive?24:-24));
    enter(env,guest);
    GA2T_CHECK(get32(self+0x1688)==1);
    GA2T_CHECK(get32(self+0x1694)==0 && get32(self+0x1698)==0);
    GA2T_CHECK(get32(self+0x1678)==1 && get32(self+0x167c)==1);
    GA2T_CHECK(get32(icon(1)+0x3c)==floatBitsOf(32.f));
    GA2T_CHECK(get32(icon(1)+0x40)==floatBitsOf(72.f));
}
}
int runW404AdvancedSelection()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        acceptance(guest,false); acceptance(guest,true);
        wrap(guest,true); wrap(guest,false);
        adjacent(guest); boundary(guest,true); boundary(guest,false);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW404AdvancedSelection);
}
GA2_END_DISC_NS
#endif
