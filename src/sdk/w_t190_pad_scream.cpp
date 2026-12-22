// t190: libpad's DMA buffer reader (SDK symbol database name) and the SCREAM library's callback poll (descriptive name).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxPad190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t wordPad190(uint32_t address) { return ::ga2::load<uint32_t>(address); }
}

// orig zettai 0x0024a748, mugen-1 0x00264348, mugen-2 0x0024c1f8, eigou-1 0x002710c0, eigou-2 0x002653b8; cluster C05174
// scePadGetDmaStr: of the two 0x80-byte halves of the port's DMA buffer the newer one (by the counters at +0x58 and
// +0xd8), copied to destination (when non-zero as a whole register) in blocks of 32 bytes; its address is returned.
gptr<void> scePadGetDmaStr(int32_t port, int32_t slot, uint64_t destination)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    const int32_t wasEnabled = DIntr();
    const uint32_t entry = kData_Ptr_PadDmaTable_t190 + static_cast<uint32_t>(slot) * 0x1cu +
                           static_cast<uint32_t>(port) * 0x70u;
    const uint32_t buffer = wordPad190(entry);
    (void)Sce_WriteBackDataCacheRange_C05809(sxPad190(buffer), sxPad190(buffer + 0xffu));
    const int32_t first = static_cast<int32_t>(wordPad190(buffer + 0x58u));
    const int32_t second = static_cast<int32_t>(wordPad190(buffer + 0xd8u));
    const uint32_t source = buffer + (first < second ? 0x80u : 0u);
    if (destination != 0u)
    {
        const uint32_t to = static_cast<uint32_t>(destination);
        for (uint32_t block = 0; block < 0x80u; block += 0x20u)
        {
            uint64_t words[4];
            for (uint32_t i = 0; i < 4u; ++i)
                words[i] = ::ga2::load<uint64_t>(source + block + 8u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                ::ga2::store<uint64_t>(to + block + 8u * i, words[i]);
        }
    }
    if (wasEnabled == 1)
        (void)EIntr();
    return gptr<void>(source);
}

// orig zettai 0x0025adc8, mugen-1 0x002749c8, mugen-2 0x0025c878, eigou-1 0x00281748, eigou-2 0x00275a38; cluster C05375
// Runs the callbacks of a finished SCREAM RPC (the batch callback, or those of the queued records) and of a finished
// load, then sends the queue when no RPC is pending. 1 while an RPC or a load is pending.
int32_t Sce_ScreamPollCallbacks_C05375()
{
    ::ga2::GuestFrame frame(0x50u);
    const uint32_t sp = frame.addr();
    ::ga2::store128(sp + 0x40u, ::ga2::g_env.ctx->r[16]);
    ::ga2::store128(sp + 0x30u, ::ga2::g_env.ctx->r[17]);
    ::ga2::store128(sp + 0x20u, ::ga2::g_env.ctx->r[18]);
    ::ga2::store128(sp + 0x10u, ::ga2::g_env.ctx->r[19]);
    w114::save(frame, 0x00u, w114::kRa);

    if (wordPad190(kData_Word_RpcPending_t159) != 0u && Sce_ScreamRpcDone_C05379() != 0)
    {
        if (wordPad190(kData_Word_ScreamBatchDone_t190) != 0u)
        {
            const uint32_t callback = wordPad190(kData_Ptr_ScreamBatchCallback_t190);
            if (callback != 0u)
                ::ga2::call<void(uint64_t, uint64_t)>(callback, sxPad190(wordPad190(kData_Word_ScreamBatchArg_t190)),
                                                      ::ga2::load<uint64_t>(kData_Dword_ScreamBatchData_t190));
            ::ga2::store<uint32_t>(kData_Ptr_ScreamBatchCallback_t190, 0u);
            ::ga2::store<uint32_t>(kData_Word_ScreamBatchDone_t190, 0u);
        }
        else
        {
            const uint32_t side = (wordPad190(kData_Word_QueueIndex_t186) ^ 1u) != 0u ? 4u : 0u;
            const uint32_t queue = kData_Ptr_QueueSend_t186 + side;
            if (static_cast<int32_t>(wordPad190(wordPad190(queue))) > 0)
            {
                int32_t i = 0;
                do
                {
                    const uint32_t record = wordPad190(kData_Ptr_ScreamRecords_t190 + side) + static_cast<uint32_t>(i) * 16u;
                    const uint32_t callback = wordPad190(record);
                    if (callback != 0u)
                    {
                        const uint32_t replies = wordPad190(kData_Ptr_QueueReceive_t186 + side);
                        const uint64_t data = ::ga2::load<uint64_t>(record + 8u);
                        const uint32_t reply = wordPad190(replies + static_cast<uint32_t>(i) * 4u + 4u);
                        ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(callback, sxPad190(reply), data, sxPad190(callback));
                    }
                    ++i;
                } while (i < static_cast<int32_t>(wordPad190(wordPad190(queue))));
            }
        }
    }
    if (wordPad190(kData_Word_ScreamLoadPending_t190) != 0u)
    {
        (void)FlushCache(0u);
        const uint32_t result = wordPad190(kData_Word_ScreamLoadResult_t190);
        if (result != 0xffffffffu)
        {
            const uint32_t record = kData_Ptr_ScreamLoadCallback_t190;
            const uint32_t callback = wordPad190(record);
            if (callback != 0u)
            {
                const uint64_t data = ::ga2::load<uint64_t>(record + 8u);
                ::ga2::store<uint32_t>(record, 0u);
                ::ga2::store<uint64_t>(record + 8u, 0u);
                ::ga2::call<void(uint64_t, uint64_t, uint64_t)>(callback, sxPad190(result), data, sxPad190(record));
            }
            ::ga2::store<uint32_t>(kData_Word_ScreamLoadResult_t190, 0u);
            ::ga2::store<uint32_t>(kData_Word_ScreamLoadPending_t190, 0u);
        }
    }
    if (wordPad190(kData_Word_RpcPending_t159) != 0u)
        return 1;
    const uint32_t queued = wordPad190(kData_Ptr_QueueSend_t186 + (wordPad190(kData_Word_QueueIndex_t186) << 2));
    if (wordPad190(queued) != 0u && wordPad190(kData_Word_ScreamHold_t190) == 0u)
        (void)Sce_SendCommandQueue_C05451();
    if (wordPad190(kData_Word_RpcPending_t159) != 0u)
        return 1;
    return wordPad190(kData_Word_ScreamLoadPending_t190) != 0u ? 1 : 0;
}
GA2_END_DISC_NS
