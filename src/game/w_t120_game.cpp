// Wave t120, game: four small routines. C01516 and C01536 are siblings of C01502 (w_t112_game.cpp): a callback word of the object
// is called with (object, a1 unchanged, argument word). C03490 is a sibling of C03489 (w_t112_game.cpp): it sweeps the sixteen object
// pointers at +0x4c and asks two questions of each object through its table. C03251 is a tail jump to the record finder
// Common_FindRecordByName_C00731 with the object found in a slot table. No symbols, so the names are descriptive. Every indirect
// call is ga2::call<Signature>(address, args...): the signature is the claim of this file (the registers the listing sets for the
// call; a1 of C03490 holds the object pointer the original loaded and is not part of the claim). Every number that differs between
// the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // `addu a0, object, a0` after `lh a0, 0(table)`: the object pointer adjusted by the signed halfword at the table's start.
    uint32_t adjusted(uint32_t object, uint32_t table)
    {
        return object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
    }
}

// orig zettai 0x00158578, mugen-1 0x0015e9c8, mugen-2 0x0015a010, eigou-1 0x00160a28, eigou-2 0x0015f3f8; cluster C01516
// Descriptive name: calls the callback of the object (+0x78, the argument word at +0x7c on every disc) with (object, a1 unchanged,
// the argument word); nothing when the callback is 0. Frame 0x10 with ra at its base. v0 is the callback's result, a0 (the whole
// register) without one.
uint64_t Game_CallCallbackAt78WithWordArg_C01516(uint64_t self, uint64_t a1)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const gptr<void> object(static_cast<uint32_t>(self));
    const uint32_t callback = field<uint32_t>(object, 0x78u);
    if (callback == 0u)
        return self;
    const int32_t argument = field<int32_t>(object, 0x7Cu);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, int32_t)>(callback, self, a1, argument);
}

// orig zettai 0x001592d8, mugen-1 0x0015f6e8, mugen-2 0x0015ad70, eigou-1 0x00161768, eigou-2 0x00160118; cluster C01536
// Descriptive name: calls the callback of the object (zettai and mugen-2: +0x1fc with the argument word at +0x200; mugen-1 and
// eigou-2: +0x200 and +0x204; eigou-1: +0x260 and +0x264) with (object, a1 unchanged, the argument word); nothing when the callback
// is 0. Frame 0x10 with ra at its base. v0 is the callback's result, a0 (the whole register) without one.
uint64_t Game_CallCallbackWithWordArg_C01536(uint64_t self, uint64_t a1)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallback = 0x260u, kArgument = 0x264u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCallback = 0x200u, kArgument = 0x204u;
#else
    constexpr uint32_t kCallback = 0x1FCu, kArgument = 0x200u;
#endif
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const gptr<void> object(static_cast<uint32_t>(self));
    const uint32_t callback = field<uint32_t>(object, kCallback);
    if (callback == 0u)
        return self;
    const int32_t argument = field<int32_t>(object, kArgument);
    return ::ga2::call<uint64_t(uint64_t, uint64_t, int32_t)>(callback, self, a1, argument);
}

// orig zettai 0x001d9a70, mugen-1 0x001f2110, mugen-2 0x001db518, eigou-1 0x001fc448, eigou-2 0x001f2cf0; cluster C03490
// Descriptive name: sweeps the sixteen object pointers at +0x4c. For each non-zero one a first question is called through the
// object's table (word at +0x18 of the object, + 0x10: halfword adjustment, function at +4) with (object + adjustment); when its
// result (the whole register) is not 0 the slot is read again and a second question is called through that object's table
// (+0x18 table + 0x28) the same way; a non-zero answer counts the slot. Returns 0 when no slot was counted, else count * 16 + 0x10
// (a word, sign-extended). Frame 0x20: s0 at +0, s1 at +8, s2 at +0x10, ra at +0x18.
int32_t Game_CountReadySlots16_C03490(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    uint32_t slot = self.addr + 0x4cu; // s0
    int32_t count = 0;                 // s1
    for (int32_t remaining = 0xF; remaining >= 0; --remaining, slot += 4u)
    {
        const uint32_t object = at<uint32_t>(slot);
        if (object == 0u)
            continue;
        const uint32_t first = at<uint32_t>(object + 0x18u) + 0x10u;
        const uint64_t ready = ::ga2::call<uint64_t(gptr<void>)>(at<uint32_t>(first + 4u), gptr<void>(adjusted(object, first)));
        if (ready == 0u)
            continue;
        const uint32_t held = at<uint32_t>(slot);
        const uint32_t second = at<uint32_t>(held + 0x18u) + 0x28u;
        const uint64_t answer = ::ga2::call<uint64_t(gptr<void>)>(at<uint32_t>(second + 4u), gptr<void>(adjusted(held, second)));
        if (answer != 0u)
            count = count + 1;
    }
    if (count == 0)
        return 0;
    return static_cast<int32_t>((static_cast<uint32_t>(count) << 4) + 0x10u);
}

// orig zettai 0x001cc6a8, mugen-1 0x001e41b0, mugen-2 0x001ce148, eigou-1 0x001ee0f0, eigou-2 0x001e4d90; cluster C03251
// Descriptive name: the object in slot `index` (a word table at the start of table, the index shifted as 32 bits) is searched for
// the record named `name`: a tail jump to Common_FindRecordByName_C00731 with (the slot's word, name), whose result is returned.
// The frame the original builds is gone before the jump.
gptr<void> Game_FindRecordInSlot_C03251(gptr<void> table, int32_t index, gptr<const char> name)
{
    const uint32_t slot = table.addr + (static_cast<uint32_t>(index) << 2);
    return Common_FindRecordByName_C00731(gptr<void>(at<uint32_t>(slot)), name);
}

GA2_END_DISC_NS
