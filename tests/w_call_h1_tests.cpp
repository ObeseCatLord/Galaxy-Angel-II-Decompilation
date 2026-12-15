#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <array>
#include <cstdint>

GA2_BEGIN_DISC_NS
void Common_AxlAddRef_C00568(::ga2::gptr<void>);
void Common_Vu0OuterProduct_C00759(::ga2::gptr<float>, ::ga2::gptr<float>, ::ga2::gptr<float>);
void Common_Vu0MulVector_C00755(::ga2::gptr<float>, ::ga2::gptr<float>);
::ga2::gptr<float> Common_Vu0OuterProductCopy_C00758(::ga2::gptr<float>, ::ga2::gptr<float>, ::ga2::gptr<float>);

namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        constexpr uint32_t kStack = 0x001f0000u, kRet = 0x00100200u;
        uint64_t low(unsigned r) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r])); }
        bool checkpoint(PS2Runtime &, R5900Context *) { return true; }
        void prep(R5900Context &ctx, uint32_t entry)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.r[4] = _mm_cvtsi64_si128(0x00900100u);
            ctx.r[5] = _mm_cvtsi64_si128(0x00b00100u);
            ctx.r[6] = _mm_cvtsi64_si128(0x00c00100u);
            ctx.r[29] = _mm_cvtsi64_si128(kStack);
            ctx.r[31] = _mm_cvtsi64_si128(kRet);
        }
    }

    int runCallH1()
    {
        const int before = counters().failures;
        installArena();
        PS2Runtime runtime;
        auto &ctx = installContext();
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        runtime.eeScheduler().requestStop();
        auto *oldRuntime = ::ga2::g_env.runtime;
        auto oldCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &checkpoint;

        constexpr std::array<uint32_t, 8> refs{{0u, 1u, 0x7fffffffu, 0x80000000u, 0xfffffffeu, 0xffffffffu, 0x12345678u, 0x87654321u}};
        for (unsigned i = 0; i < refs.size(); ++i)
        {
            prep(ctx, kAddr_Common_AxlAddRef_C00568);
            ::ga2::at<uint32_t>(0x00900118u) = refs[i];
            const auto cycles = runtime.eeScheduler().eeCycleCount();
            Common_AxlAddRef_C00568(::ga2::gptr<void>(0x00900100u));
            const uint32_t got = refs[i] + 1u;
            GA2T_CHECK(::ga2::at<uint32_t>(0x00900118u) == got);
            GA2T_CHECK(low(2) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(got))));
            GA2T_CHECK(low(29) == kStack && low(31) == kRet && ctx.pc == kRet);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_AxlAddRef_C00568 + 0x14u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - cycles == 8u);
        }

        for (unsigned i = 0; i < 8; ++i)
        {
            prep(ctx, kAddr_Common_Vu0OuterProduct_C00759);
            const float ax = static_cast<float>(i + 1), ay = static_cast<float>(i + 2);
            ::ga2::at<float>(0x00b00100u) = ax; ::ga2::at<float>(0x00b00104u) = ay;
            ::ga2::at<float>(0x00b00108u) = 0.f; ::ga2::at<float>(0x00b0010cu) = 1.f;
            ::ga2::at<float>(0x00c00100u) = 0.f; ::ga2::at<float>(0x00c00104u) = 0.f;
            ::ga2::at<float>(0x00c00108u) = 1.f; ::ga2::at<float>(0x00c0010cu) = 0.f;
            Common_Vu0OuterProduct_C00759(::ga2::gptr<float>(0x00900100u), ::ga2::gptr<float>(0x00b00100u), ::ga2::gptr<float>(0x00c00100u));
            GA2T_CHECK(::ga2::at<float>(0x00900100u) == ay && ::ga2::at<float>(0x00900104u) == -ax &&
                       ::ga2::at<float>(0x00900108u) == 0.f);
            GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_Vu0OuterProduct_C00759 + 0x14u);

            prep(ctx, kAddr_Common_Vu0MulVector_C00755);
            ::ga2::at<float>(0x00900100u) = ax; ::ga2::at<float>(0x00900104u) = ay;
            ::ga2::at<float>(0x00900108u) = 2.f; ::ga2::at<float>(0x0090010cu) = 4.f;
            ::ga2::at<float>(0x00b00100u) = 3.f; ::ga2::at<float>(0x00b00104u) = 5.f;
            ::ga2::at<float>(0x00b00108u) = 7.f; ::ga2::at<float>(0x00b0010cu) = 9.f;
            Common_Vu0MulVector_C00755(::ga2::gptr<float>(0x00900100u), ::ga2::gptr<float>(0x00b00100u));
            GA2T_CHECK(::ga2::at<float>(0x00900100u) == ax * 3.f && ::ga2::at<float>(0x00900104u) == ay * 5.f &&
                       ::ga2::at<float>(0x00900108u) == 14.f && ::ga2::at<float>(0x0090010cu) == 36.f);
            GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_Vu0MulVector_C00755 + 0x18u);

            prep(ctx, kAddr_Common_Vu0OuterProductCopy_C00758);
            ::ga2::at<float>(0x00b00100u) = 1.f; ::ga2::at<float>(0x00b00104u) = 0.f;
            ::ga2::at<float>(0x00b00108u) = 0.f; ::ga2::at<float>(0x00b0010cu) = 1.f;
            ::ga2::at<float>(0x00c00100u) = 0.f; ::ga2::at<float>(0x00c00104u) = 1.f;
            ::ga2::at<float>(0x00c00108u) = 0.f; ::ga2::at<float>(0x00c0010cu) = 0.f;
            const auto result = Common_Vu0OuterProductCopy_C00758(::ga2::gptr<float>(0x00900100u), ::ga2::gptr<float>(0x00b00100u), ::ga2::gptr<float>(0x00c00100u));
            GA2T_CHECK(result.addr == 0x00900100u && low(2) == 0x00900100u);
            GA2T_CHECK(::ga2::at<float>(0x00900100u) == 0.f && ::ga2::at<float>(0x00900104u) == 0.f &&
                       ::ga2::at<float>(0x00900108u) == 1.f && ::ga2::at<float>(0x0090010cu) == 0.f);
            GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_Vu0OuterProductCopy_C00758 + 0x34u);
            GA2T_CHECK(low(29) == kStack && low(31) == kRet);
        }

        // Re-enter the registered C00758 continuation with the callee's stack
        // result already present, as happens after an interrupted child returns.
        ctx = R5900Context{};
        ctx.pc = kAddr_Common_Vu0OuterProductCopy_C00758 + 0x18u;
        ctx.r[29] = _mm_cvtsi64_si128(kStack - 0x20u);
        ctx.r[31] = _mm_cvtsi64_si128(kAddr_Common_Vu0OuterProductCopy_C00758 + 0x18u);
        ctx.r[16] = _mm_cvtsi64_si128(0x00900100u);
        ::ga2::at<uint64_t>(kStack - 0x20u) = 0x1122334455667788ull;
        ::ga2::at<uint64_t>(kStack - 0x18u) = 0x99aabbccddeeff00ull;
        ::ga2::at<uint64_t>(kStack - 0x10u) = 0x8877665544332211ull;
        ::ga2::at<uint64_t>(kStack - 8u) = kRet;
        Common_Vu0OuterProductCopy_C00758(::ga2::gptr<float>(0u), ::ga2::gptr<float>(0u), ::ga2::gptr<float>(0u));
        GA2T_CHECK(::ga2::at<uint64_t>(0x00900100u) == 0x1122334455667788ull &&
                   ::ga2::at<uint64_t>(0x00900108u) == 0x99aabbccddeeff00ull);
        GA2T_CHECK(low(2) == 0x00900100u && low(3) == 0x1122334455667788ull &&
                   low(4) == 0x99aabbccddeeff00ull && low(16) == 0x8877665544332211ull);
        GA2T_CHECK(ctx.pc == kRet && ctx.branch_pc == kAddr_Common_Vu0OuterProductCopy_C00758 + 0x34u && low(29) == kStack);

        ::ga2::abi::g_checkpointService = oldCheckpoint;
        ::ga2::g_env.runtime = oldRuntime;
        ::ga2::g_env.ctx = nullptr;
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallH1);
}
GA2_END_DISC_NS
