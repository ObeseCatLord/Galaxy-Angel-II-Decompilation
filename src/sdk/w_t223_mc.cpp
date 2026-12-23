// t223: sceMcSetFileInfo, the memory card call that changes a file's information (protocol of the other card calls, t188).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t sxMc223(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The end function lies before a named one, at the same distance on every disc.
    constexpr uint32_t kEndPlain223 = kAddr_Sce_mceIntrReadFixAlign_C05349 - 0x490u; // zettai 0x258eb0

    void signalMc223() { (void)SignalSema(sxMc223(at<uint32_t>(kData_Word_McSema_t188))); }

    // Unaligned doublewords: a chunk is read (ldl / ldr) before it is written (sdl / sdr).
    template <unsigned N>
    void moveMc223(uint32_t to, uint32_t from)
    {
        uint8_t block[N];
        std::memcpy(block, &at<uint8_t>(from), N);
        std::memcpy(&at<uint8_t>(to), block, N);
    }
}

// orig zettai 0x00259f60, mugen-1 0x00273b60, mugen-2 0x0025ba10, eigou-1 0x002808e0, eigou-2 0x00274bd0; cluster C05361
// sceMcSetFileInfo (SDK symbol database match): command 0xe with port, slot, the low three flag bits, the 64 byte
// information block (copied into the client) and the name. -100 when not bound, -200 when the semaphore is taken, -210
// for no name, -91 when the call fails. Frame 0xa0: the ninth RPC argument at +0.
int32_t sceMcSetFileInfo(uint32_t port, uint32_t slot, uint64_t name, gptr<const void> info, uint32_t flags)
{
    ::ga2::GuestFrame frame(0xa0u);
    w114::save(frame, 0x80u, 23u);
    w114::save(frame, 0x70u, 22u);
    w114::save(frame, 0x50u, w114::kS4);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x90u, w114::kRa);
    w114::save(frame, 0x60u, w114::kS5);
    w114::save(frame, 0x10u, w114::kS0);
    const uint32_t client = kData_McClient_t188;
    if (at<uint32_t>(client + 0x24u) == 0u)
        return -100;
#if GA2_DISC_IS(EIGOU_2)
    const int32_t polled = PollSema_C07394(sxMc223(at<uint32_t>(kData_Word_McSema_t188)));
#else
    const int32_t polled = PollSema_C05772(sxMc223(at<uint32_t>(kData_Word_McSema_t188)));
#endif
    if (polled < 0)
        return -200;
    if (name == 0u || at<int8_t>(static_cast<uint32_t>(name)) == 0)
    {
        signalMc223();
        return -210;
    }
    const uint32_t params = client + 0xb0u;
    const uint32_t copy = client + 0x40u;
    at<uint32_t>(params) = port;
    at<uint32_t>(params + 4u) = slot;
    at<uint32_t>(params + 8u) = flags & 7u;
    moveMc223<24>(copy, info.addr);
    moveMc223<24>(copy + 0x18u, info.addr + 0x18u);
    moveMc223<16>(copy + 0x30u, info.addr + 0x30u);
    at<uint32_t>(params + 0x10u) = copy;
    (void)Libc_strncpy(gptr<char>(params + 0x14u), gptr<const char>(static_cast<uint32_t>(name)), 0x3ffu);
    at<uint8_t>(params + 0x413u) = 0u;
    (void)FlushCache(0u);
    ::ga2::store<uint32_t>(frame.addr(), 0u);
    const int32_t sent = sceSifCallRpc(gptr<void>(client), 0xeu, 1u, sxMc223(params), 0x414, sxMc223(client + 0x15c0u), 4,
                                       sxMc223(kEndPlain223), 0u);
    if (sent != 0)
    {
        signalMc223();
        return -91;
    }
    at<uint32_t>(kData_Word_McPending_t188) = 0xeu;
    return 0;
}
GA2_END_DISC_NS
