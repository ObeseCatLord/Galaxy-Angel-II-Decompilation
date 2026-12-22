// Wave t160, sce: sceSifResetIop (C05955) and sceSifSyncIop (C05957). Names: SDK symbol database match.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00278a48, mugen-1 0x00294648, mugen-2 0x0027a508, eigou-1 0x002a13c8, eigou-2 0x002956c8; cluster C05955
// SDK symbol database match: sceSifResetIop. Builds the 0x68 byte reset command (size byte +0, +4 zero, command 0x80000003 +8,
// argument length +0x10, mode +0x14, argument string +0x18) and sends it with one DMA descriptor {buffer, SIF register
// 0x80000000, 0x68, 0x44} built at sp. Frame 0x40: s0 +0x10, s1 +0x20, ra +0x30. Returns 1 when the DMA was queued.
int32_t sceSifResetIop(::ga2::gptr<const char> argument, int32_t mode)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    Sce_RunGpRecords_C06031(0u, 0u);
    Sce_RunGpRecords_C06031(1u, 0u);
#if GA2_DISC_IS(MUGEN_1)
    sceSifStopDma_C07335();
#else
    sceSifStopDma_C05778();
#endif
    const uint32_t destination = static_cast<uint32_t>(sceSifGetReg(0xffffffff80000000ull));
    const uint32_t packet = kData_SifResetPacket_t160;
    ::ga2::store<uint32_t>(packet + 0x14u, static_cast<uint32_t>(mode));
    uint32_t length = 0u;
    if (::ga2::load<int8_t>(argument.addr) != 0)
    {
        do
        {
            const uint8_t byte = ::ga2::load<uint8_t>(argument.addr + length);
            ::ga2::store<uint8_t>(packet + 0x18u + length, byte);
            ++length;
        } while (::ga2::load<int8_t>(argument.addr + length) != 0);
    }
    ::ga2::store<uint32_t>(packet + 4u, 0u);
    const uint64_t first = ::ga2::load<uint64_t>(packet);
    ::ga2::store<uint32_t>(packet + 0x10u, length);
    ::ga2::store<uint32_t>(packet + 8u, 0x80000003u);
    ::ga2::store<uint64_t>(packet, first & 0xffffffff000000ffull);
    ::ga2::store<uint8_t>(packet, 0x68u);
    const uint32_t sp = frame.addr();
    ::ga2::store<uint32_t>(sp + 4u, destination);
    ::ga2::store<uint32_t>(sp + 8u, 0x68u);
    ::ga2::store<uint32_t>(sp + 0xCu, 0x44u);
    ::ga2::store<uint32_t>(sp, packet);
    Sce_SifWriteBackDCache(::ga2::gptr<void>(packet), 0x68);
    sceSifSetReg(4u, 0x40000u);
    if (sceSifSetDma(sp, 1u) == 0)
        return 0;
    sceSifSetReg(4u, 0x10000u);
    sceSifSetReg(4u, 0x20000u);
    sceSifSetReg(0xffffffff80000002ull, 0u);
    sceSifSetReg(0xffffffff80000000ull, 0u);
    return 1;
}

// orig zettai 0x00278bc8, mugen-1 0x002947c8, mugen-2 0x0027a688, eigou-1 0x002a1548, eigou-2 0x00295848; cluster C05957
// SDK symbol database match: sceSifSyncIop. While SIF register 4 lacks bit 0x40000 returns 0; else clears the reset word,
// runs both record tables with argument 1 and returns 1. Frame 0x10: ra +0.
int32_t sceSifSyncIop()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    if ((sceSifGetReg(4u) & 0x40000) == 0)
        return 0;
    Sce_ClearWord_2d251c();
    Sce_RunGpRecords_C06031(1u, 1u);
    Sce_RunGpRecords_C06031(0u, 1u);
    return 1;
}

GA2_END_DISC_NS
