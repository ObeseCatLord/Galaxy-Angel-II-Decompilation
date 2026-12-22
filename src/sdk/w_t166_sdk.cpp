// Wave t166, sdk: the DMA channel enable / disable wrappers of libkernel and sceMpegAddBs.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    // DIntr unless interrupts are already off (Status.EIE), the kernel leaf, sync, EIntr again. The result is the leaf's.
    int32_t dmacBracket(uint64_t channel, int32_t (*leaf)(uint64_t))
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x10, w114::kS1);
        w114::save(frame, 0x20, w114::kRa);
        w114::save(frame, 0x00, w114::kS0);
        const uint32_t enabled = ::ga2::cop0::status() & 0x10000u;
        if (enabled != 0u)
            (void)DIntr();
        const int32_t result = leaf(channel);
        ::ga2::cop0::sync();
        if (enabled != 0u)
            (void)EIntr();
        return result;
    }
}

// orig zettai 0x002702d0, mugen-1 0x0028bed0, mugen-2 0x00271d90, eigou-1 0x00298c50, eigou-2 0x0028cf50; cluster C05815
// descriptive name (libkernel DisableDmac): _DisableDmac with interrupts off.
int32_t DisableDmac(uint64_t channel)
{
    return dmacBracket(channel, &_DisableDmac);
}

// orig zettai 0x00270338, mugen-1 0x0028bf38, mugen-2 0x00271df8, eigou-1 0x00298cb8, eigou-2 0x0028cfb8; cluster C05816
// descriptive name (libkernel EnableDmac): _EnableDmac with interrupts off.
int32_t EnableDmac(uint64_t channel)
{
    return dmacBracket(channel, &_EnableDmac);
}

// orig zettai 0x0024ed40, mugen-1 0x00268940, mugen-2 0x002507f0, eigou-1 0x002756b8, eigou-2 0x002699b0; cluster C05249
// sceMpegAddBs (SDK symbol database match): sends size + 0x13, rounded down to a multiple of 16 (rounding toward zero
// for a negative value), of the data at address to the IPU through the work block at +0x40; returns 1.
int32_t sceMpegAddBs(::ga2::gptr<void> mpeg, uint32_t address, int32_t size)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const int32_t plus = static_cast<int32_t>(static_cast<uint32_t>(size) + 0x13u);
    const int32_t rounded = -1 < plus ? plus : static_cast<int32_t>(static_cast<uint32_t>(size) + 0x22u);
    const int32_t length = static_cast<int32_t>(static_cast<uint32_t>(rounded >> 4) << 4);
    const uint32_t work = ::ga2::load<uint32_t>(mpeg.addr + 0x40u);
    (void)_sendDataToIPU(work, address, static_cast<int64_t>(length));
    return 1;
}
GA2_END_DISC_NS
