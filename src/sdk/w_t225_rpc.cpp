// t225: sceMcRename and the blocking SCREAM bank load by disc location.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxr225(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void quietMessage225(uint32_t format)
    {
        (void)Libc_printf(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f);
    }
}

// orig zettai 0x0025a130, mugen-1 0x00273d30, mugen-2 0x0025bbe0, eigou-1 0x00280ab0, eigou-2 0x00274da0; cluster C05362
// SDK symbol database name sceMcRename. -100 not bound, -200 semaphore busy, -210 an empty old name or a null name,
// -91 the call failed; else 0 with 0x13 as the pending operation. The names are compared as whole registers. Frame 0x90
// (the ninth argument of the call at sp+0).
int32_t sceMcRename(uint32_t port, uint32_t slot, uint64_t name, uint64_t newName)
{
    ::ga2::GuestFrame frame(0x90u);
    w114::save(frame, 0x70u, 22u);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x80u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x20u, w114::kS1);
    const uint32_t client = kData_McClient_t225;
    if (load<uint32_t>(client + 0x24u) == 0u)
        return -100;
    const uint64_t semaphore = sxr225(load<uint32_t>(kData_Word_McSema_t225));
#if GA2_DISC_IS(EIGOU_2)
    if (PollSema_C07394(semaphore) < 0)
        return -200;
#else
    if (PollSema_C05772(semaphore) < 0)
        return -200;
#endif
    const auto signal = [] { (void)SignalSema(sxr225(load<uint32_t>(kData_Word_McSema_t225))); };
    if (name == 0u || load<int8_t>(static_cast<uint32_t>(name)) == 0 || newName == 0u)
    {
        signal();
        return -210;
    }
    const uint32_t params = client + 0xb0u;
    store<uint32_t>(params, port);
    store<uint32_t>(params + 4u, slot);
    store<uint32_t>(params + 8u, 0x10u);
    (void)Libc_strncpy(gptr<char>(params + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    const uint32_t area = client + 0x60u;
    store<uint8_t>(params + 0x413u, 0u);
    (void)Libc_strncpy(gptr<char>(area), gptr<const char>(static_cast<uint32_t>(newName)), 0x20u);
    store<uint32_t>(params + 0x10u, client + 0x40u);
    (void)FlushCache(0u);
    store<uint32_t>(frame.addr(), 0u);
    const uint32_t end = kAddr_Sce_mceIntrReadFixAlign_C05349 - 0x490u; // zettai 0x258eb0, as in C05359
    if (sceSifCallRpc(gptr<void>(client), 0xeu, 1u, sxr225(params), 0x414, sxr225(client + 0x15c0u), 4, sxr225(end),
                      0u) != 0)
    {
        signal();
        return -91;
    }
    store<uint32_t>(kData_Word_McPending_t225, 0x13u);
    return 0;
}

// orig zettai 0x0025b2f8, mugen-1 0x00274ef8, mugen-2 0x0025cda8, eigou-1 0x00281c78, eigou-2 0x00275f68; cluster C05383
// name: the program's message "snd_BankLoadByLoc: ..." (SCREAM). As snd_BankLoad, with the two words of the location as
// the request (RPC function 3, 8 bytes). Frame 0x60.
int32_t snd_BankLoadByLoc(uint32_t first, uint32_t second)
{
    ::ga2::GuestFrame frame(0x60u);
    ::ga2::store128(frame.addr() + 0x50u, ::ga2::g_env.ctx->r[16]);
    ::ga2::store128(frame.addr() + 0x40u, ::ga2::g_env.ctx->r[17]);
    ::ga2::store128(frame.addr() + 0x30u, ::ga2::g_env.ctx->r[18]);
    ::ga2::store128(frame.addr() + 0x20u, ::ga2::g_env.ctx->r[19]);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t pending = load<uint32_t>(kData_Word_ScreamLoadPending_t225);
    store<uint32_t>(kData_Word_ScreamUnk7fe8_t225, 0u);
    if (pending != 0u)
    {
        if (load<uint32_t>(kData_Word_ScreamQuiet_t225) == 0u)
            quietMessage225(kData_Str_BankLocBusy_t225);
        return 0;
    }
    const uint32_t send = kData_Word_ScreamLocSend_t225, result = kData_Word_ScreamBankResult_t225,
                   client = kData_Sif_ClientScreamBank_t225;
    store<uint32_t>(result, 0xffffffffu);
    store<uint32_t>(send + 4u, second);
    store<uint32_t>(send, first);
    while (sceSifCheckStatRpc(gptr<void>(client)) != 0)
    {
        const bool quiet = load<uint32_t>(kData_Word_ScreamQuiet_t225) != 0u;
        if (!quiet)
            quietMessage225(kData_Str_BankLoadCollision_t225);
        (void)Sce_ScreamPollCallbacks_C05375();
        (void)FlushCache(0u);
        ::ga2::abi::spin(quiet ? 11u : 13u);
    }
    store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), 3u, 1u, sxr225(send), 8, sxr225(result), 4, 0u, 0u) < 0)
    {
        if (load<uint32_t>(kData_Word_ScreamQuiet_t225) == 0u)
            quietMessage225(kData_Str_BankLocFailed_t225);
        store<uint32_t>(kData_Word_ScreamUnk7fe8_t225, 0x106u);
        return 0;
    }
    const int32_t head = load<int32_t>(result);
    int32_t answer = load<int32_t>(result);
    if (head != -1)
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
