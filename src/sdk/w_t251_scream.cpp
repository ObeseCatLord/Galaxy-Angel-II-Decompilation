// Sound command packet wrappers.
#include "ga2gen.h"
#include "ga2/ee.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::store;

// orig zettai 0x25c650, mugen-1 0x276250, mugen-2 0x25e100, eigou-1 0x282fd0, eigou-2 0x2772c0; cluster C05440
// Send the sound command packet.
int32_t Sce_ScreamCommand1FWords5_C05440(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    store<uint32_t>(p + 0x10u, t0);
    return Sce_ScreamSendCommand_C05449(0x1fu, 20, gptr<const uint8_t>(p), 0u, 0u);
}

// orig zettai 0x25ce68, mugen-1 0x276a68, mugen-2 0x25e918, eigou-1 0x2837e8, eigou-2 0x277ad8; cluster C05455
// Send the sound command packet.
int32_t Sce_ScreamCommand34Words5_C05455(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    store<uint32_t>(p + 0x10u, t0);
    return Sce_ScreamSendCommand_C05449(0x34u, 20, gptr<const uint8_t>(p), 0u, 0u);
}

// orig zettai 0x25d188, mugen-1 0x276d88, mugen-2 0x25ec38, eigou-1 0x283b08, eigou-2 0x277df8; cluster C05471
// Wait for the sound command result.
int32_t Sce_ScreamWait31Words7_C05471(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1, uint32_t t2)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    store<uint32_t>(p + 0x10u, t0);
    store<uint32_t>(p + 0x14u, t1);
    store<uint32_t>(p + 0x18u, t2);
    return Sce_ScreamSendAndWait_C05448(0x31u, 0x1c, gptr<const void>(p));
}

// orig zettai 0x25bc80, mugen-1 0x275880, mugen-2 0x25d730, eigou-1 0x282600, eigou-2 0x2768f0; cluster C05400
// Send the sound command packet.
int32_t Sce_ScreamCommand33Words3_C05400(uint32_t a0, uint32_t a1, uint32_t a2)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    return Sce_ScreamSendCommand_C05449(0x33u, 12, gptr<const uint8_t>(p), 0u, 0u);
}

// orig zettai 0x25bd58, mugen-1 0x275958, mugen-2 0x25d808, eigou-1 0x2826d8, eigou-2 0x2769c8; cluster C05404
// Wait for the sound command result.
int32_t Sce_ScreamWait13Words6_C05404(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    store<uint32_t>(p + 0x10u, t0);
    store<uint32_t>(p + 0x14u, t1);
    return Sce_ScreamSendAndWait_C05448(0xdu, 0x18, gptr<const void>(p));
}

// orig zettai 0x25c018, mugen-1 0x275c18, mugen-2 0x25dac8, eigou-1 0x282998, eigou-2 0x276c88; cluster C05413
// Wait for the sound command result.
int32_t Sce_ScreamWait3AWords_C05413(uint32_t a0, uint64_t a1, uint32_t a2, uint64_t a3, uint32_t t0)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x30u, w114::kRa);
    store<uint32_t>(p, a0);
    store<uint64_t>(p + 8u, a1);
    ::ga2::store128(p + 0x10u, _mm_unpacklo_epi64(_mm_cvtsi64_si128(a3), _mm_srli_si128(::ga2::g_env.ctx->r[7], 8)));
    store<uint32_t>(p + 0x20u, t0);
    return Sce_ScreamSendAndWait_C05448(0x3au, 0x30, gptr<const void>(p));
}

// orig zettai 0x25c3c0, mugen-1 0x275fc0, mugen-2 0x25de70, eigou-1 0x282d40, eigou-2 0x277030; cluster C05428
// Send the sound command packet.
int32_t Sce_ScreamCommand17Words3_C05428(uint32_t a0, uint32_t a1, uint32_t a2)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    return Sce_ScreamSendCommand_C05449(0x17u, 12, gptr<const uint8_t>(p), 0u, 0u);
}

// orig zettai 0x25c568, mugen-1 0x276168, mugen-2 0x25e018, eigou-1 0x282ee8, eigou-2 0x2771d8; cluster C05436
// Wait for the sound command result.
int32_t Sce_ScreamWait1DWords6_C05436(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t t0, uint32_t t1)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    store<uint32_t>(p + 0x10u, t0);
    store<uint32_t>(p + 0x14u, t1);
    return Sce_ScreamSendAndWait_C05448(0x1du, 0x18, gptr<const void>(p));
}

// orig zettai 0x25c610, mugen-1 0x276210, mugen-2 0x25e0c0, eigou-1 0x282f90, eigou-2 0x277280; cluster C05439
// Send the sound command packet.
int32_t Sce_ScreamCommand1EWords4_C05439(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    return Sce_ScreamSendCommand_C05449(0x1eu, 16, gptr<const uint8_t>(p), 0u, 0u);
}

// orig zettai 0x25c690, mugen-1 0x276290, mugen-2 0x25e140, eigou-1 0x283010, eigou-2 0x277300; cluster C05441
// Send the sound command packet.
int32_t Sce_ScreamCommand20Words4_C05441(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    return Sce_ScreamSendCommand_C05449(0x20u, 16, gptr<const uint8_t>(p), 0u, 0u);
}

// orig zettai 0x25c6d0, mugen-1 0x2762d0, mugen-2 0x25e180, eigou-1 0x283050, eigou-2 0x277340; cluster C05442
// Send the sound command packet.
int32_t Sce_ScreamCommand21Words4_C05442(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t p = frame.addr();
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(p + 0x0u, a0);
    store<uint32_t>(p + 0x4u, a1);
    store<uint32_t>(p + 0x8u, a2);
    store<uint32_t>(p + 0xcu, a3);
    return Sce_ScreamSendCommand_C05449(0x21u, 16, gptr<const uint8_t>(p), 0u, 0u);
}

GA2_END_DISC_NS
