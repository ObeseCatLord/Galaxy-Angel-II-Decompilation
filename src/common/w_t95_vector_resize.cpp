// Wave t95, common: vector::resize of the container of the 0x10 byte CTaskGroup tree records of src/game/w_t66_task_group_trees.cpp and
// src/game/w_t90_task_group_insert.cpp (record: header node pointer +4, count +8, byte +0xc; allocation tag "RA:CTaskGroup",
// common/repalloc.h). Names are descriptive (no symbols); every number that differs between the discs is a data address.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t60.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
    uint32_t word(uint32_t base, uint32_t offset) { return field<uint32_t>(gptr<void>(base), offset); }
    void put(uint32_t base, uint32_t offset, uint32_t value) { field<uint32_t>(gptr<void>(base), offset) = value; }

    // The destructor of one record (the same listing body in the frame temporary and in the elements cut off by the shrink):
    // a non-zero count at +8 releases the tree (C06121 with the record as first argument and the header node's root +4), clears the
    // count and resets the header node (+8 = +0xc = the header, +4 = 0); the header node is released (C00024, line 0x86) either way.
    // The header node is released by the caller (the shrink loop steps its cursor first).
    void destroyRecord(uint32_t record)
    {
        if (word(record, 8) != 0u)
        {
            C06121(gptr<void>(record), gptr<void>(word(word(record, 4), 4)));
            put(record, 8, 0u);
            put(word(record, 4), 8, word(record, 4));
            put(word(record, 4), 4, 0u);
            put(word(record, 4), 0xC, word(record, 4));
        }
    }
    void releaseHeader(uint32_t header)
    {
        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(header), kData_File_Repalloc_2d8610, 0x86u);
    }
}

// orig zettai 0x00106f98, mugen-1 0x00106ff8, mugen-2 0x00107020, eigou-1 0x00106ff8, eigou-2 0x00106ff8; cluster C00131
// descriptive name: vector<record>::resize(count) of the container (begin +4, end +8) of the 0x10 byte tree records. A default record
// is built in the frame first (a header node of 0x14 bytes from C00022, line 0x7b, with the word kData_Label_TaskGroupTag as name: +0 = +4 =
// 0, +8 = +0xc = itself; count 0; byte +0xc = 0). count is a whole register compared (unsigned) with the sign-extended element count:
// when it is smaller the records from begin + count * 16 to the end are destroyed (the tree released through C06121 when the count is
// not 0, the header node through C00024, line 0x86) and the end pointer lowered by the cut-off size; otherwise
// Game_VectorFillInsertTaskGroup_C06112(self, end, count - size, the default record) appends the missing records. The default record
// is destroyed in the same way at the end. v0 (C00024's result) is not meaningful, so the result is void.
// UNVERIFIED: the frame words +0 and +0xd..+0xf of the default record are never initialised or read.
void Game_ResizeTaskGroupVector_C00131(gptr<void> self, uint64_t count)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t value = frame.addr();
    for (unsigned i = 0; i < 7; ++i)
        w114::save(frame, 0x30u + 8u*i, 16u+i);
    w114::save(frame, 0x68u, 31u);
    field<uint8_t>(gptr<void>(value), 0x24) = 0u; // the allocation tag byte, lbu'd below
    put(value, 4, 0u);
    const uint32_t node = C00022(gptr<void>(kData_Heap_Default), 0x14u, 0x10u, gptr<const char>(at<uint32_t>(kData_Label_TaskGroupTag)),
                                 gptr<const char>(kData_File_Repalloc_2d8610), 0x7Bu)
                              .addr;
    put(value, 4, node);
    put(value, 8, 0u);
    const uint32_t end = word(self.addr, 8);
    const uint8_t tag = field<uint8_t>(gptr<void>(value), 0x24);
    const uint32_t begin = word(self.addr, 4);
    field<uint8_t>(gptr<void>(value), 0xC) = tag;
    put(node, 4, 0u);
    put(node, 0, 0u);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 4);
    put(node, 8, word(value, 4));
    put(word(value, 4), 0xC, word(value, 4));
    if (count < widen(size))
    {
        const uint32_t newEnd = begin + (static_cast<uint32_t>(count) << 4);
        put(value, 0x20, newEnd);
        if (newEnd != end)
        {
            uint32_t record = newEnd;
            do
            {
                destroyRecord(record);
                const uint32_t header = word(record, 4);
                record += 0x10u;
                releaseHeader(header);
            } while (record != end);
        }
        put(self.addr, 8, word(self.addr, 8) - (end - newEnd));
    }
    else
    {
        Game_VectorFillInsertTaskGroup_C06112(self, widen(end), widen(static_cast<uint32_t>(count) - size), gptr<const void>(value));
    }
    destroyRecord(value);
    // Release the temporary through the heap's guest entry. Its nested
    // coalescer saves the live release arguments below this frame.
    auto *ctx = ::ga2::g_env.ctx;
    const auto header = gptr<void>(word(value, 4));
    const auto heap = gptr<void>(kData_Heap_Default);
    const bool shrink = count < widen(size);
    const uint64_t live[] = {shrink ? widen(end) : widen(value+0x24u),
                             shrink ? widen(word(value, 0x20)) : count,
                             widen(end), widen(self.addr),
                             shrink ? widen(end) : w114::reg(20u)};
    for (unsigned i = 0; i < 5; ++i)
        ::ga2::abi::setScalarReg(ctx->r[16u+i], live[i]);
    {
        ::ga2::abi::DirectCallScope call(kAddr_C00024, heap, header, uint64_t{kData_File_Repalloc_2d8610}, uint64_t{0x86u});
        ::ga2::abi::setScalarReg(ctx->r[31], kAddr_Game_ResizeTaskGroupVector_C00131 + 0x184u);
        releaseHeader(header.addr);
    }
    for (unsigned i = 0; i < 7; ++i)
        ::ga2::abi::setScalarReg(ctx->r[16u+i], at<uint64_t>(value+0x30u+8u*i));
    ::ga2::abi::setScalarReg(ctx->r[31], at<uint64_t>(value+0x68u));
}
GA2_END_DISC_NS
