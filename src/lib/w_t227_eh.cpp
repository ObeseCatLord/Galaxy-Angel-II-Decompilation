// t227: exception support of the runtime library (libgcc frame.c and exception.cc): the push of an exception record, the
// lazy sorting of a frame-description table and the interpreter of one call-frame instruction.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx227e(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // lwl/lwr: a word at any alignment
    uint32_t unaligned227(uint32_t address)
    {
        uint32_t value = 0u;
        for (uint32_t i = 0u; i < 4u; ++i)
            value |= static_cast<uint32_t>(load<uint8_t>(address + i)) << (8u * i);
        return value;
    }

    // The 0x480-byte copy of a frame state, four doublewords read and then written per turn.
    void copyState227(uint32_t to, uint32_t from)
    {
        for (uint32_t offset = 0u; offset < 0x480u; offset += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0u; i < 4u; ++i)
                words[i] = load<uint64_t>(from + offset + 8u * i);
            for (uint32_t i = 0u; i < 4u; ++i)
                store<uint64_t>(to + offset + 8u * i, words[i]);
        }
    }
}

// orig zettai 0x00263de0, mugen-1 0x0027f9e8, mugen-2 0x00265890, eigou-1 0x0028c768, eigou-2 0x00280a58; cluster C05593
// Pushes a new exception record {value, type, cleanup} on the per-thread exception chain (C05520): +0 the record's
// destructor, +4 the half 4, +6 the half 1, +8 and +0x28 the value, +0xc the type, +0x10 the cleanup, +0x14 and the
// doubleword +0x20 cleared, +0x18 the previous head. Returns the head pointer's address. Frame 0x30: s0..s3 +0..0x18,
// ra +0x20.
uint32_t Libc_PushExceptionInfo_C05593(uint32_t value, uint32_t type, uint32_t cleanup)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDestructor = 0x00263d80u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kDestructor = 0x0027f988u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDestructor = 0x00265830u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDestructor = 0x0028c708u;
#else
    constexpr uint32_t kDestructor = 0x002809f8u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t record = __eh_alloc(0x30u).addr;
    store<uint32_t>(record + 0xcu, type);
    store<uint32_t>(record + 0x10u, cleanup);
    store<uint32_t>(record + 0x28u, value);
    store<uint16_t>(record + 4u, static_cast<uint16_t>(4u));
    store<uint16_t>(record + 6u, static_cast<uint16_t>(1u));
    store<uint32_t>(record + 8u, value);
    store<uint32_t>(record, kDestructor);
    store<uint64_t>(record + 0x20u, 0u);
    store<uint32_t>(record + 0x14u, 0u);
    const uint32_t head = Libc_GetEhInfo_C05520();
    store<uint32_t>(record + 0x18u, load<uint32_t>(head));
    store<uint32_t>(head, record);
    return head;
}

// orig zettai 0x00262348, mugen-1 0x0027df50, mugen-2 0x00263df8, eigou-1 0x0028acd0, eigou-2 0x0027efc0; cluster C05564
// libgcc frame_init: the object's frame descriptions (+8 one list, or +0xc a null-terminated array of lists) are counted
// (kept in +0x10), gathered into a table sorted by start address, the table replaces +0xc, and +0 / +4 get the lowest and
// highest address. Nothing is done when the table allocation fails and the object already has a range. Frame 0x40: the
// accumulator +0, the range +0x10 / +0x14, s0..s2 +0x20..0x30, ra +0x38.
void frame_init(gptr<void> object)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x38u, w114::kRa);
    const uint32_t o = object.addr;
    const uint32_t sp = frame.addr();
    uint32_t count;
    if (load<uint32_t>(o) != 0u)
        count = load<uint32_t>(o + 0x10u);
    else
    {
        uint32_t list = load<uint32_t>(o + 0xcu);
        if (list == 0u)
            count = static_cast<uint32_t>(Game_CountQualifiedList_C05561(gptr<const void>(load<uint32_t>(o + 8u))));
        else
        {
            count = 0u;
            for (uint32_t fde = load<uint32_t>(list); fde != 0u; fde = load<uint32_t>(list))
            {
                list += 4u;
                count += static_cast<uint32_t>(Game_CountQualifiedList_C05561(gptr<const void>(fde)));
            }
        }
    }
    store<uint32_t>(o + 0x10u, count);
    uint32_t first = 0u;
    if (count != 0u)
        first = Libc_Malloc(count << 2).addr;
    store<uint32_t>(sp, first);
    uint32_t second = 0u;
    if (first != 0u)
        second = Libc_Malloc(count << 2).addr;
    const uint32_t table = load<uint32_t>(sp);
    store<uint32_t>(sp + 8u, second);
    store<uint32_t>(sp + 4u, 0u);
    store<uint32_t>(sp + 0xcu, 0u);
    if (table == 0u && load<uint32_t>(o) != 0u)
        return;
    uint32_t list = load<uint32_t>(o + 0xcu);
    store<uint32_t>(sp + 0x10u, 0xffffffffu);
    store<uint32_t>(sp + 0x14u, 0u);
    const gptr<void> accu(sp);
    const gptr<uint32_t> begin(sp + 0x10u), end(sp + 0x14u);
    if (list == 0u)
        Libgcc_add_fdes_C05562(gptr<void>(load<uint32_t>(o + 8u)), accu, begin, end);
    else
    {
        for (uint32_t fde = load<uint32_t>(list); fde != 0u; fde = load<uint32_t>(list))
        {
            list += 4u;
            Libgcc_add_fdes_C05562(gptr<void>(fde), accu, begin, end);
        }
    }
    const uint32_t sorted = end_fde_sort(accu, sx227e(count));
    if (sorted != 0u)
        store<uint32_t>(o + 0xcu, sorted);
    const uint32_t low = load<uint32_t>(sp + 0x10u);
    const uint32_t high = load<uint32_t>(sp + 0x14u);
    store<uint32_t>(o, low);
    store<uint32_t>(o + 4u, high);
}

// orig zettai 0x00262888, mugen-1 0x0027e490, mugen-2 0x00264338, eigou-1 0x0028b210, eigou-2 0x0027f500; cluster C05568
// libgcc execute_cfa_insn: interprets the call-frame instruction at `insn` on the frame state (cfa register +0x3f8, cfa
// offset +8, +0x10, args size +0x18, register values +0x20 + 8 reg, register kinds +0x3fc + reg, +0x477, saved state
// +0x478) with the CIE's factors (+8 code, +0xc data), advancing *pc. Returns the next instruction. A restore
// instruction (0xc0..0xff) has bit 6 and is taken as advance_loc, as in the original. Frame 0x30: two uleb outputs +0 and
// +4, a third +8, s0..s2 +0x10..0x20, ra +0x28.
gptr<const uint8_t> execute_cfa_insn(gptr<const uint8_t> insn, gptr<void> state, gptr<void> info, gptr<uint32_t> pc)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t s = state.addr;
    const uint32_t code = load<uint8_t>(insn.addr);
    gptr<const uint8_t> cursor(insn.addr + 1u);
    const gptr<uint32_t> out0(sp), out4(sp + 4u), out8(sp + 8u);
    const auto advance = [pc](uint32_t delta)
    { store<uint32_t>(pc.addr, load<uint32_t>(pc.addr) + delta); };

    if ((code & 0x40u) != 0u)
    {
        advance((code & 0x3fu) * load<uint32_t>(info.addr + 8u));
        return cursor;
    }
    if ((code & 0x80u) != 0u)
    {
        store<uint32_t>(sp + 4u, code & 0x3fu);
        cursor = Common_DecodeUleb128(cursor, out0);
        const uint32_t cfaRegister = load<uint16_t>(s + 0x3f8u);
        const uint32_t reg = load<uint32_t>(sp + 4u);
        const uint32_t value = load<uint32_t>(sp);
        if (reg != cfaRegister)
        {
            const uint32_t product = value * load<uint32_t>(info.addr + 0xcu);
            store<uint8_t>(s + 0x3fcu + reg, 1u);
            store<uint32_t>(sp, product);
            store<uint64_t>(s + 0x20u + (reg << 3), sx227e(product));
        }
        return cursor;
    }

    switch (code)
    {
    case 0x00u:
    case 0x07u:
    case 0x08u:
        break;
    case 0x01u:
        store<uint32_t>(pc.addr, unaligned227(cursor.addr));
        cursor = gptr<const uint8_t>(cursor.addr + 4u);
        break;
    case 0x02u:
    {
        const uint32_t delta = load<uint8_t>(cursor.addr);
        cursor = gptr<const uint8_t>(cursor.addr + 1u);
        advance(delta);
        break;
    }
    case 0x03u:
    {
        const uint32_t delta = load<uint8_t>(cursor.addr) | (static_cast<uint32_t>(load<uint8_t>(cursor.addr + 1u)) << 8);
        cursor = gptr<const uint8_t>(cursor.addr + 2u);
        advance(delta);
        break;
    }
    case 0x04u:
    {
        const uint32_t delta = unaligned227(cursor.addr);
        cursor = gptr<const uint8_t>(cursor.addr + 4u);
        advance(delta);
        break;
    }
    case 0x05u:
    {
        cursor = Common_DecodeUleb128(cursor, out4);
        cursor = Common_DecodeUleb128(cursor, out0);
        const uint32_t cfaRegister = load<uint16_t>(s + 0x3f8u);
        const uint32_t reg = load<uint32_t>(sp + 4u);
        const uint32_t value = load<uint32_t>(sp);
        if (reg != cfaRegister)
        {
            const uint32_t product = value * load<uint32_t>(info.addr + 0xcu);
            store<uint8_t>(s + 0x3fcu + reg, 1u);
            store<uint32_t>(sp, product);
            store<uint64_t>(s + 0x20u + (reg << 3), sx227e(product));
        }
        break;
    }
    case 0x06u:
        cursor = Common_DecodeUleb128(cursor, out4);
        store<uint8_t>(s + 0x3fcu + load<uint32_t>(sp + 4u), 0u);
        break;
    case 0x09u:
    {
        cursor = Common_DecodeUleb128(cursor, out4);
        cursor = Common_DecodeUleb128(cursor, out8);
        const uint32_t reg = load<uint32_t>(sp + 4u);
        const uint32_t target = load<uint32_t>(sp + 8u);
        store<uint8_t>(s + 0x3fcu + reg, 2u);
        store<uint64_t>(s + 0x20u + (reg << 3), static_cast<uint64_t>(target));
        break;
    }
    case 0x0au:
    {
        const uint32_t saved = Libc_Malloc(0x480u).addr;
        copyState227(saved, s);
        store<uint32_t>(s + 0x478u, saved);
        break;
    }
    case 0x0bu:
    {
        const uint32_t saved = load<uint32_t>(s + 0x478u);
        copyState227(s, saved);
        // Libc_Free reads a0, sp and ra from the context
        const ::ga2::native_entry::Saved registers;
        registers.arg(4u, saved);
        registers.enter(kAddr_Libc_Free);
        Libc_Free(gptr<void>(saved));
        registers.restore();
        break;
    }
    case 0x0cu:
    {
        cursor = Common_DecodeUleb128(cursor, out4);
        cursor = Common_DecodeUleb128(cursor, out0);
        const uint32_t offset = load<uint32_t>(sp);
        const uint16_t reg = load<uint16_t>(sp + 4u);
        store<uint64_t>(s + 8u, sx227e(offset));
        store<uint16_t>(s + 0x3f8u, reg);
        break;
    }
    case 0x0du:
        cursor = Common_DecodeUleb128(cursor, out4);
        store<uint16_t>(s + 0x3f8u, load<uint16_t>(sp + 4u));
        break;
    case 0x0eu:
        cursor = Common_DecodeUleb128(cursor, out0);
        store<uint64_t>(s + 8u, sx227e(load<uint32_t>(sp)));
        break;
    case 0x0fu:
    {
        store<uint16_t>(s + 0x3f8u, 0u);
        store<uint64_t>(s + 8u, 0u);
        store<uint64_t>(s + 0x10u, 0u);
        store<uint8_t>(s + 0x477u, 0u);
        cursor = Common_DecodeUleb128(cursor, out0);
        const uint32_t end = cursor.addr + load<uint32_t>(sp);
        if (cursor.addr < end)
        {
            do
                cursor = decode_stack_op(cursor, state);
            while (cursor.addr < end);
        }
        break;
    }
    case 0x2du: // register window save: registers 16..31 are saved at 4 bytes each
    {
        store<uint32_t>(sp + 4u, 0x10u);
        uint32_t next = 0x10u;
        do
        {
            const uint32_t reg = load<uint32_t>(sp + 4u);
            store<uint8_t>(s + 0x3fcu + next, 1u);
            next = reg + 1u;
            store<uint64_t>(s + 0x20u + (reg << 3), static_cast<uint64_t>(static_cast<uint32_t>((reg - 0x10u) << 2)));
            store<uint32_t>(sp + 4u, next);
        } while (next < 0x20u);
        break;
    }
    case 0x2eu:
        cursor = Common_DecodeUleb128(cursor, out0);
        store<uint64_t>(s + 0x18u, sx227e(load<uint32_t>(sp)));
        break;
    case 0x2fu:
    {
        cursor = Common_DecodeUleb128(cursor, out4);
        cursor = Common_DecodeUleb128(cursor, out0);
        const uint32_t factor = load<uint32_t>(info.addr + 0xcu);
        const uint32_t product = load<uint32_t>(sp) * factor;
        const uint32_t reg = load<uint32_t>(sp + 4u);
        store<uint8_t>(s + 0x3fcu + reg, 1u);
        store<uint32_t>(sp, product);
        store<uint64_t>(s + 0x20u + (reg << 3), sx227e(0u - product));
        break;
    }
    default:
        Libc_abort_C05615();
        break;
    }
    return cursor;
}
GA2_END_DISC_NS
