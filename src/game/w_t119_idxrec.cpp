// t119, game: C01803, the loader of a vector of 0x20 byte records (0x24 on eigou-1) from two sections of a CIdxRead table: the
// record count and the per-record int lists and names come from the reader, the second ints of the records are looked up in an int
// keyed tree, the names are copied into one new buffer. The vector is the triple (+8 owner word, +0xC first, +0x10 end) at
// self + 8 handled by C06404 (insert counted copies of a record). Descriptive name (no symbol); every layout number that differs
// between the discs is taken from that disc's listing (zettai, mugen-1, mugen-2 and eigou-2 share one code, eigou-1 differs).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t119.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

namespace
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrameSize = 0xF0u, kSaves = 0xA0u, kStride = 0x24u;
    constexpr uint32_t kNewEnd = 0x30u, kInts = 0x40u, kIter = 0x60u, kLocalA = 0x70u, kLocalB = 0x80u, kTotal = 0x90u;
    constexpr uint32_t kStringField = 0x18u, kLookupField = 0x14u;
#else
    constexpr uint32_t kFrameSize = 0xE0u, kSaves = 0x90u, kStride = 0x20u;
    constexpr uint32_t kNewEnd = 0x20u, kInts = 0x30u, kIter = 0x50u, kLocalA = 0x60u, kLocalB = 0x70u, kTotal = 0x80u;
    constexpr uint32_t kStringField = 0x1Cu, kLookupField = 0x18u;
#endif
    int32_t i32at(uint32_t address) { return at<int32_t>(address); }
}

// orig zettai 0x001682e8, mugen-1 0x00172cd0, mugen-2 0x00169d88, eigou-1 0x001769c8, eigou-2 0x001737f0; cluster C01803
// Descriptive name. self+0 gets the int of the key kData_Str_C01803_A (default 0); count = the int of the key kData_Str_C01803_B
// (default 0). The 0x20 (0x24) byte block at sp + 0 is cleared and serves as the record to copy. With count below the size of the
// vector (compared as unsigned 64 bit registers, the size from the pointer difference), the end pointer is moved down by
// (size - count) records (no destructor work is left in the original's loop); otherwise C06404(self + 8, end, count - size,
// block) appends the zero records. Then, for each record i < count (signed 64 bit test): the seven ints of the key with id i
// (C00241 into sp + kInts) fill the fields (bytes / halfword / words, see the stores), the name of the key id i + count
// (C00262, default 0) adds its length + 1 to the total at sp + kTotal, the link field is cleared, and a non-negative word at +8
// is looked up in the int tree (a2): the lookup field gets the word +0x14 of the node found (of the node at +8 of the tree's header
// when none is, as the listing does), a negative one leaves it 0. With a positive total a buffer of that size is allocated
// (C00061, stored in self + 4) and every name present is copied behind the previous one (the record's string pointer field is
// its address). The original's frame is kFrameSize bytes (s0 .. s7 from kSaves, fp, ra) and stores the locals the listing stores.
void Game_LoadIdxRecordVector_C01803(gptr<void> self, gptr<CIdxRead> reader, gptr<void> tree)
{
    ::ga2::GuestFrame frame(kFrameSize);
    const uint32_t sp = frame.addr();
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, kSaves + 8u * i, 16u + i);
    w114::save(frame, kSaves + 0x40u, 30u);
    w114::save(frame, kSaves + 0x48u, w114::kRa);
    const uint32_t vector = self.addr + 8u; // s5
    field<int32_t>(self, 0) = CIdxRead_GetIntFromKey(reader, gptr<const char>(kData_Str_C01803_A_t119), 0);
    const int64_t count = CIdxRead_GetIntFromKey(reader, gptr<const char>(kData_Str_C01803_B_t119), 0); // s4, sign-extended
    (void)Libc_memset(gptr<void>(sp), 0, kStride);
    const uint32_t end = at<uint32_t>(vector + 8u);   // a1
    const uint32_t begin = at<uint32_t>(vector + 4u); // a0
#if GA2_DISC_IS(EIGOU_1)
    // (end - begin) >> 2 times 0x38E38E39 (the low word of the product): the number of 0x24 byte records
    const int32_t size = static_cast<int32_t>(static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2) * 0x38E38E39u);
#else
    const int32_t size = static_cast<int32_t>(end - begin) >> 5;
#endif
    at<int32_t>(sp + kTotal) = 0; // the delay slot of the size test
    if (static_cast<uint64_t>(count) < static_cast<uint64_t>(static_cast<int64_t>(size)))
    {
        const uint32_t newEnd = begin + static_cast<uint32_t>(count) * kStride;
        at<uint32_t>(sp + kNewEnd) = newEnd;
        // the original's loop over the removed records only advances a register; the end moves down by the removed bytes
        const uint32_t current = at<uint32_t>(vector + 8u);
        at<uint32_t>(vector + 8u) = current - (end - newEnd);
    }
    else
    {
        const uint64_t more = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(count) - static_cast<uint32_t>(size))));
        C06404(gptr<void>(vector), gptr<void>(end), more, gptr<const void>(sp));
    }
    if (count > 0)
    {
        int32_t index = 0;   // s2
        uint32_t offset = 0; // s0: the record's byte offset
        do
        {
            (void)CIdxRead_GetIntsFromIdx(reader, index, gptr<int32_t>(sp + kInts), 7);
            const int32_t nameId = static_cast<int32_t>(static_cast<uint32_t>(index) + static_cast<uint32_t>(count));
            const gptr<const char> name = CIdxRead_GetStrPtrFromIdx(reader, nameId, gptr<const char>(0u));
            if (name.addr != 0u)
            {
                const uint32_t length = Libc_strlen(name);
                at<int32_t>(sp + kTotal) = static_cast<int32_t>(static_cast<uint32_t>(at<int32_t>(sp + kTotal)) + length + 1u);
            }
            index += 1;
            uint32_t record = at<uint32_t>(vector + 4u) + offset;
#if GA2_DISC_IS(EIGOU_1)
            at<uint8_t>(record + 0x1Fu) = at<uint8_t>(sp + kInts);
            record = at<uint32_t>(vector + 4u) + offset;
            at<uint8_t>(record + 0x20u) = at<uint8_t>(sp + kInts + 4u);
            record = at<uint32_t>(vector + 4u) + offset;
            at<uint32_t>(record + 4u) = at<uint32_t>(sp + kInts + 8u);
            at<uint32_t>(record + 8u) = at<uint32_t>(sp + kInts + 0xCu);
            at<uint8_t>(record + 0x1Eu) = at<uint8_t>(sp + kInts + 0x10u);
            record = at<uint32_t>(vector + 4u) + offset;
            const uint16_t half = at<uint16_t>(sp + kInts + 0x14u);
            const uint32_t first = at<uint32_t>(sp + kInts + 0x18u);
            const int32_t key = i32at(record + 8u);
            at<uint16_t>(record + 0x1Cu) = half;
            at<uint32_t>(record) = first;
            at<uint32_t>(record + 0x18u) = 0u;
            at<uint32_t>(record + 0x10u) = 0u; // the delay slot of the sign test
#else
            at<uint8_t>(record + 0xEu) = at<uint8_t>(sp + kInts);
            record = at<uint32_t>(vector + 4u) + offset;
            at<uint8_t>(record + 0xFu) = at<uint8_t>(sp + kInts + 4u);
            record = at<uint32_t>(vector + 4u) + offset;
            at<uint32_t>(record + 4u) = at<uint32_t>(sp + kInts + 8u);
            at<uint32_t>(record + 8u) = at<uint32_t>(sp + kInts + 0xCu);
            at<uint8_t>(record + 0xCu) = at<uint8_t>(sp + kInts + 0x10u);
            record = at<uint32_t>(vector + 4u) + offset;
            at<uint8_t>(record + 0xDu) = at<uint8_t>(sp + kInts + 0x14u);
            record = at<uint32_t>(vector + 4u) + offset;
            const uint32_t first = at<uint32_t>(sp + kInts + 0x18u);
            const int32_t key = i32at(record + 8u);
            at<uint32_t>(record) = first;
            at<uint32_t>(record + 0x1Cu) = 0u;
            at<uint32_t>(record + 0x14u) = 0u; // the delay slot of the sign test
#endif
            if (key < 0)
            {
                at<uint32_t>(record + kLookupField) = 0u;
            }
            else
            {
                (void)Game_IntMapFind_C06405(gptr<void>(sp + kIter), tree, gptr<const int32_t>(record + 8u));
                const uint32_t header = at<uint32_t>(tree.addr + 4u); // v0
                at<uint32_t>(sp + kLocalA) = header;
                const uint32_t found = at<uint32_t>(sp + kIter);
                if (found == header)
                {
                    const uint32_t first_node = at<uint32_t>(header + 8u);
                    const uint32_t target = at<uint32_t>(vector + 4u) + offset;
                    const uint32_t data = at<uint32_t>(first_node + 0x14u);
                    at<uint32_t>(sp + kLocalB) = first_node;
                    at<uint32_t>(target + kLookupField) = data;
                }
                else
                {
                    const uint32_t target = at<uint32_t>(vector + 4u) + offset;
                    at<uint32_t>(target + kLookupField) = at<uint32_t>(found + 0x14u);
                }
            }
            offset += kStride;
        } while (static_cast<int64_t>(index) < count);
    }
    const int32_t total = at<int32_t>(sp + kTotal);
    if (total > 0)
    {
        const uint32_t buffer = C00061(static_cast<uint64_t>(static_cast<int64_t>(total))).addr;
        at<uint32_t>(self.addr + 4u) = buffer;
        if (count > 0)
        {
            int32_t index = 0;
            uint32_t used = 0u; // s3
            uint32_t offset = 0u;
            do
            {
                const int32_t nameId = static_cast<int32_t>(static_cast<uint32_t>(index) + static_cast<uint32_t>(count));
                const gptr<const char> name = CIdxRead_GetStrPtrFromIdx(reader, nameId, gptr<const char>(0u));
                if (name.addr != 0u)
                {
                    const uint32_t length = Libc_strlen(name);
                    (void)Libc_memcpy(gptr<void>(at<uint32_t>(self.addr + 4u) + used), gptr<const void>(name.addr), length + 1u);
                    const uint32_t record = at<uint32_t>(vector + 4u) + offset;
                    const uint32_t where = at<uint32_t>(self.addr + 4u) + used;
                    at<uint32_t>(record + kStringField) = where;
                    used = used + length + 1u;
                }
                index += 1;
                offset += kStride;
            } while (static_cast<int64_t>(index) < count);
        }
    }
}
GA2_END_DISC_NS
