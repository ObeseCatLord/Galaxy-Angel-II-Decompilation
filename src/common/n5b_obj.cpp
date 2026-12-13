// Object helpers of the common library (N5, group B): a time-span test, selecting the current entry of a list object,
// a scaled pair of values and two walks over an object's link list. The classes are not decompiled yet, so members are
// named by offset; names are descriptive.
#include "ga2gen.h"
#include "ga2/gap_scan.h"
#include "runtime/ee_scheduler.h"

#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
}

// orig zettai 0x00127620, mugen-1 0x00127820, mugen-2 0x001276b0, eigou-1 0x00127968, eigou-2 0x00127820; cluster 681
// The object holds a byte count n at +0, a halfword at +2 (the end of the covered range) and n pairs of halfwords from
// +4: (start, length). The time t becomes the frame f = trunc(t * 60 + 0.5) (CVT.W.S). Returns 0 when f is not below
// the halfword at +2 or lies inside one of the spans [start, start + length); 1 when it lies before the first span,
// between two spans, or after the last (the pairs are walked in order, so each start is compared before its end) or
// when n is 0.
uint32_t Common_IsTimeInGap(gptr<void> self, float t)
{
    bool fragmented = false;
    return detail::scanGap(self, t, fragmented);
}

uint32_t detail::scanGap(gptr<void> self, float t, bool &fragmented)
{
    // This leaf has no guest stack frame. Its generated body checkpoints only on the taken backward edges at the
    // span-end return and at the next-span start comparison. Both checkpoints happen after their branch delay slots.
    float f = t * ::ga2::floatFromBits(0x42700000u);
    const uint32_t endBound = field<uint16_t>(self, 2);
    f = f + ::ga2::floatFromBits(0x3f000000u);
    const int32_t frame = ::ga2::cvtWS(f);
    constexpr uint32_t kEntry = kAddr_Common_IsTimeInGap;
    auto setLo64 = [](unsigned reg, uint64_t value) {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    };
    auto setS32 = [&](unsigned reg, int32_t value) { setLo64(reg, static_cast<uint64_t>(static_cast<int64_t>(value))); };
    auto setZ32 = [&](unsigned reg, uint32_t value) { setLo64(reg, static_cast<uint64_t>(value)); };
    auto setFloatWord = [](unsigned reg, int32_t value) { std::memcpy(&::ga2::g_env.ctx->f[reg], &value, sizeof(value)); };
    fragmented = false;
    // A full generated body checks its loop edge for 32 cycles. Once a fiber parks,
    // the dispatcher charges the resumed entry, and each later short fragment
    // returns directly to the dispatcher instead of testing another full loop.
    auto edge = [&]() {
        if (fragmented)
        {
            ::ga2::abi::spin(8u);
            return;
        }
        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t before = scheduler.eeCycleCount();
        ::ga2::abi::spin(32u);
        fragmented = scheduler.eeCycleCount() - before > 32u;
    };
    auto finish = [&](uint32_t jrOffset, uint32_t result) {
        setS32(2, static_cast<int32_t>(result)); // the JR delay slot writes the returned value to v0.
        ::ga2::g_env.ctx->branch_pc = kEntry + jrOffset;
        ::ga2::g_env.ctx->in_delay_slot = false;
        ::ga2::g_env.ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31]));
        return result;
    };
    auto publish = [&](uint32_t pcOffset, uint32_t branchOffset, uint32_t startBase, uint32_t lengthBase,
                       uint32_t count, uint32_t index, uint32_t start, uint32_t v0, uint32_t v1) {
        setS32(1, 0x3f000000); // last LUI $at
        setS32(2, static_cast<int32_t>(v0));
        setS32(3, static_cast<int32_t>(v1));
        setS32(4, static_cast<int32_t>(lengthBase));
        setZ32(5, start);
        setS32(6, static_cast<int32_t>(index));
        setS32(7, frame);
        setS32(8, static_cast<int32_t>(startBase));
        setZ32(9, count);
        setFloatWord(0, frame);
        ::ga2::g_env.ctx->f[1] = ::ga2::floatFromBits(0x3f000000u);
        ::ga2::g_env.ctx->f[12] = f;
        ::ga2::g_env.ctx->pc = kEntry + pcOffset;
        ::ga2::g_env.ctx->branch_pc = kEntry + branchOffset;
        ::ga2::g_env.ctx->in_delay_slot = false;
    };

    setS32(1, 0x42700000); // LUI $at, 0x4270
    ::ga2::g_env.ctx->f[0] = ::ga2::floatFromBits(0x42700000u);
    setS32(1, 0x3f000000); // LUI $at, 0x3f00
    ::ga2::g_env.ctx->f[1] = ::ga2::floatFromBits(0x3f000000u);
    ::ga2::g_env.ctx->f[12] = f;
    setZ32(2, endBound); // LHU $v0, 2($a0)
    setFloatWord(0, frame); // CVT.W.S writes integer bits to $f0; MFC1 sign-extends them into $a3.
    setS32(7, frame);
    setS32(2, frame < static_cast<int32_t>(endBound) ? 1 : 0);
    if (!(frame < static_cast<int32_t>(endBound)))
        return finish(0x30u, 0u);

    const uint32_t count = field<uint8_t>(self, 0);
    setZ32(9, count); // taken likely-branch delay slot: LBU $t1, 0($a0)
    setS32(6, 0);     // BEQZ delay slot: DADDU $a2, $zero, $zero
    if (count == 0u)
        return finish(0x8cu, 1u);

    const uint32_t startBase = self.addr + 4u;
    const uint32_t lengthBase = self.addr + 6u;
    setS32(4, static_cast<int32_t>(lengthBase));
    setS32(8, static_cast<int32_t>(startBase));
    uint32_t index = 0u;
    uint32_t start = field<uint16_t>(self, 4u);
    uint32_t length = field<uint16_t>(self, 6u);
    setZ32(5, start);
    setZ32(2, length);

    for (;;)
    {
        const bool beforeStart = frame < static_cast<int32_t>(start);
        setS32(3, beforeStart ? 1 : 0);
        if (beforeStart)
        {
            if (fragmented)
            {
                publish(0x8cu, 0x84u, startBase, lengthBase, count, index, start, start + length, 1u);
                edge();
            }
            return finish(0x8cu, 1u);
        }

        // Taken BEQZ at the next-start test; its delay slot has formed start + length.
        const uint32_t end = start + length;
        publish(0x58u, 0x84u, startBase, lengthBase, count, index, start, end, 0u);
        edge();

        const bool inside = frame < static_cast<int32_t>(end);
        ++index; // the non-likely BNEZ delay slot runs on both outcomes.
        if (inside)
        {
            // Taken BNEZ targets the early JR, after its delay slot incremented $a2.
            publish(0x30u, 0x5cu, startBase, lengthBase, count, index, start, 1u, 0u);
            edge();
            return finish(0x30u, 0u);
        }

        setS32(6, static_cast<int32_t>(index));
        if (!(index < count))
        {
            // The BEQZ delay slot computes a0 + index*4 before the JR; the JR delay slot then writes v0 = 1.
            setS32(5, static_cast<int32_t>(startBase + index * 4u));
            if (fragmented)
            {
                publish(0x8cu, 0x70u, startBase, lengthBase, count, index,
                        startBase + index * 4u, lengthBase + index * 4u, 0u);
                edge();
            }
            return finish(0x8cu, 1u);
        }
        start = field<uint16_t>(self, 4u + index * 4u);
        length = field<uint16_t>(self, 6u + index * 4u);
        setZ32(5, start);
        setZ32(2, length);
        if (fragmented)
        {
            publish(0x80u, 0x70u, startBase, lengthBase, count, index, start, length, 1u);
            edge();
        }
    }
}

// orig zettai 0x001171e0, mugen-1 0x001172b8, mugen-2 0x00117260, eigou-1 0x001172b8, eigou-2 0x001172b8; cluster 401
// Makes entry idx of the array at +0x44 the current one (+0x50 = idx, +0x100 = 0). An entry whose word +4 is negative
// ends the call at once (the result is then the entry pointer itself, as the original leaves it in v0). Otherwise the
// float at +0x104 becomes the entry's float +0x10, or its float +0x14 when that one is -1.0; +0x100 becomes 1 when the
// entry's float +0xc is not 0.0 (a NaN counts as not zero). Returns 1.
uint32_t Common_SelectEntryByIndex(gptr<void> self, int32_t idx)
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t pc = kAddr_Common_SelectEntryByIndex;
    const bool guestEntry = ctx && ctx->pc == pc;
    const auto word = [](uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); };
    const uint32_t array = field<uint32_t>(self, 0x44);
    field<int32_t>(self, 0x50) = idx;
    field<uint32_t>(self, 0x100) = 0u;
    const uint32_t entry = at<uint32_t>(array + static_cast<uint32_t>(idx) * 4u);
    const int32_t state = at<int32_t>(entry + 4u);
    if (guestEntry)
    {
        ::ga2::abi::setScalarReg(ctx->r[6], word(array));
        ::ga2::abi::setScalarReg(ctx->r[3], word(static_cast<uint32_t>(state)));
        ::ga2::abi::setScalarReg(ctx->r[2], word(entry));
    }
    if (state < 0)
    {
        if (guestEntry)
        {
            ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
            ctx->in_delay_slot = false;
        }
        return entry;
    }

    const uint32_t value = at<uint32_t>(entry + 0x10u);
    const bool substitute = std::bit_cast<float>(value) == -1.0f;
    field<uint32_t>(self, 0x104) = value;
    if (substitute)
        field<uint32_t>(self, 0x104) = at<uint32_t>(entry + 0x14u);

    const uint32_t selected = at<uint32_t>(array + field<uint32_t>(self, 0x50) * 4u);
    const float f0 = std::bit_cast<float>(at<uint32_t>(selected + 0xcu));
    const bool isZero = f0 == 0.0f;
    if (!isZero)
        field<uint32_t>(self, 0x100) = 1u;
    if (guestEntry)
    {
        ::ga2::abi::setScalarReg(ctx->r[1], word(0xbf800000u));
        ::ga2::abi::setScalarReg(ctx->r[2], 1u);
        ::ga2::abi::setScalarReg(ctx->r[3], word(selected));
        ctx->f[0] = f0;
        ctx->f[1] = 0.0f;
        ctx->fcr31 = (ctx->fcr31 & ~0x800000u) | (isZero ? 0x800000u : 0u);
        ctx->branch_pc = pc + 0x60u; // BC1T sets branch_pc; the JR has an inactive NOP delay.
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
        ctx->in_delay_slot = false;
    }
    return 1u;
}

// orig zettai 0x00127288, mugen-1 0x00127478, mugen-2 0x00127308, eigou-1 0x001275c0, eigou-2 0x00127478; cluster 674
// Two values for the object. Bit 1 of its flag word (+0) selects whether they are scaled: with it set each integer
// (as a float) is multiplied by the float at +0xc and by 8.0 and converted with CVT.W.S, else it is copied. flag != 0
// takes the integers at +0x18 and +0x1c into *outA and *outB; flag == 0 takes the one at +0x10 into *outA and stores 0
// in *outB. The result is whatever the original leaves in v0: 2 when scaled, else the unscaled word written to *outA.
uint32_t Common_GetScaledPair(gptr<void> self, int32_t flag, gptr<int32_t> outA, gptr<int32_t> outB)
{
    uint32_t v0 = field<uint32_t>(self, 0);
    if (flag != 0)
    {
        v0 &= 2u;
        if (v0 == 0u)
        {
            v0 = field<uint32_t>(self, 0x18);
            *outA = static_cast<int32_t>(v0);
            *outB = field<int32_t>(self, 0x1c);
            return v0;
        }
        float f1 = static_cast<float>(field<int32_t>(self, 0x18));
        const float f2 = field<float>(self, 0xc);
        const float f3 = ::ga2::floatFromBits(0x41000000u);
        f1 = f1 * f2;
        f1 = f1 * f3;
        *outA = ::ga2::cvtWS(f1);
        float f0 = static_cast<float>(field<int32_t>(self, 0x1c));
        f0 = f0 * f2;
        f0 = f0 * f3;
        *outB = ::ga2::cvtWS(f0);
        return v0;
    }
    v0 &= 2u;
    if (v0 == 0u)
    {
        v0 = field<uint32_t>(self, 0x10);
        *outA = static_cast<int32_t>(v0);
        *outB = 0;
        return v0;
    }
    float f0 = static_cast<float>(field<int32_t>(self, 0x10));
    const float f1 = field<float>(self, 0xc);
    const float f2 = ::ga2::floatFromBits(0x41000000u);
    f0 = f0 * f1;
    f0 = f0 * f2;
    *outA = ::ga2::cvtWS(f0);
    *outB = 0;
    return v0;
}

// orig zettai 0x0012a358, mugen-1 0x0012abd0, mugen-2 0x0012aa18, eigou-1 0x0012ad30, eigou-2 0x0012abd0; cluster 737
// Walks the circular link list headed at +0x78 (a link is a node's +0x88). For every node whose key (+0x94) equals key,
// or for every node when key is -1, sets the mask 2 in the node's word +0x90 when set is not 0 and clears it otherwise (mask 2 is bit 1 counted from 0).
// No result value (v0 is not written).
void Common_SetListedMask2ByKey(gptr<void> self, int32_t key, int32_t set)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    if (link == head)
        return;
    do
    {
        const gptr<void> node(link - 0x88u);
        if (key == -1 || field<int32_t>(node, 0x94) == key)
        {
            uint32_t v = field<uint32_t>(node, 0x90);
            if (set != 0)
                v |= 2u;
            else
                v &= 0xfffffffdu;
            field<uint32_t>(node, 0x90) = v;
        }
        link = at<uint32_t>(link);
    } while (link != head);
}

// orig zettai 0x0012a3b8, mugen-1 0x0012ac30, mugen-2 0x0012aa78, eigou-1 0x0012ad90, eigou-2 0x0012ac30; cluster 738
// Walks the same link list (sibling of Common_SetListedMask2ByKey) and stores value as the key (+0x94) of every node
// whose key equals key, or of every node when key is -1. Does nothing when value is -1. No result value.
void Common_SetListedKey(gptr<void> self, int32_t key, int32_t value)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    if (value == -1)
        return;
    if (link == head)
        return;
    do
    {
        const gptr<void> node(link - 0x88u);
        if (key == -1 || field<int32_t>(node, 0x94) == key)
            field<int32_t>(node, 0x94) = value;
        link = at<uint32_t>(link);
    } while (link != head);
}
GA2_END_DISC_NS
