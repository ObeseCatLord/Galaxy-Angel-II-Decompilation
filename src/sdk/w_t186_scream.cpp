// Wave t186, sdk: two SCREAM RPC senders. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    uint64_t sext186(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // the completion function the RPC of C05345 names (a label of the program)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kNamedDone186 = 0x00258eb0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kNamedDone186 = 0x00272ab0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kNamedDone186 = 0x0025a960u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kNamedDone186 = 0x0027f830u;
#else
    constexpr uint32_t kNamedDone186 = 0x00273b20u;
#endif

    // eigou-2 has another copy of the kernel call's wrapper
    int32_t pollNamedSema186()
    {
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(sext186(load<uint32_t>(kData_Word_NamedSema_t186)));
#else
        return PollSema_C05772(sext186(load<uint32_t>(kData_Word_NamedSema_t186)));
#endif
    }
}

// orig zettai 0x00259040, mugen-1 0x00272c40, mugen-2 0x0025aaf0, eigou-1 0x0027f9c0, eigou-2 0x00273cb0; cluster C05345
// Starts the no-wait RPC 2 with (id, argument, extra, name): -100 before the client is bound, -200 while the semaphore is
// taken, -210 for no name (the whole register is 0) or an empty one, -91 when the call fails; else 0 with the state word 2.
// The semaphore stays taken until the completion function runs. Frame 0x90.
int32_t Sce_StartNamedRpc_C05345(uint32_t id, uint32_t argument, uint64_t name, uint32_t extra)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x70, 22u);
    w114::save(frame, 0x60, w114::kS5);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x40, w114::kS3);
    w114::save(frame, 0x20, w114::kS1);
    w114::save(frame, 0x80, w114::kRa);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x10, w114::kS0);
    if (load<uint32_t>(kData_Sif_ClientNamed_t186 + 0x24u) == 0u)
        return -100;
    if (pollNamedSema186() < 0)
        return -200;
    if (name == 0u || load<uint8_t>(static_cast<uint32_t>(name)) == 0u)
    {
        (void)SignalSema(sext186(load<uint32_t>(kData_Word_NamedSema_t186)));
        return -210;
    }
    const uint32_t send = kData_Buf_NamedSend_t186;
    (void)Libc_strncpy(gptr<char>(send + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    store<uint32_t>(send, id);
    store<uint32_t>(send + 8u, extra);
    store<uint32_t>(send + 4u, argument);
    store<uint8_t>(send + 0x413u, 0u);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientNamed_t186), 2u, 1u, send, 0x414, kData_Buf_NamedReceive_t186, 4,
                      kNamedDone186, 0u) != 0)
    {
        (void)SignalSema(sext186(load<uint32_t>(kData_Word_NamedSema_t186)));
        return -91;
    }
    store<uint32_t>(kData_Word_NamedState_t186, 2u);
    return 0;
}

// orig zettai 0x0025cca0, mugen-1 0x002768a0, mugen-2 0x0025e750, eigou-1 0x00283620, eigou-2 0x00277910; cluster C05451
// Sends the current command queue (RPC 0x32, no wait) and switches to the other one: resets the free list array of the
// queue, waits for the client to be idle (with a message unless quiet), sends the queue's buffer and empties the other
// queue (count word 0, free bytes 0xffc). v0 is the other queue's buffer. The leaf behind the return is not part of this
// function. Frame 0x70.
int32_t Sce_SendCommandQueue_C05451()
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x50, w114::kS1);
    w114::save(frame, 0x60, w114::kS0);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x30, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x10, w114::kRa);
    const auto index = [] { return load<uint32_t>(kData_Word_QueueIndex_t186) << 2u; };
    const uint32_t first = index();
    const uint32_t countAt = load<uint32_t>(kData_Ptr_QueueSend_t186 + first);
    Axl_InitFreeListArray(gptr<uint32_t>(load<uint32_t>(kData_Ptr_QueueReceive_t186 + first)), load<int32_t>(countAt));
    while (sceSifCheckStatRpc(gptr<void>(kData_Sif_ClientQueue_t186)) != 0)
    {
        if (load<uint32_t>(kData_Word_QueueQuiet_t186) == 0u)
            (void)Libc_printf(gptr<const char>(kData_Str_QueueBusy_t186), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                              0.0f, 0.0f, 0.0f, 0.0f);
        (void)FlushCache(0u);
        ::ga2::abi::spin(8u);
    }
    const uint32_t current = index();
    const uint32_t buffer = load<uint32_t>(kData_Ptr_QueueSend_t186 + current);
    const uint32_t freeBytes = load<uint32_t>(kData_Word_QueueFree_t186 + current);
    const uint32_t count = load<uint32_t>(buffer);
    const uint32_t receive = load<uint32_t>(kData_Ptr_QueueReceive_t186 + current);
    store<uint32_t>(frame.addr(), 0u);
    (void)sceSifCallRpc(gptr<void>(kData_Sif_ClientQueue_t186), 0x32u, 1u, sext186(buffer),
                        static_cast<int32_t>(0x1000u - freeBytes), sext186(receive),
                        static_cast<int32_t>((count << 2u) + 8u), 0u, 0u);
    const uint32_t next = load<uint32_t>(kData_Word_QueueIndex_t186) != 1u ? 1u : 0u;
    store<uint32_t>(kData_Word_QueueIndex_t186, next);
    const uint32_t other = load<uint32_t>(kData_Ptr_QueueSend_t186 + (next << 2u));
    store<uint32_t>(other, 0u);
    store<uint32_t>(kData_Word_QueueFree_t186 + (next << 2u), 0xffcu);
    return static_cast<int32_t>(other);
}
GA2_END_DISC_NS
