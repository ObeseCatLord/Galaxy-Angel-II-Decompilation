// t41: small functions of the game proper: the record push of the RA_CommonWeapon vector and a large-object reset with a cleared
// vector member. Names are descriptive (no symbols); every number that differs between the discs is taken from that disc's
// instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t41.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2) // the callee exists on the other discs only
// orig mugen-1 0x0017c278, eigou-1 0x00180088, eigou-2 0x0017cd98; cluster C01948
// Appends the 0x18 byte record (a1, 0, a2, <stack word +0xc as the original leaves it>, 0, 0) to the vector at +0x3a8 (+0x3d8 on
// eigou-1) of self (finish word at +8, capacity end at +0xc): when the vector is full Game_CommonWeaponVectorInsert_C06440 inserts
// it at the finish (the record is passed in the original's frame), otherwise a non-null finish receives the record and the finish
// word becomes its current value + 0x18 (0x18 for a null finish).
void Game_CommonWeaponVectorPush_C01948(gptr<void> self, uint32_t a1, uint32_t a2)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0x3D8;
#else
    constexpr uint32_t kVector = 0x3A8;
#endif
    const gptr<void> vector(self.addr + kVector);
    ::ga2::GuestFrame frame(0x30);
    const gptr<void> record(frame.addr());
    field<uint32_t>(record, 0) = a1;
    field<uint32_t>(record, 0x10) = 0u;
    const uint32_t finish = field<uint32_t>(vector, 8);
    const uint32_t end = field<uint32_t>(vector, 0xC);
    field<uint32_t>(record, 8) = a2;
    field<uint32_t>(record, 4) = 0u;
    field<uint32_t>(record, 0x14) = 0u;
    if (finish == end)
    {
        Game_CommonWeaponVectorInsert_C06440(vector, gptr<void>(finish), gptr<const void>(frame.addr()));
        return;
    }
    uint32_t newFinish = finish;
    if (finish != 0u)
    {
        // three unaligned doublewords (LDL/LDR, SDL/SDR)
        const uint64_t d0 = field<uint64_t>(record, 0);
        const uint64_t d1 = field<uint64_t>(record, 8);
        const uint64_t d2 = field<uint64_t>(record, 0x10);
        field<uint64_t>(gptr<void>(finish), 0) = d0;
        field<uint64_t>(gptr<void>(finish), 8) = d1;
        field<uint64_t>(gptr<void>(finish), 0x10) = d2;
        newFinish = field<uint32_t>(vector, 8);
    }
    field<uint32_t>(vector, 8) = newFinish + 0x18u;
}
#endif

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2) // the callee exists on the other discs only
// orig mugen-1 0x00188348, eigou-1 0x0018d260, eigou-2 0x00188e68; cluster C02131
// Resets the large object (Game_ResetLargeObject_C01917), then stores vf0 = (0, 0, 0, 1) at +0xb60 (+0xc60 on eigou-1) and clears
// the word at +0xa54 (+0xb54 on eigou-1).
void Game_ResetLargeObjectAndClear_C02131(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVector = 0xC60, kWord = 0xB54;
#else
    constexpr uint32_t kVector = 0xB60, kWord = 0xA54;
#endif
    Game_ResetLargeObject_C01917(self);
    ::ga2::vu0::sqc2(self.addr + kVector, ::ga2::vu0::reg(0));
    field<uint32_t>(self, kWord) = 0u;
}
#endif

// orig zettai 0x001dbda8, mugen-1 0x001f4448, mugen-2 0x001dd850, eigou-1 0x001fe780, eigou-2 0x001f5028; cluster C03530
// Releases the pool node held at +0xac (Common_ReleasePoolNode_C00195) and clears the word; nothing happens when it is zero.
void Game_ReleasePoolNodeAtAC_C03530(gptr<void> self)
{
    const int32_t node = field<int32_t>(self, 0xAC);
    if (node == 0)
        return;
    Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(node)));
    field<uint32_t>(self, 0xAC) = 0u;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) // the callee exists on these discs only
// orig zettai 0x00171810, mugen-2 0x001732b0; cluster C06850
// As Game_CommonWeaponVectorPush_C01948 for the 0x14 byte record (a1, 0, a2, <stack word +0xc>, 0) of the vector at +0x354 (insert:
// Game_CommonWeaponVectorInsert_C07278).
void Game_CommonWeaponVectorPush_C06850(gptr<void> self, uint32_t a1, uint32_t a2)
{
    const gptr<void> vector(self.addr + 0x354u);
    ::ga2::GuestFrame frame(0x30);
    const gptr<void> record(frame.addr());
    field<uint32_t>(record, 0) = a1;
    field<uint32_t>(record, 8) = a2;
    const uint32_t finish = field<uint32_t>(vector, 8);
    const uint32_t end = field<uint32_t>(vector, 0xC);
    field<uint32_t>(record, 0x10) = 0u;
    field<uint32_t>(record, 4) = 0u;
    if (finish == end)
    {
        Game_CommonWeaponVectorInsert_C07278(vector, gptr<void>(finish), gptr<const void>(frame.addr()));
        return;
    }
    uint32_t newFinish = finish;
    if (finish != 0u)
    {
        const uint64_t d0 = field<uint64_t>(record, 0);
        const uint64_t d1 = field<uint64_t>(record, 8);
        const uint32_t w4 = field<uint32_t>(record, 0x10);
        field<uint64_t>(gptr<void>(finish), 0) = d0;
        field<uint64_t>(gptr<void>(finish), 8) = d1;
        field<uint32_t>(gptr<void>(finish), 0x10) = w4;
        newFinish = field<uint32_t>(vector, 8);
    }
    field<uint32_t>(vector, 8) = newFinish + 0x14u;
}
#endif

// orig zettai 0x001f0ec8, mugen-1 0x0020a2f0, mugen-2 0x001f2980, eigou-1 0x00216918, eigou-2 0x0020b050; cluster C03887
// Destroys the object holding a record vector at +0x1614 (begin) / +0x1618 (end) of 0x60 byte records: the list at +0x1640 is released
// first (Game_ReleaseListAt1640_C03899), the records are walked (their destructors are empty), the buffer is released through C00024
// (default heap, the source file name, line 0x86) and, when bit 0 of flags is set, the object itself through C00060.
void Game_DestroyRecordVector_C03887(gptr<void> self, uint32_t flags)
{
    Game_ReleaseListAt1640_C03899(self);
    const uint32_t end = field<uint32_t>(self, 0x1618);
    const uint32_t begin = field<uint32_t>(self, 0x1614);
    if (begin != end)
    {
        uint32_t walk = begin;
        do
        {
            walk += 0x60u; // the destructor of a record is empty: only the pointer moves
        } while (walk != end);
    }
    if (begin != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(begin), kData_Str_C03887, 0x86u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x00205640, mugen-1 0x0021ed70, mugen-2 0x002070e8, eigou-1 0x0022ba28, eigou-2 0x0021fde0; cluster C04191
// Destroys the object holding a vector (begin +4, end +8) of 0x10 byte records that each own a vector (+4 begin, +8 end) of 0x2a byte
// elements (empty destructors: only the pointer walks): every non-null inner buffer and then the non-null outer buffer is released
// through C00024 (default heap, the source file name, line 0x86); when bit 0 of flags is set the object itself goes through C00060.
void Game_DestroyNestedVector_C04191(gptr<void> self, uint32_t flags)
{
    const uint32_t end = field<uint32_t>(self, 8);
    const uint32_t begin = field<uint32_t>(self, 4);
    if (begin != end)
    {
        uint32_t record = begin;
        do
        {
            const uint32_t innerBegin = field<uint32_t>(gptr<void>(record), 4);
            const uint32_t innerEnd = field<uint32_t>(gptr<void>(record), 8);
            if (innerBegin != innerEnd)
            {
                uint32_t walk = innerBegin;
                do
                {
                    walk += 0x2Au; // the destructor of an element is empty: only the pointer moves
                } while (walk != innerEnd);
            }
            const uint32_t buffer = field<uint32_t>(gptr<void>(record), 4);
            if (buffer != 0u)
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(buffer), kData_Str_C04191, 0x86u);
            record += 0x10u;
        } while (record != end);
    }
    const uint32_t outer = field<uint32_t>(self, 4);
    if (outer != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(outer), kData_Str_C04191, 0x86u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
