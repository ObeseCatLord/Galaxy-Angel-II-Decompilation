// Wave t112, common: the slot replacement C00464 and the keyed slot release C00855. Both end in an indirect call (a destructor
// with delete flag 3 through the object's table, ga2::call<Signature>); the originals build a frame around it, so the natives
// lower sp the same way (GuestFrame) and store what the listing stores. No symbols: the names are descriptive. Every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t112.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }

    // A 32 bit result (lw) lives sign-extended in a 64 bit register.
    int64_t widen(uint32_t word)
    {
        return static_cast<int64_t>(static_cast<int32_t>(word));
    }

    // `lh a0, 0(table)` / `addu a0, object, a0`: the object adjusted by the signed halfword at the start of the table.
    uint32_t adjusted(uint32_t object, uint32_t table)
    {
        return object + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
    }
}

// orig zettai 0x001194c0, mugen-1 0x00119618, mugen-2 0x00119540, eigou-1 0x00119618, eigou-2 0x00119618; cluster C00464
// Descriptive name: replaces the object pointer in slot `index` (word at self + 4 * index) by `value`: a previous object is
// released first through its table (word at +0xc8 of the object, + 8: halfword adjustment, function at +4) called with
// (object + adjustment, 3). Afterwards the slot holds `value` and the word at +0x18 is -1. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
void Common_ReplaceSlotObject_C00464(gptr<void> self, int32_t index, gptr<void> value)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 8u, reg(17u));
    store<uint64_t>(frame.addr() + 0x10u, reg(18u));
    store<uint64_t>(frame.addr() + 0x18u, reg(31u));
    const uint32_t slot = self.addr + (static_cast<uint32_t>(index) << 2); // s0
    const uint32_t previous = at<uint32_t>(slot);                          // a3
    if (previous != 0u)
    {
        const uint32_t table = at<uint32_t>(previous + 0xc8u) + 8u;
        ::ga2::call<void(gptr<void>, int32_t)>(at<uint32_t>(table + 4u), gptr<void>(adjusted(previous, table)), 3);
    }
    at<uint32_t>(slot) = value.addr;
    field<int32_t>(self, 0x18u) = -1;
}

// orig zettai 0x00130f38, mugen-1 0x001318b8, mugen-2 0x001315f8, eigou-1 0x00131a18, eigou-2 0x001318b8; cluster C00855
// Descriptive name: releases the object a handle `key` stands for in the keyed slot table the global pointer holds (the table of
// Common_LookupKeyedSlotWord20_C00922: slot = key & 0x1ff, key words at +0x82c + 4 * slot, object pointers at +0x2c + 4 * slot).
// The key word must equal `key` (sign-extended word against the whole register) and the object pointer must not be 0, else 0 is
// returned. Then the key word's generation (bits 9..) is incremented (it wraps from 0x7fffff to 1) and the slot index is pushed on the
// free stack (+0x102c + 4 * count, count at +0x182c); the slot's pointer takes the word at +0x28 (the free head). The object is
// unlinked from its list (its words +4 and +8 are the neighbours) and released through its table (word at +0 of the object,
// + 0x18: halfword adjustment, function at +4) called with (object + adjustment, 3). Returns 1. a0 is not used.
// UNVERIFIED: three tests of the listing cannot fail (slot < 0x200 after the mask, the key word equal again two instructions after
// it was compared, the object not 0 again); they are kept as the listing has them.
uint32_t Common_ReleaseKeyedSlot_C00855(uint64_t unk_a0, uint64_t key)
{
    (void)unk_a0;
    ::ga2::GuestFrame frame(0x10u);
    store<uint64_t>(frame.addr(), reg(31u));
    const int64_t wanted = static_cast<int64_t>(key); // t2
    const uint32_t slot = static_cast<uint32_t>(key) & 0x1ffu; // t3
    uint32_t cell = 0u; // a0: address of the object pointer
    if (slot < 0x200u)
    {
        const uint32_t table = at<uint32_t>(kData_Ptr_KeyedSlotTable_C00855);
        if (widen(at<uint32_t>(table + (slot << 2) + 0x82cu)) == wanted)
            cell = (table + 0x28u) + (slot << 2) + 4u;
    }
    if (cell == 0u)
        return 0u;
    const uint32_t object = at<uint32_t>(cell); // t0
    if (object == 0u)
        return 0u;
    const uint32_t table = at<uint32_t>(kData_Ptr_KeyedSlotTable_C00855); // a3
    const uint32_t head = table + 0x28u;                                  // t6
    uint32_t next = 0u;
    if (slot < 0x200u)
    {
        const uint32_t base = table + 0x2cu;                              // t1
        const uint32_t keyWord = base + (slot << 2) + 0x800u;             // t4
        const uint32_t current = at<uint32_t>(keyWord);                   // a1
        if (widen(current) == wanted)
        {
            const uint32_t generation = current >> 9;
            const uint32_t successor = (generation != 0x7fffffu) ? generation + 1u : 1u;
            const uint32_t freeHead = at<uint32_t>(head);
            at<uint32_t>(keyWord) = (successor << 9) | (current & 0x1ffu);
            at<uint32_t>(base + (slot << 2)) = freeHead;
            at<uint32_t>(base + (at<uint32_t>(head + 0x1804u) << 2) + 0x1000u) = slot;
            at<uint32_t>(table + 0x182cu) = at<uint32_t>(table + 0x182cu) + 1u;
        }
    }
    // the object leaves its list: the node after it takes its predecessor pointer
    at<uint32_t>(at<uint32_t>(object + 8u)) = at<uint32_t>(object + 4u);
    const uint32_t neighbour = at<uint32_t>(object + 4u);
    at<uint32_t>(neighbour + 4u) = at<uint32_t>(object + 8u);
    if (object != 0u)
    {
        const uint32_t vtable = at<uint32_t>(object) + 0x18u;
        ::ga2::call<void(gptr<void>, int32_t)>(at<uint32_t>(vtable + 4u), gptr<void>(adjusted(object, vtable)), 3);
    }
    return 1u;
}

GA2_END_DISC_NS
