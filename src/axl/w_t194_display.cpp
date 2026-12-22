// The display flip of C04649 (t194): GS privileged registers from the buffered display environment.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x2285e0, mugen-1 0x242038, mugen-2 0x22a090, eigou-1 0x24ed38, eigou-2 0x2430a8; cluster C04649
// Picks the selected environment (C04593, kept at +0x84). When bit 4 of the word +0x50 is set the buffered image is sent:
// waits for the GS path, runs C04607(0) / C05132(1) around sceDmaSend of the word +0xa0 (then restores), or, when that word
// is 0, sceDmaSendN of +0x98 / +0x9c on channel 2. Then writes the registers of the 40 byte record of the index
// (+0x8 SMODE2, +0x0 PMODE, +0x10 DISPFB2, +0x18 DISPLAY2, +0x10 DISPFB1, +0x18 DISPLAY1 with its field at bits 12..22
// one higher). Returns v0 as left: the DISPFB value. Frame 0x30: s1 +0x18, s0 +0x10, ra +0x20; DISPLAY2 spilled at +0.
uint64_t Game_FlipDisplay_C04649()
{
    const uint32_t env = kData_Buf_DisplayEnv_t194;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18, w114::kS1);
    w114::save(frame, 0x10, w114::kS0);
    w114::save(frame, 0x20, w114::kRa);
    ::ga2::store<uint32_t>(env + 0x84u, Axl_GetSelectedEntryWord18());
    if ((::ga2::load<uint32_t>(env + 0x50u) & 0x10u) != 0u)
    {
        (void)sceGsSyncPath(0u);
        if (::ga2::load<uint32_t>(env + 0xa0u) != 0u)
        {
            const uint32_t previous = Unknown_C04607(0u);
            const uint32_t channel = Sce_GetTable10Word(1u);
            (void)sceDmaSend(::ga2::gptr<void>(channel), ::ga2::load<uint32_t>(env + 0xa0u));
            (void)sceGsSyncPath(0u);
            (void)Unknown_C04607(previous);
        }
        else
        {
            const uint32_t channel = Sce_GetTable10Word(2u);
            const uint32_t count = ::ga2::load<uint32_t>(env + 0x9cu);
            const uint32_t address = ::ga2::load<uint32_t>(env + 0x98u);
            sceDmaSendN_C05136(::ga2::gptr<uint32_t>(channel), address, count);
            (void)sceGsSyncPath(0u);
        }
    }
    const uint32_t index = ::ga2::load<uint32_t>(env + 0x84u);
    const uint32_t record = env + index * 40u;
    const uint64_t smode = ::ga2::load<uint64_t>(record + 0x8u);
    ::ga2::store<uint64_t>(frame.addr(), ::ga2::load<uint64_t>(record + 0x18u));
    ::ga2::store<uint64_t>(0x12000020u, smode);
    uint64_t display = ::ga2::load<uint64_t>(frame.addr());
    const uint64_t field = ((((display >> 12u) & 0x7ffu) + 1u) & 0x7ffu) << 12u;
    display = (display & 0xffffffffff800fffull) | field;
    ::ga2::store<uint64_t>(0x12000000u, ::ga2::load<uint64_t>(record));
    ::ga2::store<uint64_t>(0x12000090u, ::ga2::load<uint64_t>(record + 0x10u));
    ::ga2::store<uint64_t>(0x120000a0u, ::ga2::load<uint64_t>(record + 0x18u));
    const uint64_t dispfb = ::ga2::load<uint64_t>(record + 0x10u);
    ::ga2::store<uint64_t>(0x12000070u, dispfb);
    ::ga2::store<uint64_t>(0x12000080u, display);
    return dispfb;
}
GA2_END_DISC_NS
