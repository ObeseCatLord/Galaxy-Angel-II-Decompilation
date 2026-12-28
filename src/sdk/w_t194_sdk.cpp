// Movie, sound processor, IOP reboot and CD initialisation routines (t194).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint64_t sx194(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    int64_t print194(uint32_t format, uint64_t a1 = 0u, uint64_t a2 = 0u)
    {
        return Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u);
    }

    // The busy countdown loops of the CD code: 0x100000 taken back edges, then the back edge of the retry.
    void retryDelay194()
    {
        for (uint32_t turns = 0; turns < 0x100000u; ++turns)
            ::ga2::abi::spin(7u); // one round is seven instructions
        ::ga2::abi::spin();
    }

#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMpegDone194 = 0x70u;
#else
    constexpr uint32_t kMpegDone194 = 0x6cu;
#endif
}

// orig zettai 0x244508, mugen-1 0x25e108, mugen-2 0x245fb8, eigou-1 0x26ae10, eigou-2 0x25f178; cluster C05030
// Resets the movie decoder and stops the toIPU DMA channel: sceMpegReset on the decoder object, a word of it cleared,
// D4_CHCR = 5 (DMA suspended around it), QWC / MADR / TADR cleared and two flag words set. Returns v0 as left (the QWC
// register's address). Frame 0x10: s0 +0, ra +8.
int32_t Game_ResetIpuInput_C05030()
{
    const uint32_t decoder = kData_Obj_MpegDecoder_t194;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kRa);
    (void)sceMpegReset(gptr<void>(decoder));
    ::ga2::store<uint32_t>(decoder + kMpegDone194, 0u);
    (void)Dma_WriteToIpuChcr(5u);
    ::ga2::store<uint32_t>(0x1000b420u, 0u);
    ::ga2::store<uint32_t>(0x1000b410u, 0u);
    ::ga2::store<uint32_t>(0x1000b430u, 0u);
    ::ga2::store<uint32_t>(decoder + 0x1a8u, 1u);
    ::ga2::store<uint32_t>(decoder + 0x1a0u, 1u);
    return 0x1000b420;
}

// orig zettai 0x245c48, mugen-1 0x25f848, mugen-2 0x2476f8, eigou-1 0x26c588, eigou-2 0x2608b8; cluster C05073
// For both cores: while the core's flag word is 1 asks the sound driver (sceSdRemote 0x8020) for the voice transfer
// address, halves it and, when the last position lies strictly between that result and the limit (or equals the result),
// writes that position (0x8010) and clears the flag. The registers a3..t3 the call spills are passed as the thread holds
// them (except those the original loads itself). Returns 0. Frame 0x50: s0..s7 +0..+0x38, ra +0x40.
int32_t Game_UpdateSpuTransferIrq_C05073()
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40, w114::kRa);
    const uint32_t positions = kData_Word_SpuPos_t194;
    for (uint32_t core = 0; core < 2u; ++core)
    {
        for (uint32_t pass = 0; pass < 2u; ++pass)
        {
            const uint32_t flag = (pass == 0u ? kData_Word_SpuFlagA_t194 : kData_Word_SpuFlagB_t194) + 4u * core;
            const uint32_t limitTable = pass == 0u ? kData_Tab_SpuAddrA_t194 : kData_Tab_SpuAddrB_t194;
            const uint32_t position = positions + 4u * pass;
            if (::ga2::load<uint32_t>(flag) != 1u)
                continue;
            const int32_t reply =
                sceSdRemote(1u, 0x8020u, (pass == 0u ? 0x1180u : 0x1280u) | core, w114::reg(7), w114::reg(8),
                            w114::reg(9), w114::reg(10), w114::reg(11));
            // The first pass reloads the position address's upper half into t0.
            if (pass == 0u)
                ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[8], sx194((positions + 0x8000u) & 0xffff0000u));
            const uint32_t now = static_cast<uint32_t>(reply >> 1);
            const uint32_t last = ::ga2::load<uint32_t>(position);
            bool write = last == now;
            if (!write)
            {
                const uint32_t limit = ::ga2::load<uint32_t>(limitTable + 4u * core);
                if (now < limit)
                    write = now < last && last < limit;
                else if (limit < now)
                    write = limit < last && last < now;
                else
                    write = now == last;
            }
            if (!write)
            {
                // The comparison branches leave a3 zero on the skip path.
                // The next 0x8020 call forwards that register to sceSdRemote.
                ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[7], 0u);
                continue;
            }
            const uint32_t value = ::ga2::load<uint32_t>(position);
            // the first pass holds the upper half of the position words' address in t0
            const uint64_t t0 = pass == 0u ? sx194((positions + 0x8000u) & 0xffff0000u) : w114::reg(8);
            (void)sceSdRemote(1u, 0x8010u, (pass == 0u ? 0x980u : 0xa80u) | core, sx194(value), t0, w114::reg(9),
                              w114::reg(10), w114::reg(11));
            ::ga2::store<uint32_t>(flag, 0u);
        }
    }
    return 0;
}

// orig zettai 0x278c18, mugen-1 0x294818, mugen-2 0x27a6d8, eigou-1 0x2a1598, eigou-2 0x295898; cluster C05958
// SDK symbol database name sceSifRebootIop. An argument of 70 characters or more prints and returns 0; else SIF RPC is
// initialised and shut down, "prefix + argument" is built on the stack and sceSifResetIop(that, 0) returns the result.
// Frame 0x80: the buffer at +0, s0 +0x50, s1 +0x60, ra +0x70.
int32_t sceSifRebootIop(gptr<const char> argument)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x60, w114::kS1);
    w114::save(frame, 0x50, w114::kS0);
    w114::save(frame, 0x70, w114::kRa);
    uint32_t length = 0u;
    if (::ga2::load<int8_t>(argument.addr) != 0)
    {
        do
        {
            ++length;
        } while (::ga2::load<int8_t>(argument.addr + length) != 0);
    }
    if (!(length + 0xbu < 0x51u))
    {
        (void)print194(kData_Str_IopRebootTooLong_t194, sx194(argument.addr));
        return 0;
    }
    (void)sceSifInitRpc_C05861();
    Sce_ExitSifRpc_C05862();
    uint32_t to = frame.addr();
    for (uint32_t from = kData_Str_IopRebootPrefix_t194;; ++from)
    {
        const uint8_t c = ::ga2::load<uint8_t>(from);
        if (c == 0u)
            break;
        ::ga2::store<uint8_t>(to++, c);
    }
    for (uint32_t from = argument.addr;; ++from)
    {
        const uint8_t c = ::ga2::load<uint8_t>(from);
        if (c == 0u)
            break;
        ::ga2::store<uint8_t>(to++, c);
    }
    ::ga2::store<uint8_t>(to, 0u);
    return sceSifResetIop(gptr<const char>(frame.addr()), 0);
}

// orig zettai 0x24c680, mugen-1 0x266280, mugen-2 0x24e130, eigou-1 0x272ff8, eigou-2 0x2672f0; cluster C05212
// SDK symbol database name sceCdInit. mode (whole register; 5 tears down). Returns 0 when the CD is busy or the RPC call
// fails, else 1, or 2 when a version word of the reply is below 0x200. Order of the calls: sceCdSyncS(1),
// sceSifInitRpc(0), sceSifBindRpc(client, 0x80000592, 0) until it has a server (with delay loops), the data cache
// write-back of the argument, sceSifCallRpc, then cdvd_exit (mode 5) or cmd_sem_init and PowerOffCB. The function has no
// syscall, FlushCache or DI/EI of its own.
// Frame 0xb0: the ninth RPC argument at +0, s0..s2 +0x10..+0x30, s3 +0x40, s4..s7 +0x50..+0x80, fp +0x90, ra +0xa0.
int32_t sceCdInit(int64_t mode)
{
    // the port serves this SDK entry itself: a direct call from another native must not go around that
    if (::ga2::native::replaced(kAddr_sceCdInit))
        return ::ga2::abi::callout<int32_t>(kAddr_sceCdInit, mode);
    ::ga2::GuestFrame frame(0xb0u);
    w114::save(frame, 0x40, w114::kS3);
    w114::save(frame, 0xa0, w114::kRa);
    w114::save(frame, 0x90, 30u);
    for (unsigned i = 4u; i < 8u; ++i)
        w114::save(frame, 0x10u + 0x10u * i, w114::kS0 + i); // s4..s7
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x20, w114::kS1);
    w114::save(frame, 0x10, w114::kS0);
    if (sceCdSyncS(1u) != 0)
        return 0;
    (void)sceSifInitRpc_C05861();
    ::ga2::store<uint32_t>(kData_Word_CdInitState_t194, 1u);
    const uint32_t generation = ::ga2::load<uint32_t>(kData_Word_CdInitCount_t194) + 1u;
    ::ga2::store<uint32_t>(kData_Word_CdSemaA_t194, 0xffffffffu);
    ::ga2::store<uint32_t>(kData_Word_CdSemaB_t194, 0xffffffffu);
    ::ga2::store<uint32_t>(kData_Word_CdSemaC_t194, 0xffffffffu);
    ::ga2::store<uint32_t>(kData_Word_CdSemaD_t194, 0xffffffffu);
    ::ga2::store<uint32_t>(kData_Word_CdSemaE_t194, 0xffffffffu);
    ::ga2::store<uint32_t>(kData_Word_CdFlagF_t194, 0u);
    ::ga2::store<uint32_t>(kData_Word_CdInitCount_t194, generation);
    ::ga2::store<uint32_t>(kData_Word_CdBoundInit_t194, 0xffffffffu);
    const uint32_t client = kData_Obj_CdInitClient_t194;
    for (;;)
    {
        const int32_t bound = sceSifBindRpc(gptr<void>(client), 0x80000592u, 0u);
        if (bound < 0)
        {
            if (::ga2::load<int32_t>(kData_Word_CdDebugLevel_t194) > 0)
                (void)print194(kData_Str_CdBindError_t194, sx194(static_cast<uint32_t>(bound)),
                               sx194(::ga2::load<uint32_t>(kData_Word_CdInitCount_t194)));
            retryDelay194();
            continue;
        }
        if (::ga2::load<uint32_t>(client + 0x24u) != 0u)
            break;
        retryDelay194();
    }
    const uint32_t send = kData_Buf_CdInitSend_t194, receive = kData_Buf_CdInitReceive_t194;
    ::ga2::store<uint32_t>(send, static_cast<uint32_t>(mode));
    ::ga2::store<uint32_t>(kData_Word_CdBoundInit_t194, 0u);
    Sce_SifWriteBackDCache(gptr<void>(send), 4);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), 0u, 0u, send, 4, receive, 0x10, 0u, 0u) < 0)
    {
        ::ga2::store<uint32_t>(kData_Word_CdInitState_t194, 0u);
        return 0;
    }
    constexpr uint32_t kUncached = 0x20000000u;
    const int32_t status = ::ga2::load<int32_t>((receive + 0xcu) | kUncached);
    const int32_t first = ::ga2::load<int32_t>((receive + 4u) | kUncached);
    const int32_t second = ::ga2::load<int32_t>((receive + 8u) | kUncached);
    int32_t result = 1;
    if (status == 0xfe)
        ::ga2::store<uint32_t>(kData_Word_CdDebugLevel_t194, 1u);
    else if (status != 0xff)
    {
        // the version words divided by 256, rounded toward zero
        const auto page = [](int32_t v) { return (v > -1 ? v : static_cast<int32_t>(static_cast<uint32_t>(v) + 0xffu)) >> 8; };
        if (page(first) < 2 || page(second) < 2)
            result = 2;
    }
    ::ga2::store<uint32_t>(kData_Word_CdInitState_t194, 0u);
    if (mode == 5)
    {
        if (::ga2::load<int32_t>(kData_Word_CdDebugLevel_t194) > 0)
            (void)print194(kData_Str_CdExit_t194);
        Sce_cdvd_exit_C05201();
        ::ga2::store<uint32_t>(kData_Word_CdExitA_t194, 0xffffffffu);
        ::ga2::store<uint32_t>(kData_Word_CdExitB_t194, 0xffffffffu);
        ::ga2::store<uint32_t>(kData_Word_CdExitC_t194, 0xffffffffu);
        ::ga2::store<uint32_t>(kData_Word_CdReady_t194, 0u);
    }
    else
    {
        cmd_sem_init();
        (void)PowerOffCB();
        ::ga2::store<uint32_t>(kData_Word_CdReady_t194, 1u);
    }
    return result;
}
GA2_END_DISC_NS
