// Wave t226, sdk: the two synchronous SCREAM bank loads, snd_BankLoadFromEE and snd_BankLoadFromIOP (names from their
// diagnostics). They share the request words of C05386.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t226.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    uint64_t sxLoad226(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void printLoad226(uint32_t format, uint64_t a1 = 0u)
    {
        (void)Libc_printf(gptr<const char>(format), a1, 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f,
                          0.0f);
    }

    // Records the request word, waits for the client to be idle (serving callbacks), sends RPC `function` and waits for
    // the IOP to overwrite the -1 in the result word. A load already pending or a failed call returns 0.
    int32_t bankLoad226(uint64_t argument, uint32_t function, uint32_t busyText, uint32_t failedText)
    {
        ::ga2::GuestFrame frame(0x60u);
        ::ga2::store128(frame.addr() + 0x50u, ::ga2::g_env.ctx->r[16]);
        ::ga2::store128(frame.addr() + 0x40u, ::ga2::g_env.ctx->r[17]);
        ::ga2::store128(frame.addr() + 0x30u, ::ga2::g_env.ctx->r[18]);
        ::ga2::store128(frame.addr() + 0x20u, ::ga2::g_env.ctx->r[19]);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t pending = load<uint32_t>(kData_Word_ScreamLoadPending_t190);
        store<uint32_t>(kData_Word_ScreamUnk7fe8_t196, 0u);
        if (pending != 0u)
        {
            if (load<uint32_t>(kData_Word_QueueQuiet_t186) == 0u)
                printLoad226(busyText, argument);
            return 0;
        }
        const uint32_t result = kData_Word_ScreamLoadResult_t190;
        store<uint32_t>(result, 0xffffffffu);
        store<uint32_t>(kData_Word_ScreamLoadSend_t196, static_cast<uint32_t>(argument));
        const uint32_t client = kData_Sif_ClientScreamLoad_t196;
        while (sceSifCheckStatRpc(gptr<void>(client)) != 0)
        {
            const bool quiet = load<uint32_t>(kData_Word_QueueQuiet_t186) != 0u;
            if (!quiet)
                printLoad226(kData_Str_QueueBusy_t186);
            (void)Sce_ScreamPollCallbacks_C05375();
            (void)FlushCache(0u);
            ::ga2::abi::spin(quiet ? 11u : 13u);
        }
        store<uint32_t>(frame.addr(), 0u);
        const int32_t sent = sceSifCallRpc(gptr<void>(client), function, 1u, sxLoad226(kData_Word_ScreamLoadSend_t196), 4,
                                           sxLoad226(result), 4, 0u, 0u);
        uint32_t reply = load<uint32_t>(result);
        if (sent < 0)
        {
            if (load<uint32_t>(kData_Word_QueueQuiet_t186) == 0u)
                printLoad226(failedText);
            store<uint32_t>(kData_Word_ScreamUnk7fe8_t196, 0x106u);
            return 0;
        }
        if (reply == 0xffffffffu)
        {
            do
            {
                (void)FlushCache(0u);
                reply = load<uint32_t>(result);
                if (reply != 0xffffffffu)
                    break;
                ::ga2::abi::spin(7u);
            } while (true);
        }
        return static_cast<int32_t>(reply);
    }
}

// orig zettai 0x0025b570, mugen-1 0x00275170, mugen-2 0x0025d020, eigou-1 0x00281ef0, eigou-2 0x002761e0; cluster C05385
// snd_BankLoadFromEE: loads the bank at `address` in EE memory (RPC 0x3b) and waits for the answer, which is returned.
// Frame 0x60: s0..s3 as quadwords +0x50..+0x20, ra +0x10.
int32_t Sce_ScreamBankLoadFromEe_C05385(uint64_t address)
{
    return bankLoad226(address, 0x3bu, kData_Str_BankLoadEeBusy_t226, kData_Str_BankLoadEeFailed_t226);
}

// orig zettai 0x0025b7c8, mugen-1 0x002753c8, mugen-2 0x0025d278, eigou-1 0x00282148, eigou-2 0x00276438; cluster C05387
// snd_BankLoadFromIOP: the same with a bank in IOP memory (RPC 0x3c).
int32_t Sce_ScreamBankLoadFromIop_C05387(uint64_t address)
{
    return bankLoad226(address, 0x3cu, kData_Str_BankLoadIopBusy_t226, kData_Str_BankLoadIopFailed_t226);
}
GA2_END_DISC_NS
