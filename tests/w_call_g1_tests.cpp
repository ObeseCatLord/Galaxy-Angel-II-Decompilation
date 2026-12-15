#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"

#include <array>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2test::mem;
    using ::ga2test::installArena;
    using ::ga2test::installContext;
    using ::ga2test::counters;
    using ::ga2::gptr;

    namespace
    {
        using CopyFn = uint64_t (*)(gptr<void>, gptr<const void>, uint32_t);
        struct CopyCase { CopyFn fn; uint32_t entry; };
        constexpr CopyCase kCopies[] = {
            {Common_KCopy_C05963, kAddr_Common_KCopy_C05963},
            {Common_KCopy_C05972, kAddr_Common_KCopy_C05972},
            {Common_KCopy_C05986, kAddr_Common_KCopy_C05986},
            {Common_KCopy_C06045, kAddr_Common_KCopy_C06045},
        };
        constexpr uint32_t kDst = 0x00100000u, kSrc = 0x00110000u;
        uint32_t get32(uint32_t p) { uint32_t v; std::memcpy(&v, mem(p), 4); return v; }
        void put32(uint32_t p, uint32_t v) { std::memcpy(mem(p), &v, 4); }
        uint64_t low(unsigned r, const R5900Context &c) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r])); }
        void set(unsigned r, uint64_t v, R5900Context &c) { ::ga2::abi::setScalarReg(c.r[r], v); }
        uint64_t sx(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        void testCopyLeaves()
        {
            installArena();
            ::ga2::g_env.runtime = nullptr;
            for (const auto &test : kCopies)
            {
                put32(kSrc, 0x89abcdefu); put32(kSrc+4u, 0x12345678u);
                put32(kDst, 0); put32(kDst+4u, 0);
                auto &ctx = installContext(); ctx.pc=test.entry; ctx.branch_pc=0xdeadbeefu; ctx.in_delay_slot=true;
                set(4,kDst,ctx); set(5,kSrc,ctx); set(6,7u,ctx); set(7,~uint64_t{0},ctx); set(31,0x1fffc0u,ctx);
                GA2T_CHECK(test.fn(gptr<void>(kDst),gptr<const void>(kSrc),7u)==0u);
                GA2T_CHECK(get32(kDst)==0x89abcdefu); GA2T_CHECK(get32(kDst+4u)==0u);
                GA2T_CHECK(low(4,ctx)==sx(kDst+4u)); GA2T_CHECK(low(5,ctx)==sx(kSrc+4u));
                GA2T_CHECK(low(6,ctx)==1u); GA2T_CHECK(low(7,ctx)==1u); GA2T_CHECK(low(2,ctx)==0u);
                GA2T_CHECK(ctx.branch_pc==test.entry+0x30u && ctx.pc==0x1fffc0u && !ctx.in_delay_slot);

                put32(kDst,0xfeedfaceu); ctx.pc=test.entry; ctx.branch_pc=0xdeadbeefu;
                set(4,kDst,ctx); set(5,kSrc,ctx); set(6,3u,ctx); set(7,0x777u,ctx); set(31,0x1fffc0u,ctx);
                test.fn(gptr<void>(kDst),gptr<const void>(kSrc),3u);
                GA2T_CHECK(get32(kDst)==0xfeedfaceu); GA2T_CHECK(low(4,ctx)==sx(kDst));
                GA2T_CHECK(low(5,ctx)==sx(kSrc)); GA2T_CHECK(low(6,ctx)==0u); GA2T_CHECK(low(7,ctx)==0u);
                GA2T_CHECK(ctx.branch_pc==test.entry+0x30u && ctx.pc==0x1fffc0u);
            }
        }

        void testCopyCheckpoint()
        {
            installArena();
            auto &ctx=installContext();
            PS2Runtime runtime;
            runtime.eeScheduler().reset(::ga2::g_arena,ctx);
            ::ga2::g_env.runtime=&runtime;
            const auto &test=kCopies[0];
            put32(kSrc,0x11112222u); put32(kSrc+4u,0x33334444u); put32(kDst,0); put32(kDst+4u,0);
            ctx.pc=test.entry; set(4,kDst,ctx); set(5,kSrc,ctx); set(6,8u,ctx); set(31,0x1fffc0u,ctx);
            test.fn(gptr<void>(kDst),gptr<const void>(kSrc),8u);
            GA2T_CHECK(get32(kDst)==0x11112222u && get32(kDst+4u)==0x33334444u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount()==32u);
            GA2T_CHECK(low(4,ctx)==sx(kDst+8u) && low(5,ctx)==sx(kSrc+8u));
            ::ga2::g_env.runtime=nullptr;
        }

        void testPluginSelectors()
        {
            struct FnCase { int32_t (*fn)(int32_t,gptr<uint32_t>); uint32_t entry; };
            constexpr FnCase functions[] = {
                {Axl_MapPluginSelector_C04936,kAddr_Axl_MapPluginSelector_C04936},
                {Axl_MapPluginSelector_C04956,kAddr_Axl_MapPluginSelector_C04956},
                {Axl_MapPluginSelector_C04980,kAddr_Axl_MapPluginSelector_C04980},
            };
            constexpr int32_t selectors[]={1,2,3,0x12,0x13,0x22,0x23,0x24};
            constexpr int32_t results[]={0,1,3,2,4,2,5,-1};
            constexpr uint32_t targets[]={0x30u,0x38u,0x48u,0x40u,0x50u,0x40u,0x58u,0x60u};
            installArena(); ::ga2::g_env.runtime=nullptr;
            for(const auto &f:functions) for(unsigned i=0;i<8;i++)
            {
                put32(kDst,0u);
                auto &ctx=installContext(); ctx.pc=f.entry; ctx.branch_pc=0xdeadbeefu; ctx.in_delay_slot=true;
                set(4,static_cast<uint32_t>(selectors[i]),ctx); set(5,kDst,ctx); set(31,0x1fffc0u,ctx);
                GA2T_CHECK(f.fn(selectors[i],gptr<uint32_t>(kDst))==results[i]);
                GA2T_CHECK(get32(kDst)==0x6db0u);
                GA2T_CHECK(low(4,ctx)==sx(static_cast<uint32_t>(selectors[i])-1u));
                GA2T_CHECK(low(3,ctx)==(i==7?0u:sx(f.entry+targets[i])));
                GA2T_CHECK(low(2,ctx)==sx(static_cast<uint32_t>(results[i])));
                GA2T_CHECK(ctx.branch_pc==f.entry+targets[i] && ctx.pc==0x1fffc0u && !ctx.in_delay_slot);
            }
        }
    }

    int runWCallG1Tests()
    {
        const int before=counters().failures;
        testCopyLeaves();
        testCopyCheckpoint();
        testPluginSelectors();
        return counters().failures-before;
    }
    GA2T_REGISTER(runWCallG1Tests);
}
GA2_END_DISC_NS
