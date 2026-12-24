// t241: further sound driver command senders (siblings of w_t205_scream.cpp). Each builds the command's data block in
// its frame and hands it to Sce_ScreamSendCommand_C05449, whose result it returns. Names carry the command number only:
// the program gives none. The unreferenced senders behind C05416 and C05419 in their clusters and the division routine
// behind C05473 are separate entries and are not written.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t loadDouble241(uint32_t address) // ldl / ldr: any alignment
    {
        uint64_t value = 0u;
        for (uint32_t i = 0u; i < 8u; ++i)
            value |= static_cast<uint64_t>(load<uint8_t>(address + i)) << (8u * i);
        return value;
    }
    void storeDouble241(uint32_t address, uint64_t value) // sdl / sdr to a word-aligned place
    {
        store<uint32_t>(address, static_cast<uint32_t>(value));
        store<uint32_t>(address + 4u, static_cast<uint32_t>(value >> 32u));
    }

    // The block of command 0x3D (0x30 bytes at sp): +0 either the word `first` (then +0x28 bit 0 is set and +4 keeps
    // what the stack held) or, with first 0 (the whole register), the doubleword `second`; +8 and +0xC two words; +0x10
    // the whole 128-bit a2 register (sq); +0x20 and +0x22 two halves; +0x28 the flag word | 0x3C.
    // The upper half of a2 is not part of the typed argument and is taken from the register.
    void build3D241(uint32_t sp, uint64_t first, uint64_t second, uint64_t quad, uint32_t word8, uint32_t wordC,
                    uint32_t half20, uint32_t half22)
    {
        store<uint32_t>(sp + 0x28u, 0u);
        if (first == 0u)
            store<uint64_t>(sp, second);
        else
        {
            store<uint32_t>(sp, static_cast<uint32_t>(first));
            store<uint32_t>(sp + 0x28u, 1u);
        }
        const uint32_t flags = load<uint32_t>(sp + 0x28u);
        const uint64_t upper = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(::ga2::g_env.ctx->r[6], 8)));
        ::ga2::store128(sp + 0x10u, _mm_set_epi64x(static_cast<int64_t>(upper), static_cast<int64_t>(quad)));
        store<uint32_t>(sp + 8u, word8);
        store<uint32_t>(sp + 0xcu, wordC);
        store<uint16_t>(sp + 0x20u, static_cast<uint16_t>(half20));
        store<uint16_t>(sp + 0x22u, static_cast<uint16_t>(half22));
        store<uint32_t>(sp + 0x28u, flags | 0x3cu);
    }
}

// orig zettai 0x0025bb40, mugen-1 0x00275740, mugen-2 0x0025d5f0, eigou-1 0x002824c0, eigou-2 0x002767b0; cluster C05395
// Driver command 0x41 with 0x1C bytes: the word `value` and the 0x18 bytes at `data` (any alignment). With no data
// (the whole register is 0) the two words behind `value` are -1 and the rest is what the stack held. No callback.
// Frame 0x30: the block at +0, ra at +0x20.
int32_t Sce_ScreamCommand41_C05395(uint32_t value, uint64_t data)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, value);
    w114::save(frame, 0x20u, w114::kRa);
    if (data != 0u)
    {
        const uint32_t from = static_cast<uint32_t>(data);
        const uint64_t a = loadDouble241(from);
        const uint64_t b = loadDouble241(from + 8u);
        const uint64_t c = loadDouble241(from + 0x10u);
        storeDouble241(sp + 4u, a);
        storeDouble241(sp + 0xcu, b);
        storeDouble241(sp + 0x14u, c);
    }
    else
    {
        store<uint32_t>(sp + 4u, 0xffffffffu);
        store<uint32_t>(sp + 8u, 0xffffffffu);
    }
    return Sce_ScreamSendCommand_C05449(0x41u, 0x1c, gptr<const uint8_t>(sp), 0u, 0u);
}

// orig zettai 0x0025be40, mugen-1 0x00275a40, mugen-2 0x0025d8f0, eigou-1 0x002827c0, eigou-2 0x00276ab0; cluster C05407
// Driver command 0x3D (block: see build3D241) without callback. Frame 0x40: the block at +0, ra at +0x30.
int32_t Sce_ScreamCommand3D_C05407(uint64_t first, uint64_t second, uint64_t quad, uint32_t word8, uint32_t wordC,
                                   uint32_t half20, uint32_t half22)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30u, w114::kRa);
    build3D241(frame.addr(), first, second, quad, word8, wordC, half20, half22);
    return Sce_ScreamSendCommand_C05449(0x3du, 0x30, gptr<const uint8_t>(frame.addr()), 0u, 0u);
}

// orig zettai 0x0025bef0, mugen-1 0x00275af0, mugen-2 0x0025d9a0, eigou-1 0x00282870, eigou-2 0x00276b60; cluster C05409
// As C05407 with the sender's callback (t3) and user data (the ninth argument, on the caller's stack).
int32_t Sce_ScreamCommand3D_C05409(uint64_t first, uint64_t second, uint64_t quad, uint32_t word8, uint32_t wordC,
                                   uint32_t half20, uint32_t half22, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x30u, w114::kRa);
    build3D241(frame.addr(), first, second, quad, word8, wordC, half20, half22);
    return Sce_ScreamSendCommand_C05449(0x3du, 0x30, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x0025c0d8, mugen-1 0x00275cd8, mugen-2 0x0025db88, eigou-1 0x00282a58, eigou-2 0x00276d48; cluster C05416
// Driver command 0x3E with two words and the caller's callback and user data. Frame 0x20: words +0, ra +0x10.
int32_t Sce_ScreamCommand3E_C05416(uint32_t word0, uint32_t word4, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, word0);
    store<uint32_t>(sp + 4u, word4);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x3eu, 8, gptr<const uint8_t>(sp), callback, userData);
}

// orig zettai 0x0025c1d8, mugen-1 0x00275dd8, mugen-2 0x0025dc88, eigou-1 0x00282b58, eigou-2 0x00276e48; cluster C05419
// Driver command 0x44 with one word and the caller's callback and user data. Frame 0x20: word +0, ra +0x10.
int32_t Sce_ScreamCommand44_C05419(uint32_t value, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint32_t>(frame.addr(), value);
    w114::save(frame, 0x10u, w114::kRa);
    return Sce_ScreamSendCommand_C05449(0x44u, 4, gptr<const uint8_t>(frame.addr()), callback, userData);
}

// orig zettai 0x0025d210, mugen-1 0x00276e10, mugen-2 0x0025ecc0, eigou-1 0x00283b90, eigou-2 0x00277e80; cluster C05473
// Driver command 0x31 with seven words (a0..a3, t0..t2); t3 is the callback, the ninth argument (on the caller's stack)
// the user data. Frame 0x30: words +0, ra +0x20.
int32_t Sce_ScreamCommand31_C05473(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint32_t a4, uint32_t a5,
                                   uint32_t a6, uint64_t callback, uint64_t userData)
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t sp = frame.addr();
    store<uint32_t>(sp, a0);
    store<uint32_t>(sp + 0x10u, a4);
    store<uint32_t>(sp + 4u, a1);
    store<uint32_t>(sp + 8u, a2);
    w114::save(frame, 0x20u, w114::kRa);
    store<uint32_t>(sp + 0xcu, a3);
    store<uint32_t>(sp + 0x14u, a5);
    store<uint32_t>(sp + 0x18u, a6);
    return Sce_ScreamSendCommand_C05449(0x31u, 0x1c, gptr<const uint8_t>(sp), callback, userData);
}
GA2_END_DISC_NS
