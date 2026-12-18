// t111, common: removal of a word from the circular list at +0x28 followed by a virtual release of the object (C00426), and
// the dispatch of a keyed value to the sixteen objects of a table (C00361).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // Stores the 64-bit register `reg` of the calling context at frame + offset, as the original's SD does (the callee
    // runs below the frame and sees these words).
    void saveReg(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned reg)
    {
        ::ga2::store<uint64_t>(frame.addr() + offset, static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg])));
    }
}

// orig zettai 0x00117ec0, mugen-1 0x00117fd8, mugen-2 0x00117f40, eigou-1 0x00117fd8, eigou-2 0x00117fd8; cluster C00426
// descriptive name: like Common_RemoveWordFromList28_C00429, removes from the circular list at self + 0x28 every node whose
// value equals the low word of `object` (stored at sp + 0 of a 0x20-byte frame; Common_ListRemoveEqualWord_C06160), then,
// when the whole 64-bit register `object` is nonzero, calls the function at slot 1 of the vtable held at +0x1c of that
// object (vtable + 8: LH at +0 is the this-adjustment, word +4 the function) with this = object + adjustment and a1 = 3.
// The original saves s0 at +0x10 and ra at +0x18 of the frame. Indirect call typed `void(gptr<void> this, int32_t)`; its
// result is ignored and v0 is not meaningful.
void Common_RemoveWordAndRelease_C00426(gptr<void> self, uint64_t object)
{
    ::ga2::GuestFrame frame(0x20u);
    saveReg(frame, 0x10u, 16u);
    saveReg(frame, 0x18u, 31u);
    field<uint32_t>(frame.ptr<void>(0), 0u) = static_cast<uint32_t>(object);
    Common_ListRemoveEqualWord_C06160(gptr<void>(self.addr + 0x28u), frame.ptr<const uint32_t>(0));
    if (object == 0u)
        return;
    const uint32_t objectAddr = static_cast<uint32_t>(object);
    const uint32_t table = field<uint32_t>(gptr<void>(objectAddr), 0x1cu) + 8u;
    const int16_t adjust = field<int16_t>(gptr<void>(table), 0u);
    const uint32_t function = field<uint32_t>(gptr<void>(table), 4u);
    ::ga2::call<void(gptr<void>, int32_t)>(function, gptr<void>(objectAddr + static_cast<uint32_t>(static_cast<int32_t>(adjust))), 3);
}

// orig zettai 0x00114828, mugen-1 0x001148f0, mugen-2 0x001148a8, eigou-1 0x001148f0, eigou-2 0x001148f0; cluster C00361
// descriptive name: looks up the entry `index` of the word table at +0x48 of self. An empty entry returns 0. A nonzero word
// +0x40 of self also returns 0 (the branch lands on the final `daddu v0, s3, zero` with s3 cleared by the delay slot). Otherwise the entry value is sign-extended to 64 bits and, when
// the word +0x4c is zero, masked with 0xFFFFFFFFFF00FFFF; then each of the sixteen object words at self + 0, +4 .. +0x3c
// (read again before each call) that is nonzero gets a virtual call: vtable = word +0 of the object, slot at vtable + 0x10
// (LH at +0 the this-adjustment, word +4 the function), this = object + adjustment, a1 = the (masked) entry value. Returns
// 1 when any call returned a nonzero 64-bit v0, else 0.
// The original saves s0 .. s5 at +0 .. +0x28 and ra at +0x30 of a 0x40-byte frame. Indirect call typed
// `uint64_t(gptr<void> this, uint64_t)` (the whole v0 is tested by MOVN, the whole a1 is passed on).
int32_t Common_DispatchKeyToObjects_C00361(gptr<void> self, int32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        saveReg(frame, i * 8u, 16u + i);
    saveReg(frame, 0x30u, 31u);
    const uint32_t entries = field<uint32_t>(self, 0x48u);
    const uint32_t entryAddr = static_cast<uint32_t>(index) * 4u + entries;
    uint64_t entry = static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(gptr<void>(entryAddr), 0u)));
    if (entry == 0u)
        return 0;
    if (field<int32_t>(self, 0x40u) != 0)
        return 0; // 114868 bnez: lands on 1148cc (v0 = s3), s3 = 0 from the delay slot
    if (field<int32_t>(self, 0x4cu) == 0)
        entry &= 0xFFFFFFFFFF00FFFFull;
    int32_t found = 0;
    for (uint32_t i = 0; i != 0x10u; ++i)
    {
        const uint32_t object = field<uint32_t>(self, i * 4u);
        if (object == 0u)
            continue;
        const uint32_t table = field<uint32_t>(gptr<void>(object), 0u) + 0x10u;
        const int16_t adjust = field<int16_t>(gptr<void>(table), 0u);
        const uint32_t function = field<uint32_t>(gptr<void>(table), 4u);
        const uint64_t result = ::ga2::call<uint64_t(gptr<void>, uint64_t)>(
            function, gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjust))), entry);
        if (result != 0u)
            found = 1;
    }
    return found;
}

GA2_END_DISC_NS
