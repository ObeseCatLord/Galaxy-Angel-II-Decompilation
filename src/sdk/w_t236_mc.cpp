// t236: four memory card library calls. Names are SDK symbol database matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t189.h"
#include "ga2/data_addr_wave_t236.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx236m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    bool mcBound236() { return load<uint32_t>(kData_Obj_McClient_t189 + 0x24u) != 0u; }
    int32_t mcPoll236()
    {
        const uint64_t id = sx236m(load<uint32_t>(kData_Word_McSema_t189));
#if GA2_DISC_IS(EIGOU_2)
        return PollSema_C07394(id);
#else
        return PollSema_C05772(id);
#endif
    }
    void mcSignal236() { (void)SignalSema(sx236m(load<uint32_t>(kData_Word_McSema_t189))); }
    // The plain end function, zettai 0x258eb0.
    constexpr uint32_t kMcEnd236 = kAddr_Sce_mceIntrReadFixAlign_C05349 - 0x490u;

    // Request `function` with the 0x30 byte send block and a 4 byte answer; the ninth argument (0) at `sp`.
    int32_t mcCall236(uint32_t sp, uint32_t function, uint32_t mode, uint32_t end)
    {
        store<uint32_t>(sp, 0u);
        return sceSifCallRpc(gptr<void>(kData_Obj_McClient_t189), function, mode, sx236m(kData_Buf_McSend_t189), 0x30,
                             sx236m(kData_Buf_McResult_t189), 4, sx236m(end), 0u);
    }
    // the no-wait form: the function number becomes the pending operation, else the semaphore is given back
    int32_t mcStart236(uint32_t sp, uint32_t function)
    {
        if (mcCall236(sp, function, 1u, kMcEnd236) != 0)
        {
            mcSignal236();
            return -91;
        }
        store<uint32_t>(kData_Word_McCommand_t189, function);
        return 0;
    }
}

// orig zettai 0x00258f80, mugen-1 0x00272b80, mugen-2 0x0025aa30, eigou-1 0x0027f900, eigou-2 0x00273bf0; cluster C05344
// sceMcGetSlotMax: function 0x15 with the port at +4, waiting. -100 unbound, -200 busy, -91 when the call fails, else the
// answer word. Frame 0x60: ninth argument +0, s0 +0x10, s1 +0x20, s2 +0x30, s3 +0x40, ra +0x50.
int32_t sceMcGetSlotMax(uint32_t port)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    w114::save(frame, 0x40u, w114::kS3);
    w114::save(frame, 0x10u, w114::kS0);
    if (!mcBound236())
        return -100;
    if (mcPoll236() < 0)
        return -200;
    store<uint32_t>(kData_Buf_McSend_t189 + 4u, port);
    const int32_t sent = mcCall236(frame.addr(), 0x15u, 0u, 0u);
    mcSignal236();
    if (sent != 0)
        return -91;
    return load<int32_t>(kData_Buf_McResult_t189);
}

// orig zettai 0x00259920, mugen-1 0x00273520, mugen-2 0x0025b3d0, eigou-1 0x002802a0, eigou-2 0x00274590; cluster C05354
// sceMcUdCheckNewCard: function 0x35, waiting, without the bound check or the semaphore; the answer word, or -91 and the
// program's message. Frame 0x30: ninth argument +0, s0 +0x10, ra +0x20.
int32_t sceMcUdCheckNewCard()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kRa);
    if (mcCall236(frame.addr(), 0x35u, 0u, kMcEnd236) != 0)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(kData_Str_McNewCardFail_t236), 0u, 0u, 0u, 0u, 0u, 0u,
                                                  0u);
        return -91;
    }
    return load<int32_t>(kData_Buf_McResult_t189);
}

// orig zettai 0x00259ea0, mugen-1 0x00273aa0, mugen-2 0x0025b950, eigou-1 0x00280820, eigou-2 0x00274b10; cluster C05360
// sceMcFlush: function 0xa with the file descriptor at +0, not waited for. Frame 0x50: ninth argument +0, s0 +0x10,
// s1 +0x20, s2 +0x30, ra +0x40.
int32_t sceMcFlush(uint32_t fd)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x40u, w114::kRa);
    w114::save(frame, 0x30u, w114::kS2);
    if (!mcBound236())
        return -100;
    if (mcPoll236() < 0)
        return -200;
    store<uint32_t>(kData_Buf_McSend_t189, fd);
    return mcStart236(frame.addr(), 0xau);
}

// orig zettai 0x0025a288, mugen-1 0x00273e88, mugen-2 0x0025bd38, eigou-1 0x00280c08, eigou-2 0x00274ef8; cluster C05363
// sceMcUnformat: function 0x11 with port and slot at +4 and +8, not waited for. Frame 0x60: ninth argument +0, s0 +0x10,
// s1 +0x20, s2 +0x30, s3 +0x40, ra +0x50.
int32_t sceMcUnformat(uint32_t port, uint32_t slot)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x50u, w114::kRa);
    w114::save(frame, 0x40u, w114::kS3);
    if (!mcBound236())
        return -100;
    if (mcPoll236() < 0)
        return -200;
    store<uint32_t>(kData_Buf_McSend_t189 + 4u, port);
    store<uint32_t>(kData_Buf_McSend_t189 + 8u, slot);
    return mcStart236(frame.addr(), 0x11u);
}
GA2_END_DISC_NS
