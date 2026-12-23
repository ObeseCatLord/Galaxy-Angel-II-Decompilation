// Wave t226, sdk: sceDread over the file service (the protocol of sceRead, t202). Name from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t226.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxFs226(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00276300, mugen-1 0x00291f00, mugen-2 0x00277dc0, eigou-1 0x0029ec80, eigou-2 0x00292f80; cluster C05915
// sceDread (SDK symbol database match): function 0xb of the file service. -9 without sceFsInit, an entry or an open
// flags word; -11 when the call fails (after waiting on the request's semaphore, which is left in place) or the IOP
// refuses it; otherwise the result the command handler leaves at sp+0x30. Frame 0x90: the semaphore parameters at
// +0x10, the result at +0x30.
int32_t sceDread(uint64_t fd, gptr<void> buffer)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x80u, w114::kRa);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    uint32_t flags = 0u;
    if (load<uint32_t>(kData_FsInitDone_t202) != 0u && entry != 0u)
        flags = load<uint32_t>(entry + 4u);
    if (flags == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }
    const uint32_t descriptor = load<uint32_t>(entry);
    store<uint32_t>(send + 0x10u, buffer.addr);
    store<uint32_t>(send + 0xcu, descriptor);
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_StrDreadSema_t226);
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sxFs226(sp + 0x10u)));
    const uint32_t receive = kData_FsReceive_t202;
    store<uint32_t>(send, sema);
    store<uint32_t>(send + 4u, sp + 0x30u);
    store<uint32_t>(send + 8u, 4u);
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), 0xbu, 0u, sxFs226(send), 0x20, sxFs226(receive), 4, 0u,
                               0u, 0) < 0)
    {
        (void)WaitSema(sxFs226(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t reply = load<uint32_t>(receive | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sxFs226(sema));
        return -11;
    }
    (void)WaitSema(sxFs226(sema));
    (void)DeleteSema(sxFs226(sema));
    return load<int32_t>(sp + 0x30u);
}

// orig zettai 0x00274640, mugen-1 0x00290240, mugen-2 0x00276100, eigou-1 0x0029cfc0, eigou-2 0x002912c0; cluster C05897
// sceFsSetIopBuf (SDK symbol database match): function 0xfe of the file service. -0x10004 while C05895 says so, -0x10
// with files open, -0x16 unless the address is 16 KiB aligned, non zero and below 1 MiB and the size is 1..32 (both
// tested as 64-bit values), -11 when the call fails; else the IOP's answer. Frame 0x50: s0..s2 +0x10..+0x30, ra +0x40.
int32_t sceFsSetIopBuf(uint64_t address, uint64_t size)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x40u, w114::kRa);
    w114::save(frame, 0x30u, w114::kS2);
    const uint32_t sp = frame.addr(), send = kData_FsSend_t202;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_FsInitDone_t202) == 0u)
        (void)sceFsInit();
    const auto refuse = [](int32_t result) {
        (void)Sce_SignalFioSema_C05892();
        return result;
    };
    if (Sce_ThreeWordsAllDiff_C05895() != 0)
        return refuse(static_cast<int32_t>(0xfffefffcu));
    if (use_iob_cnt() != 0)
        return refuse(-0x10);
    if ((address & 0x3fffu) != 0u || address == 0u || 0xfffffu < address || size == 0u || !(size < 0x21u))
        return refuse(-0x16);
    store<uint32_t>(send, static_cast<uint32_t>(address));
    store<uint32_t>(send + 4u, static_cast<uint32_t>(size));
    const uint32_t receive = kData_FsReceive_t202;
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_FsClient_t202), 0xfeu, 0u, sxFs226(send), 8, sxFs226(receive), 4, 0u, 0u,
                               0) < 0)
        return refuse(-11);
    const int32_t reply = load<int32_t>(receive | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    return reply;
}
GA2_END_DISC_NS
