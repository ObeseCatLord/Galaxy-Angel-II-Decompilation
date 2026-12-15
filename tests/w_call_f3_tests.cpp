#include "ga2gen.h"
#include "ga2/data_addr_wave_t3.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t self=0x00900000u,game=0x00901000u,stream=0x00b00000u,table=0x00c00000u;
        constexpr uint32_t stack=0x01fc0000u;
        constexpr uint64_t returnAddress=0xabcdef0012345000ull;
        constexpr uint32_t returnPc=static_cast<uint32_t>(returnAddress);
        void put32(uint32_t p,uint32_t v){std::memcpy(mem(p),&v,4);}
        uint32_t get32(uint32_t p){uint32_t v;std::memcpy(&v,mem(p),4);return v;}
        uint64_t sx(uint32_t v){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));}
        void set(R5900Context&c,unsigned r,uint64_t v){::ga2::abi::setScalarReg(c.r[r],v);}
        uint64_t get(const R5900Context&c,unsigned r){return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));}
        void enter(R5900Context&c,uint32_t pc){c.pc=pc;c.branch_pc=0x123456;c.in_delay_slot=true;}
        struct RuntimeScope
        {
            PS2Runtime runtime; PS2Runtime*old=::ga2::g_env.runtime; uint64_t cycles=::ga2::g_env.liveCycles; bool ready=false;
            explicit RuntimeScope(R5900Context&c){ready=runtime.memory().initialize();if(ready){runtime.eeScheduler().reset(::ga2::g_arena,c);::ga2::g_env.runtime=&runtime;}}
            ~RuntimeScope(){::ga2::g_env.runtime=old;::ga2::g_env.liveCycles=cycles;}
        };
        using Fn=uint32_t(*)(gptr<void>);
        void checkOne(uint32_t entry,Fn fn,uint32_t expected,uint32_t off)
        {
            auto&c=installContext();RuntimeScope scope(c);GA2T_CHECK(scope.ready);if(!scope.ready)return;
            put32(kData_GamePtr_2cca6c,game);put32(game+off,expected);
            put32(self,stream);put32(stream+4u,0x1100u);put32(stream+8u,table);put32(stream+0x10u,0xdeadbeefu);put32(table+4u,0x40u);
            c=R5900Context{};set(c,4u,self);set(c,16u,0xfeedfacecafebeefull);set(c,29u,stack);set(c,31u,returnAddress);set(c,3u,0x9876543212345678ull);enter(c,entry);
            const uint64_t before=scope.runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(fn(gptr<void>(self))==0u);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount()-before==16u);
            GA2T_CHECK(get32(stream+0x10u)==0u&&get32(stream+8u)==0x1140u);
            GA2T_CHECK(get(c,2u)==0u&&get(c,3u)==sx(stream)&&get(c,4u)==sx(self)&&get(c,5u)==sx(0x40u));
            GA2T_CHECK(get(c,16u)==0xfeedfacecafebeefull&&get(c,29u)==stack&&get(c,31u)==returnAddress);
            GA2T_CHECK(c.pc==returnPc&&c.branch_pc==entry+0x44u&&!c.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack-0x10u)==0xfeedfacecafebeefull);
            GA2T_CHECK(::ga2::load<uint64_t>(stack-8u)==returnAddress);

            put32(game+off,expected+1u);put32(stream+8u,table);put32(stream+0x10u,0x76543210u);enter(c,entry);
            const uint64_t beforeMiss=scope.runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(fn(gptr<void>(self))==0u);
            GA2T_CHECK(scope.runtime.eeScheduler().eeCycleCount()==beforeMiss);
            GA2T_CHECK(get32(stream+8u)==table&&get32(stream+0x10u)==0x76543210u);
            GA2T_CHECK(get(c,2u)==0u&&get(c,3u)==sx(game)&&get(c,5u)==sx(expected));
            GA2T_CHECK(c.pc==returnPc&&c.branch_pc==entry+0x44u&&get(c,29u)==stack);
        }
    }
    int runCallF3Tests()
    {
        installArena();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t firstOff=0x160u,sharedOff=0x618u;
#else
        constexpr uint32_t firstOff=0x164u;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t sharedOff=0xaa8u;
#else
        constexpr uint32_t sharedOff=0xbb4u;
#endif
#endif
        checkOne(kAddr_Game_SeekStreamIfStateIs2_C02847,&Game_SeekStreamIfStateIs2_C02847,2u,firstOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs1_C02848,&Game_SeekStreamIfStateIs1_C02848,1u,sharedOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs2_C02849,&Game_SeekStreamIfStateIs2_C02849,2u,sharedOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs6_C02850,&Game_SeekStreamIfStateIs6_C02850,6u,sharedOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs4_C02863,&Game_SeekStreamIfStateIs4_C02863,4u,sharedOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs6_C02865,&Game_SeekStreamIfStateIs6_C02865,6u,sharedOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs7_C02866,&Game_SeekStreamIfStateIs7_C02866,7u,sharedOff);
        checkOne(kAddr_Game_SeekStreamIfStateIs8_C02867,&Game_SeekStreamIfStateIs8_C02867,8u,sharedOff);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkOne(kAddr_Game_SeekStreamIfStateIs3_C02921,&Game_SeekStreamIfStateIs3_C02921,3u,sharedOff);
#endif
        return counters().failures;
    }
    GA2T_REGISTER(runCallF3Tests);
}
GA2_END_DISC_NS
