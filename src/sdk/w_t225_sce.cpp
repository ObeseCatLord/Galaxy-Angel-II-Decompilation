// t225: the end of the memory card library and the blocking SCREAM bank load.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx225(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void message225(uint32_t format)
    {
        (void)Libc_printf(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }
}

// orig zettai 0x00258e00, mugen-1 0x00272a00, mugen-2 0x0025a8b0, eigou-1 0x0027f780, eigou-2 0x00273a70; cluster C05343
// SDK symbol match sceMcEnd. When the library is started (its semaphore id is not negative): takes a pending result,
// ends the RPC server thread if there is one (terminate, delete, remove the server and its queue) and deletes the two
// semaphores. The result is always 1. The routines after it in the range are entries of their own. Frame 0x40.
int32_t sceMcEnd()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    if (load<int32_t>(kData_Word_McSema_t225) < 0)
        return 1;
    (void)Sce_TakePendingResult_C05352(0u, 0u, 0u);
    const int32_t thread = load<int32_t>(kData_Word_McThread_t225);
    if (thread >= 0)
    {
#if GA2_DISC_IS(EIGOU_2)
        (void)TerminateThread_C07392(sx225(static_cast<uint32_t>(thread)));
#else
        (void)TerminateThread_C05754(sx225(static_cast<uint32_t>(thread)));
#endif
        (void)DeleteThread(sx225(load<uint32_t>(kData_Word_McThread_t225)));
        store<uint32_t>(kData_Word_McThread_t225, 0xffffffffu);
        (void)sceSifRemoveRpc(sx225(kData_Sif_McServer_t225), gptr<void>(kData_Sif_McQueue_t225));
        (void)sceSifRemoveRpcQueue(sx225(kData_Sif_McQueue_t225));
    }
    (void)DeleteSema(sx225(load<uint32_t>(kData_Word_McSema_t225)));
    const uint32_t second = load<uint32_t>(kData_Word_McSema2_t225);
    store<uint32_t>(kData_Word_McSema_t225, 0xffffffffu);
    (void)DeleteSema(sx225(second));
    return 1;
}

// orig zettai 0x0025b0a0, mugen-1 0x00274ca0, mugen-2 0x0025cb50, eigou-1 0x00281a20, eigou-2 0x00275d10; cluster C05381
// name: the program's message "snd_BankLoad: ..." (SCREAM). Loads a bank by name and waits for it: 0 while an
// asynchronous load is pending (with a message unless quiet). Else sends `value` and the name (RPC function 2), waiting
// for the client first, and returns the answer word once it is no longer -1; a failed call stores error 0x106 and
// returns 0. Frame 0x70 (the ninth argument of the call at sp+0).
int32_t snd_BankLoad(gptr<const char> name, uint32_t value)
{
    ::ga2::GuestFrame frame(0x70u);
    ::ga2::store128(frame.addr() + 0x30u, ::ga2::g_env.ctx->r[19]);
    ::ga2::store128(frame.addr() + 0x60u, ::ga2::g_env.ctx->r[16]);
    ::ga2::store128(frame.addr() + 0x50u, ::ga2::g_env.ctx->r[17]);
    ::ga2::store128(frame.addr() + 0x40u, ::ga2::g_env.ctx->r[18]);
    ::ga2::store128(frame.addr() + 0x20u, ::ga2::g_env.ctx->r[20]);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t pending = load<uint32_t>(kData_Word_ScreamLoadPending_t225);
    store<uint32_t>(kData_Word_ScreamUnk7fe8_t225, 0u);
    if (pending != 0u)
    {
        if (load<uint32_t>(kData_Word_ScreamQuiet_t225) == 0u)
            message225(kData_Str_BankLoadBusy_t225);
        return 0;
    }
    const uint32_t send = kData_Word_ScreamBankSend_t225, result = kData_Word_ScreamBankResult_t225,
                   client = kData_Sif_ClientScreamBank_t225;
    store<uint32_t>(send, value);
    (void)Libc_strcpy(gptr<char>(send + 4u), name);
    store<uint32_t>(result, 0xffffffffu);
    while (sceSifCheckStatRpc(gptr<void>(client)) != 0)
    {
        const bool quiet = load<uint32_t>(kData_Word_ScreamQuiet_t225) != 0u;
        if (!quiet)
            message225(kData_Str_BankLoadCollision_t225);
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin(quiet ? 11u : 13u);
    }
    const int32_t size = static_cast<int32_t>(Libc_strlen(name) + 5u);
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), 2u, 1u, sx225(send), size, sx225(result), 4, 0u, 0u) < 0)
    {
        if (load<uint32_t>(kData_Word_ScreamQuiet_t225) == 0u)
            message225(kData_Str_BankLoadFailed_t225);
        store<uint32_t>(kData_Word_ScreamUnk7fe8_t225, 0x106u);
        return 0;
    }
    const int32_t first = load<int32_t>(result);
    int32_t answer = load<int32_t>(result);
    if (first != -1)
        return answer;
    for (;;)
    {
        (void)FlushCache(0u);
        answer = load<int32_t>(result);
        if (answer != -1)
            return answer;
        ::ga2::abi::spin(7u);
    }
}
GA2_END_DISC_NS
