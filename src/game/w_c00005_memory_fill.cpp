// Byte/word fill with a cache-swept 64-byte bulk path.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    uint64_t addiuWord(uint64_t value, int32_t immediate)
    {
        const uint32_t result = static_cast<uint32_t>(value) + static_cast<uint32_t>(immediate);
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(result)));
    }

    uint64_t signExtendWord(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void writeScalarGpr(unsigned reg, int64_t value)
    {
        const auto entry = ::ga2::gpr128(reg);
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(entry, 8)));
    }

    uint64_t readScalarGpr(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg)));
    }
}

// orig zettai 0x00100478, mugen-1 0x001004d8, mugen-2 0x00100500, eigou-1 0x001004d8, eigou-2 0x001004d8; cluster C00005
// Fills bytes from the low word of value, then invalidates the aligned cache range before the 64-byte stores.
// The original saves/restores s0-s3 and ra; its stack-vector staging is dead stack. Preserve its path-dependent
// caller-saved v0/v1/a0-a3 values as well as its guest-memory effects.
void Game_FillMemoryWithCacheSweep(uint64_t destination, uint64_t value, uint64_t length)
{
    constexpr uint32_t dispatchCycles = 8u;
    constexpr uint32_t entry = kAddr_Game_FillMemoryWithCacheSweep;
    auto &context = ::ga2::cop0::context();
    const uint32_t callerPc = context.pc;
    const uint64_t callerRa = readScalarGpr(31);
    const uint32_t frame = static_cast<uint32_t>(addiuWord(readScalarGpr(29), -0x40));
    const __m128i savedS0 = ::ga2::gpr128(16);
    writeScalarGpr(29, static_cast<int32_t>(frame));
    ::ga2::store<uint64_t>(frame + 0x20u, readScalarGpr(17));
    ::ga2::store<uint64_t>(frame + 0x30u, readScalarGpr(19));
    ::ga2::store128(frame + 0x10u, savedS0);
    ::ga2::store<uint64_t>(frame + 0x28u, readScalarGpr(18));
    writeScalarGpr(17, static_cast<int64_t>(length));
    writeScalarGpr(19, static_cast<int64_t>(value));
    ::ga2::store<uint64_t>(frame + 0x38u, callerRa);

    uint64_t remaining = length;
    uint64_t v0 = readScalarGpr(2);
    uint64_t v1 = readScalarGpr(3);
    uint64_t a0 = destination;
    uint64_t a1 = value;
    uint64_t a2 = readScalarGpr(6);
    uint64_t a3 = readScalarGpr(7);
    uint64_t s1 = length;
    uint64_t s2 = readScalarGpr(18);
    uint64_t s3 = value;
    __m128i s0 = savedS0;
    uint32_t alias = 0;
    bool aliasActive = false;

    auto spinAt = [&](uint32_t relativePc)
    {
        writeScalarGpr(2, static_cast<int64_t>(v0));
        writeScalarGpr(3, static_cast<int64_t>(v1));
        writeScalarGpr(4, static_cast<int64_t>(a0));
        writeScalarGpr(5, static_cast<int64_t>(a1));
        writeScalarGpr(6, static_cast<int64_t>(a2));
        writeScalarGpr(7, static_cast<int64_t>(a3));
        ::ga2::setGpr128(16, s0);
        writeScalarGpr(17, static_cast<int64_t>(s1));
        writeScalarGpr(18, static_cast<int64_t>(s2));
        writeScalarGpr(19, static_cast<int64_t>(s3));
        context.pc = entry + relativePc;
        const uint32_t branchDelta = relativePc == 0x118u ? 0x14u : relativePc == 0xe0u ? 0x18u : 0x1cu;
        context.branch_pc = entry + relativePc + branchDelta;
        ::ga2::abi::spin(); // The generated back edge calls eeCheckpointDue() with its 32-cycle default.
        v0 = readScalarGpr(2);
        v1 = readScalarGpr(3);
        a0 = readScalarGpr(4);
        a1 = readScalarGpr(5);
        a2 = readScalarGpr(6);
        a3 = readScalarGpr(7);
        s0 = ::ga2::gpr128(16);
        s1 = readScalarGpr(17);
        s2 = readScalarGpr(18);
        s3 = readScalarGpr(19);
        remaining = s1;
        if (aliasActive)
            alias = static_cast<uint32_t>(s2);
    };

    if (remaining != 0)
    {
        v0 = static_cast<uint32_t>(a0 & 3u);
        a2 = remaining < 4 ? 1u : 0u; // branch delay slot at +0x2c
        while (v0 != 0)
        {
            v0 = static_cast<uint32_t>(v0) << 3;
            remaining = addiuWord(remaining, -1);
            at<uint8_t>(static_cast<uint32_t>(a0)) = static_cast<uint8_t>(static_cast<uint32_t>(s3) >> v0);
            a0 = addiuWord(a0, 1);
            v1 = static_cast<uint32_t>(a0 & 3u); // branch delay slot at +0x48
            if (remaining == 0)
                break;
            v0 = v1; // branch delay slot at +0x50
            if (v1 == 0)
                break;
            s1 = remaining;
            spinAt(0x30u); // bnez +0x4c and its delay slot
        }
    }
    a2 = remaining < 4 ? 1u : 0u; // +0x54, also reached directly when entry length is zero

    a3 = a0; // +0x5c delay slot, even when the branch is taken
    bool enteredBulk = false;
    if (a2 == 0)
    {
        v0 = static_cast<uint32_t>(a0 & 0x3fu);
        while (v0 != 0)
        {
            remaining = addiuWord(remaining, -4);
            at<uint32_t>(static_cast<uint32_t>(a3)) = static_cast<uint32_t>(s3);
            a2 = remaining < 4 ? 1u : 0u;
            a3 = addiuWord(a3, 4);
            v0 = static_cast<uint32_t>(a3 & 0x3fu); // +0x80 delay slot
            if (a2 != 0 || v0 == 0)
                break;
            s1 = remaining;
            spinAt(0x70u); // bnel +0x8c and its delay slot
        }

    }

    // The zero/short paths at +0x1c/+0x5c and the aligned-word branch at +0x64 all
    // converge on the same sltiu; its following branch delay writes a1=-64 when short.
    v0 = remaining < 0x40 ? 1u : 0u;
    if (v0 != 0)
        a1 = addiuWord(0, -0x40);
    else
        enteredBulk = true;

    if (enteredBulk)
    {
        const uint64_t cacheRangeLength = remaining & ~uint64_t{0x3f};
        const uint32_t endWord = static_cast<uint32_t>(a3) + static_cast<uint32_t>(cacheRangeLength);
        a0 = a3;
        a1 = addiuWord(endWord, -1);
        constexpr uint32_t mask = 0x0fffffffu;
        const uint32_t word = static_cast<uint32_t>(s3);
        const uint64_t fillPair = (static_cast<uint64_t>(word) << 32) | word;
        s1 = remaining;
        v1 = static_cast<uint32_t>(a3) & mask;
        v0 = 0x20000000u;
        a2 = fillPair;
        s2 = v1 | v0;
        writeScalarGpr(2, static_cast<int64_t>(v0));
        writeScalarGpr(3, static_cast<int64_t>(v1));
        writeScalarGpr(4, static_cast<int64_t>(a3));
        writeScalarGpr(5, static_cast<int64_t>(a1));
        writeScalarGpr(6, static_cast<int64_t>(a2));
        writeScalarGpr(7, static_cast<int64_t>(a3));
        writeScalarGpr(31, static_cast<int64_t>(entry + 0xe0u));
        writeScalarGpr(17, static_cast<int64_t>(remaining));
        writeScalarGpr(18, static_cast<int64_t>(s2));
        writeScalarGpr(19, static_cast<int64_t>(s3));
        const uint32_t callFrame = static_cast<uint32_t>(readScalarGpr(29));
        ::ga2::store<uint64_t>(callFrame + 8u, fillPair);
        ::ga2::store<uint64_t>(callFrame, fillPair);
        s0 = ::ga2::load128(callFrame);
        ::ga2::setGpr128(16, s0);
        context.branch_pc = entry + 0xd8u;
        context.pc = kAddr_Sce_InvalidateDataCacheRange;
        ::ga2::abi::spin(dispatchCycles);
        (void)Sce_InvalidateDataCacheRange(readScalarGpr(4), readScalarGpr(5));
        context.pc = entry + 0xe0u;
        context.branch_pc = entry + 0xd8u;
        s0 = ::ga2::gpr128(16);
        v1 = readScalarGpr(3);
        a0 = readScalarGpr(4);
        a1 = readScalarGpr(5);
        a2 = readScalarGpr(6);
        a3 = readScalarGpr(7);
        remaining = readScalarGpr(17);
        s2 = readScalarGpr(18);
        s3 = readScalarGpr(19);
        alias = static_cast<uint32_t>(s2);
        do
        {
            remaining = addiuWord(remaining, -0x40);
            const uint32_t line = alias;
            for (uint32_t wordOffset = 0; wordOffset < 0x40; wordOffset += 0x10)
                ::ga2::store128(line + wordOffset, s0);
            alias = static_cast<uint32_t>(addiuWord(alias, 0x40));
            v0 = remaining < 0x40 ? 1u : 0u;
            if (remaining >= 0x40)
            {
                s1 = remaining;
                s2 = alias;
                aliasActive = true;
                spinAt(0xe0u);
                aliasActive = false;
            }
        } while (remaining >= 0x40);

        v0 = mask; // LUI/ORI at +0x100/+0x108
        a2 = remaining < 4 ? 1u : 0u;
        a3 = alias & mask;
    }

    // The target at +0x110 is shared by the short-range branch and the bulk tail.
    // If a2 is zero, both paths enter the same word-store loop.
    while (a2 == 0)
    {
        remaining = addiuWord(remaining, -4);
        at<uint32_t>(static_cast<uint32_t>(a3)) = static_cast<uint32_t>(s3);
        v0 = remaining < 4 ? 1u : 0u;
        a3 = addiuWord(a3, 4); // branch delay slot at +0x130
        if (v0 != 0)
            break;
        s1 = remaining;
        spinAt(0x118u);
    }

    if (remaining != 0)
    {
        a0 = a3; // reached only when beql s1,$zero at +0x134 is not taken
        while (remaining != 0)
        {
            v0 = static_cast<uint32_t>(a0 & 3u);
            remaining = addiuWord(remaining, -1);
            v0 = static_cast<uint32_t>(v0) << 3;
            v0 = signExtendWord(static_cast<uint32_t>(s3) >> v0); // SRLV sign-extends its 32-bit result
            at<uint8_t>(static_cast<uint32_t>(a0)) = static_cast<uint8_t>(v0);
            a0 = addiuWord(a0, 1); // branch delay slot at +0x158
            if (remaining != 0)
            {
                s1 = remaining;
                spinAt(0x140u);
            }
        }
    }

    writeScalarGpr(2, static_cast<int64_t>(v0));
    writeScalarGpr(3, static_cast<int64_t>(v1));
    writeScalarGpr(4, static_cast<int64_t>(a0));
    writeScalarGpr(5, static_cast<int64_t>(a1));
    writeScalarGpr(6, static_cast<int64_t>(a2));
    writeScalarGpr(7, static_cast<int64_t>(a3));
    const uint32_t exitFrame = static_cast<uint32_t>(readScalarGpr(29));
    ::ga2::setGpr128(16, ::ga2::load128(exitFrame + 0x10u));
    writeScalarGpr(17, static_cast<int64_t>(::ga2::load<uint64_t>(exitFrame + 0x20u)));
    writeScalarGpr(18, static_cast<int64_t>(::ga2::load<uint64_t>(exitFrame + 0x28u)));
    writeScalarGpr(19, static_cast<int64_t>(::ga2::load<uint64_t>(exitFrame + 0x30u)));
    writeScalarGpr(31, static_cast<int64_t>(::ga2::load<uint64_t>(exitFrame + 0x38u)));
    writeScalarGpr(29, static_cast<int32_t>(exitFrame + 0x40u));
    context.branch_pc = entry + 0x170u;
    context.pc = callerPc;
}
GA2_END_DISC_NS
