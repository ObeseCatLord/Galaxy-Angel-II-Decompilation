// t190: libkernel's file service initialisation and loader binding, and libmpeg's one-jump flush. Names from the SDK
// symbol database (C05328 is a plain jump to _sceMpegFlushBuf).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxFs190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    uint32_t wordFs190(uint32_t address) { return ::ga2::load<uint32_t>(address); }

    // The two command handlers sceFsInit registers (functions of the program).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kFsHandlers190[]{0x00273e38u, 0x00274328u};
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kFsHandlers190[]{0x0028fa38u, 0x0028ff28u};
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kFsHandlers190[]{0x002758f8u, 0x00275de8u};
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFsHandlers190[]{0x0029c7b8u, 0x0029cca8u};
#else
    constexpr uint32_t kFsHandlers190[]{0x00290ab8u, 0x00290fa8u};
#endif

    // The register delay loop between two bind attempts (0x100000 taken back-edges of seven instructions).
    void delayFs190()
    {
        for (int32_t left = 0x100000 - 1; left != -1; --left)
            ::ga2::abi::spin(7u);
    }
}

// orig zettai 0x00258150, mugen-1 0x00271d50, mugen-2 0x00259c00, eigou-1 0x0027ead0, eigou-2 0x00272dc0; cluster C05328
// A jump to _sceMpegFlushBuf with the arguments unchanged.
int32_t Sce_MpegFlushBuffer_C05328(gptr<void> decoder, uint64_t command)
{
    return _sceMpegFlushBuf(decoder, command);
}

// orig zettai 0x00277ce8, mugen-1 0x002938e8, mugen-2 0x002797a8, eigou-1 0x002a0668, eigou-2 0x00294968; cluster C05938
// Binds the loader RPC service 0x80000006 once and asks it for its word (function 0xff). -1 when the bind fails,
// -65537 when the call fails, else 0.
int32_t _lf_bind()
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x40u, w114::kRa);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    if (static_cast<int32_t>(wordFs190(kData_Word_LfBound_t190)) >= 0)
        return 0;
    const uint32_t client = kData_Sif_ClientLf_t190;
    for (;;)
    {
        if (sceSifBindRpc(gptr<void>(client), 0x80000006u, 0u) < 0)
            return -1;
        if (wordFs190(client + 0x24u) != 0u)
            break;
        delayFs190();
    }
    ::ga2::store<uint32_t>(kData_Word_LfBound_t190, 0u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    if (sceSifCallRpc(gptr<void>(client), 0xffu, 0u, 0u, 0, sxFs190(kData_Buf_LfReceive_t190), 4, 0u, 0u) < 0)
        return -65537;
    ::ga2::store<uint32_t>(kData_Word_LfReply_t190, wordFs190(kData_Buf_LfReceive_t190));
    return 0;
}

// orig zettai 0x00274370, mugen-1 0x0028ff70, mugen-2 0x00275e30, eigou-1 0x0029ccf0, eigou-2 0x00290ff0; cluster C05894
// sceFsInit: the two command handlers, the RPC service 0x80000001, the cleared table of 32 file descriptors and the
// init call with two receive buffers. -22 when the bind fails, -65537 when the call fails, else 0.
int32_t sceFsInit()
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x30u, w114::kS1);
    w114::save(frame, 0x70u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS4);
    w114::save(frame, 0x50u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS2);
    const uint32_t sp = frame.addr();
    (void)sceSifInitRpc_C05861();
    const uint32_t pair = kData_Word_FsCmdPair_t190;
    ::ga2::store<uint32_t>(pair, 0u);
    ::ga2::store<uint32_t>(pair + 4u, 0u);
    const int32_t wasEnabled = DIntr();
    sceSifAddCmdHandler(static_cast<int32_t>(0x80000011u), kFsHandlers190[0], kData_Buf_FsCmdData_t190);
    sceSifAddCmdHandler(static_cast<int32_t>(0x80000013u), kFsHandlers190[1], pair);
    if (wasEnabled != 0)
        (void)EIntr();
    const uint32_t client = kData_Sif_ClientFs_t190;
    for (;;)
    {
        if (sceSifBindRpc(gptr<void>(client), 0x80000001u, 0u) < 0)
            return -22;
        if (wordFs190(client + 0x24u) != 0u)
            break;
        delayFs190();
    }
    _sceFsIobSemaMK();
    (void)WaitSema(sxFs190(wordFs190(kData_Word_FsSema_t190)));
    for (uint32_t i = 0; i < 32u; ++i)
        ::ga2::store<uint32_t>(kData_Table_FsIob_t190 + i * 0x10u + 4u, 0u);
    (void)SignalSema(sxFs190(wordFs190(kData_Word_FsSema_t190)));

    const uint32_t send = kData_Buf_FsInitSend_t190, receive = kData_Buf_FsInitReceive_t190;
    ::ga2::store<uint32_t>(send, kData_Buf_FsInitArea_t190);
    ::ga2::store<uint32_t>(send + 4u, kData_Buf_FsInitArea_t190 + 0x440u);
    ::ga2::store<uint32_t>(sp, 0u);
    ::ga2::store<uint32_t>(sp + 8u, 0u);
    if (sceFsSifCallRpc_C05887(gptr<void>(client), 0xffu, 0u, sxFs190(send), 8, sxFs190(receive), 8, 0u, 0u, 0) < 0)
        return -65537;
    // The reply is read through the uncached mirror; the second word goes through the stack.
    ::ga2::store<uint32_t>(kData_Word_FsInitReply_t190, wordFs190(receive | 0x20000000u));
    ::ga2::store<uint32_t>(sp + 0x10u, wordFs190((receive + 4u) | 0x20000000u));
    const uint32_t version = wordFs190(sp + 0x10u);
    ::ga2::store<uint32_t>(kData_Word_FsInitDone_t190, 1u);
    ::ga2::store<uint32_t>(kData_Word_FsInitVersion2_t190, version == 2u ? 1u : 0u);
    return 0;
}
GA2_END_DISC_NS
