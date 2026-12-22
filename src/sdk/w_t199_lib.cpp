// t199: three small SDK routines: a tail call into the sound block transfer (C05064), sceCdReadClock (C05221) and the
// routine that hands the decoded movie picture out (C05273).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t199.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t lw199l(uint32_t at) { return ::ga2::load<uint32_t>(at); }
    uint64_t sx199l(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x245678, mugen-1 0x25f278, mugen-2 0x247128, eigou-1 0x26bfb8, eigou-2 0x2602e8; cluster C05064
// Saves and reloads ra, then tail calls Sound_StartBlockTransfer_C05063 with the same a0.
int32_t Sound_StartBlockTransferTail_C05064(gptr<void> self)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Sound_StartBlockTransfer_C05063(self);
}

// orig zettai 0x24d1f0, mugen-1 0x266df0, mugen-2 0x24eca0, eigou-1 0x273b68, eigou-2 0x267e60; cluster C05221
// sceCdReadClock: asks the CD server (function 1, 16 reply bytes); the 8 bytes at reply+4 go to `clock` and the reply's
// first word is the result. 0 when the command is refused or the call fails. Frame 0x40: s0 +0x10, s1 +0x20, ra +0x30;
// +0 is the callee's ninth argument.
int32_t Sce_CdReadClock_C05221(gptr<void> clock)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    if (_sceCd_scmd_prechk(0xfu) == 0)
        return 0;
    constexpr uint32_t reply = kData_CdReply_t199;
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientCdScmd_t190), 1u, 0u, 0u, 0, static_cast<uint64_t>(reply), 0x10, 0u, 0u) < 0)
    {
        (void)SignalSema(sx199l(lw199l(kData_Word_CdScmdSema_t190)));
        return 0;
    }
    const uint64_t time = ::ga2::load<uint64_t>((reply + 4u) | 0x20000000u);
    ::ga2::store<uint64_t>(clock.addr, time);
    const uint32_t sema = lw199l(kData_Word_CdScmdSema_t190);
    const uint32_t result = lw199l(reply | 0x20000000u);
    (void)SignalSema(sx199l(sema));
    return static_cast<int32_t>(result);
}

// orig zettai 0x24fe10, mugen-1 0x269a10, mugen-2 0x2518c0, eigou-1 0x276788, eigou-2 0x26aa80; cluster C05273
// With a non-zero `flag` the picture is put out: a frame picture (+0x184 == 3) through _dispRefImage with the request at
// +0x1d4 (+0x160 == 3) or +0x1c8, else the field pair through _dispRefImageField. The count arguments they are given
// are not parameters of the natives. Then a state (+0x108) of 1 becomes 2. Returns 2 when it did, else 1.
// Frame 0x20: s0 +0, ra +0x10.
int32_t Sce_MpegOutputFrame_C05273(gptr<void> mpeg, int64_t count, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    (void)count;
    const uint32_t self = mpeg.addr;
    if (flag != 0u)
    {
        if (lw199l(self + 0x184u) == 3u)
        {
            const uint32_t request = lw199l(self + 0x160u) == 3u ? lw199l(self + 0x1d4u) : lw199l(self + 0x1c8u);
            (void)_dispRefImage(sx199l(self), gptr<void>(request));
        }
        else
        {
            const bool frameStructure = lw199l(self + 0x160u) == 3u;
            const uint32_t first = lw199l(self + (frameStructure ? 0x1e4u : 0x1d8u));
            const uint32_t second = lw199l(self + (frameStructure ? 0x1f4u : 0x1e8u));
            (void)_dispRefImageField(sx199l(self), gptr<void>(first), gptr<void>(second));
        }
    }
    if (lw199l(self + 0x108u) != 1u)
        return 1;
    ::ga2::store<uint32_t>(self + 0x108u, 2u);
    return 2;
}
GA2_END_DISC_NS
