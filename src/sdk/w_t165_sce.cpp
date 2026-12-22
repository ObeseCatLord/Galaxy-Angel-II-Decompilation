// Wave t165, sdk: interrupt-safe interrupt-controller wrappers and the two SIF command senders.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // The body shared by the two wrappers: interrupts off around the kernel leaf when they were on (Status.EIE, bit 16).
    // Frame 0x30: s0 +0, s1 +0x10, ra +0x20.
    int32_t interruptSafe(uint64_t cause, int32_t (*leaf)(uint64_t))
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10, w114::kS1);
        w114::save(frame, 0x20, w114::kRa);
        w114::save(frame, 0x00, w114::kS0);
        const uint32_t enabled = ::ga2::cop0::status() & 0x10000u;
        if (enabled != 0u)
            (void)DIntr();
        const int32_t result = leaf(cause);
        if (enabled != 0u)
            (void)EIntr();
        return result;
    }
}

// orig zettai 0x270200, mugen-1 0x28be00, mugen-2 0x271cc0, eigou-1 0x298b80, eigou-2 0x28ce80; cluster C05813
// descriptive name (interrupt-safe wrapper of _DisableIntc, as libkernel's DisableIntc): DIntr when Status.EIE is set,
// _DisableIntc(cause), EIntr when it was set; returns the kernel leaf's result.
int32_t DisableIntc(uint64_t cause)
{
    return interruptSafe(cause, &_DisableIntc);
}

// orig zettai 0x270268, mugen-1 0x28be68, mugen-2 0x271d28, eigou-1 0x298be8, eigou-2 0x28cee8; cluster C05814
// descriptive name (interrupt-safe wrapper of _EnableIntc, as libkernel's EnableIntc).
int32_t EnableIntc(uint64_t cause)
{
    return interruptSafe(cause, &_EnableIntc);
}

// orig zettai 0x272830, mugen-1 0x28e430, mugen-2 0x2742f0, eigou-1 0x29b1b0, eigou-2 0x28f4b0; cluster C05857
// SDK symbol database match: sceSifSendCmd. Inserts mode 0 after the command and tail-forwards the other arguments
// (packet, size, src, dest, length) one register up to _sceSifSendCmd. Frame 0x10 (ra +0).
int32_t sceSifSendCmd(uint64_t command, ::ga2::gptr<void> packet, uint64_t size, ::ga2::gptr<void> src,
                      ::ga2::gptr<void> dest, int64_t length)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    return Sce_SifSendCmd_C05856(command, 0u, packet, size, src, dest, length);
}

// orig zettai 0x272870, mugen-1 0x28e470, mugen-2 0x274330, eigou-1 0x29b1f0, eigou-2 0x28f4f0; cluster C05858
// SDK symbol database match: isceSifSendCmd (mode 1: the interrupt-safe kernel call).
int32_t isceSifSendCmd(uint64_t command, ::ga2::gptr<void> packet, uint64_t size, ::ga2::gptr<void> src,
                       ::ga2::gptr<void> dest, int64_t length)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    return Sce_SifSendCmd_C05856(command, 1u, packet, size, src, dest, length);
}
GA2_END_DISC_NS
