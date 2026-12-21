// t143, common: the sibling "ask every child" dispatchers C00364/C00365/C00366 (as C00360/C00363 of w_t114_dispatch16.cpp with the
// vtable entries at +0x28/+0x30/+0x38), the tail forwarder C00899 to C00855, the copy of the angle-between-vectors routine
// C00763 (same code as C00764) and the node stamp updater C00776. Names are descriptive: no string, SDK symbol or RTTI names them.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t143.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "../game/w_t35_vu.h"
#include "w_t114_frame.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    namespace vu = ::ga2::vu0;
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // The prologue of C00364..C00366: a 0x40 byte frame holding s0..s5 and ra (before anything is read).
    struct Prologue
    {
        ::ga2::GuestFrame frame{0x40u};
        Prologue()
        {
            w114::save(frame, 0x00, w114::kS0);
            w114::save(frame, 0x08, w114::kS1);
            w114::save(frame, 0x10, w114::kS2);
            w114::save(frame, 0x18, w114::kS3);
            w114::save(frame, 0x20, w114::kS4);
            w114::save(frame, 0x28, w114::kS5);
            w114::save(frame, 0x30, w114::kRa);
        }
    };

    // The table word at (word +0x48) + index * 4 (the index shifted as 32 bits) is the argument, sign-extended; a zero word
    // gives 0. With the word +0x40 zero every non-null child (sixteen at +0..+0x3c, read just before use) is asked through the
    // vtable entry at `entryOffset` (i16 this-adjustment, function at +4); 1 when any whole 64-bit answer is non-zero. The word
    // +0x4c zero clears byte 2 of the argument (64-bit mask 0xFFFFFFFFFF00FFFF).
    int32_t askChildrenByIndex(gptr<void> self, int32_t index, uint32_t entryOffset)
    {
        const Prologue prologue;
        const uint32_t table = field<uint32_t>(self, 0x48);
        const uint32_t word = at<uint32_t>(table + (static_cast<uint32_t>(index) << 2));
        if (word == 0u)
            return 0;
        uint64_t arg = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
        if (field<uint32_t>(self, 0x40) != 0u)
            return 0;
        if (field<uint32_t>(self, 0x4c) == 0u)
            arg &= 0xFFFFFFFFFF00FFFFull;
        int32_t any = 0;
        for (uint32_t slot = 0; slot != 16u; ++slot)
        {
            const uint32_t child = field<uint32_t>(self, slot * 4u);
            if (child == 0u)
                continue;
            const uint32_t entry = field<uint32_t>(gptr<void>(child), 0) + entryOffset;
            const int16_t adjust = field<int16_t>(gptr<void>(entry), 0);
            const uint32_t handler = field<uint32_t>(gptr<void>(entry), 4);
            const uint64_t answer = ::ga2::call<uint64_t(gptr<void>, uint64_t)>(
                handler, gptr<void>(child + static_cast<uint32_t>(static_cast<int32_t>(adjust))), arg);
            if (answer != 0u)
                any = 1;
        }
        return any;
    }

    uint64_t reg(unsigned number) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number])); }
    // lqc2 vf4, (address); vmul.xyz / vaddy.x / vaddz.x; vsqrt; vwaitq; vaddq.x; vdiv; vsub; vwaitq; vmulq.xyz; sqc2 vf6, (address)
    void normaliseAt(uint32_t address)
    {
        vu::Vec vf4 = vu::lqc2(address);
        vu::Vec vf5 = t35vu::squaredLength(vu::reg(5), vf4);
        vu::Vec vf6 = vu::reg(6);
        vf6 = t35vu::normalise(vf4, vf5, vf6);
        vu::sqc2(address, vf6);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
    }

    uint64_t sext(int32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(v)); }
    uint32_t upper(uint32_t address) { return (address + 0x8000u) & 0xffff0000u; }
}

// orig zettai 0x114a98, mugen-1 0x114b60, mugen-2 0x114b18, eigou-1 0x114b60, eigou-2 0x114b60; cluster C00364
// descriptive name: as Common_AnyChildVfn20ByIndex_C00363 with the vtable entry at +0x28 (adjust +0x28, function +0x2c).
int32_t Common_AnyChildVfn28ByIndex_C00364(gptr<void> self, int32_t index)
{
    return askChildrenByIndex(self, index, 0x28u);
}

// orig zettai 0x114b68, mugen-1 0x114c30, mugen-2 0x114be8, eigou-1 0x114c30, eigou-2 0x114c30; cluster C00365
// descriptive name: as C00364 with the vtable entry at +0x30.
int32_t Common_AnyChildVfn30ByIndex_C00365(gptr<void> self, int32_t index)
{
    return askChildrenByIndex(self, index, 0x30u);
}

// orig zettai 0x114c38, mugen-1 0x114d00, mugen-2 0x114cb8, eigou-1 0x114d00, eigou-2 0x114d00; cluster C00366
// descriptive name: as C00364 with the vtable entry at +0x38.
int32_t Common_AnyChildVfn38ByIndex_C00366(gptr<void> self, int32_t index)
{
    return askChildrenByIndex(self, index, 0x38u);
}

// orig zettai 0x132278, mugen-1 0x132bf8, mugen-2 0x132938, eigou-1 0x132d58, eigou-2 0x132bf8; cluster C00899
// descriptive name: tail-jumps to Common_ReleaseKeyedSlot_C00855 with a0 unchanged and the key taken from the word +0xc of the
// object in a1 (sign-extended). The original's 0x10 frame (ra) is popped before the jump, so the callee runs at the caller's sp.
uint32_t Common_ReleaseKeyedSlotOfWordC_C00899(uint64_t a0, gptr<void> object)
{
    const int32_t key = field<int32_t>(object, 0xC);
    return Common_ReleaseKeyedSlot_C00855(a0, sext(key));
}

// orig zettai 0x12bf20, mugen-1 0x12c798, mugen-2 0x12c5e0, eigou-1 0x12c8f8, eigou-2 0x12c798; cluster C00763
// descriptive name: the same code as Common_AngleBetweenVectors_C00764 (C00763 is a second copy): both vectors' first 16 bytes
// are copied to the frame (+0 and +0x10) and normalised there; with c = sceVu0InnerProduct the result is
// atan2(sqrt.s(1.0 - c * c), c), the float left in f0 by the last call. Frame 0x30 (ra at +0x20).
float Common_AngleBetweenVectorsCopy_C00763(gptr<void> a, gptr<void> b)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint64_t>(sp + 0x20u, reg(31u));
    const uint64_t a8 = load<uint64_t>(a.addr + 8u), b8 = load<uint64_t>(b.addr + 8u);
    const uint64_t a0 = load<uint64_t>(a.addr), b0 = load<uint64_t>(b.addr);
    store<uint64_t>(sp + 0x00u, a0);
    store<uint64_t>(sp + 0x08u, a8);
    store<uint64_t>(sp + 0x10u, b0);
    store<uint64_t>(sp + 0x18u, b8);
    normaliseAt(sp);
    normaliseAt(sp + 0x10u);
    const float c = sceVu0InnerProduct(gptr<float>(sp), gptr<float>(sp + 0x10u));
    float f12 = ::ga2::floatFromBits(0x3f800000u);
    const float square = c * c;
    f12 = f12 - square;
    f12 = sqrtf(fabsf(f12)); // c1 0xC0304 = sqrt.s f12, f12 (FPU_SQRT_S)
    return Libc_Atan2fWrapper_C05484(f12, c);
}

// orig zettai 0x12c9f0, mugen-1 0x12d268, mugen-2 0x12d0b0, eigou-1 0x12d3c8, eigou-2 0x12d268; cluster C00776
// descriptive name: stamps the root of a node chain. The stamp word +0x8c of `node` is compared with the global stamp; when equal
// nothing happens (and the original leaves s1 = the LUI half of the global's address, not restored on this path). Otherwise the
// parent chain (word +0x80) is followed to its root; a root whose stamp is zero gets its 0x40 bytes at +0 copied to +0x40 (lq/sq),
// its callback (+0x90, with the busy word +0x98 set around it, arguments root and word +0x94) called when set and not busy, and
// then (also when the root's stamp was non-zero) Common_UpdateNodeTree_C00778(word +0x88, stamp) with the root's stamp word
// now the global (for a zero stamp the global itself is the second argument, else the old stamp).
void Common_UpdateRootNodeStamp_C00776(gptr<void> node)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kRa);
    const int32_t global0 = at<int32_t>(kData_Word_C00776_Stamp_t143);
    int32_t stamp = field<int32_t>(node, 0x8C);
    if (stamp == global0)
    {
        // s1 = lui (the epilogue of this path does not reload it)
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[17], sext(static_cast<int32_t>(upper(kData_Word_C00776_Stamp_t143))));
        return;
    }
    uint32_t cur = node.addr;
    uint32_t parent = field<uint32_t>(gptr<void>(cur), 0x80);
    if (parent != 0u)
    {
        do
        {
            cur = parent;
            parent = field<uint32_t>(gptr<void>(cur), 0x80);
        } while (parent != 0u);
    }
    const gptr<void> root(cur);
    stamp = field<int32_t>(root, 0x8C);
    int64_t argument1;
    if (stamp == 0)
    {
        const uint32_t base = cur & ~15u;
        const uint64_t q0 = at<uint64_t>(base), q0h = at<uint64_t>(base + 8u);
        const uint64_t q1 = at<uint64_t>(base + 0x10u), q1h = at<uint64_t>(base + 0x18u);
        const uint64_t q2 = at<uint64_t>(base + 0x20u), q2h = at<uint64_t>(base + 0x28u);
        const uint64_t q3 = at<uint64_t>(base + 0x30u), q3h = at<uint64_t>(base + 0x38u);
        at<uint64_t>(base + 0x40u) = q0;
        at<uint64_t>(base + 0x48u) = q0h;
        at<uint64_t>(base + 0x50u) = q1;
        at<uint64_t>(base + 0x58u) = q1h;
        at<uint64_t>(base + 0x60u) = q2;
        at<uint64_t>(base + 0x68u) = q2h;
        at<uint64_t>(base + 0x70u) = q3;
        at<uint64_t>(base + 0x78u) = q3h;
        const uint32_t callback = field<uint32_t>(root, 0x90);
        if (callback != 0u && field<uint32_t>(root, 0x98) == 0u)
        {
            const int32_t callbackArgument = field<int32_t>(root, 0x94);
            field<uint32_t>(root, 0x98) = 1u;
            (void)::ga2::call<uint64_t(gptr<void>, int64_t)>(callback, root, static_cast<int64_t>(callbackArgument));
            field<uint32_t>(root, 0x98) = 0u;
        }
        const int32_t first = at<int32_t>(kData_Word_C00776_Stamp_t143);
        field<int32_t>(root, 0x8C) = first;
        argument1 = first;
        const int32_t second = at<int32_t>(kData_Word_C00776_Stamp_t143);
        const int32_t node88 = field<int32_t>(root, 0x88);
        field<int32_t>(root, 0x8C) = second;
        Common_UpdateNodeTree_C00778(sext(node88), static_cast<uint64_t>(argument1));
    }
    else
    {
        const int32_t current = at<int32_t>(kData_Word_C00776_Stamp_t143);
        const int32_t node88 = field<int32_t>(root, 0x88);
        field<int32_t>(root, 0x8C) = current;
        Common_UpdateNodeTree_C00778(sext(node88), sext(stamp));
    }
}

GA2_END_DISC_NS
