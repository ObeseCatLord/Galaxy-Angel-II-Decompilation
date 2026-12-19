// t125: indirect-call routines of the common area: the child-slot loop C00349 (sibling of C00346/C00350/C00351), the stepped
// entry updaters C00372/C00373 and the record builder C00528 that hands a stack record to a callback. Names are descriptive.
#include "ga2gen.h"

#include "w_t115_vcall.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // The listing of C00349 is C00350's with another vtable slot: the loop over the sixteen child pointers at the start of an
    // object, calling one vtable slot (adjust halfword at +0, function at +4) of every child that is set.
    uint32_t anyChildSlot(gptr<void> self, uint64_t arg, uint32_t slotOffset)
    {
        ::ga2::GuestFrame frame(0x40u);
        t115::spill(frame, 0x00u, 16u);
        t115::spill(frame, 0x08u, 17u);
        t115::spill(frame, 0x10u, 18u);
        t115::spill(frame, 0x18u, 19u);
        t115::spill(frame, 0x20u, 20u);
        t115::spill(frame, 0x28u, 21u);
        t115::spill(frame, 0x30u, 31u);
        uint32_t result = 0u;
        if (field<uint32_t>(self, 0x40u) != 0u)
            return result;
        if (field<uint32_t>(self, 0x4cu) == 0u)
            arg &= 0xffffffffff00ffffull; // lui 0xFF00 / ori 0xFFFF / and: the whole register
        for (uint32_t index = 0u; index != 16u; ++index)
        {
            const uint32_t child = field<uint32_t>(self, index * 4u);
            if (child == 0u)
                continue;
            const t115::Slot slot = t115::slotOf(child, slotOffset);
            if (::ga2::call<uint64_t(gptr<void>, uint64_t)>(slot.function, gptr<void>(slot.self), arg) != 0u)
                result = 1u;
        }
        return result;
    }

    // C00372 and C00373 differ only in add / subtract (addu / subu, add.s / sub.s). `self` holds a table pointer (+4) and an
    // entry index (+0x10, negative = none); the entry has a kind (+0), the callback argument word (+4), the current value (+8),
    // minimum (+0xC), maximum (+0x10), step (+0x14), callback (+0x18) and two more callback arguments (+0x1C, +0x20).
    void stepEntry(gptr<void> self, int32_t scale, bool subtract)
    {
        ::ga2::GuestFrame frame(0x10u);
        t115::spill(frame, 0x00u, 31u);
        const int32_t index = field<int32_t>(self, 0x10u);
        if (index < 0)
            return; // v0 is not written on this path
        const uint32_t entryAddress = at<uint32_t>(field<uint32_t>(self, 4u) + (static_cast<uint32_t>(index) << 2));
        const gptr<void> entry(entryAddress);
        const int32_t kind = field<int32_t>(entry, 0u);
        if (kind == 1)
        {
            // Integer value: wraps from above the maximum to the minimum and from below the minimum to the maximum.
            const int32_t product = static_cast<int32_t>(static_cast<uint32_t>(field<int32_t>(entry, 0x14u)) * static_cast<uint32_t>(scale));
            const uint32_t current = static_cast<uint32_t>(field<int32_t>(entry, 8u));
            const int32_t next = static_cast<int32_t>(subtract ? current - static_cast<uint32_t>(product) : current + static_cast<uint32_t>(product));
            const int32_t maximum = field<int32_t>(entry, 0x10u);
            field<int32_t>(entry, 8u) = next;
            if (maximum < next)
                field<int32_t>(entry, 8u) = field<int32_t>(entry, 0xcu);
            else if (next < field<int32_t>(entry, 0xcu))
                field<int32_t>(entry, 8u) = maximum;
        }
        else if (kind == 0)
        {
            // Flag: toggled (sltiu 1 on the loaded word).
            field<uint32_t>(entry, 8u) = field<uint32_t>(entry, 8u) == 0u ? 1u : 0u;
        }
        else if (kind == 2)
        {
            // Float value (c.lt.s, plain single precision): stepped, then clamped to the range.
            const float maximum = field<float>(entry, 0x10u); // f2
            float value = field<float>(entry, 8u);            // f1
            const float step = field<float>(entry, 0x14u);
            value = subtract ? value - step : value + step;
            const float minimum = field<float>(entry, 0xcu); // f0
            field<float>(entry, 8u) = value;
            bool store = false;
            float stored = minimum;
            if (value < maximum)
            {
                if (value < minimum)
                    store = true; // bc1tl: the minimum
            }
            else if (maximum < minimum)
                store = true; // the same with max < min
            if (!store)
            {
                float again = field<float>(entry, 8u); // lwc1 f0, 8(t0)
                if (!(again < maximum))
                    again = maximum; // bc1fl / mov.s f0, f2
                stored = again;
            }
            field<float>(entry, 8u) = stored;
        }
        const uint32_t callback = field<uint32_t>(entry, 0x18u);
        if (callback == 0u)
            return;
        ::ga2::call<void(gptr<void>, int32_t, int32_t, int32_t, int32_t, int32_t)>(
            callback, self, field<int32_t>(entry, 4u), 0, field<int32_t>(entry, 8u), field<int32_t>(entry, 0x1cu),
            field<int32_t>(entry, 0x20u));
    }
}

// orig zettai 0x001140e0, mugen-1 0x001141a8, mugen-2 0x00114160, eigou-1 0x001141a8, eigou-2 0x001141a8; cluster C00349
// Descriptive name. As C00346/C00350/C00351 with vtable slot 0x20 (adjusted this at +0x20, function at +0x24): calls it for each
// of the 16 children (null ones skipped) and returns 1 when any call's whole v0 was not zero, else 0; nothing is called when the
// word at +0x40 is set. Bits 16..23 of the argument (whole register) are cleared when the word at +0x4c is zero.
uint32_t Common_AnyChildSlot20_C00349(gptr<void> self, uint64_t arg)
{
    return anyChildSlot(self, arg, 0x20u);
}

// orig zettai 0x00115098, mugen-1 0x00115160, mugen-2 0x00115118, eigou-1 0x00115160, eigou-2 0x00115160; cluster C00372
// Descriptive name. Steps the current entry (the table word at +4 indexed by the word at +0x10, nothing when that is negative)
// by `scale` steps: kind 1 integer value += step * scale (32-bit), wrapping past the range; kind 0 toggles the flag word;
// kind 2 float value += step, clamped to [min, max] (a maximum below the minimum gives the minimum). Then, when the entry's
// callback (+0x18) is set, calls it with (self, entry+4, 0, the new value, entry+0x1C, entry+0x20) as words. No return value.
void Common_StepEntryAdd_C00372(gptr<void> self, int32_t scale)
{
    stepEntry(self, scale, false);
}

// orig zettai 0x001151c8, mugen-1 0x00115290, mugen-2 0x00115248, eigou-1 0x00115290, eigou-2 0x00115290; cluster C00373
// Descriptive name. As C00372 with the step subtracted (subu, sub.s).
void Common_StepEntrySub_C00373(gptr<void> self, int32_t scale)
{
    stepEntry(self, scale, true);
}

// orig zettai 0x0011ccf8, mugen-1 0x0011cf10, mugen-2 0x0011cd78, eigou-1 0x0011cf10, eigou-2 0x0011cf10; cluster C00528
// Descriptive name (the file tag of the clustering is common/cgman_pd.cpp). Builds a 0x40 byte record on the stack from the
// object and calls the object's function pointer at +0x78 with (arg as a whole register, self, word +0x34, the record, word
// +0x7C); returns that call's v0. Record: +0 word +8, +4 address of +0x28, +8 high nibble of byte +0x10, +0xC word +0x28
// (0 when word +8 is set), +0x10..+0x13 the bytes of word +0x38 (bits 16..23, 8..15, 0..7, 24..31), +0x14/+0x18 floats +0x3C/+0x40,
// +0x1C/+0x20 the sums of +0x3C/+0x40 and +0x4C/+0x50, +0x24/+0x28 either the sums of the sub-object's (+0x14) floats +0x3C
// + +0x44 and +0x40 + +0x48 minus +0x3C/+0x40 or, with no sub-object, the words +0x44/+0x48; +0x2C..+0x3C the words +0x54..+0x64.
uint64_t Common_CallRecordCallback_C00528(gptr<void> self, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x50u);
    t115::spill(frame, 0x40u, 31u);
    const uint32_t sp = frame.addr();
    const uint32_t flagWord = field<uint32_t>(self, 8u);
    const uint32_t embedded = self.addr + 0x28u;
    at<uint32_t>(sp + 4u) = embedded;
    at<uint32_t>(sp + 0u) = flagWord;
    if (flagWord != 0u)
        at<uint32_t>(sp + 0xcu) = 0u;
    else
        at<uint32_t>(sp + 0xcu) = at<uint32_t>(embedded);
    const float x = field<float>(self, 0x3cu);  // f2
    const float y = field<float>(self, 0x40u);  // f3
    const float sumX = x + field<float>(self, 0x4cu);
    const float sumY = y + field<float>(self, 0x50u);
    const uint32_t color = field<uint32_t>(self, 0x38u);
    const uint32_t sub = field<uint32_t>(self, 0x14u);
    at<uint32_t>(sp + 8u) = static_cast<uint32_t>(field<uint8_t>(self, 0x10u) >> 4);
    at<uint8_t>(sp + 0x10u) = static_cast<uint8_t>(color >> 16);
    at<uint8_t>(sp + 0x11u) = static_cast<uint8_t>(color >> 8);
    at<uint8_t>(sp + 0x13u) = static_cast<uint8_t>(color >> 24);
    at<float>(sp + 0x1cu) = sumX;
    at<float>(sp + 0x20u) = sumY;
    at<uint8_t>(sp + 0x12u) = static_cast<uint8_t>(color);
    at<float>(sp + 0x14u) = x;
    at<float>(sp + 0x18u) = y;
    if (sub != 0u)
    {
        const gptr<void> other(sub);
        float f = field<float>(other, 0x3cu) + field<float>(other, 0x44u);
        f = f - x;
        at<float>(sp + 0x24u) = f;
        f = field<float>(other, 0x40u) + field<float>(other, 0x48u);
        f = f - y;
        at<float>(sp + 0x28u) = f;
    }
    else
    {
        at<uint32_t>(sp + 0x24u) = field<uint32_t>(self, 0x44u);
        at<uint32_t>(sp + 0x28u) = field<uint32_t>(self, 0x48u);
    }
    at<uint32_t>(sp + 0x2cu) = field<uint32_t>(self, 0x54u);
    at<uint32_t>(sp + 0x30u) = field<uint32_t>(self, 0x58u);
    at<uint32_t>(sp + 0x34u) = field<uint32_t>(self, 0x5cu);
    at<uint32_t>(sp + 0x38u) = field<uint32_t>(self, 0x60u);
    at<uint32_t>(sp + 0x3cu) = field<uint32_t>(self, 0x64u);
    const uint32_t function = field<uint32_t>(self, 0x78u);
    return ::ga2::call<uint64_t(uint64_t, gptr<void>, int32_t, gptr<void>, int32_t)>(
        function, arg, self, field<int32_t>(self, 0x34u), gptr<void>(sp), field<int32_t>(self, 0x7cu));
}
GA2_END_DISC_NS
