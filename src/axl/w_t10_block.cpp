// Initialisation of the static block at zettai 0x2cef90 (wave t10, cluster 4737).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t10.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x0022fb58, mugen-1 0x002495b0, mugen-2 0x00231608, eigou-1 0x002562b0, eigou-2 0x0024a620; cluster 4737
// Initialises the block b at zettai 0x2cef90: word +0 = 0; unit matrices at +0x10, +0x50, +0x90, +0xd0, +0x110, +0x2a0
// and +0x2e0; floats at +0x210 = 640.0, +0x214 = 480.0, +0x218 = 1.0, +0x21c = 65535.0 (0x477fff00), +0x220 =
// 1280.0, +0x224 = 960.0, +0x228 = 1.0, +0x22c = 0x477fff00; then the sixteen zero bytes of the original's stack local
// (cleared by a memset) are copied to +0x230, to six quadwords from +0x320 and to five quadwords from +0x380.
void Axl_InitBlock_2cef90()
{
    ::ga2::GuestFrame frame(0x20); // the original's frame size
    const gptr<void> local(frame.addr());
    Libc_memset(local, 0, 0x10u);
    const uint32_t b = kData_Block_2cef90;
    field<uint32_t>(gptr<void>(b), 0) = 0u;
    sceVu0UnitMatrix(gptr<float>(b + 0x10u));
    sceVu0UnitMatrix(gptr<float>(b + 0x50u));
    sceVu0UnitMatrix(gptr<float>(b + 0x90u));
    sceVu0UnitMatrix(gptr<float>(b + 0xd0u));
    sceVu0UnitMatrix(gptr<float>(b + 0x110u));
    sceVu0UnitMatrix(gptr<float>(b + 0x2a0u));
    sceVu0UnitMatrix(gptr<float>(b + 0x2e0u));
    at<uint32_t>(b + 0x210u) = 0x44200000u;
    at<uint32_t>(b + 0x214u) = 0x43f00000u;
    at<uint32_t>(b + 0x220u) = 0x44a00000u;
    at<uint32_t>(b + 0x224u) = 0x44700000u;
    at<uint32_t>(b + 0x228u) = 0x3f800000u;
    at<uint32_t>(b + 0x22cu) = 0x477fff00u;
    at<uint32_t>(b + 0x218u) = 0x3f800000u;
    at<uint32_t>(b + 0x21cu) = 0x477fff00u;
    // lq / sq of the local's quadword (read once, then stored)
    const uint64_t lo = at<uint64_t>(local.addr);
    const uint64_t hi = at<uint64_t>(local.addr + 8u);
    at<uint64_t>(b + 0x230u) = lo;
    at<uint64_t>(b + 0x238u) = hi;
    for (uint32_t i = 0; i < 6; ++i)
    {
        const uint64_t l = at<uint64_t>(local.addr);
        const uint64_t h = at<uint64_t>(local.addr + 8u);
        at<uint64_t>(b + 0x320u + 0x10u * i) = l;
        at<uint64_t>(b + 0x328u + 0x10u * i) = h;
    }
    for (uint32_t i = 0; i < 5; ++i)
    {
        const uint64_t l = at<uint64_t>(local.addr);
        const uint64_t h = at<uint64_t>(local.addr + 8u);
        at<uint64_t>(b + 0x380u + 0x10u * i) = l;
        at<uint64_t>(b + 0x388u + 0x10u * i) = h;
    }
}
GA2_END_DISC_NS
