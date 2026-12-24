// Synthetic condition trees, record lists, group counts and sound settings.
#include "ga2gen.h"
#include "w_t115_support.h"
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#include "w_t194_support.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"
#include "w_t185_support.h"
#endif
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t sceneSlot[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t wordOffset[]{0x5c54,0x7324,0x5c5c,0x769c,0x7328};
constexpr uint32_t root=0xb00000,node=0xb10000,object=0xb20000,records=0xb30000,list=0xb40000;
void boot348(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(sceneSlot[GA2_DISC],root);
    put32(root+0x1c,node);
}
void tree348(bool guest) {
    Env env; if(!env.ok) return;
    boot348(env);
    const uint32_t words=node+wordOffset[GA2_DISC];
    put32(words+4*3,0xfffffffeu);
    put32(words+0x100+4,4);
    put32(object,0); put32(object+4,3); put32(object+0xc,0xffffffffu);
    auto run=[&](uint32_t p) {
        return invoke<&C04106>(env,guest,kAddr_C04106,gptr<void>(p));
    };
    const uint32_t expectedA[]{0,1,0,1,0,1};
    const uint32_t expectedC[]{0,1,0,1,0,1};
    for(uint32_t op=0;op<6;++op) {
        put32(object+8,op);
        const uint32_t expected=GA2_DISC_IS(EIGOU_1)?expectedC[op]:expectedA[op];
        // lhs -2, rhs -1: less for op 3/5 on the usual discs, 3/5 on Eigou-1.
        GA2T_CHECK(run(object)==expected);
    }
    put32(object+0xc,0xfffffffeu);
    for(uint32_t op=0;op<6;++op) {
        put32(object+8,op);
        const uint32_t expected=GA2_DISC_IS(EIGOU_1)
            ? (op==0 || op==2 || op==3) : (op==0 || op==4 || op==5);
        GA2T_CHECK(run(object)==expected);
    }
    put32(object+8,6); GA2T_CHECK(run(object)==0);
    put32(object,1); put32(object+4,34); put32(object+8,0); put32(object+0xc,1);
    GA2T_CHECK(run(object)==1);
    put32(object+4,33); GA2T_CHECK(run(object)==0);
    put32(object+0x20,0); put32(object+0x24,3); put32(object+0x28,0); put32(object+0x2c,0xfffffffeu);
    put32(object+0x40,9);
    put32(object,2); put32(object+4,object+0x20); put32(object+8,object+0x40);
    GA2T_CHECK(run(object)==0); // false left avoids invalid right
    put32(object+0x2c,0xffffffffu);
    put32(object+0x28,1);
    GA2T_CHECK(run(object)==0);
    put32(object+8,object+0x20); GA2T_CHECK(run(object)==1);
    put32(object,3); put32(object+8,object+0x40);
    GA2T_CHECK(run(object)==1); // true left avoids invalid right
    put32(object+4,object+0x40); put32(object+8,object+0x20);
    GA2T_CHECK(run(object)==1);
    GA2T_CHECK(!guest || env.preserved());
}
void records348(bool guest) {
    Env env; if(!env.ok) return;
    boot348(env);
    const uint32_t words=node+wordOffset[GA2_DISC];
    put32(words+4*2,77); put32(words+4*3,55); put32(words+0x100,1u<<7);
    put32(object+0x58,records); put32(object+0x5c,records+5*0x20);
    put32(records+4,0); put32(records+0xc,3);
    put32(records+0x24,1); put32(records+0x2c,2); put32(records+0x3c,list);
    put32(list+4,list+0x40); put32(list+8,list+0x58);
    put32(list+0x40,5); put32(list+0x48,77); put32(list+0x50,77);
    put32(records+0x44,1); put32(records+0x4c,3); put32(records+0x5c,list);
    put32(records+0x64,2); put32(records+0x6c,7);
    put32(records+0x84,9); put32(records+0x90,0x1234);
    auto run=[&] { invoke<&C04091>(env,guest,kAddr_C04091,gptr<void>(object)); };
    run();
    GA2T_CHECK(get32(records+0x10)==55);
    GA2T_CHECK(get32(records+0x30)==1 && get32(records+0x50)==0xffffffffu);
    GA2T_CHECK(get32(records+0x70)==1 && get32(records+0x90)==0x1234);
    put32(object+0x5c,records); put32(records+0x10,19); run();
    GA2T_CHECK(get32(records+0x10)==19);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_DISC_IS(EIGOU_1)
void groups348(bool guest) {
    Env env; if(!env.ok) return;
    boot348(env);
#if GA2_DISC_IS(ZETTAI)
    const uint32_t bits=node;
#elif GA2_DISC_IS(EIGOU_2)
    const uint32_t bits=node+0xc;
#else
    const uint32_t bits=node+8;
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t directOff=0x28;
#else
    constexpr uint32_t directOff=0x48;
#endif
    put32(bits+8,0x82);
    put32(bits+directOff,0x82);
    for(uint32_t g=0;g<6;++g) {
        put32(object+g*0x10+8,g==1?0:2);
        put32(object+g*0x10+0x14,records+g*0x1000);
        for(uint32_t i=0;i<2;++i) {
            const uint32_t r=records+g*0x1000+i*0x12c;
            put32(r,i?1:0); put16(r+4,3); put16(r+6,0xeeee);
            put32(r+8,1); put32(r+12,2); put32(r+16,7);
        }
    }
    invoke<&C06737>(env,guest,kAddr_C06737,gptr<void>(object));
    GA2T_CHECK(get32(object)==20 && get32(object+4)==30);
    for(uint32_t g=0;g<6;++g) {
        const uint32_t r=records+g*0x1000;
        GA2T_CHECK(get32(object+g*0x10+0xc)==(g==1?0:4));
        GA2T_CHECK(get32(object+g*0x10+0x10)==(g==1?0:6));
        GA2T_CHECK(get16(r+6)==(g==1?0xeeee:2));
        GA2T_CHECK(get16(r+0x12c+6)==(g==1?0xeeee:2));
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using namespace t194test;
        constexpr uint32_t settings301=0x00c00000, switch301=0x00c10000, stereo301=0x00c30000,
                           send301=0x00c50000, records301=0x00c52000, heapBlock301=0x00e00000;
#if GA2_FAMILY_IS(A)
        constexpr uint32_t switchWord301=GA2_DISC_IS(ZETTAI)?0x2b68e0:0x2b83e0;
        constexpr uint32_t stereoWord301=switchWord301+0x10;
        constexpr uint32_t movieWord301=GA2_DISC_IS(ZETTAI)?0x2d3d84:0x2d5884;
#else
        constexpr uint32_t switchWord301=GA2_DISC_IS(MUGEN_1)?0x2d2de0:GA2_DISC_IS(EIGOU_1)?0x2e0e60:0x2d3e60;
        constexpr uint32_t stereoWord301=switchWord301+0x10;
        constexpr uint32_t movieWord301=GA2_DISC_IS(MUGEN_1)?0x2f0384:GA2_DISC_IS(EIGOU_1)?0x2fe484:0x2f1444;
        constexpr uint32_t switchTab301[]={0,0x2d94f0,0,0x2e7590,0x2da598};
        constexpr uint32_t commandTab301[]={0,0x2d94e8,0,0x2e7588,0x2da590};
        constexpr uint32_t levelTab301[]={0,0x2d94c8,0,0x2e7568,0x2da570};
        constexpr uint32_t stereoTab301[]={0,0x2d94d0,0,0x2e7570,0x2da578};
        constexpr uint32_t channelTab301[]={0,0x2d94d8,0,0x2e7578,0x2da580};
        constexpr uint32_t movieTab301[]={0,0x2d94e0,0,0x2e7580,0x2da588};
#endif
        void seedSound301(World &world, uint32_t mode)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedPrinter(world.runtime);
            ::t36test::seedHeap(kData_Heap_t181,heapBlock301,0x10000);
            std::memset(mem(settings301),0,0x60000);
            t185test::seedStdout();
            put32(switchWord301,switch301); put32(stereoWord301,stereo301);
            put32(stereo301+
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
            put32(movieWord301,0); put32(movieWord301-4,0);
            put32(kData_Word_ScreamIndex_t200,0);
            put32(kData_Ptr_ScreamSend_t200,send301);
            put32(kData_Ptr_ScreamRecords_t200,records301);
            put32(kData_Word_ScreamFree_t200,0x800);
            put32(kData_Word_ScreamHold_t200,1);
            put32(kData_Word_ScreamPending_t200,0);
            put32(kData_Word_ScreamLoadPending_t190,0);
            put32(kData_Word_ScreamQuiet_t200,1);
            std::memset(mem(send301),0,0x1200);
            std::memset(mem(records301),0,0x400);
            std::memset(mem(kData_Word_SndVoiceOwner_t191),0,0x30*4);
            std::memset(mem(kData_Buf_SndVoiceState_t191),0,0x30);
            *mem(settings301+1)=1;
            *mem(settings301+2)=static_cast<uint8_t>(mode);
            *mem(settings301+4)=mode?5:0;
            *mem(settings301+5)=5;
            *mem(settings301+6)=mode?20:5;
            *mem(settings301+7)=5;
#if !GA2_FAMILY_IS(A)
            for (uint32_t m=0;m<2;++m) {
                *mem(switchTab301[GA2_DISC]+m)=static_cast<uint8_t>(17+m);
                *mem(commandTab301[GA2_DISC]+m)=static_cast<uint8_t>(33+m);
                for (uint32_t tab : {levelTab301[GA2_DISC],stereoTab301[GA2_DISC],
                                     channelTab301[GA2_DISC],movieTab301[GA2_DISC]})
                    *mem(tab+m)=m?50:200;
            }
#if GA2_DISC_IS(EIGOU_1)
            put32(0x2e759c,mode); put32(0x309dcc,1024); put32(0x309dd0,512);
#endif
#endif
        }

void sound348(bool guest,uint32_t mode,bool enabled) {
    clearArena();
    World world;
    seedSound301(world,0);
    put32(sceneSlot[GA2_DISC],root);
    put32(root+0x1c,node);
    constexpr uint32_t bias=GA2_DISC_IS(EIGOU_1)?0xae98:GA2_DISC_IS(EIGOU_2)?0x9d89:0x9d85;
    constexpr uint32_t padSlots[]{0,0x2f0380,0,0x2fe480,0x2f1440};
    constexpr uint32_t soundSlots[]{0,0x2d2de0,0,0x2e0e60,0x2d3e60};
    put32(object+0xd4,mode);
    *mem(object+0xd8)=enabled?1:0;
    put32(object+0xdc,5);
    *mem(object+0xe0)=3; *mem(object+0xe4)=4; *mem(object+0xe8)=2;
    put32(object+0xec,0);
    put32(padSlots[GA2_DISC],list);
    put32(list+8,0); // An initialized pad with no active command.
    if(mode==2) put32(get32(soundSlots[GA2_DISC])+8,0);
    onThread(world,[&](R5900Context &c,PS2Runtime &runtime) {
        ::ga2::g_env.ctx=&c;
        if(guest) (void)enter<&C01041>(kAddr_C01041,c,runtime,{object});
        else { c.pc=0x400100; C01041(gptr<void>(object)); }
    });
    const uint32_t settings=node+bias;
    GA2T_CHECK(*mem(settings+1)==(enabled?1:0) && *mem(settings+2)==0);
    GA2T_CHECK(*mem(settings+4)==3 && *mem(settings+5)==4 && *mem(settings+6)==2);
    GA2T_CHECK(get32(object+0xec)==0);
}
#endif

}
int runW348Conditions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { tree348(guest); records348(guest);
#if !GA2_DISC_IS(EIGOU_1)
        groups348(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW348Conditions);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int runW348Sound() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) for(uint32_t mode:{0u,1u,2u,3u,4u,5u}) {
        sound348(guest,mode,false);
        if(mode==0) sound348(guest,mode,true);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW348Sound);
#endif

}
GA2_END_DISC_NS
