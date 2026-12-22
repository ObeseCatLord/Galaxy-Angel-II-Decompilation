// Wave t191, sceMpegCreate.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    // the two callbacks the decoder record gets (clusters C05267 and C05268: no native yet)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kCallbackA191 = 0x0024f390u, kCallbackB191 = 0x0024f3b8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCallbackA191 = 0x00268f90u, kCallbackB191 = 0x00268fb8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallbackA191 = 0x00250e40u, kCallbackB191 = 0x00250e68u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCallbackA191 = 0x00275d08u, kCallbackB191 = 0x00275d30u;
#else
    constexpr uint32_t kCallbackA191 = 0x0026a000u, kCallbackB191 = 0x0026a028u;
#endif
}

// orig zettai 0x0024e0e0, mugen-1 0x00267ce0, mugen-2 0x0024fb90, eigou-1 0x00274a58, eigou-2 0x00268d50; cluster C05240
// sceMpegCreate(mpeg, work, size) (SDK symbol match): clears the work area, puts the decoder at its first word boundary
// (at least 0x19a0 bytes, else the error and 0), initialises the stream words of `mpeg` and the decoder, and returns 1;
// 0 with an error when the decoder is not on a 64-byte boundary. Frame 0x50: s0 +0, s1 +0x10, s2 +0x20, s3 +0x30, ra +0x40.
int32_t sceMpegCreate(gptr<void> mpeg, uint32_t work, uint32_t size)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30, w114::kS3);
    w114::save(frame, 0x10, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x20, w114::kS2);
    w114::save(frame, 0x40, w114::kRa);
    (void)Libc_memset(gptr<void>(work), 0, size);
    const uint32_t decoder = ((work + 3u) >> 2u) << 2u;
    const uint32_t room = size - (decoder - work);
    if (static_cast<int32_t>(room) < 0x19a0)
    {
        (void)_sceMpegError(decoder, kData_Str_MpegWorkSmall_t191, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(room))),
                            w114::reg(7u), w114::reg(8u), w114::reg(9u), w114::reg(10u), w114::reg(11u));
        return 0;
    }
    const uint32_t m = mpeg.addr;
    const uint32_t stream = decoder + 0x118u;
    store<uint32_t>(m + 0x40u, decoder);
    Sce_SetWords0_8_C_And4(gptr<void>(stream), decoder + 0x19a0u, room - 0x19a0u);

    const uint64_t none64 = ~0ull;
    store<uint32_t>(m, 0u);
    store<uint32_t>(m + 4u, 0u);
    store<uint32_t>(m + 8u, 0u);
    store<uint64_t>(m + 0x10u, none64);
    store<uint64_t>(m + 0x18u, none64);
    store<uint64_t>(m + 0x20u, 0u);
    store<uint64_t>(m + 0x28u, none64);
    store<uint64_t>(m + 0x30u, none64);
    store<uint64_t>(m + 0x38u, 0u);
    for (uint32_t at = 0xc8u; at <= 0xfcu; at += 4u)
        store<uint32_t>(decoder + at, 0u);
    for (const uint32_t at : {0x108u, 0xcu, 0x18u, 0x3cu, 0x48u, 0x54u})
        store<uint32_t>(decoder + at, 0u);
    store<uint64_t>(decoder + 0x100u, none64);
    store<uint32_t>(decoder + 0x24u, kCallbackA191);
    store<uint32_t>(decoder + 0x30u, kCallbackB191);
    const uint32_t carved = static_cast<uint32_t>(Sce_CarveMpegWork_C05266(decoder, gptr<uint32_t>(stream), 0x800u, 8u));

    const uint32_t none = 0xffffffffu;
    for (const uint32_t at : {0x64u, 0x10cu, 0x110u, 0x114u, 0x8cu})
        store<uint32_t>(decoder + at, 0u);
    store<uint64_t>(decoder + 0x90u, 0u);
    store<uint32_t>(decoder + 0x98u, none);
    store<uint64_t>(decoder + 0xa0u, 0u);
    store<uint32_t>(decoder + 0x9cu, 0u);
    store<uint32_t>(decoder + 0xc0u, 0u);
    store<uint32_t>(decoder + 0xa8u, none);
    store<uint32_t>(decoder + 0xacu, none);
    store<uint32_t>(decoder + 0xb0u, none);
    store<uint32_t>(decoder + 0x868u, m);
    store<uint32_t>(decoder + 0x60u, carved);
    store<uint32_t>(decoder + 0xc4u, 1u);
    (void)_clearOnce(decoder);
    (void)sceMpegReset(mpeg);
    (void)sceMpegClearRefBuff(mpeg);

    static constexpr uint32_t kBlocks[9]{0x1c8u, 0x1ccu, 0x1d4u, 0x1d8u, 0x1dcu, 0x1e4u, 0x1e8u, 0x1ecu, 0x1f4u};
    for (uint32_t i = 0; i < 9u; ++i)
        store<uint32_t>(decoder + kBlocks[i], decoder + 0x1f8u + 0x68u * i);
    Sce_CopyWord8ToC(gptr<void>(stream));
    store<uint32_t>(decoder + 0x860u, none);
    store<uint32_t>(decoder + 0x85cu, 0u);
    store<uint32_t>(decoder + 0x864u, 0u);
    if ((decoder & 0x3cu) != 0u)
    {
        (void)_sceMpegError1(decoder, kData_Str_MpegWorkAlign_t191, decoder & 0x3cu, w114::reg(7u), w114::reg(8u), w114::reg(9u),
                             w114::reg(10u), w114::reg(11u));
        return 0;
    }
    return 1;
}
GA2_END_DISC_NS
