// orig zettai 0x00275f80, mugen-1 0x00291b80, mugen-2 0x00277a40, eigou-1 0x0029e900, eigou-2 0x00292c00; cluster C05911
// Service calls and stream control: sceAddDrv, a remote-procedure request to the sound module, the movie stream's state
// step and the start of a sound request record.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/ee.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::store128;

namespace
{
    uint64_t sx228s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// sceAddDrv: the file service's add-driver call (function 15). -11 when the call fails or the reply word is 0, else the
// result word the service writes. Frame 0x90: the stack arguments +0 and +8, semaphore parameters +0x10, result +0x30.
int32_t sceAddDrv(uint32_t driver)
{
    ::ga2::GuestFrame frame(0x90u);
    const uint32_t sp = frame.addr();
    const uint32_t packet = kData_Buf_AddDrvPacket_t228;
    w114::save(frame, 0x50u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x80u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS2);
    (void)_sceFsWaitS();
    if (load<uint32_t>(kData_Word_FioInit_t228) == 0u)
        (void)sceFsInit();
    store<uint32_t>(packet + 0xcu, driver);
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x24u, kData_Str_AddDrvSema_t228);
    store<uint32_t>(sp + 0x18u, 0u);
    const uint32_t sema = static_cast<uint32_t>(CreateSema(sx228s(sp + 0x10u)));
    store<uint32_t>(packet, sema);
    store<uint32_t>(packet + 4u, sp + 0x30u);
    store<uint32_t>(packet + 8u, 4u);
    store<uint32_t>(sp, 0u);
    store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>(kData_Sif_ClientFio_t228), 0xfu, 0u, sx228s(packet), 0x10,
                               sx228s(kData_Buf_AddDrvReply_t228), 4, 0u, 0u, 0) < 0)
    {
        (void)DeleteSema(sx228s(sema));
        (void)Sce_SignalFioSema_C05892();
        return -11;
    }
    const uint32_t reply = load<uint32_t>(kData_Buf_AddDrvReply_t228 | 0x20000000u);
    (void)Sce_SignalFioSema_C05892();
    if (reply == 0u)
    {
        (void)DeleteSema(sx228s(sema));
        return -11;
    }
    (void)WaitSema(sx228s(sema));
    (void)DeleteSema(sx228s(sema));
    return load<int32_t>(sp + 0x30u);
}

// orig zettai 0x0025b458, mugen-1 0x00275058, mugen-2 0x0025cf08, eigou-1 0x00281dd8, eigou-2 0x002760c8; cluster C05384
// Sends one request (a0, a1, a2 and the dword a3) to the sound module's RPC server, once the server's status is idle;
// a request while one is already in flight only prints a message (unless messages are off). Frame 0x60.
int32_t Sce_ScreamSendRequest_C05384(uint32_t a0, uint32_t a1, uint32_t a2, uint64_t a3)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    const uint32_t busy = load<uint32_t>(kData_Word_ScreamRequestBusy_t228);
    store128(sp + 0x50u, ::ga2::gpr128(16u));
    store128(sp + 0x40u, ::ga2::gpr128(17u));
    store128(sp + 0x30u, ::ga2::gpr128(18u));
    store128(sp + 0x20u, ::ga2::gpr128(19u));
    w114::save(frame, 0x10u, w114::kRa);
    store<uint32_t>(kData_Word_ScreamRequestResult_t228, 0u);
    if (busy != 0u)
    {
        const uint32_t quiet = load<uint32_t>(kData_Word_ScreamRequestQuiet_t228);
        if (quiet != 0u)
            return static_cast<int32_t>(quiet);
        return Libc_printf(gptr<const char>(kData_Str_ScreamRequestBusy_t228), sx228s(a1), sx228s(a2), a3, sx228s(a1),
                           sx228s(a2), a3, sx228s(a0), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    const uint32_t send = kData_Buf_ScreamRequest_t228;
    const uint32_t block = kData_Buf_ScreamRequestBlock_t228;
    const uint32_t receive = kData_Buf_ScreamRequestReply_t228;
    store<uint32_t>(send + 4u, a1);
    store<uint32_t>(block, a2);
    store<uint64_t>(block + 8u, a3);
    store<uint32_t>(receive, 0xffffffffu);
    store<uint32_t>(send, a0);
    const gptr<void> client(kData_Sif_ClientScreamRequest_t228);
    while (sceSifCheckStatRpc(client) != 0)
    {
        if (load<uint32_t>(kData_Word_ScreamRequestQuiet_t228) == 0u)
        {
            (void)Libc_printf(gptr<const char>(kData_Str_ScreamRequestWait_t228), w114::reg(5), w114::reg(6), w114::reg(7),
                              w114::reg(8), w114::reg(9), w114::reg(10), w114::reg(11), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                              0.0f, 0.0f, 0.0f);
        }
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin();
    }
    store<uint32_t>(kData_Word_ScreamRequestBusy_t228, 1u);
    store<uint32_t>(sp, 0u);
    return sceSifCallRpc(client, 3u, 1u, sx228s(send), 8, sx228s(receive), 4, 0u, 0u);
}

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    constexpr uint32_t kDrive228 = 0x8cu, kDelay228 = 0x68u, kLatch228 = 0x90u;
}
#else
namespace
{
    constexpr uint32_t kDrive228 = 0x88u, kDelay228 = 0x64u, kLatch228 = 0x8cu;
}
#endif

// orig zettai 0x00244d40, mugen-1 0x0025e940, mugen-2 0x002467f0, eigou-1 0x0026b658, eigou-2 0x0025f9b0; cluster C05052
// One step of the movie stream. In state 1 it gives up after 300 steps or a failed drive check, else it pumps the PSS
// stream and the decoder and arms the first transfer; in the other states it feeds the IPU and gives up the same way.
// A registered callback is then called with (2, 0); the result is 0 when the stream is over and 1 otherwise.
int32_t Sce_StreamStep_C05052()
{
    ::ga2::GuestFrame frame(0x30u);
    const uint32_t base = kData_Obj_StreamState_t228;
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    const uint32_t ring = base + 0xc0u;
    if (load<uint32_t>(base) == 1u)
    {
        const uint32_t steps = load<uint32_t>(kData_Word_StreamSteps_t228) + 1u;
        store<uint32_t>(kData_Word_StreamSteps_t228, steps);
        if (static_cast<int32_t>(steps) >= 0x12d)
        {
            store<uint32_t>(base + 0x1b0u, 0u);
            (void)Common_PadRing_C05104(gptr<void>(ring));
            (void)C05084(gptr<void>(ring));
            return 0;
        }
        const gptr<int32_t> drive(base + kDrive228);
        if (Game_CheckDrive_C05114(drive) != 0)
        {
            store<uint32_t>(base + 0x1b0u, 0u);
            return 0;
        }
        const uint64_t mode = Sce_CdStreamStatIfOwned_C05107(gptr<void>(base + kDrive228)) != 0 ? 0u : 1u;
        (void)Game_PumpPssStream_C05022(mode, 3u);
        (void)C05084(gptr<void>(ring));
        if (load<uint32_t>(base + 0x19cu) != 0u)
        {
            (void)C05069(gptr<void>(ring + 0x58u), w114::reg(5), w114::reg(6), w114::reg(7), w114::reg(8), w114::reg(9),
                         w114::reg(10), w114::reg(11));
        }
        if (load<uint32_t>(base + 0x198u) == 0u && Axl_IsBlitRangeValid() != 0u)
        {
            const uint32_t pending = load<uint32_t>(base + 0x19cu);
            store<uint32_t>(base + 0x1a8u, 1u);
            if (pending != 0u)
                (void)Sound_StartBlockTransferTail_C05064(gptr<void>(ring + 0x58u));
            store<uint32_t>(base + 0x198u, 1u);
        }
        if (load<int32_t>(base + 0x194u) < 5)
        {
            int32_t delay = load<int32_t>(base + kDelay228);
            if (delay > 0)
            {
                --delay;
                store<int32_t>(base + kDelay228, delay);
            }
            if (delay != 0)
            {
                const uint32_t latch = load<uint32_t>(base + kLatch228);
                store<uint32_t>(base + 0x194u, latch);
                store<uint32_t>(base + 0x190u, latch);
            }
            else
            {
                if (load<uint32_t>(base + 0x110u) != 2u)
                    (void)Common_PadRing_C05104(gptr<void>(ring));
                if (Sce_Mpeg_IsWord4Clear(gptr<void>(base + 8u)) == 1)
                    (void)Unknown_StoreWord50ReturnOld_C05102(gptr<void>(ring), 3u);
            }
        }
    }
    else
    {
        (void)load<uint32_t>(0x1000b400u); // the IPU input DMA channel's control word, read before the feed
        Game_StartIpuFeedDma_C05029();
        if (load<uint32_t>(kData_Ptr_StreamCallback_t228) == 0u)
        {
            const uint32_t steps = load<uint32_t>(kData_Word_StreamSteps_t228) + 1u;
            store<uint32_t>(kData_Word_StreamSteps_t228, steps);
            if (static_cast<int32_t>(steps) >= 0x12d)
            {
                (void)Game_AddSequenceEndInState2_C05026();
                store<uint32_t>(base + 0x1b0u, 0u);
                return 0;
            }
        }
    }
    const uint32_t callback = load<uint32_t>(kData_Ptr_StreamCallback_t228);
    if (callback != 0u)
        ::ga2::call<void(uint32_t, uint32_t)>(callback, 2u, 0u);
    return 1;
}

// orig zettai 0x00219f80, mugen-1 0x002337b0, mugen-2 0x0021ba30, eigou-1 0x002404b0, eigou-2 0x00234820; cluster C04436
// Takes a free record (state word +0x80 is 0) of the multistream request table, sends the start command for it and
// fills it; returns the record's id word, or 0 with two messages when no record is free.
uint32_t Sce_MultiStreamStartRequest_C04436(uint32_t a0, uint32_t a1)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t table = kData_Obj_MultiStream_t228;
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x18u, w114::kRa);
    const int32_t count = load<int32_t>(table + 0x1acu);
    uint32_t record = 0u;
    int32_t i = 0;
    if (count > 0)
    {
        uint32_t next = load<uint32_t>(table + 0x1a8u);
        do
        {
            if (load<uint32_t>(next + 0x80u) == 0u)
            {
                record = next;
                break;
            }
            next += 0xb8u;
            ++i;
        } while (i < count);
    }
    if (record == 0u)
    {
        const uint64_t a3 = count > 0 ? static_cast<uint64_t>(static_cast<int64_t>(count)) : w114::reg(7);
        (void)Libc_printf(gptr<const char>(kData_Str_MultiStreamNoRecord_t228), sx228s(kData_Str_MultiStreamName_t228),
                          static_cast<uint64_t>(static_cast<int64_t>(i)), a3, w114::reg(8), w114::reg(9), w114::reg(10),
                          w114::reg(11), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
        (void)Libc_printf(gptr<const char>(kData_Str_MultiStreamLimit_t228), w114::reg(5), w114::reg(6), w114::reg(7),
                          w114::reg(8), w114::reg(9), w114::reg(10), w114::reg(11), 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
        return 0u;
    }
    const uint32_t id = load<uint16_t>(record + 0x84u);
    (void)Game_SoundCommand1E_C04247(static_cast<uint64_t>(id | 0x10000000u), a0, a1, 1u, 0u);
    const uint32_t from = kData_Str_MultiStreamTag_t228;
    const uint64_t head = load<uint64_t>(from);
    const uint32_t tail = load<uint32_t>(from + 8u);
    store<uint64_t>(record, head);
    store<uint32_t>(record + 8u, tail);
    store<uint32_t>(record + 0x90u, 1u);
    store<uint32_t>(record + 0x88u, a0);
    store<uint32_t>(record + 0x8cu, a1);
    store<uint32_t>(record + 0x80u, 3u);
    store<uint32_t>(record + 0x94u, 0u);
    store<uint32_t>(record + 0x98u, 0u);
    store<uint32_t>(record + 0x9cu, 0u);
    store<uint32_t>(record + 0xacu, 0u);
    store<uint32_t>(record + 0xb4u, 0u);
    return load<uint32_t>(record + 0x84u);
}
GA2_END_DISC_NS
