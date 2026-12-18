// t115: a timed float ramp of the game object: advances the clock at +0x158 toward its limit at +0x15c, blends two stored
// values with the common lerp and writes the third blend through the pointer a vtable slot of the sub-object hands out.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "ga2/fpu.h"
#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The record lookup the original calls: Game_GetTableWord178 on mugen-1 and eigou-2, Game_GetTableWord174 elsewhere.
    inline uint32_t tableRecord(gptr<void> game, int32_t idx)
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        return Game_GetTableWord178(game, idx);
#else
        return Game_GetTableWord174(game, idx);
#endif
    }
}

// orig zettai 0x001a4fa0, mugen-1 0x001b2978, mugen-2 0x001a6a40, eigou-1 0x001b8430, eigou-2 0x001b3510; cluster C02633
// Descriptive name. `step` is the clock increment (f12), `flag` a whole register. The clock at +0x158 is clamped to the
// limit at +0x15c when above it; t = clock / limit (DIV.S: a zero limit gives the largest float). The game object kData_Ptr_C02633
// holds picks a record through the word at kRecordIndex (Game_GetTableWord17x); its sub-object's pointer (+0x624 family A, +0x684 B,
// +0x764 C) is used for the vtable slot 0x68 (adjusted this at +0x68, function at +0x6c) whose result is the address the final
// blend is written to. With flag zero: +0x164 = lerp([+0x160], 0, t), +0x168 = lerp(0, 10, t), *ptr = lerp(0, 1, t);
// otherwise +0x164 = lerp(0, [+0x160], t), +0x168 = lerp(10, 0, t), *ptr = lerp(1, 0, t) (Common_C00069(a, b, t)). Afterwards the
// clock is advanced by `step` when it is still below the limit. The original keeps step, t and 0 in f22, f21 and f20.
void Game_StepTimedRamp_C02633(float step, gptr<void> self, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x40u);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSubObject = 0x624u, kRecordIndex = 0x544u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kSubObject = 0x684u, kRecordIndex = 0x554u;
#else
    constexpr uint32_t kSubObject = 0x764u, kRecordIndex = 0x5fcu;
#endif
    auto *ctx = t115::context();
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 31u);
    t115::spillFloat(frame, 0x20u, 20u);
    t115::spillFloat(frame, 0x28u, 21u);
    t115::spillFloat(frame, 0x30u, 22u);
    const float savedF20 = ctx->f[20], savedF21 = ctx->f[21], savedF22 = ctx->f[22];
    ctx->f[22] = step;
    float clock = ::ga2::field<float>(self, 0x158u);
    const float limit = ::ga2::field<float>(self, 0x15cu);
    if (limit < clock)
    {
        ::ga2::field<float>(self, 0x158u) = limit;
        clock = limit;
    }
    const float t = ::ga2::fdivS(clock, limit);
    ctx->f[21] = t;
    const gptr<void> game(::ga2::at<uint32_t>(kData_Ptr_C02633));
    const gptr<void> record(tableRecord(game, static_cast<int32_t>(::ga2::field<uint32_t>(game, kRecordIndex))));
    constexpr float zero = 0.0f, ten = 10.0f, one = 1.0f;
    float third0, third1;
    if (flag != 0u)
    {
        ctx->f[20] = zero;
        ::ga2::field<float>(self, 0x164u) = Common_C00069(zero, ::ga2::field<float>(self, 0x160u), t);
        ::ga2::field<float>(self, 0x168u) = Common_C00069(ten, zero, t);
        third0 = one;
        third1 = zero;
    }
    else
    {
        ctx->f[20] = zero;
        ::ga2::field<float>(self, 0x164u) = Common_C00069(::ga2::field<float>(self, 0x160u), zero, t);
        ::ga2::field<float>(self, 0x168u) = Common_C00069(zero, ten, t);
        third0 = zero;
        third1 = one;
    }
    const t115::Slot slot = t115::slotOf(::ga2::field<uint32_t>(record, kSubObject), 0x68u);
    const uint64_t address = ::ga2::call<uint64_t(gptr<void>)>(slot.function, gptr<void>(slot.self));
    ::ga2::store<float>(static_cast<uint32_t>(address), Common_C00069(third0, third1, t));
    const float after = ::ga2::field<float>(self, 0x158u);
    if (after < ::ga2::field<float>(self, 0x15cu))
        ::ga2::field<float>(self, 0x158u) = after + step;
    ctx->f[20] = savedF20;
    ctx->f[21] = savedF21;
    ctx->f[22] = savedF22;
}
GA2_END_DISC_NS
