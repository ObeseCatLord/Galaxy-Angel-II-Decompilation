#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x25c0a0, mugen-1 0x275ca0, mugen-2 0x25db50, eigou-1 0x282a20, eigou-2 0x276d10; cluster C05415
// Send two words and return the low signed byte of the reply.
int32_t Sce_ScreamWait3E_C05415(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t result = Sce_ScreamSendAndWait_C05448(0x3eu, 8, gptr<const void>(frame.addr()));
    return static_cast<int8_t>(result);
}

// orig zettai 0x25c430, mugen-1 0x276030, mugen-2 0x25dee0, eigou-1 0x282db0, eigou-2 0x2770a0; cluster C05430
// Queue command 0x18 with 2 words.
void Sce_ScreamCommand18_C05430(uint32_t first, uint32_t second, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0x18u, 8, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x25c4c0, mugen-1 0x2760c0, mugen-2 0x25df70, eigou-1 0x282e40, eigou-2 0x277130; cluster C05433
// Queue command 0x1a with 2 words.
void Sce_ScreamCommand1A_C05433(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0x1au, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25c4f8, mugen-1 0x2760f8, mugen-2 0x25dfa8, eigou-1 0x282e78, eigou-2 0x277168; cluster C05434
// Queue command 0x1b with 2 words.
void Sce_ScreamCommand1B_C05434(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0x1bu, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25c530, mugen-1 0x276130, mugen-2 0x25dfe0, eigou-1 0x282eb0, eigou-2 0x2771a0; cluster C05435
// Queue command 0x1c with 2 words.
void Sce_ScreamCommand1C_C05435(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0x1cu, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25cdf0, mugen-1 0x2769f0, mugen-2 0x25e8a0, eigou-1 0x283770, eigou-2 0x277a60; cluster C05453
// Queue command 0xa with 2 words.
void Sce_ScreamCommandA_C05453(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0xau, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25ce28, mugen-1 0x276a28, mugen-2 0x25e8d8, eigou-1 0x2837a8, eigou-2 0x277a98; cluster C05454
// Queue command 0xb with 3 words.
void Sce_ScreamCommandB_C05454(uint32_t first, uint32_t second, uint32_t third)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    store<uint32_t>(frame.addr()+8u, third);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0xbu, 12, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25cea8, mugen-1 0x276aa8, mugen-2 0x25e958, eigou-1 0x283828, eigou-2 0x277b18; cluster C05456
// Queue command 0x35 with 2 words.
void Sce_ScreamCommand35_C05456(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0x35u, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25cee0, mugen-1 0x276ae0, mugen-2 0x25e990, eigou-1 0x283860, eigou-2 0x277b50; cluster C05457
// Queue command 0xc with 4 words.
void Sce_ScreamCommandC_C05457(uint32_t first, uint32_t second, uint32_t third, uint32_t fourth)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    store<uint32_t>(frame.addr()+8u, third);
    store<uint32_t>(frame.addr()+12u, fourth);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0xcu, 16, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25d068, mugen-1 0x276c68, mugen-2 0x25eb18, eigou-1 0x2839e8, eigou-2 0x277cd8; cluster C05465
// Queue command 0x2e with 2 words.
void Sce_ScreamCommand2E_C05465(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr()+0u, first);
    store<uint32_t>(frame.addr()+4u, second);
    w114::save(frame, 0x10u, w114::kRa);
    (void)Sce_ScreamSendCommand_C05449(0x2eu, 8, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x25d150, mugen-1 0x276d50, mugen-2 0x25ec00, eigou-1 0x283ad0, eigou-2 0x277dc0; cluster C05470
// Clear the pending word if set; otherwise send and wait for command 0x36.
void Sce_ScreamWait36_C05470()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t flag = kData_Word_ScreamUnk7fe8_t196;
    if (::ga2::load<uint32_t>(flag) != 0u)
        store<uint32_t>(flag, 0u);
    else
        (void)Sce_ScreamSendAndWait_C05448(0x36u, 0, gptr<const void>(0u));
}
GA2_END_DISC_NS
