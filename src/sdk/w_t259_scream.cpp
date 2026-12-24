#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x25bb10, mugen-1 0x275710, mugen-2 0x25d5c0, eigou-1 0x282490, eigou-2 0x276780; cluster C05394
// Send the word at the frame base with command 0x7.
int32_t Sce_ScreamCommand07_C05394(uint32_t value, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x7u, 4, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x25bcc0, mugen-1 0x2758c0, mugen-2 0x25d770, eigou-1 0x282640, eigou-2 0x276930; cluster C05401
// Send the word at the frame base with command 0x43.
int32_t Sce_ScreamCommand43_C05401(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x43u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25c1a8, mugen-1 0x275da8, mugen-2 0x25dc58, eigou-1 0x282b28, eigou-2 0x276e18; cluster C05418
// Send the word at the frame base with command 0x44.
int32_t Sce_ScreamCommand44_C05418(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    const uint32_t result = static_cast<uint32_t>(Sce_ScreamSendAndWait_C05448(0x44u, 4, gptr<const void>(frame.addr())));
    return static_cast<int8_t>(result);
}

// orig zettai 0x25c2d8, mugen-1 0x275ed8, mugen-2 0x25dd88, eigou-1 0x282c58, eigou-2 0x276f48; cluster C05423
// Send the word at the frame base with command 0x12.
int32_t Sce_ScreamCommand12_C05423(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x12u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25c308, mugen-1 0x275f08, mugen-2 0x25ddb8, eigou-1 0x282c88, eigou-2 0x276f78; cluster C05424
// Send the word at the frame base with command 0x13.
int32_t Sce_ScreamCommand13_C05424(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x13u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25c490, mugen-1 0x276090, mugen-2 0x25df40, eigou-1 0x282e10, eigou-2 0x277100; cluster C05432
// Send the word at the frame base with command 0x19.
int32_t Sce_ScreamCommand19_C05432(uint32_t value, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x19u, 4, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x25c710, mugen-1 0x276310, mugen-2 0x25e1c0, eigou-1 0x283090, eigou-2 0x277380; cluster C05443
// Send the word at the frame base with command 0x23.
int32_t Sce_ScreamCommand23_C05443(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x23u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25cf78, mugen-1 0x276b78, mugen-2 0x25ea28, eigou-1 0x2838f8, eigou-2 0x277be8; cluster C05460
// Send the word at the frame base with command 0x2a.
int32_t Sce_ScreamCommand2A_C05460(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x2au, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

GA2_END_DISC_NS
