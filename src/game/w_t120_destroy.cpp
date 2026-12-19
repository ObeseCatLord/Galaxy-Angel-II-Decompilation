// Wave t120, game: the destructors C03211 and C03216 of two objects that own vectors of string records of the repalloc
// containers (file string common/repalloc.h, heap kData_Heap_2b6420_t120). Same shape as the end of Game_DestroyRecordVectorObject_C04104
// (w_t70_tree.cpp); the records of these vectors are destroyed through the vtable word of each element (a jalr: ga2::call) or by
// the stock string destructor C06529(.., 2). No symbols, so the names are descriptive. Every number that differs between the
// discs is taken from that disc's instruction listing (only the data addresses do).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // The register save of the shared 0x40 byte frame of both destructors: s0 at +0x10 .. s4 at +0x30, ra at +0x38 (+0 holds the
    // vector's begin word, stored later).
    void saveDestructorRegisters(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x10, w114::kS0);
        w114::save(frame, 0x18, w114::kS1);
        w114::save(frame, 0x20, w114::kS2);
        w114::save(frame, 0x28, w114::kS3);
        w114::save(frame, 0x30, w114::kS4);
        w114::save(frame, 0x38, w114::kRa);
    }

    // lw into a 64-bit register / addiu result: the sign-extended word.
    uint64_t sext(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The release of a vector's element buffer: the buffer (word +4 of the vector header, read again) goes back to the heap when
    // it is not 0.
    void releaseBuffer(uint32_t vector)
    {
        const uint32_t current = at<uint32_t>(vector + 4u);
        if (current != 0u)
            (void)C00024(gptr<void>(kData_Heap_2b6420_t120), gptr<void>(current), kData_Str_2e43d0_t120, 0x86u);
    }

    // do { C06529(record + 4, 2); record += 0x2C; } while (record != end) over [begin, end) of 0x2C byte records.
    void destroyStringRecords(uint32_t begin, uint32_t end)
    {
        if (begin == end)
            return;
        uint32_t cursor = begin;
        do
        {
            C06529(gptr<void>(cursor + 4u), 2u);
            cursor += 0x2Cu;
        } while (cursor != end);
    }
}

// orig zettai 0x001caa00, mugen-1 0x001e24d0, mugen-2 0x001cc4a0, eigou-1 0x001ec410, eigou-2 0x001e30b0; cluster C03211
// descriptive name: destructor of an object (a string of the stock class t10CFixString2ZUsUs_30_ at +0) that owns a vector header
// at +0x28 (begin word +0x2c, end word +0x30) of 0x28 byte elements, each with a vtable word at +0x24. Every element is destroyed
// through the entry at vtable + 8 (halfword this-adjustment at +0, function at +4; ga2::call with (element + adjustment, 2), the
// vtable read from the element just before its call). The element buffer (word +0x2c read again) goes back to the repalloc heap
// through C00024(heap, buffer, file string, 0x86) when it is not 0; then C06529(self, 2) runs on the object itself, and when bit 0 of
// flags is set the object is released through C00060 (its result is returned, otherwise 0). Frame 0x40: the begin word at +0, s0 at
// +0x10 .. s4 at +0x30, ra at +0x38.
uint64_t Game_DestroyElementVectorObject_C03211(gptr<void> self, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x40u);
    saveDestructorRegisters(frame);
    const uint32_t vector = self.addr + 0x28u; // s2
    const uint32_t begin = at<uint32_t>(vector + 4u);
    const uint32_t end = at<uint32_t>(vector + 8u);
    ::ga2::store<uint32_t>(frame.addr(), begin);
    if (begin != end)
    {
        uint32_t element = begin;
        do
        {
            const uint32_t table = at<uint32_t>(element + 0x24u) + 8u;
            const uint32_t thisPointer = element + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
            const uint32_t function = at<uint32_t>(table + 4u);
            const uint32_t next = element + 0x28u;
            ::ga2::call<void(gptr<void>, int32_t)>(function, gptr<void>(thisPointer), 2);
            element = next;
        } while (element != end);
    }
    releaseBuffer(vector);
    C06529(self, 2u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

// orig zettai 0x001cb000, mugen-1 0x001e2b08, mugen-2 0x001ccaa0, eigou-1 0x001eca48, eigou-2 0x001e36e8; cluster C03216
// descriptive name: destructor of an object with two vector headers: at +0x150 and at +0x140 (begin word +4, end word +8 of each)
// of 0x2C byte records whose string at +4 is destroyed by C06529(record + 4, 2), the record buffer going back to the repalloc
// heap through C00024(heap, buffer, file string, 0x86) when it is not 0. Then, when the object pointer is not 0 (the whole
// register), the eight 0x28 byte elements that precede the second vector header (self + 0 .. +0x140) are destroyed from the last
// to the first through the entry at vtable + 8 of each (the vtable word at +0x24; halfword this-adjustment at +0, function at +4;
// ga2::call with (element + adjustment, 2)); the loop ends after the call whose element pointer equals the object register.
// With bit 0 of flags set the object is released through C00060 (its result is returned, otherwise 0). Frame 0x40: the begin
// word of the vector just handled at +0, s0 at +0x10 .. s4 at +0x30, ra at +0x38.
uint64_t Game_DestroyTwoRecordVectorsObject_C03216(uint64_t self, uint64_t flags)
{
    ::ga2::GuestFrame frame(0x40u);
    saveDestructorRegisters(frame);
    const uint32_t object = static_cast<uint32_t>(self);
    uint32_t vector = object + 0x150u; // s2
    for (unsigned pass = 0; pass < 2u; ++pass)
    {
        const uint32_t begin = at<uint32_t>(vector + 4u);
        const uint32_t end = at<uint32_t>(vector + 8u);
        ::ga2::store<uint32_t>(frame.addr(), begin);
        destroyStringRecords(begin, end);
        releaseBuffer(vector);
        if (pass == 0u)
            vector = object + 0x140u;
    }
    if (self != 0u)
    {
        uint64_t element = sext(vector); // s0 = s2 (the delay slot of the test of s3)
        if (self != element)
        {
            element = sext(static_cast<uint32_t>(element) - 0x28u);
            for (;;)
            {
                const uint32_t current = static_cast<uint32_t>(element);
                const uint32_t table = at<uint32_t>(current + 0x24u) + 8u;
                const uint32_t thisPointer = current + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
                const uint32_t function = at<uint32_t>(table + 4u);
                ::ga2::call<void(gptr<void>, int32_t)>(function, gptr<void>(thisPointer), 2);
                const bool again = self != element; // the bne reads s0 before its delay slot decrements it
                element = sext(current - 0x28u);
                if (!again)
                    break;
            }
        }
    }
    if ((flags & 1u) != 0u)
        return C00060(gptr<void>(object));
    return 0u;
}

GA2_END_DISC_NS
