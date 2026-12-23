// t215: pieces of libgcc's exception support (SDK symbol database names): __eh_alloc, get_reg_addr, decode_stack_op
// and __deregister_frame_info.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t215.h"
#include "ga2/native_entry.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx215e(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x002601d0, mugen-1 0x0027bd38, mugen-2 0x00261c80, eigou-1 0x00288ab8, eigou-2 0x0027cda8; cluster C05525
// SDK symbol __eh_alloc. A request of 0 bytes (the whole register) aborts. Takes the block from malloc; if that fails,
// from the reserve pool inside the exception context: the word +0xd0 is the used-bit map of 16 byte slots, one more
// slot than needed is searched (from the top), the mask without its lowest bit is set. No room or a request of 12 slots
// or more calls the terminate handler. Frame 0x10: s0 +0, ra +8.
gptr<void> __eh_alloc(uint64_t bytes)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (bytes == 0u)
        Libc_abort_C05615();
    const gptr<void> block = Libc_Malloc(static_cast<uint32_t>(bytes));
    if (block.addr != 0u)
        return block;
    const uint32_t context = static_cast<uint32_t>(__get_eh_context());
    const uint32_t used = load<uint32_t>(context + 0xd0u);
    uint32_t slots = (static_cast<uint32_t>(bytes) + 0xfu) >> 4u;
    const uint32_t open = used | (used << 1u);
    if (!(slots < 0xdu))
        Libc_CallTerminateHandler_C05515();
    slots += slots == 1u ? 1u : 0u;
    uint32_t mask = (1u << (slots & 31u)) - 1u;
    uint32_t position = 0xcu - slots;
    bool found = false;
    while (position != 0u)
    {
        if (((open >> (position & 31u)) & mask) == 0u)
        {
            mask >>= 1u;
            found = true;
            break;
        }
        --position;
    }
    if (!found)
        Libc_CallTerminateHandler_C05515();
    store<uint32_t>(context + 0xd0u, used | (mask << (position & 31u)));
    return gptr<void>(context + (position << 4u) + 0x10u);
}

// orig zettai 0x00260858, mugen-1 0x0027c3c0, mugen-2 0x00262308, eigou-1 0x00289140, eigou-2 0x0027d430; cluster C05534
// SDK symbol get_reg_addr. The byte array at +0x3fc of the state says how a register is saved: 2 follows the 8 byte
// chain at +0x20 to another register, 1 returns the frame base (+0) plus the register's offset (+0x20 + 8 * reg), any
// other value aborts (tail call). Frame 0x10: ra +0.
uint32_t get_reg_addr(int32_t reg, gptr<void> state)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x0u, w114::kRa);
        const uint32_t base = state.addr;
        uint32_t current = static_cast<uint32_t>(reg);
        const auto how = [base](uint32_t r) { return load<int8_t>(base + 0xcu + r + 0x3f0u); };
        if (how(current) == 2)
        {
            do
            {
                current = static_cast<uint32_t>(load<uint64_t>(base + (current << 3u) + 0x20u));
            } while (how(current) == 2);
        }
        if (how(current) == 1)
            return load<uint32_t>(base) + load<uint32_t>(base + (current << 3u) + 0x20u);
    }
    Libc_abort_C05615();
    return 0u;
}

// orig zettai 0x00262768, mugen-1 0x0027e370, mugen-2 0x00264218, eigou-1 0x0028b0f0, eigou-2 0x0027f3e0; cluster C05567
// SDK symbol decode_stack_op. Reads one DWARF location operation at `op` into `state`: register (u16 +0x3f8), offset
// (+0x10), plus_uconst value (+8) and the indirect byte (+0x477). Returns the pointer after the operation. The
// register-number operation 0x90 runs on into the base-register arm (as the listing does): the number is overwritten
// by 0x20 and a second number is read as the offset. Unknown operations abort. Frame 0x30: value +0, s0 +0x10,
// s1 +0x18, ra +0x20.
gptr<const uint8_t> decode_stack_op(gptr<const uint8_t> op, gptr<void> state)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t sp = frame.addr(), s = state.addr;
    const uint32_t code = load<uint8_t>(op.addr);
    gptr<const uint8_t> cursor(op.addr + 1u);
    if (code < 0x70u)
    {
        if (!(code < 0x50u))
            store<uint16_t>(s + 0x3f8u, static_cast<uint16_t>(0xffb0u + code));
        else if (code == 6u)
            store<uint8_t>(s + 0x477u, 1u);
        else if (code == 0x23u)
        {
            cursor = Common_DecodeUleb128(cursor, gptr<uint32_t>(sp));
            store<uint64_t>(s + 8u, sx215e(load<uint32_t>(sp)));
        }
        else
            Libc_abort_C05615();
        return cursor;
    }
    if (code == 0x92u)
    {
        cursor = Common_DecodeSleb128_C05553(cursor, gptr<uint32_t>(sp));
        store<uint16_t>(s + 0x3f8u, load<uint16_t>(sp));
    }
    else if (code == 0x90u || code < 0x90u)
    {
        if (code == 0x90u)
        {
            cursor = Common_DecodeSleb128_C05553(cursor, gptr<uint32_t>(sp));
            store<uint16_t>(s + 0x3f8u, load<uint16_t>(sp));
        }
        store<uint16_t>(s + 0x3f8u, static_cast<uint16_t>(0xff90u + code));
    }
    else
    {
        Libc_abort_C05615();
        return cursor;
    }
    cursor = Common_DecodeSleb128_C05553(cursor, gptr<uint32_t>(sp));
    store<uint64_t>(s + 0x10u, sx215e(load<uint32_t>(sp)));
    return cursor;
}

// orig zettai 0x00262140, mugen-1 0x0027dd48, mugen-2 0x00263bf0, eigou-1 0x0028aac8, eigou-2 0x0027edb8; cluster C05560
// SDK symbol __deregister_frame_info. Under the semaphore: finds the object whose +8 equals `begin` (the whole
// register) in the list linked through +0x14, unlinks it, frees its +0xc block when that is neither null nor `begin`,
// and returns the object. Not found: releases the semaphore and aborts (tail call). Frame 0x20: s0 +0, s1 +8, s2 +0x10,
// ra +0x18.
gptr<void> __deregister_frame_info(uint64_t begin)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x18u, w114::kRa);
        (void)WaitSema(sx215e(load<uint32_t>(kData_Word_FrameObjectSema_t215)));
        uint32_t link = kData_Ptr_FrameObjects_t215;
        uint32_t object = load<uint32_t>(link);
        while (object != 0u)
        {
            if (sx215e(load<uint32_t>(object + 8u)) == begin)
            {
                const uint32_t next = load<uint32_t>(object + 0x14u);
                const uint32_t block = load<uint32_t>(object + 0xcu);
                store<uint32_t>(link, next);
                if (block != 0u && sx215e(block) != begin)
                {
                    // Libc_Free reads a0, sp and ra from the context
                    const ::ga2::native_entry::Saved saved;
                    saved.arg(4u, block);
                    saved.enter(kAddr_Libc_Free);
                    Libc_Free(gptr<void>(block));
                    saved.restore();
                }
                (void)SignalSema(sx215e(load<uint32_t>(kData_Word_FrameObjectSema_t215)));
                return gptr<void>(object);
            }
            link = object + 0x14u;
            object = load<uint32_t>(link);
        }
        (void)SignalSema(sx215e(load<uint32_t>(kData_Word_FrameObjectSema_t215)));
    }
    Libc_abort_C05615();
    return gptr<void>(0u);
}
GA2_END_DISC_NS
