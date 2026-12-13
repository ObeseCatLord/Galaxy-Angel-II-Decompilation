// Game-layer functions of wave t11 that call other natives or loop over records: the listed-key resets, a flag setter, the
// slot tables, a stream seek, and two record fillers. Names are descriptive (no symbols); offsets, counts and limits that
// differ between the discs are taken from the instruction listing of each disc.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t11.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001cc4e0, mugen-1 0x001e3fe8, mugen-2 0x001cdf80, eigou-1 0x001edf28, eigou-2 0x001e4bc8; cluster C03245
// For the two object pointers in the words at +0 and +4 of the array: Common_SetListedKey(object, -1, 0). The second word is
// read after the first call, as the original does.
void Game_ClearListedKeyOfTwo(gptr<void> arr)
{
    uint32_t at_ = arr.addr;
    int32_t left = 1;
    uint32_t obj = field<uint32_t>(gptr<void>(at_), 0);
    do
    {
        at_ += 4u;
        left -= 1;
        Common_SetListedKey(gptr<void>(obj), -1, 0);
        if (left >= 0)
            obj = field<uint32_t>(gptr<void>(at_), 0);
    } while (left >= 0);
}

// orig zettai 0x001cc530, mugen-1 0x001e4038, mugen-2 0x001cdfd0, eigou-1 0x001edf78, eigou-2 0x001e4c18; cluster C03246
// The same for Common_SetListedMask2ByKey(object, -1, 0).
void Game_ClearListedMask2OfTwo(gptr<void> arr)
{
    uint32_t at_ = arr.addr;
    int32_t left = 1;
    uint32_t obj = field<uint32_t>(gptr<void>(at_), 0);
    do
    {
        at_ += 4u;
        left -= 1;
        Common_SetListedMask2ByKey(gptr<void>(obj), -1, 0);
        if (left >= 0)
            obj = field<uint32_t>(gptr<void>(at_), 0);
    } while (left >= 0);
}

// orig zettai 0x001d1e48, mugen-1 0x001e9f08, mugen-2 0x001d38e8, eigou-1 0x001f3ec0, eigou-2 0x001eaae8; cluster C03313
// When Game_GetBit0OfWord0(self) differs from (set != 0): the word at +0xa0 (+0xac on mugen-1, eigou-1 and eigou-2) is
// cleared and bit 0 of the word at +0 is set (set != 0) or cleared.
void Game_SetBit0ClearWordA0(gptr<void> self, int64_t set)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xA0u;
#else
    constexpr uint32_t kOff = 0xACu;
#endif
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const bool guestEntry = ctx->pc == kAddr_Game_SetBit0ClearWordA0;
    const uint64_t entryA0 = guestEntry
        ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4]))
        : static_cast<uint64_t>(self.addr);
    const uint64_t entryA1 = guestEntry
        ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[5]))
        : static_cast<uint64_t>(set);
    const uint64_t entrySp = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[29]));
    const uint64_t entryS0 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[16]));
    const uint64_t entryS1 = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[17]));
    const uint64_t entryRa = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31]));
    auto sign32 = [](uint32_t value) -> uint64_t
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    };
    // The stock words are ADDIU, so the low 32-bit result is sign-extended to the scalar lane.
    const uint64_t frameSp = sign32(static_cast<uint32_t>(entrySp) - 0x20u);
    const uint32_t callPc = kAddr_Game_SetBit0ClearWordA0 + 0x14u;
    const uint32_t continuationPc = kAddr_Game_SetBit0ClearWordA0 + 0x1cu;

    // The generated prologue and JAL delay slot establish the exact guest state seen at C03314.
    ::ga2::abi::setScalarReg(ctx->r[29], frameSp);
    ::ga2::store<uint64_t>(static_cast<uint32_t>(frameSp) + 8u, entryS1);
    ::ga2::abi::setScalarReg(ctx->r[17], entryA1);
    ::ga2::store<uint64_t>(static_cast<uint32_t>(frameSp), entryS0);
    ::ga2::store<uint64_t>(static_cast<uint32_t>(frameSp) + 16u, entryRa);
    ::ga2::abi::setScalarReg(ctx->r[31], continuationPc);
    ::ga2::abi::setScalarReg(ctx->r[16], entryA0);
    ::ga2::abi::setScalarReg(ctx->r[4], entryA0);
    ::ga2::abi::setScalarReg(ctx->r[5], entryA1);
    ctx->pc = kAddr_Game_GetBit0OfWord0;
    ctx->branch_pc = callPc;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    // The native frame can be parked while another EE fiber runs. Resume against the
    // restored environment's context and guest registers, not a pre-checkpoint pointer.
    R5900Context *resumedCtx = ::ga2::g_env.ctx;
    const uint64_t resumedA0 = static_cast<uint64_t>(_mm_cvtsi128_si64(resumedCtx->r[4]));
    const uint64_t resumedS0 = static_cast<uint64_t>(_mm_cvtsi128_si64(resumedCtx->r[16]));
    const uint64_t resumedS1 = static_cast<uint64_t>(_mm_cvtsi128_si64(resumedCtx->r[17]));
    const uint64_t resumedSp = static_cast<uint64_t>(_mm_cvtsi128_si64(resumedCtx->r[29]));
    const uint32_t resumedFrameAddress = static_cast<uint32_t>(resumedSp);

    // C03314's `lw; jr ra; andi v0,1` leaves a zero-extended bit and its JR PC in branch_pc.
    const uint32_t bit = Game_GetBit0OfWord0(gptr<void>(static_cast<uint32_t>(resumedA0)));
    ::ga2::abi::setScalarReg(resumedCtx->r[2], bit);
    resumedCtx->pc = continuationPc;
    resumedCtx->branch_pc = kAddr_Game_GetBit0OfWord0 + 4u;
    resumedCtx->in_delay_slot = false;

    const uint64_t setNonzero = resumedS1 != 0u ? 1u : 0u; // sltu $v1, $zero, $s1
    ::ga2::abi::setScalarReg(resumedCtx->r[3], setNonzero);
    uint64_t v0 = bit;
    uint64_t v1 = setNonzero;
    if (v0 != v1)
    {
        // The `lw v0,0(s0)` in beqz's delay slot precedes either path's clear-word store.
        const uint32_t word = at<uint32_t>(static_cast<uint32_t>(resumedS0));
        v0 = sign32(word);
        at<uint32_t>(static_cast<uint32_t>(resumedS0) + kOff) = 0u;
        if (resumedS1 == 0u)
        {
            v1 = 0xfffffffffffffffeull; // addiu $v1, $zero, -2
            v0 &= v1;
        }
        else
        {
            v0 |= 1u; // ori in the unconditional branch delay slot
        }
        at<uint32_t>(static_cast<uint32_t>(resumedS0)) = static_cast<uint32_t>(v0);
    }

    ::ga2::abi::setScalarReg(resumedCtx->r[2], v0);
    ::ga2::abi::setScalarReg(resumedCtx->r[3], v1);
    ::ga2::abi::setScalarReg(resumedCtx->r[16], ::ga2::load<uint64_t>(resumedFrameAddress));
    ::ga2::abi::setScalarReg(resumedCtx->r[17], ::ga2::load<uint64_t>(resumedFrameAddress + 8u));
    const uint64_t restoredRa = ::ga2::load<uint64_t>(resumedFrameAddress + 16u);
    ::ga2::abi::setScalarReg(resumedCtx->r[31], restoredRa);
    ::ga2::abi::setScalarReg(resumedCtx->r[29], sign32(static_cast<uint32_t>(resumedSp) + 0x20u)); // ADDIU in jr delay slot
    resumedCtx->pc = static_cast<uint32_t>(restoredRa);
    resumedCtx->branch_pc = kAddr_Game_SetBit0ClearWordA0 + 0x5cu;
    resumedCtx->in_delay_slot = false;
}

// orig zettai 0x001d81c8, mugen-1 0x001f0750, mugen-2 0x001d9c70, eigou-1 0x001fa948, eigou-2 0x001f1330; cluster C03453
// For each of N pointers in the words at +0x50 + 8 * i: when it is 0, the word at B + 8 * i becomes -1 and the one at B + 4 +
// 8 * i becomes 0; else they receive the words at +8 and +0xc of the pointed-to record. N = 3 and B = 0x80 on zettai and
// mugen-2, N = 4 and B = 0x90 on mugen-1 and eigou-2, N = 6 and B = 0xb0 on eigou-1.
void Game_LoadSlotPairs50(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kCount = 3;
    constexpr uint32_t kBase = 0x80u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kCount = 6;
    constexpr uint32_t kBase = 0xB0u;
#else // MUGEN_1, EIGOU_2
    constexpr int32_t kCount = 4;
    constexpr uint32_t kBase = 0x90u;
#endif
    for (int32_t i = 0; i < kCount; ++i)
    {
        const uint32_t rec = field<uint32_t>(self, 0x50u + 8u * static_cast<uint32_t>(i));
        const uint32_t o = kBase + 8u * static_cast<uint32_t>(i);
        if (rec == 0u)
        {
            field<uint32_t>(self, o) = 0xFFFFFFFFu;
            field<uint32_t>(self, o + 4u) = 0u;
        }
        else
        {
            field<uint32_t>(self, o) = field<uint32_t>(gptr<void>(rec), 8);
            field<uint32_t>(self, o + 4u) = field<uint32_t>(gptr<void>(rec), 0xC);
        }
    }
}

// orig zettai 0x001d84d0, mugen-1 0x001f0ae8, mugen-2 0x001d9f78, eigou-1 0x001face0, eigou-2 0x001f16c8; cluster C03462
// The index of the first of the N pointers in the words at +0x50 + 8 * i that is not 0 and whose record has the word at +8
// equal to id, else -1. N = 3 on zettai and mugen-2, 4 on mugen-1 and eigou-2, 6 on eigou-1.
int32_t Game_FindSlotIndexByWord8(gptr<void> self, int32_t id)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kCount = 3;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kCount = 6;
#else // MUGEN_1, EIGOU_2
    constexpr int32_t kCount = 4;
#endif
    for (int32_t i = 0; i < kCount; ++i)
    {
        const uint32_t rec = field<uint32_t>(self, 0x50u + 8u * static_cast<uint32_t>(i));
        if (rec != 0u && field<int32_t>(gptr<void>(rec), 8) == id)
            return i;
    }
    return -1;
}

// orig zettai 0x001dd548, mugen-1 0x001f5bd0, mugen-2 0x001deff0, eigou-1 0x00200020, eigou-2 0x001f67b0; cluster C03566
// 1 when, for any of the four words at +0x5c + 0xa0 * i that is not 0, Common_IsSlotFlagSet(the global word
// kData_SlotMgr_2b68e0, the word) is not 0, else 0.
uint32_t Game_AnySlot5CFlagSet(gptr<void> self)
{
    for (uint32_t i = 0; i < 4u; ++i)
    {
        const uint32_t id = field<uint32_t>(self, 0x5Cu + 0xA0u * i);
        if (id == 0u)
            continue;
        const uint32_t mgr = at<uint32_t>(kData_SlotMgr_2b68e0);
        if (Common_IsSlotFlagSet(gptr<void>(mgr), static_cast<int32_t>(id)) != 0u)
            return 1u;
    }
    return 0u;
}

// orig zettai 0x001e1330, mugen-1 0x001f9910, mugen-2 0x001e2dd8, eigou-1 0x002040a0, eigou-2 0x001fa4f0; cluster C03617
// When the word at +0x84 (+0x88 on mugen-1 and eigou-2, +0xb0 on eigou-1) is not 0: Common_ActivateSlot(the global word
// kData_SlotMgr_2b68e0, the word), then the word is cleared.
void Game_ReleaseSlot84(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0x84u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xB0u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0x88u;
#endif
    const uint32_t id = field<uint32_t>(self, kOff);
    if (id != 0u)
    {
        const uint32_t mgr = at<uint32_t>(kData_SlotMgr_2b68e0);
        Common_ActivateSlot(gptr<void>(mgr), static_cast<int32_t>(id));
        field<uint32_t>(self, kOff) = 0u;
    }
}

// orig zettai 0x001e8628, mugen-1 0x00200d08, mugen-2 0x001ea0d0, eigou-1 0x0020b748, eigou-2 0x00201908; cluster C03746
// Fills out +0xb (byte) and out +0xc (word) from the words at +0x90, +0x94 and +0x98 of self (+4 each on eigou-1): when the
// word at +0x94 is not 2 both are 0; else the byte is 1 when the word at +0x98 is 0x76c and 2 otherwise, and the word is
// the word at +0x90.
void Game_FillFromWords90(gptr<void> self, gptr<void> out)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBase = 0x94u;
#else
    constexpr uint32_t kBase = 0x90u;
#endif
    const int32_t kind = field<int32_t>(self, kBase + 4u);
    if (kind != 2)
    {
        field<uint32_t>(out, 0xC) = 0u;
        field<uint8_t>(out, 0xB) = 0u;
        return;
    }
    if (field<int32_t>(self, kBase + 8u) != 0x76C)
        field<uint8_t>(out, 0xB) = static_cast<uint8_t>(kind);
    else
        field<uint8_t>(out, 0xB) = 1u;
    field<uint32_t>(out, 0xC) = field<uint32_t>(self, kBase);
}

// orig zettai 0x001fc478, mugen-1 0x00215a28, mugen-2 0x001fdf20, eigou-1 0x002223a0, eigou-2 0x00216788; cluster C04020
// With flag 0: subtracts an amount from the word at +0x10 of self. The amount depends on the halfword at +0xa of rec: 1 gives
// the signed halfword at +0x5e of rec (+0x6a on mugen-1 and eigou-2, +0x9e on eigou-1), 2 and 3 give 1, 0 and 4 and up give
// 0. A flag other than 0 does nothing.
void Game_SubtractFromWord10(gptr<void> self, int32_t flag, gptr<void> rec)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0x5Eu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x9Eu;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0x6Au;
#endif
    if (flag != 0)
        return;
    const uint32_t kind = field<uint16_t>(rec, 0xA);
    int32_t amount = 0;
    if (kind == 1u)
        amount = field<int16_t>(rec, kOff);
    else if (kind != 0u && kind < 4u)
        amount = 1;
    field<int32_t>(self, 0x10) = field<int32_t>(self, 0x10) - amount;
}

// the functions that exist on mugen-1, eigou-1 and eigou-2 only
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

// orig mugen-1 0x001c0c18, eigou-1 0x001c7e90, eigou-2 0x001c17b0; cluster C02872
// Reads the float at +0xa90 (+0xb9c on eigou-1) of the game object whose pointer is at kData_GamePtr_2cca6c, then: when
// Common_GetTableFloat(self, 0) is not greater than it, Common_SeekStream(self, Common_GetTableWord(self, 1)). Returns 0.
uint32_t Game_SeekStreamToTableWord1IfFloat0Le(gptr<uint32_t> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xB9Cu;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0xA90u;
#endif
    const float limit = field<float>(gptr<void>(at<uint32_t>(kData_GamePtr_2cca6c)), kOff);
    const float f0 = Common_GetTableFloat(self, 0);
    if (f0 <= limit)
    {
        const uint32_t w = Common_GetTableWord(self, 1);
        Common_SeekStream(self, static_cast<int32_t>(w));
    }
    return 0u;
}

#endif // MUGEN_1 || EIGOU_1 || EIGOU_2
GA2_END_DISC_NS
