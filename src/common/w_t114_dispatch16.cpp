// t114: the three "ask every child" routines of the common framework (C00347, C00360, C00363). An object holds sixteen
// child pointers at +0x00..+0x3c; with the word +0x40 zero, each non-null child is asked through a vtable entry (an i16
// this-adjustment and a function pointer, 8 bytes) and the result is 1 when any child answered non-zero (the whole 64-bit
// v0). The word +0x4c selects whether byte 2 of the argument is cleared (zero: cleared, through the 64-bit mask
// 0xFFFFFFFFFF00FFFF, so the upper word of a 64-bit argument passes). No SDK string or RTTI names the routines: the names
// are descriptive.
#include "ga2gen.h"

#include "ga2/field.h"
#include "w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The prologue of the three: a 0x40 byte frame holding s0..s5 and ra (before anything is read).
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

    // The loop of the three listings (they differ only in the vtable offset of the entry and in how `arg` is obtained).
    // The original saves s0..s5 and ra in a 0x40 byte frame; the children's handlers run below it. Every child pointer is
    // read just before it is used, so a handler that changes a later slot is seen.
    int32_t askChildren(gptr<void> self, uint64_t arg, uint32_t entryOffset)
    {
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

    // C00360 and C00363 take the argument from the table word at (word +0x48) + index * 4 (index shifted as 32 bits, the
    // word sign-extended); a zero word ends the call with 0 before anything else is tested.
    int32_t askChildrenByIndex(gptr<void> self, int32_t index, uint32_t entryOffset)
    {
        const uint32_t table = field<uint32_t>(self, 0x48);
        const uint32_t word = at<uint32_t>(table + (static_cast<uint32_t>(index) << 2));
        if (word == 0u)
            return 0;
        return askChildren(self, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))), entryOffset);
    }
}

// orig zettai 0x113f70, mugen-1 0x114038, mugen-2 0x113ff0, eigou-1 0x114038, eigou-2 0x114038; cluster C00347
// descriptive name: asks every child through its vtable entry at +0x10 (adjust +0x10, function +0x14) with the whole
// argument a1; 1 when any answer is non-zero, 0 otherwise (also 0 when the word +0x40 is non-zero, before any call).
int32_t Common_AnyChildVfn10_C00347(gptr<void> self, uint64_t mask)
{
    const Prologue prologue;
    return askChildren(self, mask, 0x10u);
}

// orig zettai 0x114758, mugen-1 0x114820, mugen-2 0x1147d8, eigou-1 0x114820, eigou-2 0x114820; cluster C00360
// descriptive name: as C00347 with the vtable entry at +8 (adjust +8, function +0xc) and the argument taken from the
// table at word +0x48 by index; a zero table word gives 0.
int32_t Common_AnyChildVfn08ByIndex_C00360(gptr<void> self, int32_t index)
{
    const Prologue prologue;
    return askChildrenByIndex(self, index, 0x08u);
}

// orig zettai 0x1149c8, mugen-1 0x114a90, mugen-2 0x114a48, eigou-1 0x114a90, eigou-2 0x114a90; cluster C00363
// descriptive name: as C00360 with the vtable entry at +0x20 (adjust +0x20, function +0x24).
int32_t Common_AnyChildVfn20ByIndex_C00363(gptr<void> self, int32_t index)
{
    const Prologue prologue;
    return askChildrenByIndex(self, index, 0x20u);
}
GA2_END_DISC_NS
