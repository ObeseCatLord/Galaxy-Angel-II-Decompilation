// Wave t52, game: small routines of the game proper (a text line counter wrapper, a slot page starter, a state code test, a pair of
// Cg bit setters, a selector dispatcher, a width test against a text table, and the slot walkers of the selection link and the two
// eigou-1 stream seekers). Names are descriptive (no symbols); every number that differs between the discs is taken from that
// disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t52.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <limits>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The divide of the stream seekers' percentage: the code tests the divisor (`beql a0, zero` with `break 0, 7` in the slot)
    // and goes on after the trap with the R5900 result of a division by zero (LO = 1 for a negative dividend, else -1).
    int32_t divideChecked(int32_t dividend, int32_t divisor, uint32_t trapBranch)
    {
        if (divisor == 0)
        {
            if (R5900Context *ctx = ::ga2::g_env.ctx; ctx && ::ga2::g_env.runtime)
            {
                // UNVERIFIED: the zero divisor has not been exercised by the tests (they run without a runtime).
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
            return dividend < 0 ? 1 : -1;
        }
        if (divisor == -1 && dividend == std::numeric_limits<int32_t>::min())
            return dividend;
        return dividend / divisor;
    }
}

// orig zettai 0x001e1698, mugen-1 0x001f9c78, mugen-2 0x001e3140, eigou-1 0x00204420, eigou-2 0x001fa858; cluster C03635
// descriptive name: tail call of Game_CountTextLines_C03585 for the text that lies at self + 0xd3 (0xd7 on mugen-1 and eigou-2, 0xff
// on eigou-1) with a width limit of 0; returns its line count.
int32_t Game_CountOwnTextLines_C03635(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kText = 0xD7u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kText = 0xFFu;
#else
    constexpr uint32_t kText = 0xD3u;
#endif
    return Game_CountTextLines_C03585(gptr<const char>(self.addr + kText), 0);
}

// orig zettai 0x00203840, mugen-1 0x0021cf70, mugen-2 0x002052e8, eigou-1 0x00229c28, eigou-2 0x0021dfe0; cluster C04159
// descriptive name: stores the selection (word +0xb8 = value, +0xb4 = the low word of count, flag +0xbc = 1 when the 64 bit count
// is not below 10 else 0), clears +0xc8 and +0xc4, updates the slot references (C04153) and shows the selected Cg (C04152). The
// result of the last call is left in v0 and is not returned.
void Game_SetSlotPage_C04159(gptr<void> self, int32_t value, int64_t count)
{
    field<uint32_t>(self, 0xBC) = count < 10 ? 0u : 1u;
    field<int32_t>(self, 0xB8) = value;
    field<uint32_t>(self, 0xB4) = static_cast<uint32_t>(count);
    field<uint32_t>(self, 0xC8) = 0u;
    field<uint32_t>(self, 0xC4) = 0u;
    Game_UpdateSlotReferences_C04153(self);
    Game_ShowSelectedCg4152(self);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0016f790, mugen-2 0x00171230; cluster C06840
// descriptive name: the state word +0x168 is classified (0 -> 0, 1..5 -> 1, 10..49 -> 10, 50 -> 50, 51..56 -> 0x33, 60..69 -> 0x3c,
// 70..79 -> 0x46, else -1; the original runs the classification twice, the second time only to compare with 0x33). Returns 1 when
// the class is 1 or 0x33, else 0.
int32_t Game_IsStateInPrimaryRanges_C06840(gptr<void> self)
{
    const int64_t state = field<int32_t>(self, 0x168); // LW, used as a 64 bit register
    const auto classify = [&]() -> int32_t {
        if (state == 0)
            return 0;
        if (static_cast<uint64_t>(state - 1) < 5u)
            return 1;
        if (static_cast<uint64_t>(state - 10) < 0x28u)
            return 10;
        if (state == 0x32)
            return 0x32;
        if (static_cast<uint64_t>(state - 0x33) < 6u)
            return 0x33;
        if (static_cast<uint64_t>(state - 0x3C) < 10u)
            return 0x3C;
        return static_cast<uint64_t>(state - 0x46) < 10u ? 0x46 : -1;
    };
    if (classify() == 1)
        return 1;
    return classify() == 0x33 ? 1 : 0;
}

// orig zettai 0x0013d4e8, mugen-2 0x0013e098; cluster C06728
// descriptive name: for the two index pairs (a, b) of the table kData_Tbl_C06728 (copied to the frame first) the objects at
// self + 0x28 + 4 * index get Cg_SetBit30 (manager: word +0x20): when the word +0x3c equals the pair number i the object b gets
// the flag 1 and a gets 0, otherwise a gets 1 and b gets 0. Calls and v0 as the last callee leaves it (not returned).
void Game_SetPairBits_C06728(gptr<void> self)
{
    const uint32_t table[4] = {at<uint32_t>(kData_Tbl_C06728), at<uint32_t>(kData_Tbl_C06728 + 4u), at<uint32_t>(kData_Tbl_C06728 + 8u),
                               at<uint32_t>(kData_Tbl_C06728 + 12u)};
    const auto object = [&](uint32_t index) { return field<uint32_t>(self, 0x28u + (index << 2)); };
    for (int32_t i = 0; i < 2; ++i)
    {
        const uint32_t first = table[2 * i];
        const uint32_t second = table[2 * i + 1];
        if (field<int32_t>(self, 0x3C) == i)
        {
            Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(object(second)), 1);
            Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(object(first)), 0);
        }
        else
        {
            Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(object(first)), 1);
            Cg_SetBit30(gptr<void>(field<uint32_t>(self, 0x20)), gptr<void>(object(second)), 0);
        }
    }
}

// orig zettai 0x001bbc20, mugen-2 0x001bd6c0; cluster C07136
// descriptive name: the selector idx = Common_GetIndexedByte2(self, 0) of the game object (global kData_GamePtr_C01656) acts as:
// idx < 0x22: Game_SetWordIndexed71C(game, idx, 1); 0x22..0x25: Game_SetPostEffectMapAttribute_C01749(game, table[idx], 1) with the
// word table at 0x2e3cc8 (0x2e5968 on mugen-2); 0x26: ShortC3_C01745(game, 6, 1) and (game, 7, 1); 0x27: (game, 4, 1) and (game, 5, 1).
// Then Common_SetDeviceFlagWord(0, 1). Returns 0.
int32_t Game_ApplySelector_C07136(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTable = 0x2E5968u;
#else
    constexpr uint32_t kTable = 0x2E3CC8u;
#endif
    const auto game = []() { return gptr<void>(at<uint32_t>(kData_GamePtr_C01656)); };
    const int32_t idx = Common_GetIndexedByte2(self, 0u);
    if (idx < 0x22)
    {
        Game_SetWordIndexed71C(game(), idx, 1u);
    }
    else if (idx < 0x26)
    {
        const int32_t selector = at<int32_t>(kTable + (static_cast<uint32_t>(idx) << 2));
        Game_SetPostEffectMapAttribute_C01749(game(), selector, 1);
    }
    else if (idx == 0x26)
    {
        ShortC3_C01745(game(), 6, 1);
        ShortC3_C01745(game(), 7, 1);
    }
    else if (idx == 0x27)
    {
        ShortC3_C01745(game(), 4, 1);
        ShortC3_C01745(game(), 5, 1);
    }
    Common_SetDeviceFlagWord(0, 1u);
    return 0;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
// orig mugen-1 0x00145d20, eigou-1 0x00146b38, eigou-2 0x00146848; cluster C01136
// descriptive name: the word table behind the global kData_TblPtr_C01136 gives an object chosen by the words +0xc, +0x10, +0,
// +0x18 of self (+0xc and +0x10 both zero: word 1 when +0 is zero else 3; otherwise +0 non-zero: 2, else word 8 when +0x18 is zero
// and 0 when not); its width w = Axl_GetU16_56(object) as a float (unsigned conversion through srl/andi/or and a doubling when
// the 32 bit value is negative). Returns 1 when a < word(+0x6c) + w and not b <= word(+0x6c), else 0.
int32_t Game_IsSpanInRange_C01136(gptr<void> self, float a, float b)
{
    const auto entry = [](uint32_t k) { return field<uint32_t>(gptr<void>(at<uint32_t>(kData_TblPtr_C01136)), k * 4u); };
    uint32_t object;
    if (field<int32_t>(self, 0xC) == 0 && field<int32_t>(self, 0x10) == 0)
    {
        object = field<int32_t>(self, 0) == 0 ? entry(1) : entry(3);
    }
    else if (field<int32_t>(self, 0) == 0)
    {
        object = field<int32_t>(self, 0x18) == 0 ? entry(8) : entry(0);
    }
    else
    {
        object = entry(2);
    }
    const uint32_t r = Axl_GetU16_56(gptr<void>(object));
    float width;
    if (static_cast<int32_t>(r) < 0)
    {
        const uint32_t half = (r >> 1) | (r & 1u);
        width = static_cast<float>(static_cast<int32_t>(half));
        width = width + width;
    }
    else
    {
        width = static_cast<float>(static_cast<int32_t>(r));
    }
    const float base = field<float>(self, 0x6C);
    const float end = base + width;
    if (end <= a)
        return 0;
    if (b <= base)
        return 0;
    return 1;
}

// orig mugen-1 0x0016d0d0, eigou-1 0x0016fed8, eigou-2 0x0016dbf0; cluster C01656
// descriptive name: for each slot i = 1..7 (1..13 on eigou-1) of the table at game + 0x178 (game: kData_GamePtr_C01656) that is
// set, has a non-zero word +0x3bc (+0x3ec on eigou-1), a positive word +0x204 (+0x208), zero words +0x174 and +0x378 (+0x398):
// flag 3: Game_SetSelectionLink(slot, flag, target) unless slot == target (a 64 bit compare); flag 2 needs a positive word +0x210
// (+0x21c); any other flag does not. eigou-1 calls Game_SetSelectionLink_C02147(slot, flag, target, 1, 0). The first argument
// register is not read. v0 is the last callee result and is not returned.
void Game_LinkSlotsToTarget_C01656(gptr<void> unusedA0, int32_t flag, int64_t target)
{
    (void)unusedA0;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kAlive = 0x3EC, kHealth = 0x208, kBusy = 0x398, kLinked = 0x21C;
    constexpr int32_t kLast = 0xD;
#else
    constexpr uint32_t kAlive = 0x3BC, kHealth = 0x204, kBusy = 0x378, kLinked = 0x210;
    constexpr int32_t kLast = 7;
#endif
    int32_t i = 0;
    do
    {
        ++i;
        const int32_t slotWord = field<int32_t>(gptr<void>(at<uint32_t>(kData_GamePtr_C01656)), 0x178u + (static_cast<uint32_t>(i) << 2));
        if (slotWord != 0 && field<int32_t>(gptr<void>(static_cast<uint32_t>(slotWord)), kAlive) != 0 &&
            field<int32_t>(gptr<void>(static_cast<uint32_t>(slotWord)), kHealth) > 0 &&
            field<int32_t>(gptr<void>(static_cast<uint32_t>(slotWord)), 0x174) == 0 &&
            field<int32_t>(gptr<void>(static_cast<uint32_t>(slotWord)), kBusy) == 0)
        {
            const gptr<void> slot(static_cast<uint32_t>(slotWord));
            bool call;
            if (flag == 3)
            {
                call = static_cast<int64_t>(slotWord) != target;
            }
            else
            {
                call = true;
                if (flag == 2)
                    call = field<int32_t>(slot, kLinked) > 0;
            }
            if (call)
            {
#if GA2_DISC_IS(EIGOU_1)
                Game_SetSelectionLink_C02147(slot, flag, target, 1, 0);
#else
                Game_SetSelectionLink_C07299(slot, flag, target);
#endif
            }
        }
    } while (i < kLast);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001c6898; cluster C02817
// The first two index bytes Common_GetIndexedByte2B(self, 0 / 1) = (slot, limit). A negative slot byte takes the word +0x5fc of the
// game object (global kData_GamePtr_C01656) and gives no slot when that is not positive. The slot (Game_GetTableWord174) needs a
// non-zero word +0x3ec and a positive word +0x208: with q = 100 * word(+0x228) / word(+0x224) (signed 32 bit; a zero divisor takes
// the original's break) and q >= limit the stream self is moved to its first table word (Common_SeekStream(self,
// Common_GetTableWord(self, 0))). Returns 0.
int32_t Game_SeekStreamIfSlotPercentReached_C02817(gptr<void> self)
{
    constexpr uint32_t kTrapBranch = 0x98; // BEQL at 0x1c6930 (entry 0x1c6898)
    const int32_t b0 = Common_GetIndexedByte2B(self, 0u);
    const int32_t limit = Common_GetIndexedByte2B(self, 1u);
    uint32_t slot = 0;
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_C01656));
        int32_t idx = b0;
        bool call = true;
        if (b0 < 0)
        {
            idx = field<int32_t>(game, 0x5FC);
            call = idx > 0;
        }
        if (call)
            slot = Game_GetTableWord174(game, idx);
    }
    if (slot == 0u)
        return 0;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x3EC) == 0)
        return 0;
    if (field<int32_t>(s, 0x208) <= 0)
        return 0;
    const int32_t numerator = field<int32_t>(s, 0x228);
    const int32_t divisor = field<int32_t>(s, 0x224);
    const int32_t dividend = static_cast<int32_t>(100u * static_cast<uint32_t>(numerator));
    const int32_t quotient = divideChecked(dividend, divisor, kAddr_Game_SeekStreamIfSlotPercentReached_C02817 + kTrapBranch);
    if (quotient < limit)
        return 0;
    const uint32_t word = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
    Common_SeekStream(gptr<uint32_t>(self.addr), static_cast<int32_t>(word));
    return 0;
}

// orig eigou-1 0x001c6b38; cluster C02820
// As C02817 with the game object word +0x5f4 for a negative slot byte, and the percentage q = 100 * word(+0x208) / word(+0x200)
// (a zero divisor takes the original's break) cut to a signed byte: the stream is moved when not (limit < (i8)q).
int32_t Game_SeekStreamIfSlotPercentBelow_C02820(gptr<void> self)
{
    constexpr uint32_t kTrapBranch = 0x94; // BEQL at 0x1c6bcc (entry 0x1c6b38)
    const int32_t b0 = Common_GetIndexedByte2B(self, 0u);
    const int32_t limit = Common_GetIndexedByte2B(self, 1u);
    uint32_t slot = 0;
    {
        const gptr<void> game(at<uint32_t>(kData_GamePtr_C01656));
        int32_t idx = b0;
        bool call = true;
        if (b0 < 0)
        {
            idx = field<int32_t>(game, 0x5F4);
            call = idx > 0;
        }
        if (call)
            slot = Game_GetTableWord174(game, idx);
    }
    if (slot == 0u)
        return 0;
    const gptr<void> s(slot);
    if (field<int32_t>(s, 0x3EC) == 0)
        return 0;
    const int32_t numerator = field<int32_t>(s, 0x208);
    if (numerator <= 0)
        return 0;
    const int32_t divisor = field<int32_t>(s, 0x200);
    const int32_t dividend = static_cast<int32_t>(100u * static_cast<uint32_t>(numerator));
    const int32_t quotient = divideChecked(dividend, divisor, kAddr_Game_SeekStreamIfSlotPercentBelow_C02820 + kTrapBranch);
    if (limit < static_cast<int32_t>(static_cast<int8_t>(quotient)))
        return 0;
    const uint32_t word = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
    Common_SeekStream(gptr<uint32_t>(self.addr), static_cast<int32_t>(word));
    return 0;
}
#endif
GA2_END_DISC_NS
