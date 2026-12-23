// Record flag and bit-array functions of the game proper (wave t16): the eigou-1 record flag setters and getter (eight
// three-byte records at +0x9344), the getter of the other discs, a bit array setter, the save-state reset and a two-level
// entry lookup. Index registers are tested whole (slti/sltiu/beqz on a 64-bit register), so the index parameters are 64 bit.
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    // eigou-1 record flag family (slti idx, 8 ; movn): idx itself when below 8 (signed 64-bit), else -1.
    int64_t selectBelow8(int64_t idx)
    {
        return idx < 8 ? idx : -1;
    }

    // The flag byte of eigou-1 record `sel` (sel != -1): self + sel * 3 + 0x9344 (32-bit address arithmetic).
    uint8_t &eigouRecordByte(gptr<void> self, int64_t sel)
    {
        return field<uint8_t>(self, static_cast<uint32_t>(sel) * 3u + 0x9344u);
    }

    void setRecordBit(gptr<void> self, int64_t idx, int64_t on, uint8_t bit)
    {
        const int64_t sel = selectBelow8(idx);
        if (sel == -1)
            return;
        uint8_t &b = eigouRecordByte(self, sel);
        if (on != 0)
            b = static_cast<uint8_t>(b | bit);
        else
            b = static_cast<uint8_t>(b & static_cast<uint8_t>(~bit));
    }
}

// orig eigou-1 0x00162ae8; cluster C01585
// 1 when idx (signed 64-bit) is below 8 and not -1, else 0.
uint32_t Game_IsRecordIndexValid8(int64_t idx)
{
    return selectBelow8(idx) != -1 ? 1u : 0u;
}

// orig eigou-1 0x00162b08; cluster C01586
// Sets (on != 0, the whole register) or clears bit 0 of the flag byte of record idx (eigou-1: self + idx * 3 + 0x9344);
// nothing when idx is not below 8 or is -1. Same layout as Game_SetRecordFlag1 of the other discs.
void Game_SetRecordFlag1_C01586(gptr<void> self, int64_t idx, int64_t on)
{
    setRecordBit(self, idx, on, 0x01);
}

// orig eigou-1 0x00162b70; cluster C01587
// As Game_SetRecordFlag1_C01586 for bit 1.
void Game_SetRecordFlag2_C01587(gptr<void> self, int64_t idx, int64_t on)
{
    setRecordBit(self, idx, on, 0x02);
}

// orig eigou-1 0x00162bd8; cluster C01588
// As Game_SetRecordFlag1_C01586 for bit 2.
void Game_SetRecordFlag4_C01588(gptr<void> self, int64_t idx, int64_t on)
{
    setRecordBit(self, idx, on, 0x04);
}

// orig eigou-1 0x00162c40; cluster C01589
// As Game_SetRecordFlag1_C01586 for bit 3.
void Game_SetRecordFlag8_C01589(gptr<void> self, int64_t idx, int64_t on)
{
    setRecordBit(self, idx, on, 0x08);
}

// orig eigou-1 0x00162d80; cluster C01593
// Bit 0 of the flag byte of record idx (see Game_SetRecordFlag1_C01586); 0 when idx is not below 8 or is -1.
uint32_t Game_GetRecordFlag1_C01593(gptr<void> self, int64_t idx)
{
    const int64_t sel = selectBelow8(idx);
    if (sel == -1)
        return 0u;
    return eigouRecordByte(self, sel) & 1u;
}

// orig zettai 0x0015a340, mugen-1 0x00160cf8, mugen-2 0x0015bde0, eigou-2 0x00161770; cluster C06796
// Bit 0 of the flag byte of the three-byte record idx (record base +0x89e4, +0x8554 on mugen-1 / eigou-2; the index mapping
// of Game_SetRecordFlag1): idx itself below the limit (6, or 8 on mugen-1 / eigou-2), idx - bias for 0x33..0x38, else -1.
// The limit test (the whole register) comes first and skips the 0x33..0x38 test (on the low 32 bits); 0 for -1.
uint32_t Game_GetRecordFlag1(gptr<void> self, int64_t idx)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int64_t kLimit = 8;
    constexpr uint32_t kBias = 0x2B;
    constexpr uint32_t kBase = 0x8554;
#else
    constexpr int64_t kLimit = 6;
    constexpr uint32_t kBias = 0x2D;
    constexpr uint32_t kBase = 0x89E4;
#endif
    const uint32_t lo = static_cast<uint32_t>(idx);
    int64_t sel = -1;
    if (idx < kLimit)
        sel = idx;
    else if (lo - 0x33u < 6u)
        sel = static_cast<int64_t>(static_cast<int32_t>(lo - kBias));
    if (sel == -1)
        return 0u;
    return field<uint8_t>(self, static_cast<uint32_t>(sel) * 3u + kBase) & 1u;
}

// orig mugen-1 0x00160610, eigou-1 0x00162708, eigou-2 0x00161088; cluster C01577
// A bit array of 0xa0 bits (0xb4 on eigou-1) in words from +0x54 (+0x98 eigou-1): sets (on != 0, whole register) or clears
// bit idx (unsigned 64-bit; word idx >> 5, bit idx & 31). Returns 1, or 0 when idx is out of range (nothing changes).
uint32_t Game_SetBitInFlagArray(gptr<void> self, uint64_t idx, int64_t on)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kBits = 0xB4;
    constexpr uint32_t kBase = 0x98;
#else
    constexpr uint64_t kBits = 0xA0;
    constexpr uint32_t kBase = 0x54;
#endif
    if (idx >= kBits)
        return 0u;
    const uint32_t i = static_cast<uint32_t>(idx);
    uint32_t &w = field<uint32_t>(self, (i >> 5) * 4u + kBase);
    const uint32_t mask = 1u << (i & 31u);
    if (on != 0)
        w = w | mask;
    else
        w = w & ~mask;
    return 1u;
}

// orig zettai 0x00159880, mugen-1 0x00160078, mugen-2 0x0015b320, eigou-1 0x00162130, eigou-2 0x00160ab0; cluster C01562
// Resets the save/load state object: word +0 = 1; Game_ClearBlock100And20 on the block at +0x5b20 (+0x5b60 eigou-1); the
// halfwords at +0x5c40 / +0x5c42 (+0x5c80 / +0x5c82) = 1; then for each of the 0x28 records (0x24 on mugen-1 / eigou-2, 0x30
// on eigou-1) of 0x124 bytes from +0x5c44 (+0x5c84): the block is cleared the same way and the halfwords at +0x120 / +0x122
// of the record are set to -1; finally the bytes +4, +5, +6 of each three-byte record from +0x89e0 (+0x8550, +0x9340 on
// eigou-1; 12, 15 and 8 records) are cleared. v0 is not meaningful.
void Game_ResetSaveLoadState(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirstBlock = 0x5B60, kHalves = 0x5C80, kRecords = 0x30, kPairs = 0x5DA0, kFlagBase = 0x9340, kFlagCount = 8;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFirstBlock = 0x5B20, kHalves = 0x5C40, kRecords = 0x24, kPairs = 0x5D60, kFlagBase = 0x8550, kFlagCount = 15;
#else
    constexpr uint32_t kFirstBlock = 0x5B20, kHalves = 0x5C40, kRecords = 0x28, kPairs = 0x5D60, kFlagBase = 0x89E0, kFlagCount = 12;
#endif
    auto *ctx = ::ga2::g_env.ctx;
    constexpr uint32_t entry = kAddr_Game_ResetSaveLoadState;
    if (!ctx || ctx->pc != entry)
    {
        field<uint32_t>(self, 0) = 1u;
        Game_ClearBlock100And20(gptr<void>(self.addr + kFirstBlock));
        field<uint16_t>(self, kHalves) = 1;
        field<uint16_t>(self, kHalves + 2) = 1;
        uint32_t block = self.addr + kHalves + 4;
        uint32_t pair = self.addr + kPairs;
        for (uint32_t i = 0; i < kRecords; ++i)
        {
            const uint32_t cur = block;
            block += 0x124;
            Game_ClearBlock100And20(gptr<void>(cur));
            field<uint16_t>(gptr<void>(pair), 4) = 0xFFFF;
            field<uint16_t>(gptr<void>(pair), 6) = 0xFFFF;
            pair += 0x124;
        }
        uint32_t off = kFlagBase;
        for (uint32_t i = 0; i < kFlagCount; ++i)
        {
            field<uint8_t>(self, off + 4) = 0;
            field<uint8_t>(self, off + 5) = 0;
            field<uint8_t>(self, off + 6) = 0;
            off += 3;
        }
        return;
    }

    const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        const __m128i oldValue = ctx->r[reg];
        ctx->r[reg] = _mm_set_epi64x(_mm_cvtsi128_si64(_mm_unpackhi_epi64(oldValue, oldValue)), value);
    };
    const auto word = [](uint32_t value) { return static_cast<int64_t>(static_cast<int32_t>(value)); };
    const auto addWord = [&](unsigned reg, uint32_t amount) {
        put(reg, word(static_cast<uint32_t>(low(reg)) + amount));
    };

    // Save every callee-saved register exactly as the stock 0x30-byte frame does.
    const uint32_t frame = static_cast<uint32_t>(low(29u)) - 0x30u;
    put(29u, word(frame));
    ::ga2::store<uint64_t>(frame + 0x00u, low(16u));
    put(16u, 1u);
    ::ga2::store<uint64_t>(frame + 0x10u, low(18u));
    put(18u, low(4u));
    ::ga2::store<uint64_t>(frame + 0x08u, low(17u));
    put(17u, word(static_cast<uint32_t>(low(18u)) + kPairs));
    ::ga2::store<uint64_t>(frame + 0x18u, low(19u));
    put(19u, word(kRecords - 1u));
    ::ga2::store<uint64_t>(frame + 0x20u, low(20u));
    put(20u, word(0xFFFFFFFFu));
    ::ga2::store<uint64_t>(frame + 0x28u, low(31u));

    // A caller JAL's delay slot executes before its dispatch checkpoint. The
    // shared C01603/C01604 native then handles its own two nested memset calls.
    const auto clearBlock = [&](uint32_t callOffset, auto delaySlot) {
        put(31u, entry + callOffset + 8u);
        ctx->branch_pc = entry + callOffset;
        ctx->pc = entry + callOffset + 4u;
        ctx->in_delay_slot = true;
        delaySlot();
        ctx->in_delay_slot = false;
        ctx->pc = kAddr_Game_ClearBlock100And20;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        Game_ClearBlock100And20(gptr<void>(static_cast<uint32_t>(low(4u))));
        ctx = ::ga2::g_env.ctx;
    };

    put(4u, word(static_cast<uint32_t>(low(18u)) + kFirstBlock));
    clearBlock(0x34u, [&] {
        ::ga2::store<uint32_t>(static_cast<uint32_t>(low(18u)), static_cast<uint32_t>(low(16u)));
    });
    ::ga2::store<uint16_t>(static_cast<uint32_t>(low(18u)) + kHalves, static_cast<uint16_t>(low(16u)));
    ::ga2::store<uint16_t>(static_cast<uint32_t>(low(18u)) + kHalves + 2u, static_cast<uint16_t>(low(16u)));
    put(16u, word(static_cast<uint32_t>(low(18u)) + kHalves + 4u));

    // s3 starts at records-1. The JAL delay slot decrements it before the
    // child call; the bgez delay slot advances s1 whether or not taken.
    for (;;)
    {
        put(4u, low(16u));
        addWord(16u, 0x124u);
        clearBlock(0x50u, [&] { addWord(19u, 0xFFFFFFFFu); });

        ::ga2::store<uint16_t>(static_cast<uint32_t>(low(17u)) + 4u, static_cast<uint16_t>(low(20u)));
        ::ga2::store<uint16_t>(static_cast<uint32_t>(low(17u)) + 6u, static_cast<uint16_t>(low(20u)));
        const bool repeat = static_cast<int64_t>(low(19u)) >= 0;
        addWord(17u, 0x124u);
        ctx->branch_pc = entry + 0x60u;
        ctx->in_delay_slot = false;
        ctx->pc = entry + 0x64u;
        if (!repeat)
            break;
        ctx->pc = entry + 0x48u;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
    }

    // The final three-byte records loop uses bgez with an executed store in
    // the delay slot; all loop-carried GPRs are read again after each yield.
    put(9u, word(static_cast<uint32_t>(low(18u)) + 6u)); // t1 = s2 + 6
    put(8u, word(static_cast<uint32_t>(low(18u)) + 4u)); // t0 = s2 + 4
    put(7u, word(static_cast<uint32_t>(low(18u)) + 5u)); // a3 = s2 + 5
    put(5u, kFlagBase);
    put(6u, kFlagCount - 1u);
    for (;;)
    {
        put(2u, word(static_cast<uint32_t>(low(8u)) + static_cast<uint32_t>(low(5u))));
        put(3u, word(static_cast<uint32_t>(low(7u)) + static_cast<uint32_t>(low(5u))));
        put(4u, word(static_cast<uint32_t>(low(9u)) + static_cast<uint32_t>(low(5u))));
        addWord(5u, 3u);
        addWord(6u, 0xFFFFFFFFu);
        ::ga2::store<uint8_t>(static_cast<uint32_t>(low(2u)), 0u);
        ::ga2::store<uint8_t>(static_cast<uint32_t>(low(3u)), 0u);
        const bool repeat = static_cast<int64_t>(low(6u)) >= 0;
        ::ga2::store<uint8_t>(static_cast<uint32_t>(low(4u)), 0u);
        ctx->branch_pc = entry + 0x9Cu;
        ctx->in_delay_slot = false;
        ctx->pc = entry + 0xA0u;
        if (!repeat)
            break;
        ctx->pc = entry + 0x80u;
        ::ga2::abi::spin(32u);
        ctx = ::ga2::g_env.ctx;
    }

    // Restore through the live stack pointer and return through the saved ra.
    const uint32_t liveFrame = static_cast<uint32_t>(low(29u));
    put(16u, ::ga2::load<uint64_t>(liveFrame + 0x00u));
    put(17u, ::ga2::load<uint64_t>(liveFrame + 0x08u));
    put(18u, ::ga2::load<uint64_t>(liveFrame + 0x10u));
    put(19u, ::ga2::load<uint64_t>(liveFrame + 0x18u));
    put(20u, ::ga2::load<uint64_t>(liveFrame + 0x20u));
    const uint64_t ret = ::ga2::load<uint64_t>(liveFrame + 0x28u);
    put(31u, ret);
    put(29u, word(liveFrame + 0x30u));
    ctx->branch_pc = entry + 0xBCu;
    ctx->in_delay_slot = false;
    ctx->pc = static_cast<uint32_t>(ret);
}

// orig eigou-1 0x00176cc0; cluster C01804
// Two-level lookup in a table of 0x18-byte entries (begin at +8, end at +0xc; the count is (end - begin) / 8 times the
// inverse of 3, the listing's multiply by 0xaaaaaaab) each holding a table of 0x24-byte items (begin at entry +0xc, end at
// +0x10; count (end - begin) / 4 times 0x38e38e39). With idx (signed 64-bit) and sub (the same register tested signed, then
// compared unsigned 64-bit with the sign-extended count) both in range: *out = the entry's word 0 and the address of
// the item sub is returned; otherwise 0.
gptr<void> Game_GetItemOfEntry(gptr<void> self, int64_t idx, int64_t sub, gptr<uint32_t> out)
{
    const uint32_t begin = field<uint32_t>(self, 8);
    const uint32_t end = field<uint32_t>(self, 0xC);
    const int32_t n = static_cast<int32_t>(end - begin) >> 3;
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(n) * 0xAAAAAAABu);
    if (idx < 0)
        return gptr<void>(0u);
    if (!(idx < static_cast<int64_t>(count)))
        return gptr<void>(0u);
    const uint32_t entry = begin + static_cast<uint32_t>(idx) * 24u;
    if (sub < 0)
        return gptr<void>(0u);
    const uint32_t ibegin = field<uint32_t>(gptr<void>(entry), 0xC);
    const uint32_t iend = field<uint32_t>(gptr<void>(entry), 0x10);
    const int32_t m = static_cast<int32_t>(iend - ibegin) >> 2;
    const int32_t icount = static_cast<int32_t>(static_cast<uint32_t>(m) * 0x38E38E39u);
    if (!(static_cast<uint64_t>(sub) < static_cast<uint64_t>(static_cast<int64_t>(icount))))
        return gptr<void>(0u);
    *out = field<uint32_t>(gptr<void>(entry), 0);
    return gptr<void>(ibegin + static_cast<uint32_t>(sub) * 36u);
}
GA2_END_DISC_NS
