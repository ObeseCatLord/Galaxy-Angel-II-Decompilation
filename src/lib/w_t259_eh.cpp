#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x262078, mugen-1 0x27dc80, mugen-2 0x263b28, eigou-1 0x28aa00, eigou-2 0x27ecf0; cluster C05557
// Allocate a frame registration node and pass it to the registration routine.
void Libgcc_RegisterFrame_C05557(gptr<const void> frameInfo)
{
    gptr<void> node(0u);
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kRa);
        node = Libc_Malloc(0x18u);
    }
    Libgcc_RegisterFrameInfo(frameInfo, node);
}


namespace
{
    uint64_t sx259(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // The state copy uses groups of four doublewords, then three doublewords.
    void copyState259(uint32_t dst, uint32_t src)
    {
        for (uint32_t off = 0u; off < 0x460u; off += 0x20u)
        {
            const uint64_t a = load<uint64_t>(src + off);
            const uint64_t b = load<uint64_t>(src + off + 8u);
            const uint64_t c = load<uint64_t>(src + off + 16u);
            const uint64_t d = load<uint64_t>(src + off + 24u);
            store<uint64_t>(dst + off, a);
            store<uint64_t>(dst + off + 8u, b);
            store<uint64_t>(dst + off + 16u, c);
            store<uint64_t>(dst + off + 24u, d);
        }
        const uint64_t a = load<uint64_t>(src + 0x460u);
        const uint64_t b = load<uint64_t>(src + 0x468u);
        const uint64_t c = load<uint64_t>(src + 0x470u);
        store<uint64_t>(dst + 0x460u, a);
        store<uint64_t>(dst + 0x468u, b);
        store<uint64_t>(dst + 0x470u, c);
    }
}
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x260a08, mugen-1 0x27c570, mugen-2 0x2624b8, eigou-1 0x2892f0, eigou-2 0x27d5e0; cluster C05538
// Search the saved frames for a handler, then restore the register locations up to the selected frame.
uint32_t throw_helper(gptr<void> exception, uint64_t pc, gptr<void> context, gptr<uint64_t> adjustment)
{
    ::ga2::GuestFrame frame(0xdf0u);
    const uint32_t sp = frame.addr();
    for (uint32_t i = 0u; i < 8u; ++i)
        w114::save(frame, 0xda0u + 8u * i, 16u + i);
    w114::save(frame, 0xde0u, 30u);
    w114::save(frame, 0xde8u, w114::kRa);
    store<uint32_t>(sp + 0xd80u, 0u);
    store<uint32_t>(sp + 0xd84u, adjustment.addr);
    store<uint32_t>(sp + 0xd88u, sp + 0x480u);
    store<uint32_t>(sp + 0xd8cu, static_cast<uint32_t>(pc));
    store<uint32_t>(sp + 0xd90u, 0u);
    store<uint32_t>(sp + 0xd94u, 0u);
    store<uint32_t>(sp + 0xd98u, 0u);
    store<uint32_t>(sp + 0xd9cu, 0u);
    const uint32_t ex = exception.addr, original = context.addr;
    const bool firstFlag = load<uint32_t>(ex + 0xcu) != 0u;
    const uint32_t initialBase = load<uint32_t>(ex + 8u);
    copyState259(sp, original);
    uint32_t current = sp, handler = 0u;
    uint64_t cursorPc = pc;
    uint32_t flagged = firstFlag ? 1u : 0u;
    // The listing enters at 260bec: the first frame is advanced before any
    // handler lookup. D88 holds the other state buffer on each iteration.
    for (;;)
    {
        const uint32_t previous = current;
        current = next_stack_level(cursorPc, gptr<void>(previous),
                                   gptr<void>(load<uint32_t>(sp + 0xd88u))).addr;
        store<uint32_t>(sp + 0xd88u, previous);
        if (current == 0u)
            break;

        const uint32_t table = load<uint32_t>(current + 4u);
        if (flagged != 0u)
        {
            handler = Libgcc_find_exception_handler_C05533(load<uint32_t>(ex + 0xcu), sx259(table),
                       sx259(initialBase), 1u, gptr<void>(sp + 0xd80u));
            store<uint32_t>(ex + 0xcu, 0u);
            flagged = 0u;
        }
        else if (table != 0u && load<uint32_t>(table) == 0xfffffffeu)
            handler = Libgcc_find_exception_handler_C05533(static_cast<uint32_t>(cursorPc), sx259(table),
                       sx259(initialBase), 0u, gptr<void>(sp + 0xd80u));
        else
            handler = Libgcc_old_find_exception_handler(cursorPc, sx259(table));

        if (handler != 0u)
        {
            if (load<uint32_t>(sp + 0xd80u) == 0u)
            {
                store<uint32_t>(sp + 0xd98u, 0u);
                break;
            }
            if (load<uint32_t>(sp + 0xd9cu) == 0u)
            {
                copyState259(sp + 0x900u, current);
                store<uint32_t>(sp + 0xd94u, static_cast<uint32_t>(cursorPc));
                store<uint32_t>(sp + 0xd90u, handler);
                store<uint32_t>(sp + 0xd9cu, 1u);
                store<uint32_t>(sp + 0xd98u, 1u);
            }
        }
        const uint32_t reg = load<uint16_t>(current + 0x3fau);
        const uint32_t address = get_reg_addr(static_cast<int32_t>(reg), gptr<void>(current));
        cursorPc = sx259(static_cast<uint32_t>(load<uint64_t>(address)) - 1u);
    }

    uint32_t targetPc = static_cast<uint32_t>(cursorPc);
    if (load<uint32_t>(sp + 0xd9cu) != 0u)
    {
        current = sp + 0x900u;
        handler = load<uint32_t>(sp + 0xd90u);
        targetPc = load<uint32_t>(sp + 0xd94u);
        if (load<uint32_t>(sp + 0xd98u) != 0u)
            ReturnImmediately_C05537();
    }
    if (handler != 0u)
        store<uint32_t>(ex, handler);
    else
        Libc_CallTerminateHandler_C05515();

    const uint64_t frameAdjustment = load<uint64_t>(current + 0x18u);
    if (targetPc == static_cast<uint32_t>(pc))
        current = original;
    else
    {
        copyState259(current, original);
        uint32_t previous = current;
        uint32_t out = load<uint32_t>(sp + 0xd88u);
        uint64_t stepPc = pc;
        for (;;)
        {
            current = next_stack_level(stepPc, gptr<void>(previous), gptr<void>(out)).addr;
            const uint32_t returnReg = load<uint16_t>(current + 0x3fau);
            for (uint32_t i = 0u; i < 0x7au; ++i)
                if (i != returnReg && load<int8_t>(current + 0x3fcu + i) != 0)
                    (void)Libgcc_CopyRegister_C05535(static_cast<int32_t>(i), gptr<void>(current), context);
            const uint32_t address = get_reg_addr(static_cast<int32_t>(returnReg), gptr<void>(current));
            stepPc = sx259(static_cast<uint32_t>(load<uint64_t>(address)) - 1u);
            store<uint32_t>(sp + 0xd88u, previous);
            if (static_cast<uint32_t>(stepPc) == targetPc)
                break;
            out = previous;
            previous = current;
        }
    }
    const uint32_t difference = load<uint32_t>(current) - load<uint32_t>(original);
    store<uint64_t>(adjustment.addr, sx259(difference) + frameAdjustment);
    return handler;
}
GA2_END_DISC_NS
