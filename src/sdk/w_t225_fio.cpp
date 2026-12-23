// t225: libsif sceSifGetOtherData and libfs sceDclose.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxf225(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00272f88, mugen-1 0x0028eb88, mugen-2 0x00274a48, eigou-1 0x0029b908, eigou-2 0x0028fc08; cluster C05870
// SDK symbol database name sceSifGetOtherData: asks the other processor for `size` bytes at src into dest; `rd` is the
// receive record (+0 packet, +4 record, +8 semaphore). mode bit 0: no wait. -1 no packet, -2 send failed, -3 no
// semaphore. Frame 0x90: the semaphore parameter at +0, s0..s5 at +0x20..+0x70, ra at +0x80.
int32_t sceSifGetOtherData(gptr<void> rd, uint32_t src, uint32_t dest, uint32_t size, uint32_t mode)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x30u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS5);
    w114::save(frame, 0x60u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x80u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t r = rd.addr;
    const uint32_t packet = Sce_AllocTableEntry_C05863(gptr<void>(kData_Obj_SifRpcPackets_t225)).addr;
    if (packet == 0u)
        return -1;
    const uint32_t record = at<uint32_t>(packet + 0x18u);
    at<uint32_t>(r) = packet;
    at<uint32_t>(r + 4u) = record;
    at<uint32_t>(packet + 0x20u) = src;
    at<uint32_t>(packet + 0x24u) = dest;
    at<uint32_t>(packet + 0x28u) = size;
    at<uint32_t>(packet + 0x14u) = packet;
    at<uint32_t>(packet + 0x1cu) = r;
    constexpr uint64_t command = 0xffffffff8000000cull;
    const gptr<void> block(packet);
    const gptr<void> none(0u);
    if ((mode & 1u) != 0u)
    {
        at<uint32_t>(r + 8u) = 0xffffffffu;
        if (sceSifSendCmd(command, block, 0x40u, none, none, 0) != 0)
            return 0;
        Sce_ClearWord18AndBit0At10(block);
        return -2;
    }
    const auto semaphore = [&] { return sxf225(at<uint32_t>(r + 8u)); };
    at<uint32_t>(sp + 4u) = 1u;
    at<uint32_t>(sp + 0x14u) = kData_Str_GetOtherDataSema_t225;
    at<uint32_t>(sp + 8u) = 0u;
    const int32_t created = CreateSema(sxf225(sp));
    at<int32_t>(r + 8u) = created;
    if (created < 0)
    {
        Sce_ClearWord18AndBit0At10(block);
        return -3;
    }
    if (sceSifSendCmd(command, block, 0x40u, none, none, 0) == 0)
    {
        Sce_ClearWord18AndBit0At10(block);
        (void)DeleteSema(semaphore());
        return -2;
    }
    (void)WaitSema(semaphore());
    (void)DeleteSema(semaphore());
    return 0;
}

// orig zettai 0x00276198, mugen-1 0x00291d98, mugen-2 0x00277c58, eigou-1 0x0029eb18, eigou-2 0x00292e18; cluster C05914
// SDK symbol database name sceDclose(fd): -9 for a bad or closed descriptor or an uninitialised service, -11 when the
// call (function 10) fails or the reply word is 0, else the service's result when negative and 0 otherwise. Frame 0xa0.
int32_t sceDclose(uint64_t fd)
{
    ::ga2::GuestFrame frame(0xa0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x90u, w114::kRa);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x50u, w114::kS1);
    const uint32_t entry = get_iob(fd).addr;
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_Word_FioInit_t225) == 0u || entry == 0u || load<uint32_t>(entry + 4u) == 0u)
    {
        (void)Sce_SignalFioSema_C05892();
        return -9;
    }
    const uint32_t packet = kData_Buf_FioPacket_t225;
    const uint32_t handle = load<uint32_t>(entry);
    store<uint32_t>(packet + 0xcu, handle);
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_SceDcloseSema_t225);
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sxf225(sp + 0x10u)));
    store<uint32_t>(packet, sema);
    store<uint32_t>(packet + 4u, sp + 0x30u);
    store<uint32_t>(packet + 8u, 4u);
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_Sif_ClientFio_t225), 0xau, 0u, sxf225(packet), 0x14,
                               sxf225(kData_Buf_FioReply_t225), 4, 0u, 0u, 0) < 0)
    {
        (void)DeleteSema(sxf225(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    store<uint32_t>(entry + 4u, 0u);
    const uint32_t reply = load<uint32_t>(kData_Buf_FioReply_t225 | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sxf225(sema));
        return -11;
    }
    (void)WaitSema(sxf225(sema));
    (void)DeleteSema(sxf225(sema));
    const int32_t result = load<int32_t>(sp + 0x30u);
    return result > -1 ? 0 : result;
}
GA2_END_DISC_NS
