// t67, game: vector<T>::_M_fill_insert (insert(position, count, value)) of the RA:TTItem container. T is the 0xdc byte record
// (0xe8 / 0xec on other discs) that holds three CFixString<30> members (see w_t60_record_copies.cpp: C06630 assigns a range from
// one record, C06631 copy-constructs a range, C06632 copy-constructs `count` records). The vector is the triple at +4 (begin),
// +8 (end), +0xc (capacity). The allocation tag RA:TTItem and the file string common/repalloc.h come from the program's data
// (per-disc addresses in data_addr_wave_t67.h). The element count of a byte difference is the listing's SRA by the power of two
// of the record size and a multiplication by the modular inverse of its odd factor (55, 29, 59).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t67.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // Record layout of the disc (as in w_t60_record_copies.cpp): the unaligned block copy at +0x14 runs kBlocks 12 byte pieces, then
    // a word at kW50, the string members at kFsA, kFsB, kFsC (each 0x28 bytes), words at kW7C, kW80 (kWB8 on eigou-1) and the last
    // two words kWD4, kWD8. kShift/kInverse turn a byte difference into an element count; kFrame is the stock stack frame.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kFsA = 0x60, kW7C = 0x88, kW80 = 0x8c, kFsB = 0x90, kWB8 = 0xb8, kFsC = 0xbc,
                       kWD4 = 0xe4, kWD8 = 0xe8, kStride = 0xec, kShift = 2, kInverse = 0xa08ad8f3u, kFrame = 0x160;
    constexpr bool kHasB8 = true;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kBlocks = 6, kW50 = 0x5c, kFsA = 0x60, kW7C = 0x88, kW80 = 0x8c, kFsB = 0x90, kWB8 = 0, kFsC = 0xb8,
                       kWD4 = 0xe0, kWD8 = 0xe4, kStride = 0xe8, kShift = 3, kInverse = 0x4f72c235u, kFrame = 0x160;
    constexpr bool kHasB8 = false;
#else
    constexpr uint32_t kBlocks = 5, kW50 = 0x50, kFsA = 0x54, kW7C = 0x7c, kW80 = 0x80, kFsB = 0x84, kWB8 = 0, kFsC = 0xac,
                       kWD4 = 0xd4, kWD8 = 0xd8, kStride = 0xdc, kShift = 2, kInverse = 0x586fb587u, kFrame = 0x150;
    constexpr bool kHasB8 = false;
#endif

    // A word made by ADDIU/ADDU/SUBU/SLL or loaded with LW lives sign-extended in its 64 bit register.
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    uint32_t rd(uint32_t a) { return field<uint32_t>(gptr<void>(a), 0u); }
    void wr(uint32_t a, uint32_t v) { field<uint32_t>(gptr<void>(a), 0u) = v; }
    uint32_t lhu(uint32_t a) { return field<uint16_t>(gptr<void>(a), 0u); }
    void sh(uint32_t a, uint32_t v) { field<uint16_t>(gptr<void>(a), 0u) = static_cast<uint16_t>(v); }
    void sb(uint32_t a, uint32_t v) { field<uint8_t>(gptr<void>(a), 0u) = static_cast<uint8_t>(v); }
    void copyString(uint32_t d, uint32_t s, uint32_t count)
    {
        (void)Libc_memcpy(gptr<void>(d), gptr<const void>(s), count);
    }

    // SRA of a byte difference and the multiplication (low word, sign-extended) by the inverse: the element count
    uint32_t elements(uint32_t byteDifference)
    {
        return static_cast<uint32_t>(static_cast<int32_t>(byteDifference) >> kShift) * kInverse;
    }
    // the sll/subu/addu chain that multiplies by the record size (32 bit wrap)
    uint32_t bytesOf(uint32_t records) { return records * kStride; }

    // the five words at +0 .. +0x10 and the 12 byte pieces from +0x14 (an 8 byte unaligned pair and a 4 byte one, both loaded
    // before they are stored)
    void copyHead(uint32_t d, uint32_t s)
    {
        for (uint32_t o = 0; o <= 0x10u; o += 4u)
            wr(d + o, rd(s + o));
        uint32_t from = s + 0x14u, to = d + 0x14u;
        for (uint32_t i = 0; i < kBlocks; ++i)
        {
            uint64_t eight;
            uint32_t four;
            std::memcpy(&eight, &at<uint8_t>(from), 8);
            std::memcpy(&four, &at<uint8_t>(from + 8u), 4);
            std::memcpy(&at<uint8_t>(to), &eight, 8);
            std::memcpy(&at<uint8_t>(to + 8u), &four, 4);
            from += 12u;
            to += 12u;
        }
    }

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

    // The inlined assignment of the backward move (the record at s over the record at d): the head, the words and the three
    // strings by memcpy of length + 1 bytes (the length is read before the memcpy and again after it), no vtable word.
    void assignRecord(uint32_t d, uint32_t s)
    {
        copyHead(d, s);
        const uint32_t w50 = rd(s + kW50);
        uint32_t a2 = lhu(s + kFsA + 0x20u) + 1u;
        wr(d + kW50, w50);
        copyString(d + kFsA, s + kFsA, a2);
        uint32_t v1 = lhu(s + kFsA + 0x20u);
        const uint32_t a3 = rd(s + kW7C);
        sh(d + kFsA + 0x20u, v1);
        const uint32_t v0 = rd(s + kW80);
        a2 = lhu(s + kFsB + 0x20u) + 1u;
        wr(d + kW7C, a3);
        wr(d + kW80, v0);
        copyString(d + kFsB, s + kFsB, a2);
        v1 = lhu(s + kFsB + 0x20u);
        if (kHasB8)
        {
            const uint32_t w = rd(s + kWB8);
            sh(d + kFsB + 0x20u, v1);
            wr(d + kWB8, w);
            a2 = lhu(s + kFsC + 0x20u) + 1u;
        }
        else
        {
            sh(d + kFsB + 0x20u, v1);
            a2 = lhu(s + kFsC + 0x20u) + 1u;
        }
        copyString(d + kFsC, s + kFsC, a2);
        v1 = lhu(s + kFsC + 0x20u);
        const uint32_t a0 = rd(s + kWD8), v0b = rd(s + kWD4);
        sh(d + kFsC + 0x20u, v1);
        wr(d + kWD4, v0b);
        wr(d + kWD8, a0);
    }

    // The destructor of one record: each string gets length 0 and a 0 first character (third string first).
    void clearStrings(uint32_t record)
    {
        sh(record + kFsC + 0x20u, 0u);
        sb(record + kFsC, 0u);
        sh(record + kFsB + 0x20u, 0u);
        sb(record + kFsB, 0u);
        sh(record + kFsA + 0x20u, 0u);
        sb(record + kFsA, 0u);
    }
} // namespace

// orig zettai 0x002964a8, mugen-1 0x002b2960, mugen-2 0x00297fb8, eigou-1 0x002c09a8, eigou-2 0x002b39e0; cluster C06629
// descriptive name (alloc tag RA:TTItem): vector<record>::insert(position, count, value) of the container whose header is the
// triple begin +4, end +8, capacity +0xc. count is a whole 64 bit register: zero does nothing and the room test is unsigned
// against the sign-extended free room, so a bit above 31 sends the call to the growing path (then the low word is the number of
// copies). The sign-extended low word of count is what the in-place path and the fills use.
//  - Room for count records: the value is copy-constructed into a stack temporary (C06534 per string member); with more records
//    after position than count the last count records are copy-constructed behind the end (C06631), the records before them move
//    up by assignment (the backward loop), and [position, position + count) is filled from the temporary (C06630); otherwise
//    count - after copies are constructed at the end (C06632), the old tail is copy-constructed behind them (C06631) and the
//    old tail range is filled from the temporary (C06630). The temporary's strings are cleared at the end.
//  - Otherwise a block of size + (size < count ? count : size) records is allocated through C00022 (none when that length is
//    zero), the records before position are copy-constructed there (C06631), then the copies of the caller's value (C06632) and
//    the tail (C06631); the old strings are cleared, the old block released through C00024 (when there is one) and the triple
//    stored (end, begin, capacity).
void Game_TTItemFillInsert_C06629(gptr<void> self, gptr<void> position, uint64_t count, gptr<const void> value)
{
    if (count == 0u)
        return;
    const uint32_t vec = self.addr;
    const uint32_t pos = position.addr;
    const uint32_t src = value.addr;
    const uint32_t countLow = static_cast<uint32_t>(count);
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t temp = frame.addr() + 0x10u;

    const uint64_t room = widen(elements(rd(vec + 0xCu) - rd(vec + 8u)));
    if (!(room < count))
    {
        // in place: the stack copy of the value (the record copy constructor: head, w50, string A, words, string B, [w b8], string C,
        // the last two words)
        copyHead(temp, src);
        wr(temp + kW50, rd(src + kW50));
        fixStringCopy(temp + kFsA, src + kFsA);
        const uint32_t w1 = rd(src + kW7C), w2 = rd(src + kW80);
        wr(temp + kW7C, w1);
        wr(temp + kW80, w2);
        fixStringCopy(temp + kFsB, src + kFsB);
        if (kHasB8)
            wr(temp + kWB8, rd(src + kWB8));
        fixStringCopy(temp + kFsC, src + kFsC);
        const uint32_t end = rd(vec + 8u);
        const uint32_t d1 = rd(src + kWD4), d2 = rd(src + kWD8);
        const uint32_t afterWords = (end - pos);
        const uint32_t afterRecords = elements(afterWords); // s0, held sign-extended
        wr(temp + kWD4, d1);
        wr(temp + kWD8, d2);
        const uint64_t after = widen(afterRecords);
        const uint64_t n = widen(countLow); // lw of the stored low word
        if (n < after)
        {
            (void)Game_CopyRecordRange_C06631(widen(end - bytesOf(countLow)), widen(end), widen(end));
            const uint32_t bytes = bytesOf(countLow);
            const uint32_t s7 = end - bytes;
            wr(vec + 8u, rd(vec + 8u) + bytes);
            const uint32_t moves = elements(s7 - pos);
            uint32_t from = s7, to = end;
            int32_t s6 = static_cast<int32_t>(moves);
            if (s6 > 0)
            {
                do
                {
                    from -= kStride;
                    to -= kStride;
                    assignRecord(to, from);
                    --s6;
                } while (s6 > 0);
            }
            Game_FillRecordRange_C06630(widen(pos), widen(pos + bytesOf(countLow)), gptr<const void>(temp));
        }
        else
        {
            const uint32_t extra = countLow - afterRecords;
            (void)Game_FillRecords_C06632(widen(end), widen(extra), gptr<const void>(temp));
            const uint32_t newEnd = rd(vec + 8u) + bytesOf(extra);
            wr(vec + 8u, newEnd);
            (void)Game_CopyRecordRange_C06631(widen(pos), widen(end), widen(newEnd));
            wr(vec + 8u, rd(vec + 8u) + (static_cast<uint32_t>(static_cast<int32_t>(afterWords) >> kShift) << kShift));
            Game_FillRecordRange_C06630(widen(pos), widen(end), gptr<const void>(temp));
        }
        // the destructor of the temporary
        sb(temp + kFsC, 0u);
        sh(temp + kFsC + 0x20u, 0u);
        sb(temp + kFsB, 0u);
        sh(temp + kFsB + 0x20u, 0u);
        sb(temp + kFsA, 0u);
        sh(temp + kFsA + 0x20u, 0u);
        return;
    }

    // growing: a new block of size + max(size, count) records
    const uint32_t size = elements(rd(vec + 8u) - rd(vec + 4u));
    const uint32_t extra = widen(size) < count ? countLow : size;
    const uint32_t length = size + extra;
    uint32_t block = 0u;
    uint32_t bytes = 0u;
    if (length != 0u)
    {
        bytes = bytesOf(length);
        block = C00022(gptr<void>(kData_Heap_Default), widen(bytes), 0x10u, gptr<const char>(at<uint32_t>(kData_Label_TTItem)),
                       gptr<const char>(kData_File_Repalloc_2e6290), 0x7bu)
                    .addr;
    }
    uint64_t made = Game_CopyRecordRange_C06631(widen(rd(vec + 4u)), widen(pos), widen(block));
    made = Game_FillRecords_C06632(made, widen(countLow), value);
    const uint64_t finish = Game_CopyRecordRange_C06631(widen(pos), widen(rd(vec + 8u)), made);
    const uint32_t oldBegin = rd(vec + 4u);
    const uint32_t oldEnd = rd(vec + 8u);
    if (oldBegin != oldEnd)
    {
        uint32_t record = oldBegin;
        do
        {
            clearStrings(record);
            record += kStride;
        } while (record != oldEnd);
    }
    const uint32_t release = rd(vec + 4u);
    if (release != 0u)
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(release), kData_File_Repalloc_2e6290, 0x86u);
    wr(vec + 8u, static_cast<uint32_t>(finish));
    wr(vec + 4u, block);
    wr(vec + 0xCu, block + bytes);
}

GA2_END_DISC_NS
