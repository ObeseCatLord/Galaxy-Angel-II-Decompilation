// t192: the display list kick and the state setting for a pair of textures.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // Whether a texture needs its state set: flags +0x5a bits 1..3 (frame buffer textures), or a resident raster (+0x24)
    // together with no CLUT or a resident one (+0x28); resident is any of bits 2..4 of the raster's first word.
    bool needsState192(uint32_t texture)
    {
        if ((at<uint8_t>(texture + 0x5au) & 0xeu) != 0u)
            return true;
        if ((at<uint32_t>(at<uint32_t>(texture + 0x24u)) & 0x1cu) == 0u)
            return false;
        const uint32_t clut = at<uint32_t>(texture + 0x28u);
        return clut == 0u || (at<uint32_t>(clut) & 0x1cu) != 0u;
    }
}

// orig zettai 0x00224108, mugen-1 0x0023db60, mugen-2 0x00225bb8, eigou-1 0x0024a860, eigou-2 0x0023ebd0; cluster C04576
// Starts the next of the pending display lists (count +0x3c, current index +0x38, list addresses at +0xc, 16 bytes apart):
// waits for the GS path, marks the list, flips the index when more remain, acknowledges the DMA interrupt, sets CHCR
// bits 6 and 7 of channel 1, flushes the cache (the interrupt variant when called from an interrupt), with a
// non-negative +0x94 resets the GS and stamps the start time at +0xb8, then sends the list. Returns the count when
// nothing is pending, else the value sceDmaSend returns.
int32_t Gs_KickPendingList_C04576(uint64_t inInterrupt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t state = kData_Obj_GsKick_t192;
    int32_t count = load<int32_t>(state + 0x3cu);
    if (count <= 0)
        return count;
    const uint32_t index = load<uint32_t>(state + 0x38u);
    (void)sceGsSyncPath(0u);
    store<uint32_t>(state + 0xcu + (index << 4), 3u);
    store<uint32_t>(state + 0x34u, index);
    count = load<int32_t>(state + 0x3cu);
    store<uint32_t>(state + 0x3cu, static_cast<uint32_t>(count) - 1u);
    count = load<int32_t>(state + 0x3cu);
    if (count > 0)
    {
        const uint32_t current = load<uint32_t>(state + 0x38u);
        store<uint32_t>(state + 0x38u, current == 0u ? 1u : 0u);
    }
    store<uint32_t>(0x1000E010u, 2u);
    // a1 keeps the register's address up to the cache flush call, which records it
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[5], 0x1000E010u);
    const uint32_t channel = Sce_GetTable10Word(1u);
    const uint32_t control = load<uint32_t>(channel);
    store<uint32_t>(channel, control | 0xc0u);
    if (inInterrupt == 0u)
        (void)FlushCache(0u);
    else
        (void)iFlushCache(0u);
    if (load<int32_t>(state + 0x94u) >= 0)
    {
        store<uint64_t>(0x12001000u, 2u);
        const uint64_t ticks = Timer_ReadTicks(gptr<void>(state + 0x98u));
        store<uint64_t>(state + 0xb8u, ticks);
    }
    const uint32_t list = load<uint32_t>(state + (index << 4) + 0x10u) & 0x0fffffffu;
    return static_cast<int32_t>(sceDmaSend(gptr<void>(channel), list));
}

// orig zettai 0x0022ed60, mugen-1 0x002487b8, mugen-2 0x00230810, eigou-1 0x002554b8, eigou-2 0x00249828; cluster C04713
// Sets the texture states of two textures (either may be 0; the whole registers are tested), texture 0 in context 0 and
// texture 1 in context 1. With one texture: it is made current and set, result 1 (0 when it cannot be made current).
// With both: the pair is made current and both set (1); if that fails, each texture that is still usable is set (0).
int32_t Axl_SetTexturePairState_C04713(uint64_t texture0, uint32_t flags0, uint32_t filter0, uint32_t function0, uint32_t cc0,
                                       uint64_t clamp0, uint64_t texture1, uint32_t flags1, uint32_t filter1,
                                       uint32_t function1, uint32_t cc1, uint64_t clamp1)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x40u, 30u);
    w114::save(frame, 0x48u, w114::kRa);
    const uint32_t t0 = static_cast<uint32_t>(texture0), t1 = static_cast<uint32_t>(texture1);
    const auto set0 = [&] {
        (void)Axl_TexSetTextureStateModified(gptr<void>(t0), 0, flags0, filter0, function0, cc0, clamp0);
    };
    const auto set1 = [&] {
        (void)Axl_TexSetTextureStateModified(gptr<void>(t1), 1, flags1, filter1, function1, cc1, clamp1);
    };
    if (texture0 == 0u)
    {
        if (texture1 == 0u)
            return 0;
        if (AxlClutMgrSetRasterUsed(gptr<void>(t1)) == 0)
            return 0;
        set1();
        return 1;
    }
    if (texture1 == 0u)
    {
        if (AxlClutMgrSetRasterUsed(gptr<void>(t0)) == 0)
            return 0;
        set0();
        return 1;
    }
    if (Axl_UseTexturePair_C04669(texture0, texture1) != 0)
    {
        set0();
        set1();
        return 1;
    }
    if (needsState192(t0))
        set0();
    if (needsState192(t1))
        set1();
    return 0;
}
GA2_END_DISC_NS
