// t268: libpad SDK entries. Names from the SDK symbol database; bodies from the original EE listings.
#include "ga2gen.h"
#include "ga2/pad_host.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "runtime/ga2_abi.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint32_t port268(int32_t port, int32_t slot)
    {
        return kData_PadPorts_t188 + uint32_t(port) * 0x70u + uint32_t(slot) * 0x1cu;
    }
    uint64_t sx268(uint32_t x) { return uint64_t(int64_t(int32_t(x))); }
    // Addresses formed by the LUI and ADDIU pairs in the two diagnostic paths.
    constexpr uint32_t ready268[]{0x2cfd10u, 0x2ec310u, 0x2d1810u, 0x2fa410u, 0x2ed3d0u};
    constexpr uint32_t initMsg268[]{0x2edf20u, 0x30b6c0u, 0x2efbc0u, 0x319f30u, 0x30cb50u};
    constexpr uint32_t versionMsg268[]{0x2edf48u, 0x30b6e8u, 0x2efbe8u, 0x319f58u, 0x30cb78u};
    constexpr uint32_t openMsg268[]{0x2edf90u, 0x30b730u, 0x2efc30u, 0x319fa0u, 0x30cbc0u};
    constexpr uint32_t openMsg2268[]{0x2edfc0u, 0x30b760u, 0x2efc60u, 0x319fd0u, 0x30cbf0u};
    void delay268()
    {
        for (uint32_t n = 0; n < 2u; ++n)
            ::ga2::abi::spin(7u);
    }
    int32_t rpc268(uint32_t buffer)
    {
        return sceSifCallRpc(gptr<void>(kData_PadClient_t188), 1u, 0u, sx268(buffer), 0x80,
                             sx268(buffer), 0x80, 0u, 0u);
    }
    void request268(uint32_t command, int32_t port, int32_t slot)
    {
        const uint32_t b = kData_PadBuffer_t188;
        store<uint32_t>(b, command);
        store<uint32_t>(b + 4u, uint32_t(port));
        store<uint32_t>(b + 8u, uint32_t(slot));
    }

}

// orig zettai 0x24a050, mugen-1 0x263c50, mugen-2 0x24bb00, eigou-1 0x2709c8, eigou-2 0x264cc0; cluster C05167
// SDK scePadInit: bind the two servers, check the version and initialise the library.
int32_t scePadInit(uint64_t mode)
{
    if (pad_host::useHost(kAddr_scePadInit))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadInit, mode);
    ::ga2::GuestFrame f(0x50u);
    w114::save(f, 0x30u, w114::kS3);
    w114::save(f, 0x20u, w114::kS2);
    w114::save(f, 0x40u, w114::kRa);
    w114::save(f, 0x10u, w114::kS1);
    w114::save(f, 0u, w114::kS0);
    const uint32_t ready = ready268[GA2_DISC], client = kData_PadClient_t188;
    const int32_t old = int32_t(load<uint32_t>(ready));
    if (old != 0)
    {
        // The branch at entry targets the same Init2 call as the version match path.
        const int32_t result = scePadInit2();
        store<uint32_t>(ready, 1u);
        return result;
    }
    do {
        (void)sceSifBindRpc(gptr<void>(client), 0x80000100u, 0u);
        if (load<uint32_t>(client + 0x24u) != 0u) break;
        delay268();
    } while (true);
    do {
        (void)sceSifBindRpc(gptr<void>(client + 0x28u), 0x80000101u, 0u);
        if (load<uint32_t>(client + 0x4cu) != 0u) break;
        delay268();
    } while (true);
    const int32_t version = scePadGetModVersion();
    const int32_t high = version >> 8;
    if (high != 4)
    {
        if (load<uint32_t>(ready + 4u) != 0u)
        {
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(initMsg268[GA2_DISC]), 0u, 0u, 0u, 0u, 0u, 0u, 0u);
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(versionMsg268[GA2_DISC]), 4u, 0u,
                                                     sx268(uint32_t(high)), uint32_t(version) & 0xffu, 0u, 0u, 0u);
        }
        return 0;
    }
    const int32_t result = scePadInit2();
    store<uint32_t>(ready, 1u);
    return result;
}

// orig zettai 0x24a4a8, mugen-1 0x2640a8, mugen-2 0x24bf58, eigou-1 0x270e20, eigou-2 0x265118; cluster C05172
// SDK scePadPortOpen: initialise the two DMA halves and send the open request.
int32_t scePadPortOpen(int32_t port, int32_t slot, gptr<void> dma)
{
    if (pad_host::useHost(kAddr_scePadPortOpen))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadPortOpen, port, slot, dma);
    ::ga2::GuestFrame f(0xb0u);
    for (uint32_t i = 0; i <= 7u; ++i) w114::save(f, 0x10u + i * 0x10u, 16u + i);
    w114::save(f, 0x90u, 30u);
    w114::save(f, 0xa0u, w114::kRa);
    if ((dma.addr & 0x3fu) != 0u)
    {
        if (load<uint32_t>(ready268[GA2_DISC] + 4u) != 0u)
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(openMsg268[GA2_DISC]), sx268(dma.addr),
                                                     0u, 0u, 0u, 0u, 0u, 0u);
        return 0;
    }
    const uint32_t p = port268(port, slot);
    if (load<uint32_t>(p + 0x10u) == 1u)
    {
        if (load<uint32_t>(ready268[GA2_DISC] + 4u) != 0u)
            (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(openMsg2268[GA2_DISC]), sx268(uint32_t(port)),
                                                     sx268(uint32_t(slot)), 0u, 0u, 0u, 0u, 0u);
        return 0;
    }
    for (uint32_t half = 0; half < 2u; ++half)
    {
        const uint32_t b = dma.addr + half * 0x80u;
        store<uint32_t>(b + 0x58u, 0u);
        store<uint8_t>(b + 0x70u, 5u);
        store<uint8_t>(b + 0x71u, 2u);
        store<uint8_t>(b + 0x67u, 0u);
        (void)Libc_memset(gptr<void>(b), 255, 0x20u);
        store<uint32_t>(b + 0x60u, 0u);
    }
    const uint32_t b = kData_PadBuffer_t188;
    store<uint32_t>(b, 1u);
    store<uint32_t>(b + 4u, uint32_t(port));
    store<uint32_t>(b + 8u, uint32_t(slot));
    store<uint32_t>(b + 0x10u, dma.addr);
    store<uint32_t>(f.addr(), 0u);
    const int32_t rc = rpc268(b);
    if (rc < 0) return 0;
    store<uint32_t>(p + 0x10u, 1u);
    const uint32_t state = kData_PadPorts_t188 + 0xf0u + uint32_t(slot) * 0x20u;
    const uint32_t halfState = state + uint32_t(port) * 0x80u;
    store<uint32_t>(halfState, 0u);
    store<uint32_t>(p + 0x0cu, 0u);
    store<uint32_t>(p + 8u, load<uint32_t>(b + 0x14u));
    store<uint32_t>(p, dma.addr);
    store<uint32_t>(p + 4u, halfState);
    return int32_t(load<uint32_t>(b + 0x0cu));
}

// orig zettai 0x24a690, mugen-1 0x264290, mugen-2 0x24c140, eigou-1 0x271008, eigou-2 0x265300; cluster C05173
// SDK scePadPortClose: send command 14 and clear the open word on RPC success.
int32_t scePadPortClose(int32_t port, int32_t slot)
{
    if (pad_host::useHost(kAddr_scePadPortClose))
        return ::ga2::abi::callout<int32_t>(kAddr_scePadPortClose, port, slot);
    ::ga2::GuestFrame f(0x40u);
    w114::save(f, 0x20u, w114::kS1);
    w114::save(f, 0x30u, w114::kRa);
    w114::save(f, 0x10u, w114::kS0);
    const uint32_t p = port268(port, slot), b = kData_PadBuffer_t188;
    if (load<uint32_t>(p + 0x10u) == 0u) return 0;
    request268(14u, port, slot);
    store<uint32_t>(b + 0x10u, 1u);
    store<uint32_t>(f.addr(), 0u);
    if (rpc268(b) < 0) return 0;
    store<uint32_t>(p + 0x10u, 0u);
    return int32_t(load<uint32_t>(b + 0x0cu));
}

GA2_END_DISC_NS
