// Wave t155, game: the target direction of the map object's table (mugen-1, eigou-1, eigou-2).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

GA2_BEGIN_DISC_NS
namespace
{
#if !GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTrapBranch = 0x6Cu; // beql s1, zero; break 0, 7 in the slot

    // The remainder of the first draw: the code tests the divisor (`beql s1, zero` with `break 0, 7` in the slot) and goes on
    // after the trap with the R5900 result of a division by zero (HI = the dividend).
    int32_t remainderChecked(int32_t dividend, int32_t divisor, uint32_t trapBranch)
    {
        if (divisor == 0)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                ctx->lo = dividend < 0 ? 1u : UINT64_MAX;
                ctx->hi = static_cast<uint64_t>(static_cast<int64_t>(dividend));
                const uint32_t savedPc = ctx->pc; // put back: the scheduler looks the pc up at a later checkpoint
                ctx->branch_pc = trapBranch;
                ctx->pc = trapBranch + 4u;
                ctx->in_delay_slot = true;
                ::ga2::g_env.runtime->handleBreak(::ga2::g_env.rdram, ctx);
                ctx->in_delay_slot = false;
                ctx->pc = savedPc;
            }
            return dividend;
        }
        return divisor == -1 ? 0 : dividend % divisor;
    }
#endif
}

using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig mugen-1 0x0016e8f8, eigou-1 0x00171718, eigou-2 0x0016f418; cluster C01672
// descriptive name. With the object b = word self + 0x340 (+0x360 on eigou-1): when its state +0x16c is 10 (0x14), a random
// start entry r % (n - 1) of the pointer table (n = C02351 of the word b + 0x684 (+0x764); eigou-1 uses 1 when n - 1 < 2) is
// tried, then the following ones (modulo the divisor, that many at most), with C02352 into a stack buffer; the first that
// returns not -1 gives out = buffer - the vector at b + 0x190 (all four lanes, vsub). Otherwise (another state, a zero
// divisor or nothing found) C01673(a0, out, self, b, bias). a0 is only passed on. Frame 0x70: buffer +0, bias +0x10,
// s0 +0x20 .. s7 +0x58, fp +0x60, ra +0x68.
void Game_DirectionToRandomEntry_C01672(uint32_t unusedA0, gptr<void> out, gptr<void> self, int32_t bias)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLink = 0x360u, kState = 0x14u, kTableHolder = 0x764u;
#else
    constexpr uint32_t kLink = 0x340u, kState = 0xAu, kTableHolder = 0x684u;
#endif
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x48, w114::kS5);
    w114::save(frame, 0x58, 23u);
    w114::save(frame, 0x60, 30u);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x50, 22u);
    w114::save(frame, 0x68, w114::kRa);
    uint32_t object = field<uint32_t>(self, kLink);
    ::ga2::store<int32_t>(frame.addr() + 0x10u, bias);
    if (field<uint32_t>(gptr<void>(object), 0x16Cu) == kState)
    {
        const uint32_t object0 = object;
        const gptr<void> holder(field<uint32_t>(gptr<void>(object), kTableHolder));
#if GA2_DISC_IS(EIGOU_1)
        int32_t divisor = 1;
        if (!(static_cast<int32_t>(static_cast<uint32_t>(Game_CountWordsBetweenOffsets_C02351(holder)) - 1u) < 2))
            divisor = static_cast<int32_t>(static_cast<uint32_t>(Game_CountWordsBetweenOffsets_C02351(holder)) - 1u);
        const int32_t draw = static_cast<int32_t>(Common_RandomNext31());
        // the divisor is 1 or at least 2: the trap of `beql s1, zero` is not reachable
        int32_t index = divisor == -1 ? 0 : draw % divisor;
#else
        const int32_t divisor = static_cast<int32_t>(static_cast<uint32_t>(Game_CountWordsBetweenOffsets_C02351(holder)) - 1u);
        const int32_t draw = static_cast<int32_t>(Common_RandomNext31());
        int32_t index = remainderChecked(draw, divisor, kAddr_Game_DirectionToRandomEntry_C01672 + kTrapBranch);
#endif
        for (int32_t tried = 0; tried != divisor; )
        {
            const int32_t current = index;
            index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
            if (Game_TransformByEntryMatrix_C02352(holder, gptr<void>(frame.addr()), current) != -1)
            {
                const vu::Vec vf4 = vu::lqc2(frame.addr());
                const vu::Vec vf5 = vu::lqc2(object0 + 0x190u);
                const vu::Vec difference = vu::sub<vu::XYZW>(vf4, vf4, vf5);
                vu::sqc2(out.addr, difference);
                vu::set(4, difference);
                vu::set(5, vf5);
                return;
            }
            // the divisor is not 0 here (the loop would not have been entered)
            index = divisor == -1 ? 0 : index % divisor;
            tried = static_cast<int32_t>(static_cast<uint32_t>(tried) + 1u);
        }
        object = field<uint32_t>(self, kLink);
    }
    Game_RandomDirection_C01673(unusedA0, out, self, gptr<void>(object), ::ga2::load<int32_t>(frame.addr() + 0x10u));
}

GA2_END_DISC_NS
#endif
