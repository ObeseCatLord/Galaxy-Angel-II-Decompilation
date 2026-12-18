// Wave t113, game: vector<record>::insert(position, count, value) (the _M_fill_insert of the program's STL) of the container whose
// allocation tag is the string RA_ResIdNameVec (PTR_s_RA_ResIdNameVec_002cd994, the name C00022 is given) and file string
// common/repalloc.h. The record is 0x2C bytes: a word at +0 and a CFixString<30> (t10CFixString2ZUsUs_30_) at +4 (characters, the
// 16 bit length at +0x24, the vtable word at +0x28). The vector is the triple begin +4, end +8, capacity +0xC of the object.
// Same shape as Game_TTItemFillInsert_C06629 (w_t67_ttitem_fill_insert.cpp), whose fixStringCopy helper is repeated here.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t113.h"
#include "ga2/data_addr_wave_t84.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    constexpr uint32_t kRecord = 0x2Cu;
    constexpr uint32_t kInverse = 0xBA2E8BA3u; // the modular inverse of 11 (the record is 4 * 11 bytes)

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t rd(uint32_t a) { return field<uint32_t>(gptr<void>(a), 0u); }
    void wr(uint32_t a, uint32_t v) { field<uint32_t>(gptr<void>(a), 0u) = v; }

    // SRA by 2 of a byte difference and the multiplication (low word) by the inverse: the element count (a word, sign-extended in its register)
    uint32_t elements(uint32_t byteDifference) { return static_cast<uint32_t>(static_cast<int32_t>(byteDifference) >> 2) * kInverse; }
    // the sll / subu / addu chain that multiplies by the record size (32 bit wrap)
    uint32_t bytesOf(uint32_t records) { return records * kRecord; }

    // The call of Common_FixString30_Copy (C06534): that native takes its two pointers from a0/a1 of the native-call context and
    // keeps its own frame below the context's sp (the GuestFrame of the caller). It leaves pc at the return address; the pc state
    // of the caller is put back.
    void fixStringCopy(uint32_t dst, uint32_t src)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t pc = ctx->pc, branch = ctx->branch_pc;
        const bool slot = ctx->in_delay_slot;
        ::ga2::abi::setScalarReg(ctx->r[4], widen(dst));
        ::ga2::abi::setScalarReg(ctx->r[5], widen(src));
        Common_FixString30_Copy(gptr<void>(dst), gptr<const void>(src));
        ctx = ::ga2::g_env.ctx;
        ctx->pc = pc;
        ctx->branch_pc = branch;
        ctx->in_delay_slot = slot;
    }
}

// orig zettai 0x00290fd0, mugen-1 0x002ad480, mugen-2 0x00292ae0, eigou-1 0x002bb4c8, eigou-2 0x002ae500; cluster C06523
// Descriptive name (allocation tag RA_ResIdNameVec): vector<record>::insert(position, count, value). count is a whole 64 bit
// register: zero does nothing and the room test is unsigned against the sign-extended free room, so a bit above 31 sends the call to
// the growing path (the low word is then the number of copies). position is passed on to C06538 as a whole register.
//  - Room for count records: the value is copy-constructed into a stack temporary (word +0, then C06534 on the string); with more
//    records after position than count (compared as sign-extended words) the last count records are copy-constructed behind the end
//    (C06539), the end moves up by count records, the records before them move up by assignment (word, string by length + 1 bytes, length;
//    backward loop) and [position, position + count) is filled from the temporary (C06538); otherwise count - after copies are
//    constructed at the end (C06540), the end moves by that many records, the old tail is copy-constructed behind them (C06539), the end
//    moves by the old tail's size (the byte difference with its low two bits cleared) and the old tail range is filled from the temporary.
//    The temporary's string gets length 0 and a 0 first character.
//  - Otherwise a block of size + (size < count ? count : size) records is allocated through C00022 (none when that length is zero), the
//    records before position are copy-constructed there (C06539), then the copies of the caller's value (C06540) and the tail (C06539);
//    the old records get length 0 and a 0 first character, the old block is released through C00024 (when there is one) and the triple
//    stored (end, begin, capacity).
// The original's 0xA0 byte frame: count's low word at +0, the temporary record at +0x10 (string at +0x14, length +0x34), cleanup words
// at +0x40 and +0x44, the callee-saved s0..s7 at +0x50.., fp +0x90 and ra +0x98 (the dead words are written as the listing writes them).
void Game_ResIdNameVecFillInsert_C06523(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0xA0u);
    const uint32_t sp = frame.addr();
    static constexpr unsigned saved[] = {16, 17, 18, 19, 20, 21, 22, 23, 30, 31};
    static constexpr uint32_t savedAt[] = {0x50, 0x58, 0x60, 0x68, 0x70, 0x78, 0x80, 0x88, 0x90, 0x98};
    for (unsigned i = 0; i < 10u; ++i)
        ::ga2::store<uint64_t>(sp + savedAt[i], gpr(saved[i]));
    const uint32_t countLow = static_cast<uint32_t>(count);
    ::ga2::store<uint32_t>(sp, countLow);
    if (count == 0u)
        return;
    const uint32_t vec = self.addr;
    const uint32_t pos = static_cast<uint32_t>(position);
    const uint32_t src = value.addr;
    const uint32_t temp = sp + 0x10u;

    const uint64_t room = widen(elements(rd(vec + 0xCu) - rd(vec + 8u)));
    if (!(room < count))
    {
        // in place: the stack copy of the value
        wr(temp, rd(src));
        fixStringCopy(temp + 4u, src + 4u);
        const uint32_t end = rd(vec + 8u);
        const uint32_t afterBytes = end - pos;
        const uint32_t afterRecords = elements(afterBytes); // s1, held sign-extended
        if (widen(countLow) < widen(afterRecords))
        {
            ::ga2::store<uint32_t>(sp + 0x40u, end);
            (void)Common_FixString30_CopyRange(gptr<void>(end - bytesOf(countLow)), gptr<void>(end), gptr<void>(end));
            const uint32_t bytes = bytesOf(countLow);
            const uint32_t s3Start = end - bytes;
            wr(vec + 8u, rd(vec + 8u) + bytes);
            int32_t moves = static_cast<int32_t>(elements(s3Start - pos));
            uint32_t from = s3Start, to = end;
            if (moves > 0)
            {
                do
                {
                    from -= kRecord;
                    to -= kRecord;
                    wr(to, rd(from));
                    const uint32_t length = static_cast<uint32_t>(field<uint16_t>(gptr<void>(from + 4u), 0x20u)) + 1u;
                    (void)Libc_memcpy(gptr<void>(to + 4u), gptr<const void>(from + 4u), length);
                    field<uint16_t>(gptr<void>(to + 4u), 0x20u) = field<uint16_t>(gptr<void>(from + 4u), 0x20u);
                    --moves;
                } while (moves > 0);
            }
            Common_FillRecordRange_C06538(position, widen(pos + bytesOf(countLow)), gptr<const void>(temp));
        }
        else
        {
            const uint32_t extra = countLow - afterRecords;
            ::ga2::store<uint32_t>(sp + 0x40u, end);
            (void)Common_FixString30_FillN(gptr<void>(end), static_cast<int32_t>(extra), gptr<void>(temp));
            const uint32_t newEnd = rd(vec + 8u) + bytesOf(extra);
            wr(vec + 8u, newEnd);
            ::ga2::store<uint32_t>(sp + 0x40u, newEnd);
            (void)Common_FixString30_CopyRange(gptr<void>(pos), gptr<void>(end), gptr<void>(newEnd));
            wr(vec + 8u, rd(vec + 8u) + ((static_cast<uint32_t>(static_cast<int32_t>(afterBytes) >> 2)) << 2));
            Common_FillRecordRange_C06538(position, widen(end), gptr<const void>(temp));
        }
        // the destructor of the temporary
        field<uint8_t>(gptr<void>(temp + 4u), 0) = 0u;
        field<uint16_t>(gptr<void>(temp + 4u), 0x20u) = 0u; // temp + 0x24
        return;
    }

    // growing: a new block of size + max(size, count) records
    const uint32_t size = elements(rd(vec + 8u) - rd(vec + 4u));
    ::ga2::store<uint32_t>(sp + 0x44u, size);
    const uint32_t extra = widen(size) < count ? countLow : size;
    const uint32_t length = size + extra;
    uint32_t block = 0u;
    uint32_t bytes = 0u;
    if (length != 0u)
    {
        bytes = bytesOf(length);
        block = C00022(gptr<void>(kData_RepallocHeap_2b6420), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Ptr_2cd994_t113)),
                       gptr<const char>(kData_File_2e43d0_t113), 0x7bu)
                    .addr;
    }
    ::ga2::store<uint32_t>(sp + 0x40u, block);
    const uint32_t first = static_cast<uint32_t>(Common_FixString30_CopyRange(gptr<void>(rd(vec + 4u)), gptr<void>(pos), gptr<void>(block)).addr);
    ::ga2::store<uint32_t>(sp + 0x40u, first);
    const uint32_t second = Common_FixString30_FillN(gptr<void>(first), static_cast<int32_t>(countLow), gptr<void>(src)).addr;
    ::ga2::store<uint32_t>(sp + 0x40u, second);
    const uint32_t finish = Common_FixString30_CopyRange(gptr<void>(pos), gptr<void>(rd(vec + 8u)), gptr<void>(second)).addr;
    const uint32_t oldBegin = rd(vec + 4u);
    const uint32_t oldEnd = rd(vec + 8u);
    ::ga2::store<uint32_t>(sp + 0x40u, oldBegin);
    if (oldBegin != oldEnd)
    {
        uint32_t record = oldBegin;
        do
        {
            field<uint16_t>(gptr<void>(record + 4u), 0x20u) = 0u;
            field<uint8_t>(gptr<void>(record + 4u), 0) = 0u;
            record += kRecord;
        } while (record != oldEnd);
    }
    const uint32_t release = rd(vec + 4u);
    if (release != 0u)
        (void)C00024(gptr<void>(kData_RepallocHeap_2b6420), gptr<void>(release), kData_File_2e43d0_t113, 0x86u);
    wr(vec + 8u, finish);
    wr(vec + 4u, block);
    wr(vec + 0xCu, block + bytes);
}

GA2_END_DISC_NS
