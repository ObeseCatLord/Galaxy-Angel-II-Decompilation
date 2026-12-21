// t143, sdk: the sound driver callback dispatcher _sdrCB (C05238; the name is the SDK symbol database match).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t143.h"
#include "ga2/field.h"
#include "../common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

// orig zettai 0x24df18, mugen-1 0x267b18, mugen-2 0x24f9c8, eigou-1 0x274890, eigou-2 0x268b88; cluster C05238
// SDK symbol _sdrCB. `events` (a1) points at a flag word; the three callbacks (words at kData_Sdr_Cb0..2, each with its own gp
// word at kData_Sdr_Gp0..2 and argument word at kData_Sdr_Arg0..2) run when the flag bit is set and the pointer is not null, each
// under its own gp: bit 0x100 calls cb0(0, arg0), bit 0x200 calls cb1(1, arg1), bit 0x400 calls cb2(events[1], arg2). The flag word is
// read again before each test. Returns 0. a0 is not read. Frame 0x30: s0 at +0, s1 at +0x10, ra at +0x20.
int32_t _sdrCB(uint64_t unk_a0, gptr<uint32_t> events)
{
    (void)unk_a0;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x20, w114::kRa);
    if ((at<uint32_t>(events.addr) & 0x100u) != 0u)
    {
        if (at<uint32_t>(kData_Sdr_Cb0_t143) != 0u)
        {
            const uint32_t gpWord = at<uint32_t>(kData_Sdr_Gp0_t143);
            ::ga2::GpScope gp(gpWord);
            const uint32_t callback = at<uint32_t>(kData_Sdr_Cb0_t143);
            (void)::ga2::call<uint64_t(int32_t, int32_t)>(callback, 0, at<int32_t>(kData_Sdr_Arg0_t143));
        }
    }
    if ((at<uint32_t>(events.addr) & 0x200u) != 0u)
    {
        if (at<uint32_t>(kData_Sdr_Cb1_t143) != 0u)
        {
            const uint32_t gpWord = at<uint32_t>(kData_Sdr_Gp1_t143);
            ::ga2::GpScope gp(gpWord);
            const uint32_t callback = at<uint32_t>(kData_Sdr_Cb1_t143);
            (void)::ga2::call<uint64_t(int32_t, int32_t)>(callback, 1, at<int32_t>(kData_Sdr_Arg1_t143));
        }
    }
    if ((at<uint32_t>(events.addr) & 0x400u) != 0u)
    {
        if (at<uint32_t>(kData_Sdr_Cb2_t143) != 0u)
        {
            const uint32_t gpWord = at<uint32_t>(kData_Sdr_Gp2_t143);
            ::ga2::GpScope gp(gpWord);
            const uint32_t callback = at<uint32_t>(kData_Sdr_Cb2_t143);
            (void)::ga2::call<uint64_t(int32_t, int32_t)>(callback, at<int32_t>(events.addr + 4u),
                                                          at<int32_t>(kData_Sdr_Arg2_t143));
        }
    }
    return 0;
}

GA2_END_DISC_NS
