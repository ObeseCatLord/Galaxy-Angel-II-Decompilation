#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::field;
        using ::ga2::gptr;

        constexpr uint32_t kSelf = 0x00024000u;
        constexpr uint32_t kChild = 0x00025000u;
        constexpr uint32_t kStackLow = 0x00301000u;
        constexpr uint32_t kReturnPc = 0x00123450u;
        constexpr uint64_t kStackUpper = 0xfeedfacecafebeefull;
        constexpr uint64_t kV0Upper = 0x76543210abcdef01ull;

        struct Checkpoint
        {
            uint32_t pc;
            uint32_t branchPc;
            uint64_t sp;
            uint64_t ra;
            uint64_t a0;
            uint32_t f12;
            uint64_t savedRa;
            uint32_t inDelaySlot;
        };

        std::vector<Checkpoint> *g_checkpoints = nullptr;

        uint64_t reg(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint64_t upperLane(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[index], 8)));
        }

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(::ga2test::mem(address), &value, sizeof(value));
        }

        void setFloatBits(float &target, uint32_t bits)
        {
            std::memcpy(&target, &bits, sizeof(bits));
        }

        uint32_t floatBits(float value)
        {
            uint32_t bits = 0u;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        void seedContext(R5900Context &ctx, uint32_t entry, uint64_t self, uint64_t sp, uint64_t ra,
                         uint32_t f12Bits)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.in_delay_slot = false;
            ctx.r[2] = _mm_set_epi64x(static_cast<int64_t>(kV0Upper), 0x1122334455667788ll);
            ctx.r[3] = _mm_cvtsi64_si128(0x8877665544332211ll);
            ctx.r[4] = _mm_cvtsi64_si128(static_cast<int64_t>(self));
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(kStackUpper), static_cast<int64_t>(sp));
            ctx.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(ra));
            setFloatBits(ctx.f[12], f12Bits);
        }

        bool recordCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            const uint32_t sp = static_cast<uint32_t>(reg(*ctx, 29u));
            g_checkpoints->push_back({ctx->pc,
                                      ctx->branch_pc,
                                      reg(*ctx, 29u),
                                      reg(*ctx, 31u),
                                      reg(*ctx, 4u),
                                      floatBits(ctx->f[12]),
                                      ::ga2::load<uint64_t>(sp),
                                      ctx->in_delay_slot});
            return true;
        }

        constexpr uint32_t childOffset()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return 0x6fcu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            return 0xba0u;
#else
            return 0xd8cu;
#endif
        }
    }

    int runRayParentC01740Tests()
    {
        const int before = ::ga2test::counters().failures;
        ::ga2test::installArena();
        R5900Context &ctx = ::ga2test::installContext();

        // C01833 writes the exact f12 bits and its v0 result through the JR delay slot.
        constexpr uint32_t directFloatBits = 0x3f123456u;
        const float directFloat = [] { float value; setFloatBits(value, directFloatBits); return value; }();
        seedContext(ctx, kAddr_Game_C01833, kChild, kStackLow, kReturnPc, directFloatBits);
        const uint64_t originalV0Upper = upperLane(ctx, 2u);
        GA2T_CHECK(Game_C01833(gptr<void>(kChild), directFloat) == 1u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x184u) == directFloatBits);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x164u) == 1u);
        GA2T_CHECK(reg(ctx, 2u) == 1u && upperLane(ctx, 2u) == originalV0Upper);
        GA2T_CHECK(reg(ctx, 4u) == kChild && floatBits(ctx.f[12]) == directFloatBits);
        GA2T_CHECK(ctx.pc == kReturnPc && ctx.branch_pc == kAddr_Game_C01833 + 0x08u && !ctx.in_delay_slot);

        // C01740's one JAL checkpoint observes the stack save, live delay-slot a0, and incoming f12.
        PS2Runtime runtime;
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

        constexpr uint32_t callerSp = 0x00301000u;
        constexpr uint32_t parentFloatBits = 0xc0123456u;
        float parentFloat;
        setFloatBits(parentFloat, parentFloatBits);
        put32(kSelf + childOffset(), kChild);
        put32(kChild + 0x164u, 0xdeadbeefu);
        put32(kChild + 0x184u, 0xfeedfaceu);
        seedContext(ctx, kAddr_Game_C01740, kSelf, (uint64_t{0x12345678u} << 32u) | callerSp,
                    kReturnPc, parentFloatBits);
        const uint64_t originalV0 = reg(ctx, 2u);
        const uint64_t originalV0High = upperLane(ctx, 2u);
        const uint64_t cycleBefore = runtime.eeScheduler().eeCycleCount();
        {
            const ::ga2::abi::CallScope scope(::ga2::g_arena, &ctx, &runtime);
            GA2T_CHECK(Game_C01740(gptr<void>(kSelf), parentFloat) == 1u);
        }
        const uint64_t cycleAfter = runtime.eeScheduler().eeCycleCount();

        bool checkpointOk = checkpoints.size() == 1u && cycleAfter - cycleBefore == 8u;
        if (checkpointOk)
        {
            const Checkpoint &cp = checkpoints.front();
            checkpointOk = cp.pc == kAddr_Game_C01833 &&
                           cp.branchPc == kAddr_Game_C01740 + 0x08u &&
                           cp.sp == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(callerSp - 0x10u))) &&
                           cp.ra == kAddr_Game_C01740 + 0x10u &&
                           cp.a0 == kChild && cp.f12 == parentFloatBits && cp.savedRa == kReturnPc &&
                           cp.inDelaySlot == 0u;
        }
        GA2T_CHECK(checkpointOk);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x164u) == 1u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x184u) == parentFloatBits);
        GA2T_CHECK(reg(ctx, 4u) == kChild && floatBits(ctx.f[12]) == parentFloatBits);
        GA2T_CHECK(reg(ctx, 2u) == 1u && upperLane(ctx, 2u) == originalV0High && originalV0 != 1u);
        GA2T_CHECK(reg(ctx, 29u) == 0x00301000u && upperLane(ctx, 29u) == kStackUpper);
        GA2T_CHECK(reg(ctx, 31u) == kReturnPc &&
                   ctx.pc == kReturnPc && ctx.branch_pc == kAddr_Game_C01740 + 0x14u && !ctx.in_delay_slot);
        ::ga2::g_env.ctx = nullptr;
        ::ga2::g_env.runtime = nullptr;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runRayParentC01740Tests);
}
GA2_END_DISC_NS
