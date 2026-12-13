// Small leaf functions of the game proper (wave t11): byte and bit flag tests, a bit array, field accessors and addresses,
// a block clear, a record initialiser and a global word. Names are descriptive (no symbols); offsets and limits that differ
// between the discs are taken from the instruction listing of each disc.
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

// the functions that exist on mugen-1, eigou-1 and eigou-2 only
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)

// orig mugen-1 0x00160218, eigou-1 0x001622d0, eigou-2 0x00160c50; cluster C01569
// 1 when the byte at +4 is not 0 and (flag is not 0 or the byte at +3 is not 0), else 0.
uint32_t Game_TestBytes4And3(gptr<void> self, int64_t flag)
{
    if (field<uint8_t>(self, 4) == 0u)
        return 0u;
    if (flag != 0)
        return 1u;
    if (field<uint8_t>(self, 3) == 0u)
        return 0u;
    return 1u;
}

// orig mugen-1 0x00160530, eigou-1 0x00162628, eigou-2 0x00160fa8; cluster C01575
// Sets (set != 0) or clears bit idx of the bit array of words at +0x68 (+0xb0 on eigou-1); an index above 0x8c9f (0xa40f on
// eigou-1), unsigned, does nothing and returns 0, else the result is 1.
uint32_t Game_SetBitInWordArray(gptr<void> self, uint32_t idx, int64_t set)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLimit = 0xA40Fu;
    constexpr uint32_t kBase = 0xB0u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kLimit = 0x8C9Fu;
    constexpr uint32_t kBase = 0x68u;
#endif
    if (kLimit < idx)
        return 0u;
    // the original rounds a negative index toward zero first; an index below the limit is never negative
    const uint32_t wordOff = kBase + ((idx >> 5) << 2);
    const uint32_t bit = 1u << (idx & 31u);
    if (set != 0)
        field<uint32_t>(self, wordOff) = field<uint32_t>(self, wordOff) | bit;
    else
        field<uint32_t>(self, wordOff) = field<uint32_t>(self, wordOff) & ~bit;
    return 1u;
}

// orig mugen-1 0x001605c0, eigou-1 0x001626b8, eigou-2 0x00161038; cluster C01576
// 1 when bit idx of the bit array of words at +0x68 (+0xb0 on eigou-1) is set, else 0; an index above 0x8c9f (0xa40f on
// eigou-1), unsigned, gives 0.
uint32_t Game_TestBitInWordArray(gptr<void> self, uint32_t idx)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kLimit = 0xA40Fu;
    constexpr uint32_t kBase = 0xB0u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kLimit = 0x8C9Fu;
    constexpr uint32_t kBase = 0x68u;
#endif
    if (kLimit < idx)
        return 0u;
    const uint32_t word = field<uint32_t>(self, kBase + ((idx >> 5) << 2));
    return (word & (1u << (idx & 31u))) != 0u ? 1u : 0u;
}

// orig mugen-1 0x0016fec8, eigou-1 0x00173b98, eigou-2 0x001709e8; cluster C01727
// The float at +0xb88 (+0xd74 on eigou-1).
float Game_GetFloatB88(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xD74u;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0xB88u;
#endif
    return field<float>(self, kOff);
}

// orig mugen-1 0x0017c318, eigou-1 0x00180128, eigou-2 0x0017ce38; cluster C01949
// Initialises a record: words at +0x58 and +0x5c are -1, +0x38 is 2.0f, +0x48 and +0x3c/+0x40/+0x44 are 128.0f, the other
// words +0 .. +0x30, +0x4c .. +0x54 and +0xb0 are 0. The stores are made in the original's order.
void Game_InitRecord_C01949(gptr<void> self)
{
    constexpr uint32_t kTwo = 0x40000000u;      // 2.0f
    constexpr uint32_t k128 = 0x43000000u;      // 128.0f
    field<uint32_t>(self, 0x5C) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x38) = kTwo;
    field<uint32_t>(self, 0x48) = k128;
    field<uint32_t>(self, 0x00) = 0u;
    field<uint32_t>(self, 0x04) = 0u;
    field<uint32_t>(self, 0x08) = 0u;
    field<uint32_t>(self, 0x0C) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x1C) = 0u;
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x2C) = 0u;
    field<uint32_t>(self, 0x30) = 0u;
    field<uint32_t>(self, 0xB0) = 0u;
    field<uint32_t>(self, 0x3C) = k128;
    field<uint32_t>(self, 0x40) = k128;
    field<uint32_t>(self, 0x44) = k128;
    field<uint32_t>(self, 0x4C) = 0u;
    field<uint32_t>(self, 0x50) = 0u;
    field<uint32_t>(self, 0x54) = 0u;
    field<uint32_t>(self, 0x58) = 0xFFFFFFFFu;
}

#endif // MUGEN_1 || EIGOU_1 || EIGOU_2

// orig zettai 0x0015a630, mugen-1 0x00160fe8, mugen-2 0x0015c0d0, eigou-1 0x00163030, eigou-2 0x00161a60; cluster C01603
// Zeroes 0x100 bytes at +0 and 0x20 bytes at +0x100 with Libc_memset; returns the second call's result (the original leaves
// it in v0).
gptr<void> Game_ClearBlock100And20(gptr<void> self)
{
    auto *ctx = ::ga2::g_env.ctx;
    // C01603 and C01604 have identical bodies at distinct entry addresses.
    if (!ctx || (ctx->pc != kAddr_Game_ClearBlock100And20 && ctx->pc != kAddr_Game_ClearBlock100And20_C01604))
    {
        Libc_memset(self, 0, 0x100u);
        return Libc_memset(gptr<void>(self.addr + 0x100u), 0, 0x20u);
    }
    const uint32_t entry = ctx->pc;

    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i old = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(old, old)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    const uint32_t stack = static_cast<uint32_t>(low(29u)) - 0x10u;
    put(29u, word(stack));
    ::ga2::store<uint64_t>(stack, low(16u));
    put(16u, low(4u));
    ::ga2::store<uint64_t>(stack + 8u, low(31u));

    const auto clear = [&](uint32_t site, uint32_t bytes) {
        put(5u, 0u);
        put(31u, site + 8u);
        ctx->pc = site + 4u;
        ctx->branch_pc = site;
        ctx->in_delay_slot = true;
        put(6u, bytes);
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Libc_memset;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const auto result = Libc_memset(gptr<void>(static_cast<uint32_t>(low(4u))),
                                        static_cast<int32_t>(low(5u)), static_cast<uint32_t>(low(6u)));
        ctx = ::ga2::g_env.ctx;
        return result;
    };
    clear(entry + 0x14u, 0x100u);
    put(4u, word(static_cast<uint32_t>(low(16u)) + 0x100u));
    const auto result = clear(entry + 0x24u, 0x20u);
    const uint32_t frame = static_cast<uint32_t>(low(29u));
    const uint64_t ret = ::ga2::load<uint64_t>(frame + 8u);
    put(16u, ::ga2::load<uint64_t>(frame));
    put(31u, ret);
    put(29u, word(frame + 0x10u));
    ctx->branch_pc = entry + 0x34u;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
    return result;
}

// orig zettai 0x001d5cc8, mugen-1 0x001edf08, mugen-2 0x001d7770, eigou-1 0x001f7fb8, eigou-2 0x001eeae8; cluster C03392
// The word at +0xa0.
uint32_t Game_GetWordA0(gptr<void> self)
{
    return field<uint32_t>(self, 0xA0);
}

// orig zettai 0x001d5d10, mugen-1 0x001edf50, mugen-2 0x001d77b8, eigou-1 0x001f8000, eigou-2 0x001eeb30; cluster C03395
// The word at +0xa8.
uint32_t Game_GetWordA8(gptr<void> self)
{
    return field<uint32_t>(self, 0xA8);
}

// orig zettai 0x001ddee0, mugen-1 0x001f63b0, mugen-2 0x001df988, eigou-1 0x00200800, eigou-2 0x001f6f90; cluster C03581
// Bit 0 of the word at +0x60 (+0x5c on mugen-1, eigou-1 and eigou-2).
uint32_t Game_GetBit0OfWord60(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0x60u;
#else
    constexpr uint32_t kOff = 0x5Cu;
#endif
    return field<uint32_t>(self, kOff) & 1u;
}

// orig zettai 0x001e1680, mugen-1 0x001f9c60, mugen-2 0x001e3128, eigou-1 0x00204408, eigou-2 0x001fa840; cluster C03634
// The length of the string at +0xd3 (+0xd7 on mugen-1 and eigou-2, +0xff on eigou-1): a tail call of Libc_strlen.
uint32_t Game_StrlenAtD3(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xD3u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xFFu;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0xD7u;
#endif
    return Libc_strlen(gptr<const char>(self.addr + kOff));
}

// orig zettai 0x001e16b8, mugen-1 0x001f9c98, mugen-2 0x001e3160, eigou-1 0x00204440, eigou-2 0x001fa878; cluster C03636
// The address self + 0xd3 (+0xd7 on mugen-1 and eigou-2, +0xff on eigou-1).
gptr<void> Game_AddressOfD3(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOff = 0xD3u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xFFu;
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOff = 0xD7u;
#endif
    return gptr<void>(self.addr + kOff);
}

// orig zettai 0x001e7ff8, mugen-1 0x002006d8, mugen-2 0x001e9aa0, eigou-1 0x0020b080, eigou-2 0x002012d8; cluster C03725
// The word at +8 (a second copy of Game_GetWord8).
uint32_t Game_GetWord8_C03725(gptr<void> self)
{
    return field<uint32_t>(self, 8);
}

// orig zettai 0x001e8118, mugen-1 0x002007f8, mugen-2 0x001e9bc0, eigou-1 0x0020b1e8, eigou-2 0x002013f8; cluster C03732
// 0xc when the float at +0x44 (+0x48 on eigou-1) is below 0.0, else 0.
uint32_t Game_CodeIfFloat44Negative(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0x48u;
#else
    constexpr uint32_t kOff = 0x44u;
#endif
    return field<float>(self, kOff) < 0.0f ? 0xCu : 0u;
}

// the function that exists on zettai and mugen-2 only
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)

// orig zettai 0x001ddf50, mugen-2 0x001df9f8; cluster C07214
// The word at the data address kData_Word_2cda28 (0x2cda28 on zettai, 0x2cf548 on mugen-2).
uint32_t Game_GetGlobalWord_2cda28()
{
    return at<uint32_t>(kData_Word_2cda28);
}

#endif // ZETTAI || MUGEN_2
GA2_END_DISC_NS
