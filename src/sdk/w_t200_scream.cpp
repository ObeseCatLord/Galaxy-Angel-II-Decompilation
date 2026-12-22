// t200: queues one command (with its data and completion callback) for the Scream driver on the IOP.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
namespace
{
    inline void print200(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }
    inline uint64_t wordValue200(uint32_t v)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v)));
    }
}

// orig zettai 0x25c990, mugen-1 0x276590, mugen-2 0x25e440, eigou-1 0x283310, eigou-2 0x277600; cluster C05449
// A command without data or callback, while nothing is queued or held, is sent directly by a non-blocking RPC once the
// client is free. Otherwise it is written into the current send buffer (two buffers of 0x1000 bytes; the queue is held
// back while waiting for room, with the pending callbacks polled), its callback and user data are put into the record of
// its position, and C05450 commits it.
int32_t Sce_ScreamSendCommand_C05449(uint32_t command, int64_t size, gptr<const uint8_t> data, uint64_t callback,
                                     uint64_t userData)
{
    ::ga2::GuestFrame frame(0xc0u);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    ::ga2::store128(frame.addr() + 0xa0u, ctx->r[17]);
    ::ga2::store128(frame.addr() + 0x60u, ctx->r[21]);
    ::ga2::store128(frame.addr() + 0x50u, ctx->r[22]);
    ::ga2::store128(frame.addr() + 0x40u, ctx->r[23]);
    ::ga2::store128(frame.addr() + 0x30u, ctx->r[30]);
    ::ga2::store128(frame.addr() + 0xb0u, ctx->r[16]);
    ::ga2::store128(frame.addr() + 0x90u, ctx->r[18]);
    ::ga2::store128(frame.addr() + 0x80u, ctx->r[19]);
    ::ga2::store128(frame.addr() + 0x70u, ctx->r[20]);
    w114::save(frame, 0x20, w114::kRa);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, userData);

    if (::ga2::load<uint32_t>(kData_Word_ScreamHold_t200) == 0u &&
        ::ga2::load<uint32_t>(kData_Word_ScreamPending_t200) == 0u && size == 0 && callback == 0u)
    {
        Axl_InitFreeListArray(gptr<uint32_t>(kData_Buf_ScreamReceive_t200), 1);
        const gptr<void> client(kData_Sif_ClientScream_t200);
        while (sceSifCheckStatRpc(client) != 0)
        {
            const bool quiet = ::ga2::load<uint32_t>(kData_Word_ScreamQuiet_t200) != 0u;
            if (!quiet)
                print200(kData_Str_ScreamBusy_t200);
            (void)Sce_ScreamPollCallbacks_C05375();
            (void)FlushCache(0u);
            ::ga2::abi::spin(quiet ? 11u : 13u);
        }
        ::ga2::store<uint32_t>(frame.addr(), 0u); // the ninth argument of the call
        return sceSifCallRpc(client, command, 1u, 0u, 0, kData_Buf_ScreamReceive_t200, 0xc, 0u, 0u);
    }

    int32_t need = static_cast<int32_t>(static_cast<uint32_t>(size) + 4u);
    if ((need & 3) != 0)
    {
        const int32_t rounded = need >= 0 ? need : static_cast<int32_t>(static_cast<uint32_t>(size) + 7u);
        const uint32_t remainder = static_cast<uint32_t>(need) - (static_cast<uint32_t>(rounded >> 2) << 2);
        need = static_cast<int32_t>(static_cast<uint32_t>(size) + 8u - remainder);
    }

    bool held = false;
    int32_t turns = 0;
    const auto offsetNow = [] { return ::ga2::load<uint32_t>(kData_Word_ScreamIndex_t200) << 2; };
    const auto bufferAt = [](uint32_t offset) { return ::ga2::load<uint32_t>(kData_Ptr_ScreamSend_t200 + offset); };
    const auto full = [need](uint32_t offset) {
        return ::ga2::load<int32_t>(kData_Word_ScreamFree_t200 + offset) < need;
    };
    uint32_t offset = offsetNow();
    bool wait = ::ga2::load<uint32_t>(bufferAt(offset)) == 0x100u || full(offset);
    while (wait)
    {
        uint32_t cost = 15u; // instructions of this turn
        if (::ga2::load<uint32_t>(kData_Word_ScreamHold_t200) != 0u)
        {
            ::ga2::store<uint32_t>(kData_Word_ScreamHold_t200, 0u);
            held = true;
            cost += 2u;
        }
        (void)Sce_ScreamPollCallbacks_C05375();
        if (turns == 1)
        {
            cost += 2u;
            if (::ga2::load<uint32_t>(kData_Word_ScreamQuiet_t200) == 0u)
            {
                const uint32_t index = ::ga2::load<uint32_t>(kData_Word_ScreamIndex_t200);
                const uint32_t buffer = bufferAt(index << 2);
                print200(kData_Str_ScreamWaiting_t200, wordValue200(index),
                         wordValue200(::ga2::load<uint32_t>(buffer)));
                cost += 10u;
            }
        }
        ++turns;
        offset = offsetNow();
        if (::ga2::load<uint32_t>(bufferAt(offset)) != 0x100u)
        {
            cost += 5u;
            wait = full(offset);
        }
        if (wait)
            ::ga2::abi::spin(cost);
    }
    if (turns != 0 && ::ga2::load<uint32_t>(kData_Word_ScreamQuiet_t200) == 0u)
        print200(kData_Str_ScreamWaited_t200, wordValue200(static_cast<uint32_t>(turns)));
    if (held)
        ::ga2::store<uint32_t>(kData_Word_ScreamHold_t200, 1u);

    offset = offsetNow();
    const uint32_t freeBefore = ::ga2::load<uint32_t>(kData_Word_ScreamFree_t200 + offset);
    uint32_t at = bufferAt(offset) - (freeBefore - 0x1000u);
    ::ga2::store<uint16_t>(at, static_cast<uint16_t>(command));
    at += 2u;
    ::ga2::store<uint16_t>(at, static_cast<uint16_t>(size));
    at += 2u;
    if (size > 0)
    {
        uint32_t i = 0u;
        do
        {
            ::ga2::store<uint8_t>(at + i, ::ga2::load<uint8_t>(data.addr + i));
            ++i;
        } while (static_cast<int64_t>(static_cast<int32_t>(i)) < size);
    }
    offset = offsetNow();
    const uint32_t freeWord = kData_Word_ScreamFree_t200 + offset;
    ::ga2::store<uint32_t>(freeWord, ::ga2::load<uint32_t>(freeWord) - static_cast<uint32_t>(need));
    const uint32_t sendSlot = kData_Ptr_ScreamSend_t200 + offset;
    const uint32_t recordSlot = kData_Ptr_ScreamRecords_t200 + offset;
    const auto record = [sendSlot, recordSlot] {
        const uint32_t buffer = ::ga2::load<uint32_t>(sendSlot);
        const uint32_t records = ::ga2::load<uint32_t>(recordSlot);
        return (::ga2::load<uint32_t>(buffer) << 4) + records;
    };
    ::ga2::store<uint32_t>(record(), static_cast<uint32_t>(callback));
    const uint32_t second = record();
    ::ga2::store<uint64_t>(second + 8u, ::ga2::load<uint64_t>(frame.addr() + 0x10u));
    return Sce_ScreamCommitCommand_C05450();
}

GA2_END_DISC_NS
