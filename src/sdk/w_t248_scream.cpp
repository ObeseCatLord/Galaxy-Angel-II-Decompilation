// t248: w_t248_scream.cpp
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x25bd98, mugen-1 0x275998, mugen-2 0x25d848, eigou-1 0x282718, eigou-2 0x276a08; cluster C05405
// Builds the command block and waits for command 0x3d.
int32_t Sce_ScreamCommandWait3D_C05405(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp + 0x28u, 0u);
    if (a0 == 0u) store<uint64_t>(sp, a1);
    else {
        store<uint32_t>(sp, static_cast<uint32_t>(a0));
        store<uint32_t>(sp + 0x28u, 1u);
    }
    const uint32_t kind = load<uint32_t>(sp + 0x28u) | 0x3cu;
    std::memcpy(::ga2::hostAddress(sp + 0x10u), &::ga2::g_env.ctx->r[6], 16);
    store<uint32_t>(sp + 8u, static_cast<uint32_t>(a3));
    store<uint32_t>(sp + 0xcu, static_cast<uint32_t>(a4));
    store<uint16_t>(sp + 0x20u, static_cast<uint16_t>(a5));
    store<uint16_t>(sp + 0x22u, static_cast<uint16_t>(a6));
    w114::save(frame, 0x30u, w114::kRa);
    store<uint32_t>(sp + 0x28u, kind);
    return Sce_ScreamSendAndWait_C05448(0x3du, 0x30, gptr<const void>(sp));
}

// orig zettai 0x25bdf8, mugen-1 0x2759f8, mugen-2 0x25d8a8, eigou-1 0x282778, eigou-2 0x276a68; cluster C05406
// Sends the command with words taken from argument registers.
int32_t Sce_ScreamCommandE_C05406(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, static_cast<uint32_t>(a0));
    store<uint32_t>(sp + 0x10u, static_cast<uint32_t>(a4));
    store<uint32_t>(sp + 4u, static_cast<uint32_t>(a1));
    store<uint32_t>(sp + 8u, static_cast<uint32_t>(a2));
    store<uint32_t>(sp + 0xcu, static_cast<uint32_t>(a3));
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp + 0x14u, static_cast<uint32_t>(a5));
    return Sce_ScreamSendCommand_C05449(14u, 24, gptr<const uint8_t>(sp), 0u, 0u);
}

// orig zettai 0x25bf88, mugen-1 0x275b88, mugen-2 0x25da38, eigou-1 0x282908, eigou-2 0x276bf8; cluster C05411
// Sends command 0x3d with a caller supplied block.
int32_t Sce_ScreamCommand3D_C05411(uint64_t a0, uint64_t a1, uint64_t a2)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    (void)a1; (void)a2;
    return Sce_ScreamSendCommand_C05449(0x3du, 0x30, gptr<const uint8_t>(static_cast<uint32_t>(a0)), 0u, 0u);
}

// orig zettai 0x25c058, mugen-1 0x275c58, mugen-2 0x25db08, eigou-1 0x2829d8, eigou-2 0x276cc8; cluster C05414
// Sends command 0x3a with the register block and callback.
int32_t Sce_ScreamCommand3A_C05414(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, static_cast<uint32_t>(a0));
    std::memcpy(::ga2::hostAddress(sp + 0x10u), &::ga2::g_env.ctx->r[7], 16);
    store<uint32_t>(sp + 0x20u, static_cast<uint32_t>(a4));
    store<uint32_t>(sp + 4u, static_cast<uint32_t>(a2));
    w114::save(frame, 0x30u, w114::kRa);
    store<uint64_t>(sp + 8u, a1);
    return Sce_ScreamSendCommand_C05449(0x3au, 0x30, gptr<const uint8_t>(sp), a5, a6);
}

// orig zettai 0x25c150, mugen-1 0x275d50, mugen-2 0x25dc00, eigou-1 0x282ad0, eigou-2 0x276dc0; cluster C05417
// Sends command 0x40 with four words from the second argument.
int32_t Sce_ScreamCommand40_C05417(uint64_t a0, gptr<const uint32_t> a1)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp, static_cast<uint32_t>(a0));
    store<uint32_t>(sp + 4u, load<uint32_t>(a1.addr));
    store<uint32_t>(sp + 8u, load<uint32_t>(a1.addr + 4u));
    store<uint32_t>(sp + 0xcu, load<uint32_t>(a1.addr + 8u));
    store<uint32_t>(sp + 0x10u, load<uint32_t>(a1.addr + 0xcu));
    return Sce_ScreamSendCommand_C05449(0x40u, 0x14, gptr<const uint8_t>(sp), 0u, 0u);
}

// orig zettai 0x25d1c8, mugen-1 0x276dc8, mugen-2 0x25ec78, eigou-1 0x283b48, eigou-2 0x277e38; cluster C05472
// Sends the command with words taken from argument registers.
int32_t Sce_ScreamCommand31_C05472(uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5, uint64_t a6)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, static_cast<uint32_t>(a0));
    store<uint32_t>(sp + 0x10u, static_cast<uint32_t>(a4));
    store<uint32_t>(sp + 4u, static_cast<uint32_t>(a1));
    store<uint32_t>(sp + 8u, static_cast<uint32_t>(a2));
    store<uint32_t>(sp + 0xcu, static_cast<uint32_t>(a3));
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp + 0x14u, static_cast<uint32_t>(a5));
    store<uint32_t>(sp + 0x18u, static_cast<uint32_t>(a6));
    return Sce_ScreamSendCommand_C05449(49u, 28, gptr<const uint8_t>(sp), 0u, 0u);
}

GA2_END_DISC_NS
