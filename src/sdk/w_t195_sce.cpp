// t195: a FIO semaphore signal, two libcdvd RPC calls and the SCREAM send-and-wait. Names marked descriptive have no symbol.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t107.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx195(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void print195(uint32_t format)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }
}

// orig zettai 0x00274278, mugen-1 0x0028fe78, mugen-2 0x00275d38, eigou-1 0x0029cbf8, eigou-2 0x00290ef8; cluster C05892
// descriptive name: signals the FIO semaphore (a tail call: v0 is SignalSema's). The code behind the jump in the cluster's
// listing is a separate body that nothing references; it stays with the recompiled code.
int32_t Sce_SignalFioSema_C05892()
{
    return SignalSema(sx195(load<uint32_t>(kData_Word_FsSema_t107)));
}

// orig zettai 0x0024d040, mugen-1 0x00266c40, mugen-2 0x0024eaf0, eigou-1 0x002739b8, eigou-2 0x00267cb0; cluster C05218
// sceCdStatus (SDK symbol database match): the drive state from RPC 0xc; -1 when the command channel is busy or the call
// fails. The answer is read uncached before the semaphore is signalled. Frame 0x30.
int32_t sceCdStatus()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x20u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    if (_sceCd_scmd_prechk(2u) == 0)
        return -1;
    const uint32_t answer = kData_Buf_CdReadyReceive_t192;
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientCdStatus_t195), 0xcu, 0u, 0u, 0, sx195(answer), 4, 0u, 0u) < 0)
    {
        (void)SignalSema(sx195(load<uint32_t>(kData_Word_CdReadySema_t192)));
        return -1;
    }
    const uint32_t sema = load<uint32_t>(kData_Word_CdReadySema_t192);
    const int32_t result = load<int32_t>(answer | 0x20000000u);
    (void)SignalSema(sx195(sema));
    if (load<int32_t>(kData_Word_CdDebug_t192) >= 2)
        print195(kData_Str_CdStatus_t195);
    return result;
}

// orig zettai 0x0024d628, mugen-1 0x00267228, mugen-2 0x0024f0d8, eigou-1 0x00273fa0, eigou-2 0x00268298; cluster C05231
// sceCdStream (SDK symbol database match): sends the stream command (four words and, for a mode pointer, its first three
// bytes) with RPC 9. Returns the answer; 0 when the command channel is busy or the call fails. Frame 0xa0.
int32_t sceCdStream(uint32_t lbn, uint32_t sectors, uint32_t buffer, uint32_t command, uint64_t mode)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x80u, 23u);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x90u, w114::kRa);
    w114::save(frame, 0x70u, 22u);
    if (_sceCd_ncmd_prechk(0xfu) == 0)
        return 0;
    const uint32_t block = kData_Buf_CdStreamSend_t195;
    int32_t level = load<int32_t>(kData_Word_CdDebug_t192);
    if (level > 0)
    {
        print195(kData_Str_CdStreamCall_t195);
        level = load<int32_t>(kData_Word_CdDebug_t192);
    }
    store<uint32_t>(block, lbn);
    store<uint32_t>(block + 4u, sectors);
    store<uint32_t>(block + 8u, buffer);
    store<uint32_t>(block + 0xcu, command);
    if (mode != 0u)
    {
        const uint32_t from = static_cast<uint32_t>(mode);
        store<uint8_t>(block + 0x10u, load<uint8_t>(from));
        store<uint8_t>(block + 0x11u, load<uint8_t>(from + 1u));
        store<uint8_t>(block + 0x12u, load<uint8_t>(from + 2u));
    }
    if (level > 0)
        print195(kData_Str_CdStreamCmd_t195);
    Sce_SifWriteBackDCache(gptr<void>(block), 0x14);
    const uint32_t answer = kData_Buf_CdStreamReceive_t195;
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(kData_Sif_ClientCdStream_t195), 9u, 0u, sx195(block), 0x14, sx195(answer), 4, 0u, 0u) < 0)
    {
        (void)SignalSema(sx195(load<uint32_t>(kData_Word_CdSearchSema_t192)));
        return 0;
    }
    if (load<int32_t>(kData_Word_CdDebug_t192) > 0)
        print195(kData_Str_CdStreamEnd_t195);
    const uint32_t sema = load<uint32_t>(kData_Word_CdSearchSema_t192);
    const int32_t result = load<int32_t>(answer | 0x20000000u);
    (void)SignalSema(sx195(sema));
    return result;
}

// orig zettai 0x0025c7f0, mugen-1 0x002763f0, mugen-2 0x0025e2a0, eigou-1 0x00283170, eigou-2 0x00277460; cluster C05448
// descriptive name: sends `size` bytes to the SCREAM server function and waits for the answer. Copies the bytes to the
// send buffer, waits for the previous request, then the client, calls, waits for the completion flag, and sends the
// command queue when it has entries and nothing holds it. v0 is the word at +4 of the answer. Frame 0x70.
int32_t Sce_ScreamSendAndWait_C05448(uint32_t function, int64_t size, gptr<const void> source)
{
    ::ga2::GuestFrame frame(0x70u);
    auto save128 = [&](uint32_t offset, unsigned r) { ::ga2::store128(frame.addr() + offset, ::ga2::g_env.ctx->r[r]); };
    save128(0x60u, 16u);
    save128(0x50u, 17u);
    save128(0x30u, 19u);
    save128(0x20u, 20u);
    save128(0x40u, 18u);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t send = kData_Buf_ScreamRpcSend_t195, receive = kData_Obj_ScreamRpcReceive_t195,
                   client = kData_Sif_ClientQueue_t186;
    if (size > 0)
    {
        int64_t i = 0;
        do
        {
            const uint8_t byte = load<uint8_t>(source.addr + static_cast<uint32_t>(i));
            store<uint8_t>(send + static_cast<uint32_t>(i), byte);
            i = static_cast<int32_t>(static_cast<uint32_t>(i) + 1u);
        } while (i < size);
    }
    while (load<uint32_t>(kData_Word_RpcPending_t159) != 0u)
    {
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin(6u);
    }
    Axl_InitFreeListArray(gptr<uint32_t>(receive), 1);
    while (sceSifCheckStatRpc(gptr<void>(client)) != 0)
    {
        if (load<uint32_t>(kData_Word_QueueQuiet_t186) == 0u)
            (void)Libc_printf(gptr<const char>(kData_Str_QueueBusy_t186), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                              0.0f, 0.0f, 0.0f, 0.0f);
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin(8u);
    }
    store<uint32_t>(frame.addr(), 0u);
    if (size != 0)
        (void)sceSifCallRpc(gptr<void>(client), function, 1u, sx195(send), size, sx195(receive), 0xc, 0u, 0u);
    else
        (void)sceSifCallRpc(gptr<void>(client), function, 1u, 0u, 0, sx195(receive), 0xc, 0u, 0u);
    while (Sce_ScreamRpcDone_C05379() == 0)
        ::ga2::abi::spin(7u);
    const int32_t result = load<int32_t>(receive + 4u);
    const uint32_t index = load<uint32_t>(kData_Word_QueueIndex_t186) << 2u;
    const uint32_t queue = load<uint32_t>(kData_Ptr_QueueSend_t186 + index);
    if (load<uint32_t>(queue) != 0u && load<uint32_t>(kData_Word_ScreamHold_t190) == 0u)
        (void)Sce_SendCommandQueue_C05451();
    return result;
}
GA2_END_DISC_NS
