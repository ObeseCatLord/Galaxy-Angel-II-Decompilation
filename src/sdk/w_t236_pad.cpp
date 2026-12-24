// t236: three pad library requests, the libcdvd command callback setter and libmpeg's copyright extension. Names are SDK
// symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t222.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The pad packet goes out and comes back in the same 0x80 bytes; the ninth argument (0) at `sp`.
    int32_t padCall236(uint32_t sp)
    {
        const uint32_t packet = kData_Buf_PadPacket_t186;
        store<uint32_t>(sp, 0u);
        return sceSifCallRpc(gptr<void>(kData_Sif_ClientPad_t186), 1u, 0u, packet, 0x80, packet, 0x80, 0u, 0u);
    }
}

// orig zettai 0x0024b3b8, mugen-1 0x00264fb8, mugen-2 0x0024ce68, eigou-1 0x00271d30, eigou-2 0x00266028; cluster C05187
// scePadSetVrefParam: request 0xb with port, slot and 12 bytes of parameters (unaligned) at +0xc. 0 when the call fails,
// else the answer word +0x1c; an answer of 1 sets the request state to 2 first (the word is then read again). Frame 0x50:
// ninth argument +0, s0 +0x10, s1 +0x20, s2 +0x30, ra +0x40.
int32_t scePadSetVrefParam(uint32_t port, uint32_t slot, gptr<const uint8_t> parameters)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x40u, w114::kRa);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet + 4u, port);
    store<uint32_t>(packet, 0xbu);
    store<uint32_t>(packet + 8u, slot);
    uint8_t bytes[12];
    for (uint32_t i = 0u; i < 12u; ++i)
        bytes[i] = load<uint8_t>(parameters.addr + i);
    for (uint32_t i = 0u; i < 12u; ++i)
        store<uint8_t>(packet + 0xcu + i, bytes[i]);
    if (padCall236(frame.addr()) < 0)
        return 0;
    int32_t answer = load<int32_t>(packet + 0x1cu);
    if (answer == 1)
    {
        (void)scePadSetReqState(static_cast<int32_t>(port), static_cast<int32_t>(slot), 2u);
        answer = load<int32_t>(packet + 0x1cu);
    }
    return answer;
}

// orig zettai 0x0024b4f0, mugen-1 0x002650f0, mugen-2 0x0024cfa0, eigou-1 0x00271e68, eigou-2 0x00266160; cluster C05189
// scePadGetSlotMax: request 0xd with the port; the answer word +0xc, or 0 when the call fails. Frame 0x30: s0 +0x10,
// ra +0x20.
int32_t scePadGetSlotMax(uint32_t port)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet + 4u, port);
    store<uint32_t>(packet, 0xdu);
    if (padCall236(frame.addr()) < 0)
        return 0;
    return load<int32_t>(packet + 0xcu);
}

// orig zettai 0x0024b5c0, mugen-1 0x002651c0, mugen-2 0x0024d070, eigou-1 0x00271f38, eigou-2 0x00266230; cluster C05191
// scePadSetWarningLevel: request 0x14 with the level; the answer word +8, or 0 when the call fails. Frame 0x30: s0 +0x10,
// ra +0x20.
int32_t scePadSetWarningLevel(uint32_t level)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t packet = kData_Buf_PadPacket_t186;
    store<uint32_t>(packet + 4u, level);
    store<uint32_t>(packet, 0x14u);
    if (padCall236(frame.addr()) < 0)
        return 0;
    return load<int32_t>(packet + 8u);
}

// orig zettai 0x0024b850, mugen-1 0x00265450, mugen-2 0x0024d300, eigou-1 0x002721c8, eigou-2 0x002664c0; cluster C05197
// sceCdCallback: when no command runs, installs the callback and the caller's gp with interrupts off and returns the old
// callback; else 0. Frame 0x30: s0 +0, s1 +0x10, ra +0x20.
int32_t sceCdCallback(uint32_t callback)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    if (sceCdSync(1u) != 0)
        return 0;
    const int32_t enabled = DIntr();
    const int32_t previous = load<int32_t>(kData_Ptr_CdCallback_t222);
    store<uint32_t>(kData_Ptr_CdCallback_t222, callback);
    store<uint32_t>(kData_Word_CdCallbackGp_t222, static_cast<uint32_t>(w114::reg(28u)));
    if (enabled != 0)
        (void)EIntr();
    return previous;
}

// orig zettai 0x00258398, mugen-1 0x00271f98, mugen-2 0x00259e48, eigou-1 0x0027ed18, eigou-2 0x00273008; cluster C05333
// _copyrightExtension: passes over the extension's fields by asking for the next 1, 8, 1, 7, 1, 20, 1, 22, 1 and 22 bits;
// returns what the last request returns. Frame 0x20: s0 +0, ra +0x10.
int32_t _copyrightExtension(gptr<void> decoder)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    static constexpr uint32_t kBits[9] = {1u, 8u, 1u, 7u, 1u, 0x14u, 1u, 0x16u, 1u};
    for (const uint32_t bits : kBits)
        (void)_sceMpegNextBit(decoder, bits);
    return _sceMpegNextBit(decoder, 0x16u);
}
GA2_END_DISC_NS
