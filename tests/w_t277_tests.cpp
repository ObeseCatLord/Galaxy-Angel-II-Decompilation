// t277: exercise the model constructors and the unit update on each applicable disc.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "w_t209_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t209test;
    namespace
    {
        constexpr uint32_t unit277=0x00650000u, target277=0x00652000u, record277=0x00654000u,
                           child277=0x00655000u, table277=0x00656000u, bank277=0x00657000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t bankWord=0x2ccfac, stateOff=0x5ec, targetOff=0x2fc, dirOff=0x190,
            aimOff=0x5f0, listOff=0x344, activeOff=0x338, busyOff=0x24c, farOff=0x34c;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t bankWord=0x2f75dc, stateOff=0x720, targetOff=0x360, dirOff=0x1a0,
            aimOff=0x730, listOff=0x3c8, activeOff=0x398, busyOff=0x294, farOff=0x3d0;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t bankWord=0x2ceacc, stateOff=0x5ec, targetOff=0x2fc, dirOff=0x190,
            aimOff=0x5f0, listOff=0x344, activeOff=0x338, busyOff=0x24c, farOff=0x34c;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t bankWord=0x2e952c, stateOff=0x648, targetOff=0x340, dirOff=0x1a0,
            aimOff=0x650, listOff=0x398, activeOff=0x378, busyOff=0x288, farOff=0x3a0;
#else
        constexpr uint32_t bankWord=0x2ea5dc, stateOff=0x648, targetOff=0x340, dirOff=0x1a0,
            aimOff=0x650, listOff=0x398, activeOff=0x378, busyOff=0x288, farOff=0x3a0;
#endif
        void seed277(Env &env)
        {
            clearState();
            fresh(env);
            stubs().reset();
            seedBase();
            put32(bankWord,bank277);
        }
        void unitCases277(Env &env)
        {
            for(uint32_t state : {1u,2u,3u,4u,5u,0x36u,0x37u,0x38u,0xffffffffu})
            {
                seed277(env);
                put32(unit277+stateOff,state);
                put32(unit277+targetOff,target277);
                put32(unit277+listOff,record277+4);
                put32(unit277+activeOff,1);
                putF(unit277+farOff,100.f);
                putF(record277+0x14,1.f);
                putF(unit277+dirOff,1.f);
                putF(unit277+aimOff,1.f);
                putF(unit277+0x1a8,1.f); // state 5: skip the turn
                putF(unit277+0x1b8,1.f);
#if GA2_FAMILY_IS(A)
                Game_UnitAimUpdate_C06855(gptr<void>(unit277),0.25f,2.f);
#else
                Game_UnitAimUpdate_C01955(gptr<void>(unit277),0.25f,2.f);
#endif
                if(state==1) GA2T_CHECK(get32(unit277+stateOff)==2);
                if(state==3 || state==4) GA2T_CHECK(get32(unit277+stateOff)==3);
                if(state>=0x38u) GA2T_CHECK(get32(unit277+stateOff)==state);
            }
        }
        void floatRegisters277(Env &env)
        {
            // A query in state 3 observes the live saved registers; the early
            // return must restore their original bit patterns.
            seed277(env);
            constexpr uint32_t original[] = {0x80000000u,0x7fc12345u,0x3f123456u};
            for(unsigned i=0;i<3;++i) env.ctx.f[20+i]=::ga2::floatFromBits(original[i]);
            put32(unit277+stateOff,3);
            put32(unit277+targetOff,target277);
            put32(unit277+listOff,table277+4);
            put32(table277,record277);
            put32(unit277+activeOff,0);
#if GA2_FAMILY_IS(A)
            constexpr uint32_t phaseOff=0x970;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t phaseOff=0xb50;
#else
            constexpr uint32_t phaseOff=0xa50;
#endif
            put32(unit277+phaseOff,2);
            putF(record277+0x14,3.f);
            putF(record277+0x18,1.f);
            constexpr uint32_t childOffsets[]={0x624,0x684,0x624,0x764,0x684};
            put32(unit277+childOffsets[GA2_DISC],child277);
            vtableSlot(child277,table277+0x100,0x38,0,stubAddress(0));
#if GA2_FAMILY_IS(A)
            Game_UnitAimUpdate_C06855(gptr<void>(unit277),0.25f,2.f);
#else
            Game_UnitAimUpdate_C01955(gptr<void>(unit277),0.25f,2.f);
#endif
            GA2T_CHECK(get32(unit277+stateOff)==5);
            GA2T_CHECK(stubs().seen.size()==1);
            if(stubs().seen.size()==1)
            {
                const auto &seen=stubs().seen[0];
                GA2T_CHECK(seen.a0==child277 && seen.a1==child277);
                GA2T_CHECK(seen.f20==::ga2::bitsOfFloat(2.f));
#if GA2_FAMILY_IS(A)
                GA2T_CHECK(seen.f21==::ga2::bitsOfFloat(0.25f));
                GA2T_CHECK(seen.f22==original[2]);
#else
                GA2T_CHECK(seen.f21==original[1]);
                GA2T_CHECK(seen.f22==::ga2::bitsOfFloat(0.25f));
#endif
            }
            for(unsigned i=0;i<3;++i)
                GA2T_CHECK(::ga2::bitsOfFloat(env.ctx.f[20+i])==original[i]);
        }
        void modelCases277(Env &env)
        {
            seed277(env);
#if GA2_FAMILY_IS(A)
            seedModel(0x20);
            putF(kMatrix,3.f); putF(kMatrix+4,4.f); putF(kMatrix+8,5.f); putF(kMatrix+12,1.f);
            auto obj=Game_CreateModelAtQuad_C07006(gptr<void>(kMatrix));
            GA2T_CHECK(inHeap(obj.addr) && get32(obj.addr+0x64)!=0);
            GA2T_CHECK(getF(obj.addr+0x70)==3.f && getF(obj.addr+0x7c)==1.f);
#else
            seedModel(7*4);
            auto failed=Game_CreateScaledVoiceEffect_C02441(gptr<float>(kMatrix));
            GA2T_CHECK(failed.addr==0);
            put32(kOwner+kPools+0xc,100);
            put32(kOwner+kPools+0x24,200);
            auto obj=Game_CreateScaledVoiceEffect_C02441(gptr<float>(kMatrix));
            GA2T_CHECK(inHeap(obj.addr) && get32(obj.addr+0x84)==1);
#endif
            seed277(env);
            seedModel(GA2_FAMILY_IS(A) ? 0xb0u : 0x9cu);
            vtableSlot(child277,table277,0x78,0,stubAddress(0));
            stubs().results[0]={kMatrix};
#if GA2_DISC_IS(EIGOU_1)
            put32(unit277+0x764,child277);
#elif GA2_FAMILY_IS(A)
            put32(unit277+0x624,child277);
#else
            put32(unit277+0x684,child277);
#endif
            env.ctx.f[20]=-3.25f;
            auto from=Game_CreateModelFromObject_C02492(gptr<void>(unit277));
            GA2T_CHECK(env.ctx.f[20]==-3.25f);
            GA2T_CHECK(inHeap(from.addr) && get32(from.addr+0x64)!=0);
            GA2T_CHECK(stubs().seen.size()==1 && static_cast<uint32_t>(stubs().seen[0].a0)==child277);
            GA2T_CHECK(get32(from.addr+0x68)==unit277);
            GA2T_CHECK(get32(from.addr+0x6c)==0u);
            if(stubs().seen.size()==1) GA2T_CHECK(stubs().seen[0].f20==0u);
            constexpr uint32_t budgetOffsets[]={0x1dc,0x210,0x1dc,0x21c,0x210};
            constexpr uint32_t transforms[]={0x710,0x780,0x710,0x870,0x780};
            for(int64_t index : {-1ll,0ll})
            {
                seed277(env);
                seedModel(0);
                put32(unit277+0x20,7);
                put32(target277+budgetOffsets[GA2_DISC],0);
                putF(target277+transforms[GA2_DISC],2.5f);
                auto p=Game_CreateModelAtValues_C03028(gptr<void>(unit277),gptr<void>(target277),index,
                                                        1.f,2.f,3.f,0.25f,0.5f,0.75f);
                GA2T_CHECK(inHeap(p.addr) && getF(p.addr+0x84)==0.25f && getF(p.addr+0x80)==3.f);
                GA2T_CHECK(get32(target277+budgetOffsets[GA2_DISC])==0xfffffff9u);
                if(index==-1) GA2T_CHECK(get32(p.addr+0x64)==0);
                else {
                    const uint32_t model=get32(p.addr+0x64);
                    GA2T_CHECK(model!=0);
                    if(model) GA2T_CHECK(getF(model+0x10)==2.5f);
                }
            }
        }
#if !GA2_FAMILY_IS(A)
        void voiceAndGroup277(Env &env)
        {
            for(uint32_t occupied : {0u,1u})
            {
                seed277(env);
                put32(unit277+0x28,child277);
                put32(child277+0x174,occupied);
                Game_StopVoiceIfEmpty_C02571(gptr<void>(unit277));
                GA2T_CHECK(get32(child277+0x174)==occupied);
            }
            for(uint64_t on : {0ull,1ull,0x100000000ull})
            {
                seed277(env);
                put32(unit277+0x50,1);
                put32(unit277+0x54,0x80000001);
                put32(unit277+0x19c,0x10);
                put32(unit277+0x194,0);
                Game_SetGroupBitByKey_C01489(gptr<void>(unit277),-2147483647ll,on);
                GA2T_CHECK(get32(unit277+0x19c)==(on ? 0x11u : 0x10u));
            }
            seed277(env);
            put32(unit277+0x50,1); put32(unit277+0x54,42);
            put32(unit277+0x19c,0x55);
            Game_SetGroupBitByKey_C01489(gptr<void>(unit277),43,1);
            GA2T_CHECK(get32(unit277+0x19c)==0x55);
        }
#endif
    }
    int runW277()
    {
        const int before=counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if(!env.ok) return 1;
        unitCases277(env);
        floatRegisters277(env);
        modelCases277(env);
#if !GA2_FAMILY_IS(A)
        voiceAndGroup277(env);
#endif
        return counters().failures-before;
    }
    GA2T_REGISTER(runW277);
}
GA2_END_DISC_NS
