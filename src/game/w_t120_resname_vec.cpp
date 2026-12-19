// Wave t120, game: vector<record>::insert(position, count, value) (the _M_fill_insert of the program's STL) of the container whose
// allocation tag is the string behind the pointer variable kData_Ptr_2cd990_t120 (the name C00022 is given; the Ghidra label is
// PTR_s_RA_ResNameVec_002cd990) and file string common/repalloc.h. The record is the 0x28 byte fixed string
// t10CFixString2ZUsUs_30_ (characters from +0, the 16 bit length at +0x20, the vtable word at +0x24). The vector is the triple
// begin +4, end +8, capacity +0xC of the object. Same shape as Game_ResIdNameVecFillInsert_C06523 (w_t113_resid_vec.cpp, records of
// 0x2C bytes with a leading word) and Game_TTItemFillInsert_C06629. The names are descriptive; every number that differs between the
// discs is taken from that disc's instruction listing (only data addresses do).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t120.h"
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

    constexpr uint32_t kRecord = 0x28u;
    constexpr uint32_t kInverse = 0xCCCCCCCDu; // the modular inverse of 5 (the record is 8 * 5 bytes)

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t rd(uint32_t a) { return field<uint32_t>(gptr<void>(a), 0u); }
    void wr(uint32_t a, uint32_t v) { field<uint32_t>(gptr<void>(a), 0u) = v; }

    // SRA by 3 of a byte difference and the multiplication (low word) by the inverse: the element count (a word, sign-extended in its register)
    uint32_t elements(uint32_t byteDifference) { return static_cast<uint32_t>(static_cast<int32_t>(byteDifference) >> 3) * kInverse; }
    // the sll / addu / sll chain that multiplies by the record size (32 bit wrap)
    uint32_t bytesOf(uint32_t records) { return records * kRecord; }

    // Common_FixString30_Copy (C06534) and Common_FixString30_CopyRange28 (C06535) take their arguments from a0.. of the native-call
    // context and keep their own frame below the context's sp (the GuestFrame of the caller). They leave pc at the return address;
    // the pc state of the caller is put back.
    struct PcState
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        uint32_t pc = ctx->pc, branch = ctx->branch_pc;
        bool slot = ctx->in_delay_slot;
        void restore() const
        {
            R5900Context *c = ::ga2::g_env.ctx;
            c->pc = pc;
            c->branch_pc = branch;
            c->in_delay_slot = slot;
        }
    };
    void fixStringCopy(uint32_t dst, uint32_t src)
    {
        const PcState state;
        ::ga2::abi::setScalarReg(state.ctx->r[4], widen(dst));
        ::ga2::abi::setScalarReg(state.ctx->r[5], widen(src));
        Common_FixString30_Copy(gptr<void>(dst), gptr<const void>(src));
        state.restore();
    }
    // a0 and a1 are whole registers as the listing leaves them (position: the register of the caller; the end: an ADDU result)
    void fixStringCopyRange(uint64_t first, uint64_t last, uint32_t src)
    {
        const PcState state;
        ::ga2::abi::setScalarReg(state.ctx->r[4], first);
        ::ga2::abi::setScalarReg(state.ctx->r[5], last);
        ::ga2::abi::setScalarReg(state.ctx->r[6], widen(src));
        Common_FixString30_CopyRange28(gptr<void>(static_cast<uint32_t>(first)), gptr<void>(static_cast<uint32_t>(last)), gptr<const void>(src));
        state.restore();
    }
}

// orig zettai 0x00290cb0, mugen-1 0x002ad160, mugen-2 0x002927c0, eigou-1 0x002bb1a8, eigou-2 0x002ae1e0; cluster C06522
// Descriptive name (allocation tag RA_ResNameVec): vector<record>::insert(position, count, value). count is a whole 64 bit
// register: zero does nothing and the room test is unsigned against the sign-extended free room, so a bit above 31 sends the call to
// the growing path (the low word is then the number of copies). position is passed on to the callees as a whole register.
//  - Room for count records: the value is copy-constructed into a stack temporary (C06534); with more records after position than
//    count (the stored low word of count against the sign-extended record count, unsigned) the last count records are copy-constructed
//    behind the end (C06536), the end moves up by count records, the records before them move up by assignment (string by length + 1
//    bytes and the length; backward loop) and [position, position + count) is assigned the temporary (C06535); otherwise
//    count - after copies are constructed at the end (C06537), the end moves by that many records, the old tail is copy-constructed
//    behind them (C06536), the end moves by the old tail's size (the byte difference with its low three bits cleared) and the old
//    tail range is assigned the temporary. The temporary's string gets a 0 first character and length 0.
//  - Otherwise a block of size + (size < count ? count : size) records is allocated through C00022 (none when that length is zero),
//    the records before position are copy-constructed there (C06536), then the copies of the caller's value (C06537) and the tail
//    (C06536); the old records are destroyed through their vtable entry +8 (jalr, ga2::call, with 2; each vtable word is read
//    just before its call), the old block is released through C00024 (when there is one) and the triple stored (end, begin,
//    capacity).
// The original's 0x90 byte frame: count's low word at +0, the temporary record at +0x10 (length +0x30), cleanup words at +0x40
// and the size at +0x44, the callee-saved s0..s6 at +0x50.. and ra at +0x88 (the dead words are written as the listing writes them).
void Game_ResNameVecFillInsert_C06522(gptr<void> self, uint64_t position, uint64_t count, gptr<const void> value)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    static constexpr unsigned saved[] = {16, 17, 18, 19, 20, 21, 22, 31};
    static constexpr uint32_t savedAt[] = {0x50, 0x58, 0x60, 0x68, 0x70, 0x78, 0x80, 0x88};
    for (unsigned i = 0; i < 8u; ++i)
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
        fixStringCopy(temp, src);
        const uint32_t end = rd(vec + 8u);
        const uint32_t afterBytes = end - pos;
        const uint32_t afterRecords = elements(afterBytes); // s1, held sign-extended
        if (widen(rd(sp)) < widen(afterRecords))
        {
            ::ga2::store<uint32_t>(sp + 0x40u, end);
            (void)Common_FixString30_CopyElems(gptr<void>(end - bytesOf(countLow)), gptr<void>(end), gptr<void>(end));
            const uint32_t bytes = bytesOf(rd(sp));
            const uint32_t tailStart = end - bytes; // s0
            wr(vec + 8u, rd(vec + 8u) + bytes);
            int32_t moves = static_cast<int32_t>(elements(tailStart - pos)); // s1
            uint32_t from = tailStart, to = end;
            if (moves > 0)
            {
                do
                {
                    from -= kRecord;
                    to -= kRecord;
                    const uint32_t length = static_cast<uint32_t>(field<uint16_t>(gptr<void>(from), 0x20u)) + 1u;
                    --moves;
                    (void)Libc_memcpy(gptr<void>(to), gptr<const void>(from), length);
                    field<uint16_t>(gptr<void>(to), 0x20u) = field<uint16_t>(gptr<void>(from), 0x20u);
                } while (moves > 0);
            }
            const uint32_t rangeBytes = bytesOf(rd(sp));
            fixStringCopyRange(position, widen(pos + rangeBytes), temp);
        }
        else
        {
            const uint32_t extra = rd(sp) - afterRecords;
            ::ga2::store<uint32_t>(sp + 0x40u, end);
            (void)Common_FixString30_FillN28(widen(end), static_cast<int64_t>(widen(extra)), gptr<const void>(temp));
            const uint32_t newEnd = rd(vec + 8u) + bytesOf(rd(sp) - afterRecords);
            wr(vec + 8u, newEnd);
            ::ga2::store<uint32_t>(sp + 0x40u, newEnd);
            (void)Common_FixString30_CopyElems(gptr<void>(pos), gptr<void>(end), gptr<void>(newEnd));
            wr(vec + 8u, rd(vec + 8u) + ((static_cast<uint32_t>(static_cast<int32_t>(afterBytes) >> 3)) << 3));
            fixStringCopyRange(position, widen(end), temp);
        }
        // the destructor of the temporary
        field<uint8_t>(gptr<void>(temp), 0) = 0u;
        field<uint16_t>(gptr<void>(sp), 0x30u) = 0u; // temp + 0x20
        return;
    }

    // growing: a new block of size + max(size, count) records
    const uint32_t size = elements(rd(vec + 8u) - rd(vec + 4u));
    ::ga2::store<uint32_t>(sp + 0x44u, size);
    const uint32_t extra = widen(size) < count ? rd(sp) : size;
    const uint32_t length = size + extra;
    uint32_t block = 0u;
    uint32_t bytes = 0u;
    if (length != 0u)
    {
        bytes = bytesOf(length);
        block = C00022(gptr<void>(kData_Heap_2b6420_t120), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Ptr_2cd990_t120)),
                       gptr<const char>(kData_Str_2e43d0_t120), 0x7bu)
                    .addr;
    }
    ::ga2::store<uint32_t>(sp + 0x40u, block);
    const uint32_t first = Common_FixString30_CopyElems(gptr<void>(rd(vec + 4u)), gptr<void>(pos), gptr<void>(block)).addr;
    ::ga2::store<uint32_t>(sp + 0x40u, first);
    const uint32_t second = Common_FixString30_FillN28(widen(first), static_cast<int64_t>(widen(rd(sp))), gptr<const void>(src)).addr;
    ::ga2::store<uint32_t>(sp + 0x40u, second);
    const uint32_t finish = Common_FixString30_CopyElems(gptr<void>(pos), gptr<void>(rd(vec + 8u)), gptr<void>(second)).addr;
    const uint32_t oldBegin = rd(vec + 4u);
    const uint32_t oldEnd = rd(vec + 8u);
    ::ga2::store<uint32_t>(sp + 0x40u, oldBegin);
    if (oldBegin != oldEnd)
    {
        uint32_t record = oldBegin;
        do
        {
            const uint32_t table = rd(record + 0x24u) + 8u;
            const uint32_t function = rd(table + 4u);
            const uint32_t thisPointer = record + static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(table)));
            record += kRecord;
            ::ga2::call<void(gptr<void>, int32_t)>(function, gptr<void>(thisPointer), 2);
        } while (record != oldEnd);
    }
    const uint32_t release = rd(vec + 4u);
    if (release != 0u)
        (void)C00024(gptr<void>(kData_Heap_2b6420_t120), gptr<void>(release), kData_Str_2e43d0_t120, 0x86u);
    wr(vec + 8u, finish);
    wr(vec + 4u, block);
    wr(vec + 0xCu, block + bytes);
}

GA2_END_DISC_NS
