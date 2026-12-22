// Wave t191, the second GS set-up block: its initialisation and test transfers.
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
}

// orig zettai 0x00226de8, mugen-1 0x00240840, mugen-2 0x00228898, eigou-1 0x0024d540, eigou-2 0x002418b0; cluster C04642
// Fills the 0xf-quadword GS set-up block (keeping the bits no field replaces) and sends it sixteen times over DMA channel 2
// with the field at +0x10 stepping by 0x20. v0 is the last sceGsSyncPath result. Frame 0x50: s0 +0 ... s7 +0x38,
// fp +0x40, ra +0x48.
int32_t Axl_InitGsSetupBlock_C04642()
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x40, 30u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x48, w114::kRa);
    const uint32_t env = kData_GsSetupBlock_t191;
    const uint32_t channel = Sce_GetTable10Word(2u);

    const uint64_t d10 = load<uint64_t>(env + 0x10u);
    const uint64_t d00 = load<uint64_t>(env + 0x00u);
    const uint64_t d08 = load<uint64_t>(env + 0x08u);
    const uint64_t d20 = load<uint64_t>(env + 0x20u);
    const uint64_t d40 = load<uint64_t>(env + 0x40u);
    const uint64_t d50 = load<uint64_t>(env + 0x50u);
    const uint64_t d70 = load<uint64_t>(env + 0x70u);
    const uint64_t d80 = load<uint64_t>(env + 0x80u);
    const uint64_t d90 = load<uint64_t>(env + 0x90u);
    const uint64_t d60 = load<uint64_t>(env + 0x60u);
    const uint64_t da0 = load<uint64_t>(env + 0xa0u);

    store<uint64_t>(env + 0x10u, (d10 & 0xffffffffc0c0fe00ull) | 0x10000ull);
    store<uint64_t>(env + 0x00u, (d00 & 0x00003fffffff8000ull) | 0x100000000000800eull);
    store<uint64_t>(env + 0x08u, (d08 & 0xfffffffffffffff0ull) | 0xeull);
    store<uint64_t>(env + 0x18u, 0x4cu);
    store<uint64_t>(env + 0x20u, (d20 & 0xfffffffff0fffe00ull) | 0x101000000ull);
    store<uint64_t>(env + 0x28u, 0x4eu);
    store<uint64_t>(env + 0x38u, 0x18u);
    store<uint64_t>(env + 0x40u, (d40 & 0xf800f800f800f800ull) | 0x3ff0000003f0000ull);
    store<uint64_t>(env + 0x48u, 0x40u);
    store<uint64_t>(env + 0x50u, d50 | 0x1ull);
    store<uint64_t>(env + 0x58u, 0x1au);
    store<uint64_t>(env + 0x70u, (d70 & 0xfffffffffffffffeull));
    store<uint64_t>(env + 0x80u, (d80 & 0xfffffffffff90000ull) | 0x30000ull);
    store<uint64_t>(env + 0x90u, (d90 & 0xfffffffffffffffcull));
    store<uint64_t>(env + 0x60u, d60 | 0x1ull);
    store<uint64_t>(env + 0x68u, 0x46u);
    store<uint64_t>(env + 0x78u, 0x45u);
    store<uint64_t>(env + 0x88u, 0x47u);
    store<uint64_t>(env + 0x98u, 0x22u);
    store<uint32_t>(env + 0x14u, 0x0u);
    store<uint16_t>(env + 0x30u, 0x0u);
    store<uint16_t>(env + 0x34u, 0x0u);
    store<uint64_t>(env + 0xa0u, (da0 & 0xfffffffffffffffeull));
    store<uint64_t>(env + 0xa8u, 0x4au);
    store<uint64_t>(env + 0xc8u, 0x1u);
    store<uint32_t>(env + 0xc4u, 0x3f800000u);
    store<uint16_t>(env + 0xe0u, 0x400u);
    store<uint16_t>(env + 0xe2u, 0x4000u);
    store<uint64_t>(env + 0xe8u, 0x5u);
    store<uint64_t>(env + 0xb8u, 0x0u);
    store<uint8_t>(env + 0xc0u, 0x0u);
    store<uint8_t>(env + 0xc1u, 0x0u);
    store<uint8_t>(env + 0xc2u, 0x0u);
    const uint64_t db0 = load<uint64_t>(env + 0xb0u);
    store<uint64_t>(env + 0xb0u, (db0 & 0xfffffffffffff800ull) | 0x6ull);
    store<uint8_t>(env + 0xc3u, 0x0u);
    store<uint16_t>(env + 0xd0u, 0x0u);
    store<uint16_t>(env + 0xd2u, 0x0u);
    store<uint32_t>(env + 0xd4u, 0x0u);
    store<uint64_t>(env + 0xd8u, 0x5u);
    store<uint32_t>(env + 0xe4u, 0u);
    int32_t status = sceGsSyncPath(0u);

    for (uint32_t i = 0; i < 16u; ++i)
    {
        const uint64_t field = load<uint64_t>(env + 0x10u);
        store<uint64_t>(env + 0x10u, (field & ~0x1ffull) | ((i << 5u) & 0x1e0u));
        (void)FlushCache(0u);
        (void)sceDmaSync(gptr<uint32_t>(channel), 0u);
        sceDmaSendN_C05136(gptr<uint32_t>(channel), env, 0xfu);
        status = sceGsSyncPath(0u);
    }
    return status;
}
GA2_END_DISC_NS
