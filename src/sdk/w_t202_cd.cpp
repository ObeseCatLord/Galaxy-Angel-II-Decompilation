// t202: libcdvd: the two stream commands that wrap sceCdStream, and sceCdRead. Names from the SDK symbol database.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t202.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxCd202(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    void printCd202(uint32_t format)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The completion handler sceCdRead passes to the RPC (a function of the program).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kReadEnd202 = 0x0024bac8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kReadEnd202 = 0x002656c8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kReadEnd202 = 0x0024d578u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kReadEnd202 = 0x00272440u;
#else
    constexpr uint32_t kReadEnd202 = 0x00266738u;
#endif
}

// orig zettai 0x0024d2b0, mugen-1 0x00266eb0, mugen-2 0x0024ed60, eigou-1 0x00273c28, eigou-2 0x00267f20; cluster C05222
// sceCdStInit (SDK symbol database match): clears the stream word and sends stream command 5 with the program's mode
// block; the three arguments pass through. Frame 0x10.
int32_t sceCdStInit(uint32_t bufferMax, uint32_t bankMax, uint32_t iopBuffer)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    store<uint32_t>(kData_CdStMode_t202, 0u);
    return sceCdStream(bufferMax, bankMax, iopBuffer, 5u, sxCd202(kData_CdStInitBlock_t202));
}

// orig zettai 0x0024d2e0, mugen-1 0x00266ee0, mugen-2 0x0024ed90, eigou-1 0x00273c58, eigou-2 0x00267f50; cluster C05223
// sceCdStStart (SDK symbol database match): sets the stream word and sends stream command 1 for `lbn` with the caller's
// mode. Frame 0x10.
int32_t sceCdStStart(uint32_t lbn, uint64_t mode)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    store<uint32_t>(kData_CdStMode_t202, 1u);
    return sceCdStream(lbn, 0u, 0u, 1u, mode);
}

// orig zettai 0x0024cda0, mugen-1 0x002669a0, mugen-2 0x0024e850, eigou-1 0x00273718, eigou-2 0x00267a10; cluster C05215
// sceCdRead (SDK symbol database match): sends the read of `sectors` sectors (0x800, 0x918 or 0x924 bytes each, by the
// third byte of the mode) with RPC 1, not waiting. 1 when sent, 0 when the drive or the command channel is not ready or
// the call fails. Frame 0x80.
int32_t sceCdRead(uint32_t lbn, uint32_t sectors, uint32_t buffer, gptr<const void> mode)
{
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x70u, w114::kRa);
    if ((load<uint32_t>(kData_CdFlags_t202) & 1u) == 0u && sceCdNcmdDiskReady() == 6)
        return 0;
    if (_sceCd_ncmd_prechk(4u) == 0)
        return 0;
    const uint32_t send = kData_CdReadSend_t202, bufferA = kData_CdReadBufA_t202, bufferB = kData_CdReadBufB_t202;
    const uint32_t from = mode.addr;
    store<uint32_t>(send, lbn);
    store<uint32_t>(send + 4u, sectors);
    store<uint32_t>(send + 8u, buffer);
    store<uint8_t>(send + 0xcu, load<uint8_t>(from));
    store<uint8_t>(send + 0xdu, load<uint8_t>(from + 1u));
    const uint8_t third = load<uint8_t>(from + 2u);
    store<uint32_t>(send + 0x10u, bufferA);
    store<uint8_t>(send + 0xeu, third);
    store<uint32_t>(send + 0x14u, bufferB);
    const uint8_t kind = load<uint8_t>(from + 2u);
    uint32_t bytes = sectors << 11u;
    if (kind == 1u)
        bytes = sectors * 0x918u;
    else if (kind == 2u)
        bytes = sectors * 0x924u;
    const uint32_t flags = load<uint32_t>(kData_CdFlags_t202);
    store<uint32_t>(bufferB, 0u);
    if ((flags & 2u) == 0u)
        Sce_SifWriteBackDCache(gptr<void>(buffer), static_cast<int32_t>(bytes));
    Sce_SifWriteBackDCache(gptr<void>(bufferA), 0x90);
    Sce_SifWriteBackDCache(gptr<void>(send), 0x18);
    Sce_SifWriteBackDCache(gptr<void>(bufferB), 4);
    if (load<int32_t>(kData_CdDebug_t202) > 0)
        printCd202(kData_StrCdReadCall_t202);
    store<uint32_t>(kData_CdReadFlagA_t202, 1u);
    store<uint32_t>(kData_CdReadFlagB_t202, 1u);
    store<uint32_t>(frame.addr(), bufferA);
    if (sceSifCallRpc(gptr<void>(kData_CdNcmdClient_t202), 1u, 1u, sxCd202(send), 0x18, 0u, 0, kReadEnd202, bufferA) < 0)
    {
        store<uint32_t>(kData_CdReadFlagA_t202, 0u);
        store<uint32_t>(kData_CdReadFlagB_t202, 0u);
        (void)SignalSema(sxCd202(load<uint32_t>(kData_CdReadSema_t202)));
        return 0;
    }
    if (load<int32_t>(kData_CdDebug_t202) > 0)
        printCd202(kData_StrCdReadEnd_t202);
    return 1;
}
GA2_END_DISC_NS
