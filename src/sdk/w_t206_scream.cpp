// t206: five fixed-command wrappers of the Scream driver's command sender (C05449).
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x0025ba20, mugen-1 0x00275620, mugen-2 0x0025d4d0, eigou-1 0x002823a0, eigou-2 0x00276690; cluster C05389
// Descriptive name: command 5 with no data. Returns the sender's result. Frame 0x10.
int32_t Sce_ScreamCommand5_C05389()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(5u, 0, gptr<const uint8_t>(0u), 0u, 0u);
}

// orig zettai 0x0025ba50, mugen-1 0x00275650, mugen-2 0x0025d500, eigou-1 0x002823d0, eigou-2 0x002766c0; cluster C05390
// Descriptive name: command 4 with the word `value` as its four data bytes. Frame 0x20: the word at +0, ra at +0x10.
int32_t Sce_ScreamCommand4_C05390(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), value);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(4u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x0025bbc8, mugen-1 0x002757c8, mugen-2 0x0025d678, eigou-1 0x00282548, eigou-2 0x00276838; cluster C05396
// Descriptive name: command 8 with the word `value` as its four data bytes. Frame 0x20.
int32_t Sce_ScreamCommand8_C05396(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), value);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(8u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x0025bab0, mugen-1 0x002756b0, mugen-2 0x0025d560, eigou-1 0x00282430, eigou-2 0x00276720; cluster C05392
// Descriptive name: command 6 with two words as its eight data bytes. Frame 0x20.
int32_t Sce_ScreamCommand6_C05392(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), first);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr() + 4u, second);
    return Sce_ScreamSendCommand_C05449(6u, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x0025bea8, mugen-1 0x00275aa8, mugen-2 0x0025d958, eigou-1 0x00282828, eigou-2 0x00276b18; cluster C05408
// Descriptive name: command 0xd with six words as its 0x18 data bytes (in the order a0, a1, a2, a3, t0, t1); t2 and t3
// are the sender's callback and user data. Frame 0x30: the block at +0, ra at +0x20.
int32_t Sce_ScreamCommandD_C05408(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1,
                                  uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, a0);
    store<uint32_t>(sp + 0x10u, t0);
    store<uint32_t>(sp + 4u, a1);
    store<uint32_t>(sp + 8u, a2);
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp + 0xcu, a3);
    store<uint32_t>(sp + 0x14u, t1);
    return Sce_ScreamSendCommand_C05449(0xdu, 0x18, gptr<const uint8_t>(sp), callback, userData);
}
GA2_END_DISC_NS
