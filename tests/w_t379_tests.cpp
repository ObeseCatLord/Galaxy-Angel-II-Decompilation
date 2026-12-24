// Synthetic scene settings, indexed model cache and effect initialization.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t37.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t194_support.h"
#include "w_t185_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <vector>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00980000, scene=0x00a00000, child=0x00a10000,
    source=0x00a80000, dest=0x00b80000, node=0x00a20000, pool=0x00a30000,
    game=0x00a40000, table=0x00a50000, block=0x00e00000;
constexpr uint32_t sceneSlot[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t gameSlot[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};

void boot(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}

void cache379(Env &e,bool guest,uint32_t mode,uint32_t option)
{
    boot(e);
    t181test::seedDefaultHeap();
    t44idx::setupLibc();
    std::vector<t44idx::Entry> entries{{"#0","dir/ship.agi"},{"#1","dir/ship.agi"}};
    for(uint32_t base : {100u,200u,300u,400u,500u,550u,600u,700u})
        for(uint32_t i=0;i<5;++i)
            entries.push_back({"#"+std::to_string(base+i),"dir/g"+std::to_string(base)+".agi"});
    t44idx::buildTable({{"S",entries}});
    put32(t44idx::kReader+4,3);
    put32(kData_NodeList_7fb700,node+0x1c);
    put32(node+0x1c,node+0x100+0x1c);
    put32(node+0x18,4);
    std::memcpy(mem(node+0x34),"ship",5);
    constexpr uint32_t groups[]{100,200,300,400,500,550,600,700};
    for(uint32_t i=0;i<8;++i) {
        const uint32_t n=node+0x100*(i+1);
        put32(n+0x1c,i==7?kData_NodeList_7fb700:n+0x100+0x1c);
        put32(n+0x18,4);
        const std::string name="g"+std::to_string(groups[i]);
        std::memcpy(mem(n+0x34),name.c_str(),name.size()+1);
    }
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t slots=pool+0x4000,tags=pool+0x5000,free=pool+0x6000;
    put32(handles[GA2_DISC],pool);
    put32(pool+4,slots); put32(pool+8,slots+0x10);
    put32(pool+0x14,tags); put32(pool+0x18,tags+0x10);
    put32(pool+0x20,free); put32(pool+0x24,free);
    put32(pool+0x28,free+0x10); put32(pool+0x2c,free+0x20);
    for(uint32_t i=0;i<4;++i) put32(free+4*i,i);
    put32(gameSlot[GA2_DISC],game);
#if GA2_FAMILY_IS(A)
    put32(game+0x544,mode); put32(game+0x548,option);
    *mem(game+0x166)=static_cast<uint8_t>(option);
    constexpr uint32_t vectors[]{0x7eb700,0,0x7ed390,0,0};
    constexpr uint32_t clearA[]{0x2cd4b8,0,0x2cefd8,0,0};
    constexpr uint32_t clearB[]{0x2cd4bc,0,0x2cefdc,0,0};
    put32(clearA[GA2_DISC],0x12345678); put32(clearB[GA2_DISC],0x87654321);
    put32(vectors[GA2_DISC]+0x88,0xdeadbeef);
    auto r=invoke<&C07026>(e,guest,kAddr_C07026,gptr<::ga2::types::CIdxRead>(t44idx::kReader));
#else
    constexpr bool special=GA2_DISC_IS(EIGOU_1);
    put32(game+(special?0x5fc:0x554),mode);
    put32(game+(special?0x600:0x558),option);
    *mem(game+0x16a)=static_cast<uint8_t>(option);
    put32(game+0x178+4*(mode-1),table+0x3000);
    put32(game+0x178+4*mode,table);
    auto r=invoke<&C02685>(e,guest,kAddr_C02685,gptr<::ga2::types::CIdxRead>(t44idx::kReader));
#endif
    const uint32_t obj=static_cast<uint32_t>(r);
    GA2T_CHECK(obj!=0);
    if(!obj) return;
    uint32_t selected=mode==1?100:mode==2?(option?600:200):mode==3?300:
        mode==4?400:mode==5?
#if GA2_DISC_IS(EIGOU_1)
        500:
#else
        (option<5?550:500):
#endif
        700;
    uint32_t selectedNode=0;
    constexpr uint32_t selectionGroups[]{100,200,300,400,500,550,600,700};
    for(uint32_t i=0;i<8;++i) if(selectionGroups[i]==selected) selectedNode=node+0x100*(i+1);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(obj+0x148)==node && get32(obj+0x14c)==node);
    GA2T_CHECK(get32(obj+0x150)!=0 && get32(obj+0x15c)!=0);
    GA2T_CHECK(get32(clearA[GA2_DISC])==0 && get32(clearB[GA2_DISC])==0);
    if(mode>=1 && mode<=5) {
        for(uint32_t i=0;i<5;++i) GA2T_CHECK(get32(vectors[GA2_DISC]+0x88+4*i)==selectedNode);
    } else GA2T_CHECK(get32(vectors[GA2_DISC]+0x88)==0xdeadbeef);
#else
    GA2T_CHECK(get32(obj+0x10c)==table);
    GA2T_CHECK(get32(table+(special?0xc68:0xb68))==node);
    GA2T_CHECK(get32(table+(special?0xc70:0xb70))==node);
    for(uint32_t i=0;i<5;++i) GA2T_CHECK(get32(table+(special?0xba8:0xaa8)+4*i)==selectedNode);
    for(uint32_t off : {0xd0u,0xd4u,0xfcu,0x100u,0x104u,0x108u})
        GA2T_CHECK(get32(get32(obj+off)+0x1c)==1);
    GA2T_CHECK(get32(obj+0x128)==0 && get32(obj+0x12c)==0);
#endif
    GA2T_CHECK(get32(node+0x18)==6u);
    if(mode) GA2T_CHECK(get32(selectedNode+0x18)==9u);
    GA2T_CHECK(!guest || e.preserved());
}

#if !GA2_FAMILY_IS(A)
void effect379(Env &e,bool guest,uint32_t flags,uint64_t mode)
{
    boot(e);
    constexpr uint32_t db=0x00a60000, header=0x00a61000, tree=0x00a62000,
                       resource=0x00a63000, entries=0x00a64000, sorted=0x00a70000, free=0x00a71000;
    put32(kData_Ptr_ResourceDb_C04209_t166,db);
    put32(db+8,header); put32(header+4,tree);
    put32(tree+8,0); put32(tree+0xc,0); put32(tree+0x10,5); put32(tree+0x14,resource);
    put32(resource+0x144,entries); put32(resource+0x148,entries);
    put32(kData_FixedPool_2b6690+0xc,1);
    put32(kData_FixedPool_2b6690+0x10,free); put32(free,0);
    put32(sorted,sorted); put32(sorted+4,sorted);
    constexpr uint32_t rates[]{0,0x2ea008,0,0x2f80f8,0x2eb0b8};
    constexpr uint32_t shift=GA2_DISC_IS(EIGOU_1)?4:0;
    // Non-neutral rates and directional coordinates expose accidental extra arithmetic.
    put32(rates[GA2_DISC],0x42280000);
    put32(rates[GA2_DISC]+12,0x42700000);
    put32(rates[GA2_DISC]+20,0x428c0000);
    const uint32_t coords=rates[GA2_DISC]+(GA2_DISC_IS(EIGOU_1)?0x30:0x20);
    put32(coords,0x42c80000); put32(coords+4,0x43480000);
    put32(coords+8,0x43960000); put32(coords+12,0x43c80000);
    std::memset(mem(self),0xcc,0x80);
    invoke<&C03409>(e,guest,kAddr_C03409,gptr<void>(self),sorted,static_cast<int64_t>(mode),
                    5ull,0ull,static_cast<uint64_t>(flags));
    GA2T_CHECK(get32(self)==3 && get32(self+4)==sorted && get32(self+8)==5);
    GA2T_CHECK(get32(self+0x10)==0);
    if(!(flags&2u) || (flags&0xf0000u)>=0x30000u)
        GA2T_CHECK(get32(self+0x1c)==get32(rates[GA2_DISC]+4*static_cast<uint32_t>(mode)));
    const bool relative=(flags&1)!=0, directional=(flags&2)!=0;
    GA2T_CHECK(get32(self+0x34)==(relative?0u:0x3f800000u));
    GA2T_CHECK(get32(self+0x38)==(GA2_DISC_IS(EIGOU_1)?0u:0x3f800000u));
    if(directional) {
        const float rate=::ga2::load<float>(rates[GA2_DISC]+4*static_cast<uint32_t>(mode));
        const uint32_t dir=flags&0xf0000;
        const uint32_t coords=rates[GA2_DISC]+(GA2_DISC_IS(EIGOU_1)?0x30:0x20);
        if(dir==0x10000 || dir==0x20000) {
            const float x=relative?rate+(dir==0x10000?-64.f:64.f):
                ::ga2::load<float>(coords+(dir==0x10000?0:4));
            GA2T_CHECK(::ga2::load<float>(self+0x1c)==x);
        } else {
            const float y=relative?480.f+(dir==0x30000?-128.f:128.f):
                ::ga2::load<float>(coords+(dir==0x30000?8:12));
            GA2T_CHECK(::ga2::load<float>(self+0x20)==y);
        }
        GA2T_CHECK(get32(self+0x50+shift)==get32(self+0x1c));
        GA2T_CHECK(get32(self+0x54+shift)==get32(self+0x20));
    }
    if(mode!=(GA2_DISC_IS(EIGOU_1)?5u:3u)) {
        GA2T_CHECK(get32(self+0x18)==free);
        GA2T_CHECK(get32(free+0x78)==(GA2_DISC_IS(EIGOU_1)?0x1fa468u:
            GA2_DISC_IS(MUGEN_1)?0x1f02d8u:0x1f0eb8u));
    } else GA2T_CHECK(get32(self+0x18)==0);
    GA2T_CHECK(!guest || e.preserved());
}
#endif

using namespace t194test;
        constexpr uint32_t settings379=0x00c00000, switch379=0x00c10000, stereo379=0x00c30000,
                           send379=0x00c50000, records379=0x00c52000, heapBlock379=0x00e00000;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t switchWord379=GA2_DISC_IS(ZETTAI)?0x2b68e0:0x2b83e0;
        constexpr uint32_t stereoWord379=switchWord379+0x10;
        constexpr uint32_t movieWord379=GA2_DISC_IS(ZETTAI)?0x2d3d84:0x2d5884;
#else
        constexpr uint32_t switchWord379=GA2_DISC_IS(MUGEN_1)?0x2d2de0:GA2_DISC_IS(EIGOU_1)?0x2e0e60:0x2d3e60;
        constexpr uint32_t stereoWord379=switchWord379+0x10;
        constexpr uint32_t movieWord379=GA2_DISC_IS(MUGEN_1)?0x2f0384:GA2_DISC_IS(EIGOU_1)?0x2fe484:0x2f1444;
        constexpr uint32_t switchTab379[]={0,0x2d94f0,0,0x2e7590,0x2da598};
        constexpr uint32_t commandTab379[]={0,0x2d94e8,0,0x2e7588,0x2da590};
        constexpr uint32_t levelTab379[]={0,0x2d94c8,0,0x2e7568,0x2da570};
        constexpr uint32_t stereoTab379[]={0,0x2d94d0,0,0x2e7570,0x2da578};
        constexpr uint32_t channelTab379[]={0,0x2d94d8,0,0x2e7578,0x2da580};
        constexpr uint32_t movieTab379[]={0,0x2d94e0,0,0x2e7580,0x2da588};
#endif
        void seedSound379(t194test::World &world, uint32_t mode)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedPrinter(world.runtime);
            ::t36test::seedHeap(kData_Heap_t181,heapBlock379,0x10000);
            std::memset(mem(settings379),0,0x60000);
            t185test::seedStdout();
            put32(switchWord379,switch379); put32(stereoWord379,stereo379);
            put32(stereo379+
#if GA2_DISC_IS(ZETTAI)
                  0x7800
#elif GA2_DISC_IS(MUGEN_2)
                  0x8340
#elif GA2_DISC_IS(EIGOU_1)
                  0xd840
#else
                  0xab40
#endif
                  +0x40,0xffffffffu);
            put32(movieWord379,0); put32(movieWord379-4,0);
            put32(kData_Word_ScreamIndex_t200,0);
            put32(kData_Ptr_ScreamSend_t200,send379);
            put32(kData_Ptr_ScreamRecords_t200,records379);
            put32(kData_Word_ScreamFree_t200,0x800);
            put32(kData_Word_ScreamHold_t200,1);
            put32(kData_Word_ScreamPending_t200,0);
            put32(kData_Word_ScreamLoadPending_t190,0);
            put32(kData_Word_ScreamQuiet_t200,1);
            std::memset(mem(send379),0,0x1200);
            std::memset(mem(records379),0,0x400);
            std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
            std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
            *mem(settings379+1)=1;
            *mem(settings379+2)=static_cast<uint8_t>(mode);
            *mem(settings379+4)=mode?5:0;
            *mem(settings379+5)=5;
            *mem(settings379+6)=mode?20:5;
            *mem(settings379+7)=5;
#if !GA2_FAMILY_IS(A)
            for (uint32_t m=0;m<2;++m) {
                *mem(switchTab379[GA2_DISC]+m)=static_cast<uint8_t>(17+m);
                *mem(commandTab379[GA2_DISC]+m)=static_cast<uint8_t>(33+m);
                for (uint32_t tab : {levelTab379[GA2_DISC],stereoTab379[GA2_DISC],
                                     channelTab379[GA2_DISC],movieTab379[GA2_DISC]})
                    *mem(tab+m)=m?50:200;
            }
#if GA2_DISC_IS(EIGOU_1)
            put32(0x2e759c,mode); put32(0x309dcc,1024); put32(0x309dd0,512);
#endif
#endif
        }

void copyScene379(bool guest)
{
    t194test::World world;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedSound379(world,0);
    constexpr uint32_t indexOff[]{0xcfc,0xe38,0xcfc,0x10a4,0xe3c};
    constexpr uint32_t slotOff[]{0xa8c,0xbc8,0xa8c,0xe34,0xbcc};
    constexpr uint32_t destOff[]{0x134,0x1804,0x13c,0x1b3c,0x1808};
    constexpr uint32_t sizes[]{0x8a14,0x858c,0x8a14,0x9368,0x858c};
    constexpr uint32_t soundOff[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
    std::memset(mem(source),0,0xb000);
    std::memset(mem(dest),0xcc,0xb000);
    put32(sceneSlot[GA2_DISC],scene); put32(scene+0x1c,dest);
    put32(self+indexOff[GA2_DISC],1);
    put32(self+slotOff[GA2_DISC]+0x30,source);
    *mem(source)=0x5a;
    *mem(source+sizes[GA2_DISC]-1)=0xa6;
    const uint32_t sound=source+soundOff[GA2_DISC]-destOff[GA2_DISC];
    *mem(sound+1)=1; *mem(sound+5)=5; *mem(sound+7)=5;
    onThread(world,[&](R5900Context &c,PS2Runtime &rt) {
        ::ga2::g_env.ctx=&c;
        if(guest) (void)::t169test::enter<&C01347>(kAddr_C01347,c,rt,{self});
        else { c.pc=0x400100; C01347(gptr<void>(self)); }
    });
    const uint32_t out=dest+destOff[GA2_DISC];
    GA2T_CHECK(*mem(out)==0x5a && *mem(out+sizes[GA2_DISC]-1)==0xa6);
    GA2T_CHECK(*mem(dest+soundOff[GA2_DISC]+1)==1);
    GA2T_CHECK(get32(send379+0x800)!=0);
}
}
int runW379Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        copyScene379(guest);
        #if GA2_FAMILY_IS(A)
        { Env e; if(e.ok) cache379(e,guest,0,0); }
#endif
        for(uint32_t mode:{1u,2u,3u,4u,5u,6u}) {
            if(GA2_FAMILY_IS(A) && mode==6) continue;
            for(uint32_t option:{0u,5u}) {
                Env e;
                if(e.ok) cache379(e,guest,mode,option);
            }
        }
#if !GA2_FAMILY_IS(A)
        for(uint32_t flags : {0u,1u,2u,3u})
            for(uint32_t direction : {0x10000u,0x20000u,0x30000u,0x40000u})
                for(uint64_t mode : {0ull,GA2_DISC_IS(EIGOU_1)?5ull:3ull,
                                     0x100000000ull+(GA2_DISC_IS(EIGOU_1)?5ull:3ull)}) {
                    Env e;
                    if(e.ok) effect379(e,guest,flags|direction,mode);
                }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW379Functions);
}
GA2_END_DISC_NS
