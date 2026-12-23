// Wave t175, sdk: sceSifCallRpc, WaitDma and _waitIpuIdle. The names are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sx175(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    gptr<void> ptr175(uint64_t value) { return gptr<void>(static_cast<uint32_t>(value)); }
}

// orig zettai 0x00273430, mugen-1 0x0028f030, mugen-2 0x00274ef0, eigou-1 0x0029bdb0, eigou-2 0x002900b0; cluster C05875
// sceSifCallRpc(client, function, mode, send, sendSize, receive, receiveSize, endFunction, endParameter) (SDK symbol
// match; the ninth argument comes on the stack). Takes a packet from the table, fills the client and the packet, writes back
// the data caches unless mode bit 1, and sends command 0x8000000a. With mode bit 0 (no wait) returns at once; else waits on
// a semaphore of its own for the reply. 0, or -1 (no packet), -2 (not sent), -3 (no semaphore). send, receive and both
// sizes are compared as whole registers.
int32_t sceSifCallRpc(gptr<void> client, uint32_t function, uint32_t mode, uint64_t send, int64_t sendSize,
                      uint64_t receive, int64_t receiveSize, uint64_t endFunction, uint32_t endParameter)
{
    // the port serves this SDK entry itself: a direct call from another native must not go around that
    if (::ga2::native::replaced(kAddr_sceSifCallRpc))
        return ::ga2::abi::callout<int32_t>(kAddr_sceSifCallRpc, client, function, mode, send, sendSize, receive,
                                             receiveSize, endFunction, endParameter);
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x30, w114::kS1);
    w114::save(frame, 0xa0, 30u);
    w114::save(frame, 0x90, 23u);
    w114::save(frame, 0x80, 22u);
    w114::save(frame, 0x70, w114::kS5);
    w114::save(frame, 0x60, w114::kS4);
    w114::save(frame, 0x50, w114::kS3);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0xb0, w114::kRa);
    const uint32_t c = client.addr;
    const uint32_t packet = Sce_AllocTableEntry_C05863(gptr<void>(kData_Obj_SifRpcPackets_t175)).addr;
    if (packet == 0u)
        return -1;

    const uint32_t id = at<uint32_t>(packet + 0x18u);
    at<uint32_t>(c + 0x20u) = endParameter;
    at<uint32_t>(c + 0x04u) = id;
    at<uint32_t>(c + 0x00u) = packet;
    at<uint32_t>(c + 0x1cu) = static_cast<uint32_t>(endFunction);
    at<uint32_t>(c + 0x18u) = static_cast<uint32_t>(w114::reg(28u)); // the caller's gp
    at<uint32_t>(packet + 0x20u) = function;
    at<uint32_t>(packet + 0x24u) = static_cast<uint32_t>(sendSize);
    at<uint32_t>(packet + 0x28u) = static_cast<uint32_t>(receive);
    at<uint32_t>(packet + 0x2cu) = static_cast<uint32_t>(receiveSize);
    at<uint32_t>(packet + 0x14u) = packet;
    const uint32_t recordId = at<uint32_t>(c + 0x24u);
    at<uint32_t>(packet + 0x1cu) = c;
    at<uint32_t>(packet + 0x34u) = recordId;

    if ((mode & 2u) == 0u)
    {
        if (send == receive)
            Sce_SifWriteBackDCache(ptr175(send), sendSize < receiveSize ? receiveSize : sendSize);
        else
        {
            if (sendSize > 0)
                Sce_SifWriteBackDCache(ptr175(send), sendSize);
            if (receiveSize > 0)
                Sce_SifWriteBackDCache(ptr175(receive), receiveSize);
        }
    }

    constexpr uint64_t kCallCommand = 0xffffffff8000000aull;
    if ((mode & 1u) != 0u)
    {
        at<uint32_t>(packet + 0x30u) = endFunction != 0u ? 1u : 0u;
        const uint32_t server = at<uint32_t>(c + 0x14u);
        at<int32_t>(c + 0x08u) = -1;
        if (sceSifSendCmd(kCallCommand, gptr<void>(packet), 0x40u, ptr175(send), gptr<void>(server), sendSize) != 0)
            return 0;
    }
    else
    {
        const uint32_t sp = frame.addr(); // the semaphore parameters
        at<uint32_t>(sp + 0x08u) = 0u;
        at<uint32_t>(sp + 0x14u) = kData_Str_BeforeSifRpcCall_t175 + 0x10u; // "SceSifrpcCall"
        at<uint32_t>(sp + 0x04u) = 1u;
        const int32_t sema = CreateSema(sx175(sp));
        at<int32_t>(c + 0x08u) = sema;
        if (sema < 0)
        {
            Sce_ClearWord18AndBit0At10(gptr<void>(packet));
            return -3;
        }
        at<uint32_t>(packet + 0x30u) = 1u;
        if (sceSifSendCmd(kCallCommand, gptr<void>(packet), 0x40u, ptr175(send), gptr<void>(at<uint32_t>(c + 0x14u)),
                          sendSize) != 0)
        {
            (void)WaitSema(sx175(at<uint32_t>(c + 0x08u)));
            (void)DeleteSema(sx175(at<uint32_t>(c + 0x08u)));
            return 0;
        }
        (void)DeleteSema(sx175(at<uint32_t>(c + 0x08u)));
    }
    Sce_ClearWord18AndBit0At10(gptr<void>(packet));
    return -2;
}

// orig zettai 0x00248ac0, mugen-1 0x002626c0, mugen-2 0x0024a570, eigou-1 0x0026f438, eigou-2 0x00263730; cluster C05128
// WaitDma(channel) (SDK symbol match): waits while STR (bit 8) of the D_CHCR register at `channel` is set. After 0x1000000
// turns every further turn prints "libdma: sync timeout" and calls sceDmaPause. v0 is left 0.
int32_t Sce_WaitDma_C05128(gptr<uint32_t> channel)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x30, w114::kRa);
    w114::save(frame, 0x20, w114::kS2);
    if ((::ga2::load<uint32_t>(channel.addr) & 0x100u) == 0u)
        return 0;
    int32_t remaining = 0x00ffffff;
    for (;;)
    {
        if (remaining < 0)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_DmaTimeout_t175), 0u, 0u, 0u, 0u, 0u, 0u,
                                                      0u);
            (void)sceDmaPause(channel);
        }
        const uint32_t chcr = ::ga2::load<uint32_t>(channel.addr);
        --remaining;
        if ((chcr & 0x100u) == 0u)
            return 0;
        ::ga2::abi::spin();
    }
}

// orig zettai 0x00255fe8, mugen-1 0x0026fbe8, mugen-2 0x00257a98, eigou-1 0x0027c968, eigou-2 0x00270c58; cluster C05306
// _waitIpuIdle(dec) (SDK symbol match): when IPU_CTRL shows busy (bit 31) without the error bit 14, tail jump to
// _sceMpegWaitIpuIdle; else v0 is left 0x80000000.
int32_t Sce_WaitIpuIdle_C05306(gptr<void> dec)
{
    if ((::ga2::load<uint32_t>(0x10002010u) & 0x80004000u) == 0x80000000u)
        return _sceMpegWaitIpuIdle(dec);
    return static_cast<int32_t>(0x80000000u);
}
GA2_END_DISC_NS
