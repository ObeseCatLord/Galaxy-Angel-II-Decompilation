// t205: sound driver command senders and the C library's abort.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

namespace
{
    // Frame 0x20: the value word at +0, ra +0x10.
    int32_t sendWord205(uint32_t command, uint32_t value)
    {
        ::ga2::GuestFrame frame(0x20u);
        store<uint32_t>(frame.addr(), value);
        w114::save(frame, 0x10u, w114::kRa);
        return Sce_ScreamSendCommand_C05449(command, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
    }
}

// orig zettai 0x0025bfe8, mugen-1 0x00275be8, mugen-2 0x0025da98, eigou-1 0x00282968, eigou-2 0x00276c58; cluster C05412
// Sends driver command 0x11 with one word; returns the send's result.
int32_t Sce_ScreamCommand11_C05412(uint32_t value) { return sendWord205(0x11u, value); }

// orig zettai 0x0025c248, mugen-1 0x00275e48, mugen-2 0x0025dcf8, eigou-1 0x00282bc8, eigou-2 0x00276eb8; cluster C05420
// Driver command 0xF with one word.
int32_t Sce_ScreamCommandF_C05420(uint32_t value) { return sendWord205(0xfu, value); }

// orig zettai 0x0025c278, mugen-1 0x00275e78, mugen-2 0x0025dd28, eigou-1 0x00282bf8, eigou-2 0x00276ee8; cluster C05421
// Driver command 0x10 with one word.
int32_t Sce_ScreamCommand10_C05421(uint32_t value) { return sendWord205(0x10u, value); }

// orig zettai 0x0025c5c8, mugen-1 0x002761c8, mugen-2 0x0025e078, eigou-1 0x00282f48, eigou-2 0x00277238; cluster C05438
// Sends driver command 0x1D with six words and the caller's callback and user data. Frame 0x30: words +0, ra +0x20.
int32_t Sce_ScreamCommand1D_C05438(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                                   uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, a0);
    store<uint32_t>(sp + 0x10u, a4);
    store<uint32_t>(sp + 0x4u, a1);
    store<uint32_t>(sp + 0x8u, a2);
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp + 0xcu, a3);
    store<uint32_t>(sp + 0x14u, a5);
    return Sce_ScreamSendCommand_C05449(0x1du, 0x18, gptr<const uint8_t>(sp), callback, userData);
}

// orig zettai 0x002652c0, mugen-1 0x00280ec8, mugen-2 0x00266d70, eigou-1 0x0028dc48, eigou-2 0x00281f38; cluster C05615
// newlib abort: raise(6), then the exit stub with status 1. Frame 0x10: ra +0.
void Libc_abort_C05615()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    (void)Libc_raise_C05657(6u);
    Sce_ExitStub_C00002(1u);
}
GA2_END_DISC_NS
