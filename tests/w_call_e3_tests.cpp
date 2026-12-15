#include "ga2gen.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include "test_support.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t self=0x00900000u, manager=0x00b00000u, object=0x00c00000u;
        constexpr uint32_t stack=0x01fe0000u, ra=0x00100300u;
        void put32(uint32_t p,uint32_t v){std::memcpy(mem(p),&v,4);}
        uint32_t get32(uint32_t p){uint32_t v;std::memcpy(&v,mem(p),4);return v;}
        uint64_t sx(uint32_t x){return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x)));}
        void set(R5900Context &c,unsigned r,uint64_t v){::ga2::abi::setScalarReg(c.r[r],v);}
        uint64_t get(const R5900Context &c,unsigned r){return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));}
        void enter(R5900Context &c,uint32_t pc)
        { c.pc=pc;c.branch_pc=0x1fffc0u;c.in_delay_slot=true; }
        struct RuntimeScope
        {
            PS2Runtime runtime;
            PS2Runtime *old=::ga2::g_env.runtime;
            uint64_t oldCycles=::ga2::g_env.liveCycles;
            bool ready=false;
            RuntimeScope(R5900Context &ctx)
            {
                ready=runtime.memory().initialize();
                if(ready){runtime.eeScheduler().reset(::ga2::g_arena,ctx);::ga2::g_env.runtime=&runtime;}
            }
            ~RuntimeScope(){::ga2::g_env.runtime=old;::ga2::g_env.liveCycles=oldCycles;}
        };

        using FloatFn=void(*)(gptr<void>);
        void checkFloatCall(uint32_t entry,FloatFn fn)
        {
            auto &c=installContext();
            RuntimeScope scope(c); GA2T_CHECK(scope.ready); if(!scope.ready)return;
            put32(self+0x20u,manager);put32(self+0x24u,object);
            put32(object+8u,4u);put32(object+0x10u,0x123u);
            c=R5900Context{};set(c,4,self);set(c,29,stack);set(c,31,ra);set(c,3,0xabcdef0123456789ull);
            enter(c,entry);
            constexpr float first=1.25f, second=-2.5f;
            c.f[12]=first;c.f[13]=second;
            fn(gptr<void>(self));
            GA2T_CHECK(get32(object+0x38u)==std::bit_cast<uint32_t>(first));
            GA2T_CHECK(get32(object+0x3cu)==std::bit_cast<uint32_t>(second));
            GA2T_CHECK(get32(object+0x10u)==0x923u);
            GA2T_CHECK(get(c,2)==1u&&get(c,3)==sx(0x923u)&&get(c,4)==sx(manager)&&get(c,5)==sx(object));
            GA2T_CHECK(get(c,29)==stack&&get(c,31)==ra&&c.pc==ra&&c.branch_pc==entry+0x18u&&!c.in_delay_slot);
            GA2T_CHECK(::ga2::load<uint64_t>(stack-0x10u)==ra);

            put32(object+8u,3u);put32(object+0x10u,0x456u);put32(object+0x38u,0xdeadbeefu);put32(object+0x3cu,0xcafebabeu);
            c=R5900Context{};set(c,4,self);set(c,29,stack);set(c,31,ra);set(c,3,0xfeedfaceu);enter(c,entry);
            c.f[12]=first;c.f[13]=second;
            fn(gptr<void>(self));
            GA2T_CHECK(get(c,2)==0u&&get(c,3)==0xfeedfaceu&&get32(object+0x10u)==0x456u);
            GA2T_CHECK(get32(object+0x38u)==0xdeadbeefu&&get32(object+0x3cu)==0xcafebabeu);
            GA2T_CHECK(c.branch_pc==entry+0x18u&&c.pc==ra&&get(c,29)==stack);
        }

        using UnaryFn=uint32_t(*)(gptr<void>);
        void checkVisible(uint32_t entry,UnaryFn fn,uint32_t objectOffset)
        {
            auto &c=installContext();RuntimeScope scope(c);GA2T_CHECK(scope.ready);if(!scope.ready)return;
            put32(self+4u,manager);put32(self+objectOffset,object);put32(object+0x10u,0x20000000u);
            c=R5900Context{};set(c,4,self);set(c,29,stack);set(c,31,ra);set(c,3,0xfeed1234u);enter(c,entry);
            GA2T_CHECK(fn(gptr<void>(self))==0u);
            GA2T_CHECK(get(c,2)==0u&&get(c,3)==sx(0x20000000u)&&get(c,4)==sx(manager)&&get(c,5)==sx(object));
            GA2T_CHECK(c.branch_pc==entry+0x1cu&&c.pc==ra&&get(c,29)==stack&&!c.in_delay_slot);
            put32(object+0x10u,0u);enter(c,entry);
            GA2T_CHECK(fn(gptr<void>(self))==1u&&get(c,2)==1u);
            put32(self+objectOffset,0u);set(c,3,0xfeed1234u);enter(c,entry);
            GA2T_CHECK(fn(gptr<void>(self))==1u&&get(c,2)==1u&&get(c,3)==0xfeed1234u);
        }
        void checkFlag4(uint32_t entry,UnaryFn fn)
        {
            auto &c=installContext();RuntimeScope scope(c);GA2T_CHECK(scope.ready);if(!scope.ready)return;
            put32(self+4u,manager);put32(self+0x14u,object);put32(object+8u,4u);
            for(uint32_t flags:{0u,4u,0x80000004u})
            {
                put32(object+0x10u,flags);c=R5900Context{};set(c,4,self);set(c,29,stack);set(c,31,ra);
                set(c,3,0xfeed1234u);enter(c,entry);
                const uint32_t want=(flags&4u)?1u:0u;
                GA2T_CHECK(fn(gptr<void>(self))==want&&get(c,2)==want&&get(c,3)==0xfeed1234u);
                GA2T_CHECK(c.branch_pc==entry+0x1cu&&c.pc==ra&&get(c,29)==stack);
            }
            put32(object+8u,3u);put32(object+0x10u,4u);enter(c,entry);
            GA2T_CHECK(fn(gptr<void>(self))==0u&&get(c,2)==0u);
        }

        void checkRecordLookup()
        {
#if GA2_DISC_IS(EIGOU_1)
            auto &c=installContext();RuntimeScope scope(c);GA2T_CHECK(scope.ready);if(!scope.ready)return;
            put32(self+0x7a4u,manager);put32(manager+8u,object);
            constexpr uint32_t entries=manager+0x100u,records=manager+0x200u,entryRec=manager+0x300u,record=manager+0x400u;
            put32(object+0x44u,entries);put32(object+0x24u,records);put32(object+0x50u,1u);
            put32(entries+4u,entryRec);put32(entryRec,0u);put32(records,record);put32(record+4u,0x81234567u);
            c=R5900Context{};set(c,4,self);set(c,29,stack);set(c,31,ra);set(c,5,0xabcdef01u);enter(c,kAddr_E3_CurrentRecordValue);
            E3_CurrentRecordValue(gptr<void>(self));
            GA2T_CHECK(get(c,2)==sx(0x81234567u)&&get(c,3)==entries+4u&&get(c,4)==entryRec);
            GA2T_CHECK(get(c,5)==record&&get(c,6)==sx(0x81234567u));
            GA2T_CHECK(c.branch_pc==kAddr_E3_CurrentRecordValue+0x18u&&c.pc==ra&&get(c,29)==stack&&get(c,31)==ra);
            put32(records,0u);enter(c,kAddr_E3_CurrentRecordValue);E3_CurrentRecordValue(gptr<void>(self));
            GA2T_CHECK(get(c,2)==0u&&get(c,5)==0u&&get(c,6)==0u);
#endif
        }
    }

    int runCallE3Tests()
    {
        installArena();
        checkFloatCall(kAddr_E3_Config0_SetFloatPair,&E3_Config0_SetFloatPair);
        checkFloatCall(kAddr_E3_Config1_SetFloatPair,&E3_Config1_SetFloatPair);
        checkFloatCall(kAddr_E3_Config2_SetFloatPair,&E3_Config2_SetFloatPair);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkFloatCall(kAddr_E3_Config3_SetFloatPair,&E3_Config3_SetFloatPair);
#endif
        checkVisible(kAddr_E3_TopPage_IsNotVisible,&E3_TopPage_IsNotVisible,0x14u);
        checkFlag4(kAddr_E3_TopPage_HasFlag4,&E3_TopPage_HasFlag4);
#if GA2_DISC_IS(EIGOU_1)
        checkVisible(kAddr_E3_GalleryTop_IsNotVisible,&E3_GalleryTop_IsNotVisible,0x14u);
        checkFlag4(kAddr_E3_GalleryTop_HasFlag4,&E3_GalleryTop_HasFlag4);
#endif
        checkVisible(kAddr_E3_GalleryPage_IsNotVisible,&E3_GalleryPage_IsNotVisible,0x14u);
#if GA2_DISC_IS(EIGOU_1)
        checkVisible(kAddr_E3_SoundTest_IsNotVisible,&E3_SoundTest_IsNotVisible,0x14u);
#endif
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkVisible(kAddr_E3_ScoreAttack_IsNotVisible,&E3_ScoreAttack_IsNotVisible,0x1cu);
#else
        checkVisible(kAddr_E3_ScoreAttack_IsNotVisible,&E3_ScoreAttack_IsNotVisible,0x18u);
#endif
        checkRecordLookup();
#if !GA2_DISC_IS(EIGOU_1)
        checkVisible(kAddr_E3_BgmPlayer_IsNotVisible,&E3_BgmPlayer_IsNotVisible,0x14u);
#endif
        return counters().failures;
    }
    GA2T_REGISTER(runCallE3Tests);
}
GA2_END_DISC_NS
