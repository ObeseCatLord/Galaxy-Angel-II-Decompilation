#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    int runWCallM1()
    {
        const int before=counters().failures;
        auto *oldRam=::ga2::g_env.rdram; auto *oldCtx=::ga2::g_env.ctx; auto *oldArena=::ga2::g_arena;
        auto *oldRuntime=::ga2::g_env.runtime;
        PS2Runtime rt;
        GA2T_CHECK(rt.memory().initialize());
        if (rt.memory().getRDRAM())
        {
            auto *ram=rt.memory().getRDRAM(); R5900Context initial{};
            rt.eeScheduler().reset(ram,initial); rt.eeScheduler().bindMainContextForSyscall(initial,ram);
            auto *ctx=rt.eeScheduler().currentContext();
            GA2T_CHECK(ctx!=nullptr);
            if (ctx)
            {
                ::ga2::g_env.rdram=ram; ::ga2::g_env.ctx=ctx; ::ga2::g_env.runtime=&rt; ::ga2::g_arena=ram;
                constexpr uint32_t base=0x900000u, sp=0x1fc0000u;
                for (unsigned r=1;r<32;++r) ::ga2::abi::setScalarReg(ctx->r[r],0x1234567800000000ull+r);
                ::ga2::abi::setScalarReg(ctx->r[29],sp); ::ga2::abi::setScalarReg(ctx->r[31],0x12345678u);

                // Cached singleton's already-initialized branch does not touch the object or call allocator.
                constexpr uint32_t slots[]{0x2cca74u,0x2e8fc4u,0x2ce594u,0x2f7078u,0x2ea074u};
                constexpr uint32_t lui17[]{0x2d0000u,0x2f0000u,0x2d0000u,0x2f0000u,0x2f0000u};
                ::ga2::store<uint32_t>(slots[GA2_DISC],base+0x100u);
                ctx->pc=kAddr_Game_C01753; Game_C01753();
                GA2T_CHECK(ctx->pc==0x12345678u);
                GA2T_CHECK(ctx->branch_pc==kAddr_Game_C01753+0x3cu);
                GA2T_CHECK(::ga2::load<uint32_t>(slots[GA2_DISC])==base+0x100u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]))==lui17[GA2_DISC]);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]))==sp);

                // CScene vfn_7 exercises both sides; the release side uses C00060's null-payload route.
                ::ga2::abi::setScalarReg(ctx->r[4],base); ::ga2::abi::setScalarReg(ctx->r[5],0u);
                ::ga2::abi::setScalarReg(ctx->r[29],sp); ::ga2::abi::setScalarReg(ctx->r[31],0x12345700u);
                ctx->pc=kAddr_CScene_vfn_7; CScene_vfn_7(gptr<void>(base),0u);
                GA2T_CHECK(::ga2::load<uint32_t>(base+4u)!=0u);
                GA2T_CHECK(ctx->pc==0x12345700u && ctx->branch_pc==kAddr_CScene_vfn_7+0x2cu);
                ::ga2::abi::setScalarReg(ctx->r[4],0u); ::ga2::abi::setScalarReg(ctx->r[5],1u);
                ::ga2::abi::setScalarReg(ctx->r[29],sp); ::ga2::abi::setScalarReg(ctx->r[31],0x12345780u);
                ctx->pc=kAddr_CScene_vfn_7; CScene_vfn_7(gptr<void>(0u),1u);
                GA2T_CHECK(ctx->pc==0x12345780u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]))==sp);

                constexpr uint32_t slots7[]{0x2b68f4u,0x2d2df4u,0x2b83f4u,0x2e0e74u,0x2d3e74u};
                constexpr uint32_t lui7[]{0x2b0000u,0x2d0000u,0x2c0000u,0x2e0000u,0x2d0000u};
                ::ga2::store<uint32_t>(slots7[GA2_DISC],base+0x180u);
                ::ga2::abi::setScalarReg(ctx->r[31],0x12345678u); ctx->pc=kAddr_Common_InitFileCacheRecord; Common_InitFileCacheRecord();
                GA2T_CHECK(ctx->pc==0x12345678u);
                GA2T_CHECK(::ga2::load<uint32_t>(slots7[GA2_DISC])==base+0x180u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]))==lui7[GA2_DISC]);
#if !GA2_DISC_IS(ZETTAI)
                constexpr uint32_t slots14[]{0u,0x2d947cu,0x2bea7cu,0x2e751cu,0x2da524u};
                constexpr uint32_t lui14[]{0u,0x2e0000u,0x2c0000u,0x2e0000u,0x2e0000u};
                ::ga2::store<uint32_t>(slots14[GA2_DISC],base+0x1c0u);
                ::ga2::abi::setScalarReg(ctx->r[31],0x12345678u); ctx->pc=kAddr_Game_C01444; Game_C01444();
                GA2T_CHECK(ctx->pc==0x12345678u);
                GA2T_CHECK(::ga2::load<uint32_t>(slots14[GA2_DISC])==base+0x1c0u);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[2]))==lui14[GA2_DISC]);
#endif
                const auto seedAllocator=[&]() {
                    constexpr uint32_t debug[]{0x2b6408u,0x2d2908u,0x2b7f08u,0x2e0988u,0x2d3988u};
                    const uint32_t h=debug[GA2_DISC]+0x18u;
                    for(uint32_t o=0;o<0x70u;o+=4u) ::ga2::store<uint32_t>(h+o,0u);
                    ::ga2::store<uint32_t>(debug[GA2_DISC],UINT32_MAX);
                    ::ga2::store<uint32_t>(debug[GA2_DISC]+4u,0u);
                    ::ga2::store<uint32_t>(debug[GA2_DISC]+8u,0u);
                    ::ga2::store<uint32_t>(h+0x20u,base+0x200u);
                    ::ga2::store<uint32_t>(h+0x24u,0x1a0u);
                    ::ga2::store<uint32_t>(h+0x28u,base+0x210u);
                    ::ga2::store<uint32_t>(h+0x2cu,1u);
                    ::ga2::store<uint32_t>(h+0x3cu,0x180u);
                    ::ga2::store<uint32_t>(h+0x40u,0x190u);
                    ::ga2::store<uint32_t>(h+0x44u,0x180u);
                    ::ga2::store<uint32_t>(h+0x48u,1u);
                    ::ga2::store<uint32_t>(h+0x5cu,0xffffu);
                    ::ga2::store<uint32_t>(h+0x60u,0xffffu);
                    ::ga2::store<uint32_t>(base+0x200u,0u);
                    ::ga2::store<uint32_t>(base+0x204u,0u);
                    ::ga2::store<uint32_t>(base+0x208u,3u);
                    ::ga2::store<uint32_t>(base+0x20cu,0x180u);
                    ::ga2::store<uint32_t>(base+0x210u,0u);
                    ::ga2::store<uint32_t>(base+0x214u,0u);
                    ::ga2::store<uint32_t>(base+0x218u,0u);
                    ::ga2::store<uint32_t>(base+0x21cu,0x180u);
                    ::ga2::store<uint32_t>(base+0x390u,0x180u);
                    ::ga2::store<uint32_t>(base+0x398u,1u);
                    ::ga2::store<uint32_t>(base+0x39cu,0u);
                };
                ::ga2::store<uint32_t>(slots7[GA2_DISC],0u); seedAllocator();
                ::ga2::abi::setScalarReg(ctx->r[29],sp); ::ga2::abi::setScalarReg(ctx->r[31],0x12345840u);
                ctx->pc=kAddr_Common_InitFileCacheRecord; Common_InitFileCacheRecord();
                const uint32_t half=::ga2::load<uint32_t>(slots7[GA2_DISC]);
                GA2T_CHECK(half!=0u && ::ga2::load<uint32_t>(half)==0u && ::ga2::load<uint32_t>(half+4u)==0u);
                GA2T_CHECK(::ga2::load<uint32_t>(half+8u)==0x80000000u && ::ga2::load<uint32_t>(half+12u)==0x3f000000u);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[2]))==0xffffffff80000000ull);
                GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[1]))==0x3f000000u && ctx->f[0]==0.5f);
                GA2T_CHECK(ctx->pc==0x12345840u && ctx->branch_pc==kAddr_Common_InitFileCacheRecord+0x44u);
#if !GA2_DISC_IS(ZETTAI)
                ::ga2::store<uint32_t>(slots14[GA2_DISC],0u); seedAllocator();
                ::ga2::abi::setScalarReg(ctx->r[29],sp); ::ga2::abi::setScalarReg(ctx->r[31],0x12345880u);
                ctx->pc=kAddr_Game_C01444; Game_C01444();
                const uint32_t node=::ga2::load<uint32_t>(slots14[GA2_DISC]);
                GA2T_CHECK(node!=0u && ::ga2::load<uint32_t>(node)==node && ::ga2::load<uint32_t>(node+4u)==node);
                GA2T_CHECK(ctx->pc==0x12345880u && ctx->branch_pc==kAddr_Game_C01444+0x44u);
#endif
                constexpr uint32_t seqVtable[]{0x2d3ff0u,0x2f05f0u,0x2d5af0u,0x2fe6f0u,0x2f16b0u};
                seedAllocator();
                ::ga2::abi::setScalarReg(ctx->r[4],base+0x500u); ::ga2::abi::setScalarReg(ctx->r[5],0x89abcdefu);
                ::ga2::abi::setScalarReg(ctx->r[29],sp); ::ga2::abi::setScalarReg(ctx->r[31],0x12345900u);
                ctx->pc=kAddr_Common_InitMovieSequence;
                Common_InitMovieSequence(gptr<void>(base+0x500u),0x89abcdefu);
                const uint32_t sequence=::ga2::load<uint32_t>(base+0x500u);
                GA2T_CHECK(::ga2::load<uint32_t>(base+0x504u)==seqVtable[GA2_DISC]);
                GA2T_CHECK(sequence!=0u && ::ga2::load<uint32_t>(sequence)==0x89abcdefu);
                GA2T_CHECK(::ga2::load<uint32_t>(sequence+4u)==0u && ::ga2::load<uint32_t>(sequence+12u)==0u);
                GA2T_CHECK(ctx->pc==0x12345900u && ctx->branch_pc==kAddr_Common_InitMovieSequence+0x48u);

                constexpr uint32_t mgrVtable[]{0x2d3fc0u,0x2f05c0u,0x2d5ac0u,0x2fe6c0u,0x2f1680u};
                seedAllocator();
                ::ga2::abi::setScalarReg(ctx->r[4],base+0x600u); ::ga2::abi::setScalarReg(ctx->r[29],sp);
                ::ga2::abi::setScalarReg(ctx->r[31],0x12345980u); ctx->pc=kAddr_Common_InitMovieManager;
                Common_InitMovieManager(gptr<void>(base+0x600u));
                const uint32_t manager=::ga2::load<uint32_t>(base+0x604u);
                GA2T_CHECK(::ga2::load<uint32_t>(base+0x600u)==mgrVtable[GA2_DISC]);
                GA2T_CHECK(::ga2::load<uint32_t>(base+0x608u)==0x3fffu);
                GA2T_CHECK(manager!=0u);
                for(uint32_t off:{0x30u,0u,4u,0x10u,0x18u,8u}) GA2T_CHECK(::ga2::load<uint32_t>(manager+off)==0u);
                GA2T_CHECK(ctx->pc==0x12345980u && ctx->branch_pc==kAddr_Common_InitMovieManager+0x50u);
            }
        }
        ::ga2::g_env.rdram=oldRam; ::ga2::g_env.ctx=oldCtx; ::ga2::g_env.runtime=oldRuntime; ::ga2::g_arena=oldArena;
        return counters().failures-before;
    }
    GA2T_REGISTER(runWCallM1);
}
GA2_END_DISC_NS
