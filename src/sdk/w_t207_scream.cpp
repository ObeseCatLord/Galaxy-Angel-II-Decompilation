// t207: five small senders of the Scream sound driver: each puts its words into its 0x20 byte frame and queues one command.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x25ba80, mugen-1 0x275680, mugen-2 0x25d530, eigou-1 0x282400, eigou-2 0x2766f0; cluster C05391
// Command 4 with the word `value`, the caller's callback and user data.
int32_t Sce_ScreamCommand4_C05391(uint32_t value, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(4u, 4, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x25c7c0, mugen-1 0x2763c0, mugen-2 0x25e270, eigou-1 0x283140, eigou-2 0x277430; cluster C05447
// Command 0x27 with the word `value`, the caller's callback and user data.
int32_t Sce_ScreamCommand27_C05447(uint32_t value, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(frame.addr(), value);
    return Sce_ScreamSendCommand_C05449(0x27u, 4, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x25bd20, mugen-1 0x275920, mugen-2 0x25d7d0, eigou-1 0x2826a0, eigou-2 0x276990; cluster C05403
// Command 0x16 with two words, the caller's callback and user data.
int32_t Sce_ScreamCommand16_C05403(uint32_t first, uint32_t second, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), first);
    store<uint32_t>(frame.addr() + 4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x16u, 8, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x25bc50, mugen-1 0x275850, mugen-2 0x25d700, eigou-1 0x2825d0, eigou-2 0x2768c0; cluster C05399
// Command 0x37 with the word `value`, without callback.
int32_t Sce_ScreamCommand37_C05399(uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), value);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x37u, 4, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25cfd8, mugen-1 0x276bd8, mugen-2 0x25ea88, eigou-1 0x283958, eigou-2 0x277c48; cluster C05462
// Command 0x46 with two words, without callback.
int32_t Sce_ScreamCommand46_C05462(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), first);
    store<uint32_t>(frame.addr() + 4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x46u, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}
GA2_END_DISC_NS
