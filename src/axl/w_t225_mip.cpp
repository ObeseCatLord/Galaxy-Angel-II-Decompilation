// t225: attaching a mipmap texture array to a texture.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    void print225(uint32_t format, uint32_t a1)
    {
        (void)Libc_printf(gptr<const char>(format), static_cast<uint64_t>(a1), 0u, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f,
                          0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x0022e0e8, mugen-1 0x00247b40, mugen-2 0x0022fb98, eigou-1 0x00254840, eigou-2 0x00248bb0; cluster C04694
// Sets the texture's mip array (+0x30, six words from a fixed pool, the count in the byte +0x5b) to the `count` textures
// of `mips`, adding a reference (+0x18) to each and releasing the ones it held. count is compared unsigned as a whole
// register: 7 and above changes nothing and returns 0, as does an empty pool. The old pointers are kept on the stack
// frame (0x50) until the new ones are stored.
uint32_t AxlTexAttachMipmapTextures(gptr<void> texture, gptr<uint32_t> mips, uint64_t count)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kS4);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x48u, w114::kRa);
    if (!(count < 7u))
        return 0u;
    const uint32_t self = texture.addr;
    const int32_t wanted = static_cast<int32_t>(count);
    uint32_t held = 0u;
    const uint32_t array = at<uint32_t>(self + 0x30u);
    if (array != 0u)
    {
        held = at<uint8_t>(self + 0x5bu);
        for (uint32_t i = 0; i < held; ++i)
            at<uint32_t>(frame.addr() + 4u * i) = at<uint32_t>(array + 4u * i);
    }
    else
    {
        const uint32_t fresh = AxlFixedMemPool_Alloc(gptr<void>(kData_Pool_MipArray_t225)).addr;
        at<uint32_t>(self + 0x30u) = fresh;
        if (fresh == 0u)
        {
            print225(kData_Str_ErrorPrefix_t225, kData_Str_AttachMipmap_t225);
            print225(kData_Str_MipPoolEmpty_t225, 0u);
            return 0u;
        }
    }

    int32_t i = 0;
    if (wanted > 0)
    {
        const uint32_t slots = at<uint32_t>(self + 0x30u);
        do
        {
            const uint32_t from = mips.addr + 4u * static_cast<uint32_t>(i);
            const uint32_t to = slots + 4u * static_cast<uint32_t>(i);
            ++i;
            at<uint32_t>(to) = at<uint32_t>(from);
            const uint32_t entry = at<uint32_t>(from);
            at<uint32_t>(entry + 0x18u) += 1u;
        } while (i < wanted);
    }
    at<uint8_t>(self + 0x5bu) = static_cast<uint8_t>(wanted);
    if (i < 6)
    {
        uint32_t slot = at<uint32_t>(self + 0x30u) + 4u * static_cast<uint32_t>(i);
        do
        {
            ++i;
            at<uint32_t>(slot) = 0u;
            slot += 4u;
        } while (i < 6);
    }
    for (uint32_t k = 0; k < held; ++k)
        (void)Axl_ReleaseTexture_C04692(gptr<void>(at<uint32_t>(frame.addr() + 4u * k)));
    return 1u;
}
GA2_END_DISC_NS
