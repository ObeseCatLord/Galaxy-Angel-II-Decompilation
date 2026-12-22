// t207: two header readers of libmpeg: the sequence header (with its quantiser matrices sent to the IPU) and the group of
// pictures header.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxm207(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    constexpr uint32_t kIpuCommand207 = 0x10002000u, kDmaMadr207 = 0x1000b410u, kDmaQwc207 = 0x1000b420u,
                       kDmaChcr207 = 0x1000b400u;
    constexpr uint32_t kSetIq207 = 0x50000000u, kSetIqNonIntra207 = 0x58000000u;

    uint32_t nextBits207(uint32_t dec, uint32_t count)
    {
        return static_cast<uint32_t>(_sceMpegNextBit(gptr<void>(dec), count));
    }

    // the matrix that came with the header: the IPU reads it from the stream
    void matrixFromStream207(uint32_t dec, uint32_t command)
    {
        (void)_waitIpuIdle(gptr<void>(dec));
        store<uint32_t>(kIpuCommand207, command);
        store<uint32_t>(dec + 0x82cu, kSetIq207);
        store<uint32_t>(dec + 0x828u, 1u);
        (void)_waitIpuIdle(gptr<void>(dec));
    }

    // the default matrix at `table`: event {2} to the owner, the IPU input rewound, 4 quadwords by DMA to the IPU, the
    // SETIQ command, event {3}. `dmaFirst` 0x101 is written before the interrupts come back in both blocks.
    void defaultMatrix207(uint32_t dec, uint32_t sp, uint32_t table, uint32_t command)
    {
        const uint32_t owner = load<uint32_t>(dec + 0x868u);
        store<uint32_t>(sp, 2u);
        (void)_sceMpegDispatchMpegCallback(sxm207(owner), gptr<int32_t>(sp));
        (void)_waitIpuIdle(gptr<void>(dec));
        store<uint32_t>(kIpuCommand207, 0u);
        (void)_waitIpuIdle(gptr<void>(dec));
        const int32_t enabled = DIntr();
        store<uint32_t>(kDmaMadr207, table & 0x0fffffffu);
        store<uint32_t>(kDmaQwc207, 4u);
        store<uint32_t>(kDmaChcr207, 0x101u);
        if (enabled != 0)
            (void)EIntr();
        store<uint32_t>(kIpuCommand207, command);
        store<uint32_t>(dec + 0x82cu, kSetIq207);
        store<uint32_t>(dec + 0x828u, 1u);
        (void)_waitIpuIdle(gptr<void>(dec));
        const uint32_t again = load<uint32_t>(dec + 0x868u);
        store<uint32_t>(sp, 3u);
        (void)_sceMpegDispatchMpegCallback(sxm207(again), gptr<int32_t>(sp));
    }
}

// orig zettai 0x257660, mugen-1 0x271260, mugen-2 0x259110, eigou-1 0x27dfe0, eigou-2 0x2722d0; cluster C05319
// _sequenceHeader (SDK symbol database match): width (+0x134) and height (+0x138; 2801 or more reports an error), aspect
// and rate fields (+0x144, +0x148), then the intra matrix (+0x850 set: from the stream, else the default) and the non-intra
// matrix (+0x854) into the IPU, the extension and user data, and the picture size of the owner. Frame 0x60.
void _sequenceHeader(gptr<void> decoder)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x30u, w114::kS1);
    w114::save(frame, 0x50u, w114::kRa);
    w114::save(frame, 0x40u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS0);
    const uint32_t dec = decoder.addr;
    store<uint32_t>(dec + 0xe8u, 0u);
    const uint32_t size = nextBits207(dec, 0x20u);
    const uint32_t height = (size >> 8) & 0xfffu;
    store<uint32_t>(dec + 0x134u, size >> 20);
    store<uint32_t>(dec + 0x138u, height);
    if (height >= 0xaf1u)
        (void)_sceMpegError(sxm207(dec), sxm207(kData_Str_MpegVertical_t207), w114::reg(6u), w114::reg(7u), w114::reg(8u),
                            w114::reg(9u), w114::reg(10u), w114::reg(11u));
    const uint32_t rate = nextBits207(dec, 0x1eu);
    store<uint32_t>(dec + 0x144u, rate >> 12);
    store<uint32_t>(dec + 0x148u, (rate >> 1) & 0x3ffu);
    const uint32_t loadIntra = nextBits207(dec, 1u);
    store<uint32_t>(dec + 0x850u, loadIntra);
    if (loadIntra != 0u)
        matrixFromStream207(dec, kSetIq207);
    else
        defaultMatrix207(dec, sp, kData_Data_MpegIntraMatrix_t207, kSetIq207);
    const uint32_t loadNonIntra = nextBits207(dec, 1u);
    store<uint32_t>(dec + 0x854u, loadNonIntra);
    if (loadNonIntra != 0u)
        matrixFromStream207(dec, kSetIqNonIntra207);
    else
        defaultMatrix207(dec, sp, kData_Data_MpegNonIntraMatrix_t207, kSetIqNonIntra207);
    (void)_extensionAndUserData(gptr<void>(dec));
    Sce_SetPictureSize_C05318(gptr<void>(load<uint32_t>(dec + 0x868u)));
}

// orig zettai 0x257910, mugen-1 0x271510, mugen-2 0x2593c0, eigou-1 0x27e290, eigou-2 0x272580; cluster C05320
// descriptive name (the group of pictures header: its fields are 1, 5, 6, 1, 6, 6, 1, 1 bits): clears +0xFC, sets +0x864,
// keeps +0x860 + 1 at +0x85C, reads the time code and the two flags (+0x1B4, +0x1B8), then the extension and user data
// (a tail call). Frame 0x20.
uint32_t Sce_MpegReadGroupHeader_C05320(gptr<void> decoder)
{
    const uint32_t dec = decoder.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x10u, w114::kRa);
        store<uint32_t>(dec + 0xfcu, 0u);
        const uint32_t pictures = load<uint32_t>(dec + 0x860u);
        store<uint32_t>(dec + 0x864u, 1u);
        store<uint32_t>(dec + 0x85cu, pictures + 1u);
        for (const uint32_t bits : {1u, 5u, 6u, 1u, 6u, 6u})
            (void)nextBits207(dec, bits);
        store<uint32_t>(dec + 0x1b4u, nextBits207(dec, 1u));
        store<uint32_t>(dec + 0x1b8u, nextBits207(dec, 1u));
    }
    return _extensionAndUserData(gptr<void>(dec));
}
GA2_END_DISC_NS
