// Synthetic scene construction, resource lists and interface state.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t181.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000, scene=0xa10000, settings=0xa20000,
    game=0xa30000, list=0xa40000, table=0xa50000, manager=0xa52000,
    slots=0xa53000, generations=0xa54000, node=0xa55000, owner=0xa56000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t counters[]{0x2bceb8,0x2d93b8,0x2be9b8,0x2e7438,0x2da460};
constexpr uint32_t vtables[]{0x2d4e90,0x2f1588,0x2d69d8,0x2ff718,0x2f2648};
constexpr uint32_t formats[]{0x2e3d18,0x300d68,0x2e59b8,0x30f308,0x302198};
constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t managers[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
void boot(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
// Register ten already loaded resources, so lookups exercise reference retention without file I/O.
void resources() {
    const uint32_t head=kData_NodeList_7fb700;
    constexpr uint32_t nodes=0xa60000;
    put32(head,nodes+0x1c);
    put32(head+4,nodes+9*0x100+0x1c);
    for(uint32_t i=0;i<10;++i) {
        const uint32_t n=nodes+0x100*i;
        put32(n+0x1c,i==9?head:n+0x100+0x1c);
        put32(n+0x20,i? n-0x100+0x1c:head);
        std::snprintf(reinterpret_cast<char *>(mem(n+0x34)),32,"slot%u",i+20);
    }
}
void resourceList(bool guest) {
    Env env; if(!env.ok) return;
    boot(env); resources();
    constexpr uint32_t paths=0xa70000, nodes=0xa60000;
    for(uint32_t i=0;i<10;++i) put32(paths+4*i,nodes+0x100*i+0x34);
    invoke<&C02535>(env,guest,kAddr_C02535,gptr<void>(self),gptr<uint32_t>(paths),int64_t(3));
    GA2T_CHECK(get32(self+0x180)==3);
    for(uint32_t i=0;i<3;++i) {
        GA2T_CHECK(get32(self+0x174+4*i)==nodes+0x100*i);
        GA2T_CHECK(get32(nodes+0x100*i+0x18)==1);
    }
    invoke<&C02535>(env,guest,kAddr_C02535,gptr<void>(self),gptr<uint32_t>(paths),int64_t(-2));
    GA2T_CHECK(get32(self+0x180)==0xfffffffeu && get32(self+0x174)==nodes);
    GA2T_CHECK(!guest || env.preserved());
}
void construct(bool guest,int mode) {
    const bool loadResources=mode!=0;
    Env env; if(!env.ok) return;
    boot(env);
    t36test::seedHeap(kData_Heap_t181,0xb00000,0x40000);
    t157test::seedStdio();
    resources();
    put32(games[GA2_DISC],game);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t gameState=0xb94;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t gameState=0xa88;
#else
    constexpr uint32_t gameState=0x5fc;
#endif
    put32(game+gameState,mode==1?1:0);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,settings);
    put32(settings+ (GA2_DISC_IS(ZETTAI)?0x8b4c:GA2_DISC_IS(MUGEN_2)?0x8b54:
        GA2_DISC_IS(EIGOU_1)?0xaeb0:GA2_DISC_IS(MUGEN_1)?0x9d9c:0x9da0),
        mode==2?(GA2_FAMILY_IS(A)?1:2):(GA2_FAMILY_IS(A)?0:3));
    std::memcpy(mem(formats[GA2_DISC]),"base",5);
    std::memcpy(mem(formats[GA2_DISC]+8),"slot%d",7);
    put32(counters[GA2_DISC],7);
    const uint32_t result=static_cast<uint32_t>(invoke<&C02766>(env,guest,kAddr_C02766));
    GA2T_CHECK(result!=0);
    if(!result) return;
    GA2T_CHECK(get32(result+8)==vtables[GA2_DISC] && get32(counters[GA2_DISC])==8);
    for(uint32_t i=0;i<10;++i) {
        const uint32_t expected=loadResources?0xa60000+0x100*i:0;
        GA2T_CHECK(get32(result+0x84+4*i)==expected);
        GA2T_CHECK(get32(0xa60000+0x100*i+0x18)==(loadResources?1u:0u));
    }
    GA2T_CHECK(!guest || env.preserved());
}
void interfaceState(bool guest) {
    Env env; if(!env.ok) return;
    boot(env);
    constexpr uint32_t cg1=0xa57000,cg2=0xa58000;
    put32(handles[GA2_DISC],table); put32(managers[GA2_DISC],manager);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,node); put32(manager+8,1);
    put32(node+0x70,0xffffffff); put32(node+0x4c,cg1); put32(node+0x50,cg2);
    put32(cg1+0x10,0x20000000);
    put32(self+0x48,0x80);
    invoke<&C03384>(env,guest,kAddr_C03384,gptr<void>(self),uint64_t(1));
    GA2T_CHECK(get32(self+0x48)==0x84 && get32(node+0x70)==0xffffffff);
    invoke<&C03384>(env,guest,kAddr_C03384,gptr<void>(self),uint64_t(0));
    GA2T_CHECK(get32(self+0x48)==0x80 && get32(cg1+0x10)==0x20000000);
    GA2T_CHECK(!guest || env.preserved());
}
void selection(bool guest) {
    Env env; if(!env.ok) return;
    boot(env);
    constexpr uint32_t listOffset=GA2_FAMILY_IS(A)?0x7c:0x80;
    auto run=[&](int64_t advance) {
        return static_cast<uint32_t>(invoke<&C03932>(env,guest,kAddr_C03932,gptr<void>(self),advance));
    };
    GA2T_CHECK(run(1)==1); // disabled: no other state is needed
    put32(self+4,0x105);
    GA2T_CHECK(run(1)==0 && get32(self+4)==5);
    // An exhausted selection clears the scene words before returning.
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,settings);
    constexpr uint32_t firstWord=GA2_FAMILY_IS(A)?0x19:0x1e;
    constexpr uint32_t wordOffsets[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
    constexpr uint32_t firstAddress=settings+wordOffsets[GA2_DISC]+4*firstWord;
    put32(firstAddress-4,0xabcd);
    put32(firstAddress,0x1234);
    put32(self+4,1); put32(self+0x78,0); put32(self+listOffset,list);
    GA2T_CHECK(run(1)==0);
    GA2T_CHECK(get32(firstAddress)==0);
    GA2T_CHECK(get32(firstAddress-4)==0xabcd);
    // Active refresh with valid independent table, interface and slot owner.
    put32(self+4,1); put32(self+0x10,owner); put32(self+0x24,1);
    put32(self+listOffset,list); put32(list+(GA2_FAMILY_IS(A)?0x2c:0x30),0xffffffff);
    put32(self+0x74,0xffffffff);
    put32(handles[GA2_DISC],table); put32(managers[GA2_DISC],manager);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(slots+4,node);
    for(uint32_t i=6;i<=8;++i) put32(manager+4+4*i,1);
    GA2T_CHECK(run(0)==1);
    GA2T_CHECK(get32(self+4)==0 && get32(node+0x88)==get32(
        (GA2_DISC_IS(ZETTAI)?0x7eb988:GA2_DISC_IS(MUGEN_1)?0x5094a8:
         GA2_DISC_IS(MUGEN_2)?0x7ed618:GA2_DISC_IS(EIGOU_1)?0x517d38:0x50a928)));
    // Family A keeps the current selection when the list matches and permits continuation.
#if GA2_FAMILY_IS(A)
    constexpr uint32_t rambleSlots[]{0x2d4810,0x2f0e64,0x2d6310,0x2feff4,0x2f1f24};
    constexpr uint32_t ramble=0xa80000;
    put32(rambleSlots[GA2_DISC],ramble);
    put32(self+4,1); put32(self+0x78,3); put32(list,3);
    put32(list+0x20,1); put32(list+0x2c,0xffffffff);
    GA2T_CHECK(run(1)==1);
    GA2T_CHECK(get32(self+0x78)==3);
    // A different list advances the selection.
    put32(self+4,1); put32(self+0x78,3); put32(list,4);
    GA2T_CHECK(run(1)==1);
    GA2T_CHECK(get32(self+0x78)==4);
#endif
#if GA2_DISC_IS(MUGEN_2)
    // Queue a stereo BGM switch; distinct source words expose the selected volume address.
    constexpr uint32_t music=0xa90000, musicObject=music+0x8350;
    put32(0x2b83f0,music);
    put32(music+8,2); put32(music+0xa0+0xc+0x9c,2);
    put32(musicObject+0x30,0); put32(musicObject+0x68,0);
    put32(0x2cf660,0x3f000000); // 0.5 * 16383 = 8191.5, truncated to 8191
    put32(0x2df660,0x3f800000);
    put32(self+4,1); put32(list+0x2c,1);
    GA2T_CHECK(run(0)==1);
    GA2T_CHECK(get32(musicObject+0x54)==1);
    GA2T_CHECK(get32(musicObject+0x58)==8191 && get32(musicObject+0x5c)==8191);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW377Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        resourceList(guest);
        construct(guest,0); construct(guest,1); construct(guest,2);
        interfaceState(guest); selection(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW377Functions);
}
GA2_END_DISC_NS
