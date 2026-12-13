#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kObject = 0x00910000u;
        constexpr uint32_t kReturnPc = 0x00100200u;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kClearOffset = 0xA0u;
#else
        constexpr uint32_t kClearOffset = 0xACu;
#endif

        struct Checkpoint
        {
            uint32_t pc;
            uint32_t branchPc;
            uint32_t sp;
            uint64_t scalarSp;
            uint64_t spUpper;
            uint64_t ra;
            uint64_t a0;
            uint64_t a1;
            uint64_t s0;
            uint64_t s1;
            uint64_t v0;
            uint64_t v1;
            uint64_t savedS0;
            uint64_t savedS1;
            uint64_t savedRa;
            uint32_t inDelaySlot;
        };

        std::vector<Checkpoint> *g_checkpoints = nullptr;

        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        bool recordCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            const uint32_t sp = static_cast<uint32_t>(reg(*ctx, 29));
            g_checkpoints->push_back({ctx->pc,
                                      ctx->branch_pc,
                                      sp,
                                      reg(*ctx, 29),
                                      static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx->r[29], 8))),
                                      reg(*ctx, 31),
                                      reg(*ctx, 4),
                                      reg(*ctx, 5),
                                      reg(*ctx, 16),
                                      reg(*ctx, 17),
                                      reg(*ctx, 2),
                                      reg(*ctx, 3),
                                      ::ga2::load<uint64_t>(sp),
                                      ::ga2::load<uint64_t>(sp + 8u),
                                      ::ga2::load<uint64_t>(sp + 16u),
                                      ctx->in_delay_slot});
            return true;
        }

        void seedContext(R5900Context &ctx, uint64_t set)
        {
            ctx = R5900Context{};
            ctx.pc = kAddr_Game_SetBit0ClearWordA0;
            ctx.branch_pc = 0x12345678u;
            ctx.r[2] = _mm_cvtsi64_si128(static_cast<int64_t>(0xaaaabbbbccccddddull));
            ctx.r[3] = _mm_cvtsi64_si128(static_cast<int64_t>(0x1111222233334444ull));
            ctx.r[4] = _mm_cvtsi64_si128(static_cast<int64_t>(0x1234567800000000ull | kObject));
            ctx.r[5] = _mm_cvtsi64_si128(static_cast<int64_t>(set));
            ctx.r[9] = _mm_cvtsi64_si128(static_cast<int64_t>(0x5555666677778888ull));
            ctx.r[16] = _mm_cvtsi64_si128(static_cast<int64_t>(0x1011121314151617ull));
            ctx.r[17] = _mm_cvtsi64_si128(static_cast<int64_t>(0x2021222324252627ull));
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(0xfeedfacecafebeefull),
                                       static_cast<int64_t>(0xdeadbeef00f00000ull));
            ctx.r[31] = _mm_cvtsi64_si128(kReturnPc);
        }

        bool checkCall(PS2Runtime &runtime, R5900Context &ctx, std::vector<Checkpoint> &checkpoints,
                       uint64_t set, uint32_t word, uint32_t expectedWord, bool changed, uint64_t expectedV0,
                       uint64_t expectedV1)
        {
            std::memset(ga2test::mem(kObject), 0, 0x200u);
            ::ga2::store<uint32_t>(kObject, word);
            ::ga2::store<uint32_t>(kObject + kClearOffset, 0xdeadbeefu);
            seedContext(ctx, set);
            const uint64_t s0 = reg(ctx, 16), s1 = reg(ctx, 17), ra = reg(ctx, 31);
            const uint64_t v0 = reg(ctx, 2), v1 = reg(ctx, 3);
            const size_t checkpointIndex = checkpoints.size();
            const uint64_t cycleBefore = runtime.eeScheduler().eeCycleCount();
            // Inspect the guest body's ADDIU result before the ABI wrapper restores the entry SP.
            const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
            Game_SetBit0ClearWordA0(::ga2::gptr<void>(kObject), static_cast<int64_t>(set));
            const uint64_t cycleAfter = runtime.eeScheduler().eeCycleCount();

            bool ok = checkpoints.size() == checkpointIndex + 1u;
            ok = ok && cycleAfter - cycleBefore == 8u;
            if (ok)
            {
                const Checkpoint &cp = checkpoints.back();
                const uint32_t frameSp = 0x00efffe0u;
                ok = cp.pc == kAddr_Game_GetBit0OfWord0 &&
                     cp.branchPc == kAddr_Game_SetBit0ClearWordA0 + 0x14u &&
                     cp.sp == frameSp && cp.scalarSp == frameSp && cp.spUpper == 0xfeedfacecafebeefull &&
                     cp.ra == kAddr_Game_SetBit0ClearWordA0 + 0x1cu &&
                     cp.a0 == reg(ctx, 4) && cp.a1 == set &&
                     cp.s0 == cp.a0 && cp.s1 == set && cp.v0 == v0 && cp.v1 == v1 &&
                     cp.savedS0 == s0 && cp.savedS1 == s1 && cp.savedRa == ra && cp.inDelaySlot == 0u;
            }
            ok = ok && ::ga2::load<uint32_t>(kObject) == expectedWord;
            ok = ok && ::ga2::load<uint32_t>(kObject + kClearOffset) == (changed ? 0u : 0xdeadbeefu);
            ok = ok && ctx.pc == kReturnPc &&
                 ctx.branch_pc == kAddr_Game_SetBit0ClearWordA0 + 0x5cu && !ctx.in_delay_slot;
            ok = ok && reg(ctx, 2) == expectedV0 && reg(ctx, 3) == expectedV1 &&
                 reg(ctx, 16) == s0 && reg(ctx, 17) == s1 && reg(ctx, 29) == 0x00f00000u &&
                 static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[29], 8))) == 0xfeedfacecafebeefull &&
                 reg(ctx, 31) == ra;
            return ok;
        }

        int runC03313Timing()
        {
            const int beforeFailures = ::ga2test::counters().failures;
            ::ga2test::installArena();
            PS2Runtime runtime;
            R5900Context &ctx = ::ga2test::installContext();
            std::vector<Checkpoint> checkpoints;
            g_checkpoints = &checkpoints;
            const auto previousService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &recordCheckpoint;
            struct RestoreService
            {
                ::ga2::abi::CheckpointService previous;
                ~RestoreService()
                {
                    ::ga2::abi::g_checkpointService = previous;
                    g_checkpoints = nullptr;
                }
            } restore{previousService};
            runtime.postEeEvent(EeEvent{EeEventType::ExternalWake, 0u, 0u});

            const bool setChanged = checkCall(runtime, ctx, checkpoints, 0x100000000ull,
                                              0x80000000u, 0x80000001u, true,
                                              0xffffffff80000001ull, 1u);
            const bool setSame = checkCall(runtime, ctx, checkpoints, 1u,
                                           0x00000003u, 0x00000003u, false, 1u, 1u);
            const bool clearChanged = checkCall(runtime, ctx, checkpoints, 0u,
                                                0x80000001u, 0x80000000u, true,
                                                0xffffffff80000000ull, 0xfffffffffffffffeull);
            const bool clearSame = checkCall(runtime, ctx, checkpoints, 0u,
                                             0u, 0u, false, 0u, 0u);
            GA2T_CHECK(setChanged);
            GA2T_CHECK(setSame);
            GA2T_CHECK(clearChanged);
            GA2T_CHECK(clearSame);
            return ::ga2test::counters().failures - beforeFailures;
        }
        GA2T_REGISTER(runC03313Timing);
    }
}
GA2_END_DISC_NS
