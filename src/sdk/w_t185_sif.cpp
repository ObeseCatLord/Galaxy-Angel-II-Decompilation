// libsif / libkernel pieces (t185): sceSifBindRpc, the request-call handler that follows it, and a data cache
// write-back range.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x270018, mugen-1 0x28bc18, mugen-2 0x271ad8, eigou-1 0x298998, eigou-2 0x28cc98; cluster C05809
// Writes back the data cache over [first, last] (both rounded down to 64), with interrupts off when they were on.
// The result is the one of the last call: EIntr's when it ran, else _sceSDC's.
uint32_t Sce_WriteBackDataCacheRange_C05809(uint64_t first, uint64_t last)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, 18u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    const uint32_t enabled = ::ga2::cop0::status() & 0x10000u;
    if (enabled != 0u)
        (void)DIntr();
    constexpr uint64_t mask = ~uint64_t{0x3f};
    const uint32_t swept = _sceSDC(first & mask, last & mask);
    if (enabled != 0u)
        return static_cast<uint32_t>(EIntr());
    return swept;
}

// orig zettai 0x273250, mugen-1 0x28ee50, mugen-2 0x274d10, eigou-1 0x29bbd0, eigou-2 0x28fed0; cluster C05874
// SDK symbol database name sceSifBindRpc. mode bit 0: no wait. -1 no packet, -2 send failed, -3 no semaphore.
// Frame 0x70: the semaphore parameter at +0, s0..s3 at +0x20..+0x50, ra at +0x60.
int32_t sceSifBindRpc(gptr<void> client, uint32_t sid, uint64_t mode)
{
    // the port serves this SDK entry itself: a direct call from another native must not go around that
    if (::ga2::native::replaced(kAddr_sceSifBindRpc))
        return ::ga2::abi::callout<int32_t>(kAddr_sceSifBindRpc, client, sid, mode);
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x30u, w114::kS1);
    w114::save(frame, 0x50u, 19u);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x60u, w114::kRa);
    const uint32_t sp = frame.addr();
    const uint32_t c = client.addr;
    at<uint32_t>(c + 0x10u) = 0u;
    at<uint32_t>(c + 0x24u) = 0u;
    const uint32_t packet = Sce_AllocTableEntry_C05863(gptr<void>(kData_Obj_SifRpcPackets_t175)).addr;
    if (packet == 0u)
        return -1;
    const uint32_t record = at<uint32_t>(packet + 0x18u);
    at<uint32_t>(c) = packet;
    at<uint32_t>(c + 4u) = record;
    at<uint32_t>(packet + 0x20u) = sid;
    at<uint32_t>(packet + 0x14u) = packet;
    at<uint32_t>(packet + 0x1cu) = c;
    constexpr uint64_t command = 0xffffffff80000009ull;
    const gptr<void> block(packet);
    const gptr<void> none(0u);
    if ((mode & 1u) != 0u)
    {
        at<uint32_t>(c + 8u) = 0xffffffffu;
        if (sceSifSendCmd(command, block, 0x40u, none, none, 0) != 0)
            return 0;
        Sce_ClearWord18AndBit0At10(block);
        return -2;
    }
    const auto semaphore = [&] { return static_cast<uint64_t>(static_cast<int64_t>(at<int32_t>(c + 8u))); };
    at<uint32_t>(sp + 4u) = 1u;
    at<uint32_t>(sp + 0x14u) = kData_Str_BeforeSifRpcCall_t175;
    at<uint32_t>(sp + 8u) = 0u;
    const int32_t created = CreateSema(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(sp))));
    at<int32_t>(c + 8u) = created;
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

// orig zettai 0x2733a0 (0x150 into the range of cluster C05874, the same on every disc)
// The handler of an incoming call request: appends the server data named by the packet (+0x34) to its queue (+0x40),
// copies the request fields, and wakes the queue's thread when it has one and is not active.
void Sce_RpcRequestCall_C05874(gptr<void> packet)
{
    const uint32_t p = packet.addr;
    const uint32_t server = at<uint32_t>(p + 0x34u);
    const uint32_t queue = at<uint32_t>(server + 0x40u);
    if (at<uint32_t>(queue + 0xcu) == 0u)
        at<uint32_t>(queue + 0xcu) = server;
    else
        at<uint32_t>(at<uint32_t>(queue + 0x10u) + 0x3cu) = server;
    at<uint32_t>(queue + 0x10u) = server;
    const auto copyPair = [&](uint32_t fromA, uint32_t toA, uint32_t fromB, uint32_t toB)
    {
        const uint32_t a = at<uint32_t>(p + fromA);
        const uint32_t b = at<uint32_t>(p + fromB);
        at<uint32_t>(server + toA) = a;
        at<uint32_t>(server + toB) = b;
    };
    copyPair(0x14u, 0x20u, 0x1cu, 0x1cu);
    const auto copy = [&](uint32_t from, uint32_t to)
    {
        const uint32_t value = at<uint32_t>(p + from);
        at<uint32_t>(server + to) = value;
    };
    copy(0x20u, 0x24u);
    copy(0x24u, 0x0cu);
    copy(0x28u, 0x28u);
    copy(0x2cu, 0x2cu);
    copy(0x30u, 0x30u);
    copy(0x10u, 0x34u);
    const int32_t thread = at<int32_t>(queue);
    if (thread >= 0 && at<uint32_t>(queue + 4u) == 0u)
        (void)iWakeupThread(static_cast<uint64_t>(static_cast<int64_t>(thread)));
}
GA2_END_DISC_NS
