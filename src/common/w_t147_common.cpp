// t147, common: two child broadcasts (the siblings of C00353 / C00346 in w_t115_children.cpp), a string copy out of an entry
// table, a name lookup in a pointer array and the start of the selected entry of a framework object. Names are descriptive (no
// symbols). Every call through a function pointer is a ga2::call; the frames the originals build around them are reproduced.
#include "ga2gen.h"

#include "w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // The loop shared by C00354 and C00355: the sixteen child words at +0..+0x3c, each set one called through the vtable slot
    // `slot` (adjusted this at +slot, function at +slot + 4) with the argument passed on whole.
    void broadcastSlot(gptr<void> self, uint64_t arg, uint32_t slot)
    {
        ::ga2::GuestFrame frame(0x30u);
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 17u);
        t115::spill(frame, 0x10u, 18u);
        t115::spill(frame, 0x18u, 19u);
        t115::spill(frame, 0x20u, 31u);
        if (::ga2::field<uint32_t>(self, 0x40u) != 0u)
            return;
        if (::ga2::field<uint32_t>(self, 0x4cu) == 0u)
            arg &= 0xffffffffff00ffffull; // lui 0xff00 / ori 0xffff, whole register
        for (uint32_t index = 0u; index != 16u; ++index)
        {
            const uint32_t child = ::ga2::field<uint32_t>(self, index * 4u);
            if (child == 0u)
                continue;
            const t115::Slot target = t115::slotOf(child, slot);
            ::ga2::call<void(gptr<void>, uint64_t)>(target.function, gptr<void>(target.self), arg);
        }
    }
}

// orig zettai 0x00114478, mugen-1 0x00114540, mugen-2 0x001144f8, eigou-1 0x00114540, eigou-2 0x00114540; cluster C00354
// Descriptive name; the sibling of Common_AnyChildSlot8_C00346 without the result. Nothing happens when the word at +0x40 is set;
// otherwise, with bits 16..23 of the argument cleared (whole register) when the word at +0x4c is zero, slot 0x48 (adjusted this
// at +0x48, function at +0x4c) of each of the 16 child objects at +0..+0x3c (null ones skipped) is called with the argument.
// Void (v0 is whatever the last call left). Frame 0x30: s0..s3 +0..+0x18, ra +0x20.
void Common_BroadcastSlot48_C00354(gptr<void> self, uint64_t arg) { broadcastSlot(self, arg, 0x48u); }

// orig zettai 0x00114510, mugen-1 0x001145d8, mugen-2 0x00114590, eigou-1 0x001145d8, eigou-2 0x001145d8; cluster C00355
// As Common_BroadcastSlot48_C00354 for slot 0x50 (adjusted this at +0x50, function at +0x54).
void Common_BroadcastSlot50_C00355(gptr<void> self, uint64_t arg) { broadcastSlot(self, arg, 0x50u); }

// orig zettai 0x0010afb0, mugen-1 0x0010b010, mugen-2 0x0010b030, eigou-1 0x0010b010, eigou-2 0x0010b010; cluster C00187
// Descriptive name. The table at +0 of self holds 0x18 byte entries (count at +4); entry `index` has a string pointer at +4. For
// 0 <= index < count (signed, whole register) and size >= 2 (signed, whole register) the string is copied with Libc_strncpy into
// dst (n = the low word of size), the byte at dst + size - 1 (32-bit sum) is set to 0 and 1 is returned; otherwise 0.
// Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Common_CopyEntryString_C00187(gptr<void> self, int64_t index, gptr<char> dst, int64_t size)
{
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 31u);
    if (index < 0 || !(index < static_cast<int64_t>(t115::word(::ga2::field<uint32_t>(self, 4u))))) // bltz; slt against the sign-extended count
        return 0;
    if (size < 2)
        return 0;
    const uint32_t i = static_cast<uint32_t>(index);
    const uint32_t entry = i * 24u + ::ga2::field<uint32_t>(self, 0u); // sll 1, addu, sll 3, addu: 32-bit
    Libc_strncpy(dst, gptr<const char>(::ga2::at<uint32_t>(entry + 4u)), static_cast<uint32_t>(size));
    ::ga2::at<uint8_t>(dst.addr + static_cast<uint32_t>(size) - 1u) = 0u;
    return 1;
}

// orig zettai 0x00116080, mugen-1 0x00116148, mugen-2 0x00116100, eigou-1 0x00116148, eigou-2 0x00116148; cluster C00385
// Descriptive name. The pointer array between the words at +4 (cursor) and +8 (end, re-read after every miss) is walked; each
// element points to a record with a name string at +4 and a value at +8. The first record whose name equals `name`
// (Libc_strcmp == 0) stores its value through `out` and gives 1; the end of the array gives 0.
// Frame 0x30: s0..s4 +0..+0x20, ra +0x28.
int32_t Common_FindEntryValue_C00385(gptr<void> self, gptr<const char> name, gptr<uint32_t> out)
{
    ::ga2::GuestFrame frame(0x30u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 31u);
    uint32_t cursor = ::ga2::field<uint32_t>(self, 4u);
    uint32_t end = ::ga2::field<uint32_t>(self, 8u);
    while (cursor != end)
    {
        const uint32_t record = ::ga2::at<uint32_t>(cursor);
        cursor += 4u;
        if (Libc_strcmp(gptr<const char>(::ga2::at<uint32_t>(record + 4u)), name) == 0)
        {
            ::ga2::at<uint32_t>(out.addr) = ::ga2::at<uint32_t>(record + 8u);
            return 1;
        }
        end = ::ga2::field<uint32_t>(self, 8u);
    }
    return 0;
}

// orig zettai 0x00116250, mugen-1 0x00116318, mugen-2 0x001162d0, eigou-1 0x00116318, eigou-2 0x00116318; cluster C00389
// Descriptive name. The word at +0x10 is the index of the selected entry (nothing when negative) in the pointer array at +4. The
// entry's callback (word +0x18, when set) is called with the whole of `self` in a0, a1 = +4, a2 = 1, a3 = +8, t0 = +0x1c,
// t1 = +0x20 of the entry (sign-extended words). Then, when the entry's kind word (+0, read after the call) is 4 and its word
// +0x24 is set, that word is stored at self + 0x38 and Common_CallEntryCallbacks_C00390(word, self) runs.
// Void. Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Common_StartSelectedEntry_C00389(uint64_t self)
{
    ::ga2::GuestFrame frame(0x20u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 31u);
    const uint32_t base = static_cast<uint32_t>(self);
    const int32_t index = ::ga2::at<int32_t>(base + 0x10u);
    if (index < 0)
        return;
    const uint32_t entry = ::ga2::at<uint32_t>(::ga2::at<uint32_t>(base + 4u) + static_cast<uint32_t>(index) * 4u);
    const uint32_t callback = ::ga2::at<uint32_t>(entry + 0x18u);
    if (callback != 0u)
        ::ga2::call<void(uint64_t, int32_t, int32_t, int32_t, int32_t, int32_t)>(
            callback, self, ::ga2::at<int32_t>(entry + 4u), 1, ::ga2::at<int32_t>(entry + 8u), ::ga2::at<int32_t>(entry + 0x1cu),
            ::ga2::at<int32_t>(entry + 0x20u));
    if (::ga2::at<int32_t>(entry) != 4)
        return;
    const uint32_t follow = ::ga2::at<uint32_t>(entry + 0x24u);
    if (follow == 0u)
        return;
    ::ga2::at<uint32_t>(base + 0x38u) = follow;
    Common_CallEntryCallbacks_C00390(t115::word(follow), base);
}
GA2_END_DISC_NS
