// Axl library accessors over its static state blocks and objects (N4, group A): getters, setters and small updates of the
// global blocks (state block at zettai 0x7f8d20, accumulator slots, float block) and of single object members.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00216718, mugen-1 0x0022ff48, mugen-2 0x002181c8, eigou-1 0x0023cc48, eigou-2 0x00230fb8; cluster 4385
// Returns the word at the first global block address (lui 0x2d / lw -0x23a4 on zettai).
uint32_t Axl_GetGlobalWord_2cdc5c()
{
    return at<uint32_t>(kData_Word_2cdc5c);
}

// orig zettai 0x00216a88, mugen-1 0x002302b8, mugen-2 0x00218538, eigou-1 0x0023cfb8, eigou-2 0x00231328; cluster 4394
// Returns the word at the second global block address (lui 0x2d / addiu -0x23e8 on zettai).
uint32_t Axl_GetGlobalWord_2cdc18()
{
    return at<uint32_t>(kData_Word_2cdc18);
}

// orig zettai 0x002218b0, mugen-1 0x0023b308, mugen-2 0x00223360, eigou-1 0x00248008, eigou-2 0x0023c378; cluster 4535
// Returns the word at +0x38.
uint32_t Axl_GetWord_38(gptr<void> self)
{
    return field<uint32_t>(self, 0x38);
}

// orig zettai 0x002218b8, mugen-1 0x0023b310, mugen-2 0x00223368, eigou-1 0x00248010, eigou-2 0x0023c380; cluster 4536
// Returns the word at +0x2c.
uint32_t Axl_GetWord_2C(gptr<void> self)
{
    return field<uint32_t>(self, 0x2c);
}

// orig zettai 0x00223978, mugen-1 0x0023d3d0, mugen-2 0x00225428, eigou-1 0x0024a0d0, eigou-2 0x0023e440; cluster 4570
// Loads the pointer stored at +0 of self and returns the low two bits of the word it points to. The pointer is, in the game,
// the address of an EE timer's mode register (0x10000010: a hardware address), so the load goes through ga2::load.
uint32_t Axl_GetLow2BitsOfIndirectWord(gptr<void> self)
{
    const uint32_t p = field<uint32_t>(self, 0);
    return ::ga2::load<uint32_t>(p) & 0x3u;
}

// orig zettai 0x002244d0, mugen-1 0x0023df28, mugen-2 0x00225f80, eigou-1 0x0024ac28, eigou-2 0x0023ef98; cluster 4582
// Address of the member at +0x98 of the state block, 0 when the signed word at +0x94 is negative.
gptr<void> Axl_GetStateMember98OrNull()
{
    const int32_t v = at<int32_t>(kData_StateBlock_7f8d20 + 0x94u);
    if (v < 0)
        return gptr<void>(0u);
    return gptr<void>(kData_StateBlock_7f8d20 + 0x98u);
}

// orig zettai 0x002247c8, mugen-1 0x0023e220, mugen-2 0x00226278, eigou-1 0x0024af20, eigou-2 0x0023f290; cluster 4593
// The signed index at +0x34 of the state block selects a 16-byte entry (the original addresses the word as
// block + index * 16 + 0x18); returns that word, 0 when the index is negative.
uint32_t Axl_GetSelectedEntryWord18()
{
    const int32_t sel = at<int32_t>(kData_StateBlock_7f8d20 + 0x34u);
    if (sel < 0)
        return 0u;
    return at<uint32_t>(kData_StateBlock_7f8d20 + (static_cast<uint32_t>(sel) << 4) + 0x18u);
}

// orig zettai 0x00224a48, mugen-1 0x0023e4a0, mugen-2 0x002264f8, eigou-1 0x0024b1a0, eigou-2 0x0023f510; cluster 4598
// Two values from the state block. When bit 0 of the state word is set the second value is 0 and the span comes from
// the members +0x6c / +0x60 / +0x64; otherwise the second value is word +0x14 of the entry selected by the signed
// index at +0x30 (of the block itself when the index is negative, with span 0). Each value is stored through its
// out pointer when that pointer is not 0; the function returns the span.
int32_t Axl_GetSelectedSpanAndWord(gptr<int32_t> outSpan, gptr<int32_t> outWord)
{
    const uint32_t b = kData_StateBlock_7f8d20;
    int32_t span;
    int32_t word;
    if (Axl_TestStateBit0() != 0u)
    {
        const int32_t w6c = at<int32_t>(b + 0x6cu);
        word = 0;
        if (w6c != 0)
        {
            span = w6c - at<int32_t>(b + 0x60u);
        }
        else
        {
            const int32_t w60 = at<int32_t>(b + 0x60u);
            span = at<int32_t>(b + 0x64u) - w60;
        }
    }
    else
    {
        const int32_t sel = at<int32_t>(b + 0x30u);
        if (sel < 0)
        {
            word = at<int32_t>(b + 0x14u);
            span = 0;
        }
        else
        {
            const int32_t w6c = at<int32_t>(b + 0x6cu);
            word = at<int32_t>(b + (static_cast<uint32_t>(sel) << 4) + 0x14u);
            if (w6c != 0)
            {
                span = w6c - at<int32_t>(b + 0x60u);
            }
            else
            {
                const int32_t w60 = at<int32_t>(b + 0x60u);
                span = at<int32_t>(b + 0x64u) - w60;
            }
        }
    }
    if (outSpan.addr != 0u)
        *outSpan = span;
    if (outWord.addr != 0u)
        *outWord = word;
    return span;
}

// orig zettai 0x00226db0, mugen-1 0x00240808, mugen-2 0x00228860, eigou-1 0x0024d508, eigou-2 0x00241878; cluster 4641
// Replaces bits 0-8 of the two 64-bit words at +0x20 and +0x70 of the block with the low 9 bits of value.
void Axl_SetLow9BitsOfSlotWords(uint32_t value)
{
    const uint32_t b = kData_SlotWords_7f8df0;
    const uint64_t v = value & 0x1ffu;
    const uint64_t a = at<uint64_t>(b + 0x20u);
    const uint64_t c = at<uint64_t>(b + 0x70u);
    at<uint64_t>(b + 0x20u) = (a & 0xfffffffffffffe00ull) | v;
    at<uint64_t>(b + 0x70u) = (c & 0xfffffffffffffe00ull) | v;
}

// orig zettai 0x00232d18, mugen-1 0x0024c778, mugen-2 0x002347c8, eigou-1 0x00259478, eigou-2 0x0024d7e8; cluster 4787
// Stores nine floats into the block (the first eight arrive in f12-f19, the ninth in the stack slot at sp + 0).
void Axl_SetFloatBlock_2cf690(float f0, float f1, float f2, float f3, float f4, float f5, float f6, float f7, float f8)
{
    const uint32_t b = kData_FloatBlock_2cf690;
    at<float>(b + 0x54u) = f7;
    at<float>(b + 0x24u) = f8;
    at<float>(b + 0x18u) = f0;
    at<float>(b + 0x1cu) = f1;
    at<float>(b + 0x30u) = f2;
    at<float>(b + 0x34u) = f3;
    at<float>(b + 0x40u) = f4;
    at<float>(b + 0x44u) = f5;
    at<float>(b + 0x50u) = f6;
}

// orig zettai 0x0023a268, mugen-1 0x00253ce8, mugen-2 0x0023bd18, eigou-1 0x002609e8, eigou-2 0x00254d58; cluster 4869
// The address of the member at +0x10.
gptr<void> Axl_AddrOf_10(gptr<void> self)
{
    return gptr<void>(self.addr + 0x10u);
}

// orig zettai 0x00242828, mugen-1 0x0025c428, mugen-2 0x002442d8, eigou-1 0x00269128, eigou-2 0x0025d498; cluster 4998
// Two accumulator slots of 12 bytes: advances the slot counter (modulo 2, signed remainder) and clears the new slot.
void Axl_AdvanceAccumSlot()
{
    int32_t c = at<int32_t>(kData_AccumCounter_2cf958) + 1;
    // the original computes c - ((c + (c >>> 31)) >> 1 << 1), the signed remainder by 2
    const int32_t r = c - (((c + static_cast<int32_t>(static_cast<uint32_t>(c) >> 31)) >> 1) << 1);
    at<int32_t>(kData_AccumCounter_2cf958) = r;
    const uint32_t e = kData_AccumTable_2cf940 + ((static_cast<uint32_t>(r) * 3u) << 2);
    at<uint32_t>(e + 8u) = 0u;
    at<uint32_t>(e + 0u) = 0u;
    at<uint32_t>(e + 4u) = 0u;
}

// orig zettai 0x00242878, mugen-1 0x0025c478, mugen-2 0x00244328, eigou-1 0x00269178, eigou-2 0x0025d4e8; cluster 4999
// Adds a to word +4 and b to word +8 of the current accumulator slot.
void Axl_AddToAccumSlot(int32_t a, int32_t b)
{
    const uint32_t idx = at<uint32_t>(kData_AccumCounter_2cf958);
    const uint32_t e = kData_AccumTable_2cf940 + ((idx * 3u) << 2);
    const uint32_t v1 = at<uint32_t>(e + 4u) + static_cast<uint32_t>(a);
    const uint32_t v2 = at<uint32_t>(e + 8u) + static_cast<uint32_t>(b);
    at<uint32_t>(e + 4u) = v1;
    at<uint32_t>(e + 8u) = v2;
}

// orig zettai 0x00242ab0, mugen-1 0x0025c6b0, mugen-2 0x00244560, eigou-1 0x002693b0, eigou-2 0x0025d720; cluster 5002
// For a < 2 and b < 4 (unsigned): index = a * 4 + b; 1 when the word of the first table at that index is not 0 and the
// word of the second table at the same index is greater than 0 (signed), else 0.
uint32_t Axl_TestSlotValuePositive(uint32_t a, uint32_t b)
{
    if (a >= 2u || b >= 4u)
        return 0u;
    const uint32_t off = ((a << 2) + b) << 2;
    if (at<uint32_t>(kData_SlotFlags_7fea00 + off) == 0u)
        return 0u;
    const int32_t v = at<int32_t>(kData_SlotValues_2cf9d0 + off);
    return 0 < v ? 1u : 0u;
}
GA2_END_DISC_NS
