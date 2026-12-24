// t243: libsif's IOP status test and ELF part load, the two retry alarms of the request handlers and libfileio's power
// off interrupt handler.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t243.h"
#include "ga2/ee.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

namespace
{
    uint64_t sx243s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // the two alarms' answer: 0 when the command went out, else 0x800 (the alarm is set again after that time)
    int32_t retryAnswer243(int32_t sent) { return sent != 0 ? 0 : 0x800; }
}

// orig zettai 0x00278ba0, mugen-1 0x002947a0, mugen-2 0x0027a660, eigou-1 0x002a1520, eigou-2 0x00295820; cluster C05956
// sceSifIsAliveIop (SDK symbol database match): bit 16 of SIF register 4. Frame 0x10: ra at +0.
int32_t sceSifIsAliveIop()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return (static_cast<uint32_t>(sceSifGetReg(4u)) & 0x10000u) != 0u ? 1 : 0;
}

// orig zettai 0x00278830, mugen-1 0x00294430, mugen-2 0x0027a2f0, eigou-1 0x002a11b0, eigou-2 0x002954b0; cluster C05952
// Descriptive name: _sceSifLoadElfPart with loader function 1. Frame 0x10: ra at +0. The unreferenced routine at +0x20
// of the range (the same call with a fixed section name) is not translated.
int32_t Sce_SifLoadElfPart_C05952(gptr<const char> path, gptr<const char> section, gptr<uint32_t> out)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return _sceSifLoadElfPart(path, section, out, 1u);
}

// orig zettai 0x00272e78, mugen-1 0x0028ea78, mugen-2 0x00274938, eigou-1 0x0029b7f8, eigou-2 0x0028faf8; cluster C05868
// _alarm_rdata (SDK symbol database match): the timer alarm of _request_rdata: sends the reply packet (the alarm's
// fourth argument) again with the data it names. Frame 0x10: ra at +0.
int32_t _alarm_rdata(uint64_t unk_id, uint64_t unk_time, uint64_t unk_a2, gptr<void> packet)
{
    (void)unk_id;
    (void)unk_time;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    const uint32_t p = packet.addr;
    const uint32_t source = load<uint32_t>(p + 0x24u);
    const uint32_t target = load<uint32_t>(p + 0x28u);
    const int32_t length = load<int32_t>(p + 0x2cu);
    return retryAnswer243(
        isceSifSendCmd(sx243s(0x80000008u), packet, 0x40u, gptr<void>(source), gptr<void>(target), length));
}

// orig zettai 0x00273140, mugen-1 0x0028ed40, mugen-2 0x00274c00, eigou-1 0x0029bac0, eigou-2 0x0028fdc0; cluster C05872
// _alarm_bind (SDK symbol database match): the timer alarm of _request_bind: sends the reply packet again, without data.
// Frame 0x10: ra at +0.
int32_t _alarm_bind(uint64_t unk_id, uint64_t unk_time, uint64_t unk_a2, gptr<void> packet)
{
    (void)unk_id;
    (void)unk_time;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return retryAnswer243(isceSifSendCmd(sx243s(0x80000008u), packet, 0x40u, gptr<void>(0u), gptr<void>(0u), 0));
}

// orig zettai 0x00274328, mugen-1 0x0028ff28, mugen-2 0x00275de8, eigou-1 0x0029cca8, eigou-2 0x00290fa8; cluster C05893
// _sceFs_Poff_Intr (SDK symbol database match): the record (a1) holds a callback and its argument; calls it under the
// library's gp word (a1 still holds the record), then enables interrupts. Frame 0x20: s0 +0, ra +0x10.
void _sceFs_Poff_Intr(uint64_t unk_a0, gptr<uint32_t> record)
{
    (void)unk_a0;
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t callback = load<uint32_t>(record.addr);
    w114::save(frame, 0x10u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    if (callback != 0u)
    {
        ::ga2::GpScope gp(load<uint32_t>(kData_Word_FsPoffGp_t243));
        (void)::ga2::call<uint64_t(int32_t, gptr<uint32_t>)>(callback, load<int32_t>(record.addr + 4u), record);
    }
    ::ga2::cop0::sync();
    ::ga2::cop0::ei();
}
GA2_END_DISC_NS
