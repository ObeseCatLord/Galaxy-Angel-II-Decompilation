// Wave t121, game: small table routines.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t121.h"
#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x169b18, mugen-1 0x174548, mugen-2 0x16b5b8, eigou-1 0x178208, eigou-2 0x175068; cluster C01823
// Descriptive name: releases the entries 0, 1 and 2 of the 0x38 byte table of self in order (Game_ReleaseTableEntry_C01814 with
// the whole register self). A 0x20 byte frame holds s0 (+0), s1 (+8) and ra (+0x10). v0 is the last slti (3 < 3: 0).
uint64_t Game_ReleaseFirstThreeEntries_C01823(uint64_t self)
{
    ::ga2::GuestFrame frame(0x20u);
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    ::ga2::store<uint64_t>(frame.addr(), reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 8u, reg(17u));
    int32_t index = 0;
    do
    {
        const int32_t current = index;
        ++index;
        (void)Game_ReleaseTableEntry_C01814(self, current);
    } while (index < 3);
    return 0u;
}

// orig zettai 0x1675f0, mugen-1 0x171f88, mugen-2 0x169090, eigou-1 0x175c58, eigou-2 0x172aa8; cluster C01777
// CLODModel::vfn_1 (RTTI virtual slot 1, db/classes.tsv; the deleting destructor): stores the CLODModel vtable at +0, runs
// CLODModel::vfn_3 (C01779) on the object, stores the ISLGModel vtable (the base class) at +0 and, when bit 0 of flags is set,
// tail-calls C00060(self) (its v0 is the result). Without the bit v0 is what the listing's lui / addiu pair left in it: the
// ISLGModel vtable address. A 0x20 byte frame holds s0 (+0), s1 (+8) and ra (+0x10) (the tail jump restores them first).
uint64_t CLODModel_vfn_1(::ga2::gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x20u);
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::store<uint64_t>(frame.addr() + 8u, reg(17u));
    ::ga2::store<uint64_t>(frame.addr(), reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    ::ga2::store<uint32_t>(self.addr, kData_CLODModelVtable);
    CLODModel_vfn_3(self);
    ::ga2::store<uint32_t>(self.addr, kData_Vtbl_ISLGModel_t121);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kData_Vtbl_ISLGModel_t121)));
}

// orig zettai 0x1d79f8, mugen-1 0x1f0030, mugen-2 0x1d94a0, eigou-1 0x1fa1c0, eigou-2 0x1f0c10; cluster C03426
// Descriptive name. Self holds an array of 8 byte slots from +0x50 (word 0 = the entry, 0 = empty); `selected` is the slot index of
// the entry to place last (the whole register: the other slots are skipped when it equals their index, so a value with upper bits
// matches none; its low word << 3 addresses the slot). When the selected slot is empty v0 is the address self + (selected << 3) and
// nothing else happens. Otherwise the first kSlots slots are scanned (3; 4 on mugen-1 and eigou-2; 6 on eigou-1): each other
// nonempty entry whose Cg_GetWord0C(word +4, word +0x18) lies in 0x4ba .. 0x4c3 gets a record {slot index, that value} (8 bytes
// from frame + kRecords) and the pointer to it is appended to the array at the frame. The array is sorted with Libc_qsort
// (4 byte elements, the comparison function at kComparator: an entry point inside C03480 / the listing's lui + addiu) and the
// entries are re-sorted in that order with Common_ReinsertSortedNodeIfAny(word +4, word +0x18, 0x4ba + rank, 0); the selected
// entry follows with the rank after the last one. v0 is that last call's result. Frame 0x80 (0xa0 on eigou-1): array at +0,
// records at +0x10 (+0x20 on eigou-1), s0..s7 and ra from +0x30 (+0x50).
uint64_t Game_RekeyCgSlotsBySortedWord_C03426(::ga2::gptr<void> self, uint64_t selected)
{
    using ::ga2::at;
    using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFrame = 0x80u, kRecords = 0x10u, kSaves = 0x30u, kSlots = 3u, kComparator = 0x1e0000u - 0x7488u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFrame = 0x80u, kRecords = 0x10u, kSaves = 0x30u, kSlots = 4u, kComparator = 0x1f0000u + 0x1218u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFrame = 0x80u, kRecords = 0x10u, kSaves = 0x30u, kSlots = 3u, kComparator = 0x1e0000u - 0x59e0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrame = 0xa0u, kRecords = 0x20u, kSaves = 0x50u, kSlots = 6u, kComparator = 0x200000u - 0x4ab0u;
#else
    constexpr uint32_t kFrame = 0x80u, kRecords = 0x10u, kSaves = 0x30u, kSlots = 4u, kComparator = 0x1f0000u + 0x1df8u;
#endif
    const auto widen = [](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(kFrame);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + kSaves + 8u * n, reg(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + kSaves + 0x40u, reg(31u));
    const uint32_t selectedOffset = static_cast<uint32_t>(selected) << 3;                 // s7
    const uint32_t selectedSlot = self.addr + selectedOffset;                            // v0 = s7 + s6
    if (at<uint32_t>(selectedSlot + 0x50u) == 0u)
        return widen(selectedSlot);
    uint32_t count = 0u;                                                                  // s4
    uint32_t record = frame.addr() + kRecords;                                            // s0
    uint32_t table = frame.addr();                                                        // s3
    for (uint32_t index = 0u; index < kSlots; ++index)                                    // s1
    {
        const uint32_t entry = at<uint32_t>(self.addr + 0x50u + 8u * index);
        if (entry == 0u || selected == index)
            continue;
        const uint32_t key = Cg_GetWord0C(gptr<void>(at<uint32_t>(entry + 4u)), gptr<void>(at<uint32_t>(entry + 0x18u)));
        if (key - 0x4bau >= 10u)
            continue;
        at<uint32_t>(table) = record;
        table += 4u;
        at<uint32_t>(record + 4u) = key;
        ++count;
        at<uint32_t>(record) = index;
        record += 8u;
    }
    Libc_qsort(frame.addr(), count, 4u, kComparator);
    uint32_t rank = 0u;                                                                   // s0
    uint32_t cursor = frame.addr();                                                       // s1
    if (static_cast<int32_t>(count) > 0)
    {
        do
        {
            const uint32_t item = at<uint32_t>(cursor);
            cursor += 4u;
            const uint32_t entry = at<uint32_t>(self.addr + 0x50u + (at<uint32_t>(item) << 3));
            (void)Common_ReinsertSortedNodeIfAny(gptr<void>(at<uint32_t>(entry + 4u)), gptr<void>(at<uint32_t>(entry + 0x18u)), rank + 0x4bau,
                                                 0u);
            ++rank;
        } while (static_cast<int32_t>(rank) < static_cast<int32_t>(count));
    }
    const uint32_t entry = at<uint32_t>(selectedSlot + 0x50u);
    return widen(Common_ReinsertSortedNodeIfAny(gptr<void>(at<uint32_t>(entry + 4u)), gptr<void>(at<uint32_t>(entry + 0x18u)), rank + 0x4bau,
                                                0u));
}

// orig zettai 0x1cabf8, mugen-1 0x1e26c8, mugen-2 0x1cc698, eigou-1 0x1ec608, eigou-2 0x1e32a8; cluster C03213
// Descriptive name (sibling of C03214, Game_LoadResIdNameVecFromIdx_C03214). Fills the vector of 0x28 byte records (begin +4, end
// +8; a fixed string t10CFixString2ZUsUs_30_ of 0x20 characters, its length halfword at +0x20 and its vtable word at +0x24) from the
// strings of a CIdxRead table: the largest id (CIdxRead_GetMaxId) is clamped to 0x200 (0x400 on mugen-1, eigou-1 and eigou-2) and
// a negative one ends the function with v0 = 1. The vector is resized to maxId + 1 records: fewer than it holds destroy the
// tail records through their vtable (the halfword at vtable + 8 is the this adjustment, the function at vtable + 0xc is called
// with (record + adjustment, 2): jalr, ga2::call) and move the end down, more are appended by Game_ResNameVecFillInsert_C06522
// from a default constructed stack string (Common_FixString30_Init), which is destroyed (C06529(.., 2)) afterwards. Then the ids 0 ..
// maxId are asked in order (GetStrPtrFromIdx with no default); record i gets the length (min(strlen, 0x1E)) at +0x20 and the
// characters with a closing 0, or length 0 and a 0 first byte when the id has no string. v0 is always 1. The original's 0x90 byte
// frame: the stack string at +0 (spill word +0x30), s0 .. s7 at +0x40 .. +0x78, ra at +0x80.
uint64_t Game_LoadNameVecFromIdx_C03213(::ga2::gptr<::ga2::types::CIdxRead> reader, ::ga2::gptr<void> vec)
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kLimit = 0x200;
#else
    constexpr int32_t kLimit = 0x400;
#endif
    const auto widen = [](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    for (unsigned n = 0; n < 8u; ++n)
        w114::save(frame, 0x40u + 8u * n, 16u + n);
    w114::save(frame, 0x80u, w114::kRa);
    int32_t last = CIdxRead_GetMaxId(reader);
    if (!(last < kLimit + 1))
        last = kLimit;
    if (last < 0)
        return 1u;
    const uint32_t wanted = static_cast<uint32_t>(last) + 1u; // s0
    Common_FixString30_Init(gptr<void>(sp));
    const uint32_t end = field<uint32_t>(vec, 8u);
    const uint32_t begin = field<uint32_t>(vec, 4u);
    const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3) * 0xcccccccdu;
    if (widen(wanted) < widen(count))
    {
        const uint32_t newEnd = begin + wanted * 0x28u; // s1
        ::ga2::store<uint32_t>(sp + 0x30u, newEnd);
        if (newEnd != end)
        {
            uint32_t record = newEnd; // s0
            do
            {
                const uint32_t table = at<uint32_t>(record + 0x24u) + 8u;
                const uint32_t function = at<uint32_t>(table + 4u);
                const uint32_t self = record + static_cast<uint32_t>(static_cast<int32_t>(static_cast<int16_t>(at<uint16_t>(table))));
                record += 0x28u;
                ::ga2::call<void(uint64_t, uint64_t)>(function, widen(self), 2u);
            } while (record != end);
        }
        field<uint32_t>(vec, 8u) = field<uint32_t>(vec, 8u) - (end - newEnd);
    }
    else
    {
        Game_ResNameVecFillInsert_C06522(vec, widen(end), widen(wanted - count), gptr<const void>(sp));
    }
    C06529(gptr<void>(sp), 2u);
    uint32_t id = 0u;     // s2
    uint32_t offset = 0u; // s5
    do
    {
        const uint32_t record = field<uint32_t>(vec, 4u) + offset; // s0
        const gptr<const char> text = CIdxRead_GetStrPtrFromIdx(reader, static_cast<int32_t>(id), gptr<const char>(0u));
        ++id;
        offset += 0x28u;
        if (text.addr == 0u)
        {
            field<uint16_t>(gptr<void>(record), 0x20u) = 0u;
            field<uint8_t>(gptr<void>(record), 0u) = 0u;
        }
        else
        {
            const uint32_t length = Libc_strlen(text);
            if (length < 0x1fu)
                field<uint16_t>(gptr<void>(record), 0x20u) = static_cast<uint16_t>(length);
            else
                field<uint16_t>(gptr<void>(record), 0x20u) = 0x1eu;
            (void)Libc_memcpy(gptr<void>(record), gptr<const void>(text.addr), field<uint16_t>(gptr<void>(record), 0x20u));
            field<uint8_t>(gptr<void>(record + field<uint16_t>(gptr<void>(record), 0x20u)), 0u) = 0u;
        }
    } while (!(last < static_cast<int32_t>(id)));
    return 1u;
}

// orig zettai 0x168ed8, mugen-1 0x1738c0, mugen-2 0x16a978, eigou-1 0x177658, eigou-2 0x1743e0; cluster C01810
// Descriptive name (the table of Game_ReleaseTableEntry_C01814: three 0x38 byte entries from self + 0x10, the first word of an
// entry is its record, the word +0x18 the priority, 0 = free). Claims an entry for the request (object, key2, priority, t0, t1,
// t2). Each of the three entries is looked at in order: an entry that is in use and whose word +0x10 equals the word +4 of
// `object` or whose word +0x14 equals key2 (an older request for the same thing) ends the function (v0 0) when its priority is not
// below `priority` (signed compare of the word with the whole register a3) and is released with
// Game_ReleaseTableEntry_C01814(self, index) otherwise; an entry that is free (or was just released) is remembered if it is the
// first one; an entry in use with a priority below `priority` and below the smallest seen so far is the replacement candidate.
// Afterwards the first free entry (else the candidate, released first; with no candidate the function ends with v0 = 0) is
// filled: +0 object, +4 1, +8 0, +0x10 the word +4 of object, +0x14 key2, +0x18 priority, +0x1c 0, +0x20 0, +0x2c t0, +0x30 t1,
// +0x34 t2; v0 is the address of the entry's word +0x20. The words of the arguments are spilled to the original's 0x70 byte frame
// (a1 at +0, a2 +4, t0 +8, t1 +0xc, t2 +0x10); s0 .. s7 at +0x20 .. +0x58, fp at +0x60, ra at +0x68.
uint64_t Game_ClaimTableEntry_C01810(uint64_t self, uint32_t object, uint32_t key2, int64_t priority, uint32_t t0, uint32_t t1, uint32_t t2)
{
    using ::ga2::at;
    const auto widen = [](uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); };
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp, object);
    ::ga2::store<uint32_t>(sp + 4u, key2);
    ::ga2::store<uint32_t>(sp + 8u, t0);
    ::ga2::store<uint32_t>(sp + 0xcu, t1);
    ::ga2::store<uint32_t>(sp + 0x10u, t2);
    for (unsigned n = 0; n < 8u; ++n)
        ::ga2::store<uint64_t>(sp + 0x20u + 8u * n, reg(16u + n));
    ::ga2::store<uint64_t>(sp + 0x60u, reg(30u));
    ::ga2::store<uint64_t>(sp + 0x68u, reg(31u));
    const uint32_t base = static_cast<uint32_t>(self);
    int32_t lowest = 0x7fffffff; // s7
    int32_t free = -1;           // s5
    int32_t candidate = -1;      // fp
    for (int32_t index = 0; index < 3; ++index)
    {
        const uint32_t offset = static_cast<uint32_t>(index) * 0x38u;
        const uint32_t entry = base + 0x10u + offset;
        uint32_t record = at<uint32_t>(entry);
        if (record != 0u)
        {
            if (at<uint32_t>(entry + 0x10u) == at<uint32_t>(object + 4u) || at<uint32_t>(entry + 0x14u) == key2)
            {
                if (!(static_cast<int64_t>(static_cast<int32_t>(at<uint32_t>(base + 0x28u + offset))) < priority))
                    return 0u;
                (void)Game_ReleaseTableEntry_C01814(self, index);
                record = at<uint32_t>(entry);
            }
        }
        if (record != 0u)
        {
            const int32_t entryPriority = static_cast<int32_t>(at<uint32_t>(base + 0x28u + offset));
            if (static_cast<int64_t>(entryPriority) < priority && entryPriority < lowest)
            {
                lowest = entryPriority;
                candidate = index;
            }
        }
        else if (free < 0)
            free = index;
    }
    int32_t chosen = free;
    if (free < 0)
    {
        if (candidate < 0)
            return 0u;
        (void)Game_ReleaseTableEntry_C01814(self, candidate);
        chosen = candidate;
    }
    const uint32_t entry = base + 0x10u + static_cast<uint32_t>(chosen) * 0x38u;
    at<uint32_t>(entry + 8u) = 0u;
    at<uint32_t>(entry + 4u) = 1u;
    at<uint32_t>(entry + 0x10u) = at<uint32_t>(object + 4u);
    at<uint32_t>(entry + 0x14u) = key2;
    at<uint32_t>(entry + 0x18u) = static_cast<uint32_t>(priority);
    at<uint32_t>(entry + 0x1cu) = 0u;
    at<uint32_t>(entry) = object;
    at<uint32_t>(entry + 0x2cu) = t0;
    at<uint32_t>(entry + 0x30u) = t1;
    at<uint32_t>(entry + 0x20u) = 0u;
    at<uint32_t>(entry + 0x34u) = t2;
    return widen(entry + 0x20u);
}

GA2_END_DISC_NS
