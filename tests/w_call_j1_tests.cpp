#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kSelf=0x00110000u,kObject=0x00111000u,kStack=0x00120000u;
        void put32(uint32_t p,uint32_t v){std::memcpy(mem(p),&v,4u);}
        uint32_t get32(uint32_t p){uint32_t v;std::memcpy(&v,mem(p),4u);return v;}
        uint64_t low(__m128i x){return static_cast<uint64_t>(_mm_cvtsi128_si64(x));}
        void set(R5900Context &c,unsigned r,uint64_t v){::ga2::abi::setScalarReg(c.r[r],v);}
        R5900Context &entry(uint32_t pc)
        {
            auto &c=installContext();c=R5900Context{};c.pc=pc;c.branch_pc=0x76543210u;
            set(c,29u,kStack);set(c,31u,0x123450u);return c;
        }
        void testC00032()
        {
            put32(kSelf+0xcu,kObject);put32(kObject+0xcu,0xabcdef01u);auto &c=entry(kAddr_Common_TestStoredWord_C00032);set(c,4u,kSelf);set(c,5u,kObject);
            GA2T_CHECK(Common_TestStoredWord_C00032(gptr<void>(kSelf),gptr<void>(kObject))==0u);
            GA2T_CHECK(get32(kSelf+0xcu)==0u);GA2T_CHECK(get32(kObject+0xcu)==0xabcdef01u);
            GA2T_CHECK(low(c.r[2])==0u&&low(c.r[4])==kSelf&&c.pc==0x123450u);
            GA2T_CHECK(low(c.r[29])==kStack&&low(c.r[31])==0x123450u);
            put32(kSelf+0xcu,kObject+4u);c=R5900Context{};c.pc=kAddr_Common_TestStoredWord_C00032;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);set(c,5u,kObject);put32(kObject+0xcu,kObject);
            GA2T_CHECK(Common_TestStoredWord_C00032(gptr<void>(kSelf),gptr<void>(kObject))==0u);GA2T_CHECK(get32(kSelf+0xcu)==kObject+4u);
            GA2T_CHECK(get32(kObject+0xcu)==kObject&&low(c.r[4])==kSelf);
            put32(kSelf+0xcu,0xabcdef01u);c=R5900Context{};c.pc=kAddr_Common_TestStoredWord_C00032;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);set(c,5u,0u);
            GA2T_CHECK(Common_TestStoredWord_C00032(gptr<void>(kSelf),gptr<void>(0u))==1u);GA2T_CHECK(get32(kSelf+0xcu)==0xabcdef01u);
            GA2T_CHECK(low(c.r[2])==1u&&c.pc==0x123450u);
        }
        void testC00663()
        {
            put32(kSelf+8u+0x9cu,1u);auto &c=entry(kAddr_Common_GetVoiceState_C00663);set(c,4u,kSelf);
            GA2T_CHECK(Common_GetVoiceState_C00663(gptr<void>(kSelf))==1u);GA2T_CHECK(low(c.r[2])==1u&&low(c.r[3])==1u&&low(c.r[5])==1u);
            c=R5900Context{};c.pc=kAddr_Common_GetVoiceState_C00663;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);put32(kSelf+8u+0x9cu,2u);
            GA2T_CHECK(Common_GetVoiceState_C00663(gptr<void>(kSelf))==2u);GA2T_CHECK(low(c.r[2])==2u&&low(c.r[3])==2u&&low(c.r[5])==0u);
            c=R5900Context{};c.pc=kAddr_Common_GetVoiceState_C00663;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);put32(kSelf+8u+0x9cu,3u);
            GA2T_CHECK(Common_GetVoiceState_C00663(gptr<void>(kSelf))==0u);GA2T_CHECK(low(c.r[2])==0u&&low(c.r[3])==2u);
        }
        void testC00660And78()
        {
            put32(kSelf+4u,0u);auto &c=entry(kAddr_Common_ReleaseVoiceBuffer_C00660);set(c,4u,kSelf);
            Common_ReleaseVoiceBuffer_C00660(gptr<void>(kSelf));GA2T_CHECK(low(c.r[2])==0u&&low(c.r[29])==kStack&&c.pc==0x123450u);
            put32(kSelf,0u);put32(kSelf+4u,0u);c=R5900Context{};c.pc=kAddr_Common_ReleaseAnimationBuffer_C00678;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);
            Common_ReleaseAnimationBuffer_C00678(gptr<void>(kSelf));GA2T_CHECK(low(c.r[2])==0u&&low(c.r[29])==kStack&&c.pc==0x123450u);
        }
        void testC00822()
        {
            put32(kObject,0xffffffffu);put32(kObject+4u,0x12345678u);put32(kObject+8u,0x87654321u);
            auto &c=entry(kAddr_Common_ClearVoiceFlags_C00822);set(c,4u,0u);set(c,5u,kObject);
            Common_ClearVoiceFlags_C00822(0u,gptr<void>(kObject));GA2T_CHECK(get32(kObject)==0xffffff17u);GA2T_CHECK(get32(kObject+4u)==0u&&get32(kObject+8u)==5u);
            GA2T_CHECK(low(c.r[2])==5u&&low(c.r[6])==kObject&&c.pc==0x123450u);
            put32(kObject,0xffffffffu);put32(kObject+4u,0xabcdef01u);put32(kObject+8u,0x10203040u);
            c=R5900Context{};c.pc=kAddr_Common_ClearVoiceFlags_C00822;c.branch_pc=0x87654321u;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,1u);set(c,5u,kObject);
            Common_ClearVoiceFlags_C00822(1u,gptr<void>(kObject));GA2T_CHECK(get32(kObject)==0xffffff17u);GA2T_CHECK(get32(kObject+4u)==0xabcdef01u&&get32(kObject+8u)==0x10203040u);
            GA2T_CHECK(c.branch_pc==kAddr_Common_ClearVoiceFlags_C00822+0x30u&&c.pc==0x123450u);
        }
        void testC00879()
        {
            put32(kSelf+0x14u,2u);auto &c=entry(kAddr_CSpaceSoundSourceControlShot1_vfn_5_C00879);set(c,4u,kSelf);
            GA2T_CHECK(CSpaceSoundSourceControlShot1_vfn_5_C00879(gptr<void>(kSelf))==1u);GA2T_CHECK(low(c.r[2])==1u&&c.pc==0x123450u);
            put32(kSelf+0x14u,0u);float positive=1.0f;std::memcpy(mem(kSelf+0x18u),&positive,4u);
            c=R5900Context{};c.pc=kAddr_CSpaceSoundSourceControlShot1_vfn_5_C00879;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);
            GA2T_CHECK(CSpaceSoundSourceControlShot1_vfn_5_C00879(gptr<void>(kSelf))==0u);GA2T_CHECK(low(c.r[2])==0u&&c.pc==0x123450u);
            float negative=-1.0f;std::memcpy(mem(kSelf+0x18u),&negative,4u);put32(kSelf+0x24u,0u);
            c=R5900Context{};c.pc=kAddr_CSpaceSoundSourceControlShot1_vfn_5_C00879;set(c,29u,kStack);set(c,31u,0x123450u);set(c,4u,kSelf);
            GA2T_CHECK(CSpaceSoundSourceControlShot1_vfn_5_C00879(gptr<void>(kSelf))==1u);
            GA2T_CHECK(low(c.r[2])==1u&&c.pc==0x123450u&&c.branch_pc==kAddr_Common_CheckOptionalTypeFive_C00827+0x38u);
        }
    }
    int runWCallJ1()
    {
        installArena();
        auto &ctx = installContext();
        const int before = counters().failures;
        auto previous = ::ga2::g_env;
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().bindMainContextForSyscall(ctx, ::ga2::g_arena);
        ::ga2::g_env.runtime = &runtime;
        testC00032();testC00663();testC00660And78();testC00822();testC00879();
        ::ga2::g_env = previous;
        ctx.pc = 0u;
        return counters().failures - before;
    }
    GA2T_REGISTER(runWCallJ1);
}
GA2_END_DISC_NS
