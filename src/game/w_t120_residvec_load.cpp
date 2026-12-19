// Wave t120, game: C03214, the loader of the container Game_ResIdNameVecFillInsert_C06523 serves (w_t113_resid_vec.cpp): a vector of
// 0x2C byte records (a word, the id, at +0 and a fixed string t10CFixString2ZUsUs_30_ at +4) filled from the keys of the open
// section of a CIdxRead table. No symbols, so the name is descriptive. The code of zettai and mugen-2 ends after the loop; mugen-1,
// eigou-1 and eigou-2 count the records that got a string and end with two checks that call CIdxRead_OpenSection(reader, the
// string behind kData_Ptr_Section_t120) (the Ghidra label of that pointer variable is PTR_s_BASIC_002e9f88). Every number that
// differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;

    constexpr uint32_t kInverse = 0xBA2E8BA3u; // the modular inverse of 11 (the record is 4 * 11 bytes)

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    // SRA by 2 of a byte difference and the multiplication (low word) by the inverse: the record count (a word, sign-extended in its register)
    uint32_t elements(uint32_t byteDifference) { return static_cast<uint32_t>(static_cast<int32_t>(byteDifference) >> 2) * kInverse; }
    // the sll / addu / sll / subu / sll chain that multiplies by the record size (32 bit wrap)
    uint32_t bytesOf(uint32_t records) { return records * 0x2Cu; }
}

// orig zettai 0x001cadb8, mugen-1 0x001e2888, mugen-2 0x001cc858, eigou-1 0x001ec7c8, eigou-2 0x001e3468; cluster C03214
// Descriptive name: resizes the vector (begin +4, end +8) to the key count of the open section of `reader`
// (CIdxRead_GetKeyCount, unsigned compare against the sign-extended record count): fewer records than before destroy the
// tail strings (C06529(record + 4, 2)) and move the end down, otherwise Game_ResIdNameVecFillInsert_C06523 appends the missing
// ones copied from a stack record whose word +0 is not written (stack garbage) and whose string is the default constructed
// (Common_FixString30_Init) one; that string is destroyed (C06529(.., 2)) afterwards. Then, with the largest id of the section
// (CIdxRead_GetMaxId) not below 0, the ids 0 .. maxId are asked in order (CIdxRead_GetStrPtrFromIdx with no default); for each
// string found the next record gets the id at +0, the length (min(strlen, 0x1E)) at +0x24 and the characters with a closing 0
// at +4. mugen-1, eigou-1 and eigou-2 count those records and, when the largest id is above 0xFFFF, and again when the count is
// not the key count, call CIdxRead_OpenSection(reader, the string pointer variable's word). The original's 0x90 byte frame: the
// stack record at +0 (string at +4, spill word at +0x30), s0 .. s7 at +0x40 .. +0x78, fp at +0x80 and ra at +0x88.
void Game_LoadResIdNameVecFromIdx_C03214(gptr<CIdxRead> reader, gptr<void> vec)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x40, 16u);
    w114::save(frame, 0x48, 17u);
    w114::save(frame, 0x50, 18u);
    w114::save(frame, 0x58, 19u);
    w114::save(frame, 0x60, 20u);
    w114::save(frame, 0x68, 21u);
    w114::save(frame, 0x70, 22u);
    w114::save(frame, 0x78, 23u);
    w114::save(frame, 0x80, 30u);
    w114::save(frame, 0x88, w114::kRa);
    const int32_t keyCount = CIdxRead_GetKeyCount(reader);
    const int32_t maxId = CIdxRead_GetMaxId(reader);
    Common_FixString30_Init(gptr<void>(sp + 4u));
    const uint32_t end = field<uint32_t>(vec, 8u);
    const uint32_t begin = field<uint32_t>(vec, 4u);
    const uint32_t current = elements(end - begin);
    if (widen(static_cast<uint32_t>(keyCount)) < widen(current))
    {
        // shrink: the records from key count up are destroyed and the end moves down
        const uint32_t newEnd = begin + bytesOf(static_cast<uint32_t>(keyCount));
        ::ga2::store<uint32_t>(sp + 0x30u, newEnd);
        uint32_t last = end; // a2 of the listing: the end before the destructors
        if (newEnd != end)
        {
            uint32_t record = newEnd;
            do
            {
                const uint32_t target = record + 4u;
                record += 0x2Cu;
                C06529(gptr<void>(target), 2u);
            } while (record != end);
            last = field<uint32_t>(vec, 8u);
        }
        field<uint32_t>(vec, 8u) = last - (end - newEnd);
    }
    else
    {
        Game_ResIdNameVecFillInsert_C06523(vec, widen(end), widen(static_cast<uint32_t>(keyCount) - current), gptr<const void>(sp));
    }
    C06529(gptr<void>(sp + 4u), 2u);
    uint32_t added = 0u; // s6 on mugen-1, eigou-1 and eigou-2
    if (maxId >= 0)
    {
        uint32_t offset = bytesOf(0u); // s2: the offset of the next record, from the counter that is 0 here
        int32_t id = 0;                // s3
        do
        {
            const gptr<const char> text = CIdxRead_GetStrPtrFromIdx(reader, id, gptr<const char>(0u));
            if (text.addr != 0u)
            {
                const uint32_t record = field<uint32_t>(vec, 4u) + offset;
                offset += 0x2Cu;
                field<int32_t>(gptr<void>(record), 0u) = id;
                const uint32_t string = record + 4u;
                const uint32_t length = Libc_strlen(text);
                if (length < 0x1Fu)
                    field<uint16_t>(gptr<void>(string), 0x20u) = static_cast<uint16_t>(length);
                else
                    field<uint16_t>(gptr<void>(string), 0x20u) = 0x1Eu;
                added = added + 1u;
                (void)Libc_memcpy(gptr<void>(string), gptr<const void>(text.addr), field<uint16_t>(gptr<void>(string), 0x20u));
                field<uint8_t>(gptr<void>(string + field<uint16_t>(gptr<void>(string), 0x20u)), 0u) = 0u;
            }
            id = id + 1;
        } while (!(maxId < id));
    }
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    if (0xFFFF < maxId)
        (void)CIdxRead_OpenSection(reader, gptr<const char>(at<uint32_t>(kData_Ptr_Section_t120)));
    if (static_cast<int32_t>(added) != keyCount)
        (void)CIdxRead_OpenSection(reader, gptr<const char>(at<uint32_t>(kData_Ptr_Section_t120)));
#endif
}

GA2_END_DISC_NS
