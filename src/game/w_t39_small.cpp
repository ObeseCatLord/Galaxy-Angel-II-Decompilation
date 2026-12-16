// t39: two one-instruction field accessors of an unidentified game object (gap/game/scream_to_end_03 and _04 in the
// symbol database; no RTTI, callers or strings name the class, so the names are descriptive).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

// orig mugen-1 0x002a5d58, eigou-1 0x002b3a10, eigou-2 0x002a6dd8; cluster C06350
// Returns the word at +0x164 (LW: sign-extended into v0). Absent from Zettai and Mugen 2.
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
int32_t Game_GetWord164_C06350(gptr<void> self)
{
    const int32_t value = field<int32_t>(self, 0x164);
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_GetWord164_C06350)
    {
        ::ga2::abi::setScalarReg(ctx->r[2], static_cast<int64_t>(value)); // LW v0 in the JR delay slot
        ctx->branch_pc = kAddr_Game_GetWord164_C06350;
        ctx->in_delay_slot = false;
    }
    return value;
}
#endif

// orig eigou-1 0x002b8410; cluster C06438
// Adds the second argument (low 32 bits, ADDU) to the word at +0x754 and leaves the sum in v0. Eigou 1 only.
#if GA2_DISC_IS(EIGOU_1)
int32_t Game_AddToWord754_C06438(gptr<void> self, int32_t delta)
{
    const uint32_t sum = field<uint32_t>(self, 0x754) + static_cast<uint32_t>(delta);
    field<uint32_t>(self, 0x754) = sum; // SW in the JR delay slot
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Game_AddToWord754_C06438)
    {
        ::ga2::abi::setScalarReg(ctx->r[2], static_cast<int64_t>(static_cast<int32_t>(sum)));
        ctx->branch_pc = kAddr_Game_AddToWord754_C06438 + 8u;
        ctx->in_delay_slot = false;
    }
    return static_cast<int32_t>(sum);
}
#endif
GA2_END_DISC_NS
