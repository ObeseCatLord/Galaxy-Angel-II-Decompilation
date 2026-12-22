// t190: libcdvd's two command pre-checks (N and S commands). Names from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxCd190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t wordCd190(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    int32_t debugCd190() { return static_cast<int32_t>(wordCd190(kData_Word_CdDebug_t190)); }

    int32_t pollSemaCd190(uint32_t id)
    {
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(sxCd190(id));
#else
        return PollSema_C05772(sxCd190(id));
#endif
    }

    void printCd190(uint32_t format, uint64_t a1, uint64_t a2)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u);
    }

    // The register delay loop between two bind attempts (0x100000 taken back-edges of seven instructions).
    void delayCd190()
    {
        for (int32_t left = 0x100000 - 1; left != -1; --left)
            ::ga2::abi::spin(7u);
    }

    struct CdPrecheck190
    {
        uint32_t sema, number, bound, client, service, busyText, bindText;
    };

    template <class Sync>
    int32_t precheck190(const CdPrecheck190 &p, uint64_t command, Sync &&sync)
    {
        cmd_sem_init();
        const int32_t polled = pollSemaCd190(wordCd190(p.sema));
        if (static_cast<int32_t>(wordCd190(p.sema)) != polled)
        {
            if (debugCd190() > 0)
                printCd190(p.busyText, command, sxCd190(wordCd190(p.number)));
            return 0;
        }
        ::ga2::store<uint32_t>(p.number, static_cast<uint32_t>(command));
        if (sync() != 0)
        {
            (void)SignalSema(sxCd190(wordCd190(p.sema)));
            return 0;
        }
        (void)sceSifInitRpc_C05861();
        if (static_cast<int32_t>(wordCd190(p.bound)) >= 0)
            return 1;
        for (;;)
        {
            if (sceSifBindRpc(gptr<void>(p.client), p.service, 0u) >= 0)
            {
                if (wordCd190(p.client + 0x24u) != 0u)
                    break;
            }
            else if (debugCd190() > 0)
                printCd190(p.bindText, 0u, 0u);
            delayCd190();
        }
        ::ga2::store<uint32_t>(p.bound, 0u);
        return 1;
    }
}

// orig zettai 0x0024c178, mugen-1 0x00265d78, mugen-2 0x0024dc28, eigou-1 0x00272af0, eigou-2 0x00266de8; cluster C05207
// Takes the N command semaphore, records the command, checks no command is running and binds the RPC service
// 0x80000595 once. 1 when the command may be sent.
int32_t _sceCd_ncmd_prechk(uint64_t command)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS2);
    const CdPrecheck190 p{kData_Word_CdNcmdSema_t190,   kData_Word_CdNcmdNumber_t190, kData_Word_CdNcmdBound_t190,
                          kData_Sif_ClientCdNcmd_t190,  0x80000595u,                  kData_Str_CdNcmdBusy_t190,
                          kData_Str_CdNcmdBind_t190};
    return precheck190(p, command, [] { return sceCdSync(1u); });
}

// orig zettai 0x0024c478, mugen-1 0x00266078, mugen-2 0x0024df28, eigou-1 0x00272df0, eigou-2 0x002670e8; cluster C05211
// The same for S commands (service 0x80000593).
int32_t _sceCd_scmd_prechk(uint64_t command)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x10u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS2);
    const CdPrecheck190 p{kData_Word_CdScmdSema_t190,   kData_Word_CdScmdNumber_t190, kData_Word_CdScmdBound_t190,
                          kData_Sif_ClientCdScmd_t190,  0x80000593u,                  kData_Str_CdScmdBusy_t190,
                          kData_Str_CdScmdBind_t190};
    return precheck190(p, command, [] { return sceCdSyncS(1u); });
}
GA2_END_DISC_NS
