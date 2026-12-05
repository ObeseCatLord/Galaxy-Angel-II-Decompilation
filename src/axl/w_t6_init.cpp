// The static packet records of the Axl library (wave t6): C04771 writes the initial contents of the 0x3e8 bytes at zettai
// 0x2cf380 (GIF tags, register descriptors, quadword counts, identity-like float rows) with constant stores. Every store
// is listed at its offset; no byte outside the stored fields is written. The per-disc addresses are in data_addr_wave_t6.h
// (the block moves as a whole: every store of every disc's listing is at the same offset from the block's base).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
}

// orig zettai 0x00231938, mugen-1 0x0024b398, mugen-2 0x002333e8, eigou-1 0x00258098, eigou-2 0x0024c408; cluster 4771
// Initialises the records of the block at zettai 0x2cf380 (152 constant stores in ascending address order; the original
// stores them in another order, which no one observes: no two stores overlap).
void Axl_InitPacketRecords()
{
    const uint32_t b = kData_Block_2cf380;
    at<uint64_t>(b + 0x0u) = 0x4400000000008001ull;
    at<uint64_t>(b + 0x8u) = 0x4410ull;
    at<uint64_t>(b + 0x10u) = 0x41ull;
    at<uint64_t>(b + 0x18u) = 0x0ull;
    at<uint64_t>(b + 0x20u) = 0x0ull;
    at<uint64_t>(b + 0x28u) = 0x0ull;
    at<uint64_t>(b + 0x30u) = 0x5400000000008001ull;
    at<uint64_t>(b + 0x38u) = 0x44410ull;
    at<uint64_t>(b + 0x40u) = 0x43ull;
    at<uint64_t>(b + 0x48u) = 0x0ull;
    at<uint64_t>(b + 0x50u) = 0x0ull;
    at<uint64_t>(b + 0x58u) = 0x0ull;
    at<uint64_t>(b + 0x60u) = 0x0ull;
    at<uint64_t>(b + 0x70u) = 0x7400000000008001ull;
    at<uint64_t>(b + 0x78u) = 0x4141410ull;
    at<uint64_t>(b + 0x80u) = 0x4bull;
    at<uint64_t>(b + 0x88u) = 0x0ull;
    at<uint64_t>(b + 0x90u) = 0x0ull;
    at<uint64_t>(b + 0x98u) = 0x0ull;
    at<uint64_t>(b + 0xa0u) = 0x0ull;
    at<uint64_t>(b + 0xa8u) = 0x0ull;
    at<uint64_t>(b + 0xb0u) = 0x0ull;
    at<uint64_t>(b + 0xc0u) = 0xa400000000008001ull;
    at<uint64_t>(b + 0xc8u) = 0x4124124120ull;
    at<uint64_t>(b + 0xd0u) = 0x5bull;
    at<uint32_t>(b + 0xd8u) = 0x0u;
    at<uint32_t>(b + 0xdcu) = 0x0u;
    at<uint32_t>(b + 0xe0u) = 0x0u;
    at<uint32_t>(b + 0xe4u) = 0x3f800000u;
    at<uint64_t>(b + 0xe8u) = 0x0ull;
    at<uint32_t>(b + 0xf0u) = 0x0u;
    at<uint32_t>(b + 0xf4u) = 0x0u;
    at<uint32_t>(b + 0xf8u) = 0x0u;
    at<uint32_t>(b + 0xfcu) = 0x3f800000u;
    at<uint64_t>(b + 0x100u) = 0x0ull;
    at<uint32_t>(b + 0x108u) = 0x0u;
    at<uint32_t>(b + 0x10cu) = 0x0u;
    at<uint32_t>(b + 0x110u) = 0x0u;
    at<uint32_t>(b + 0x114u) = 0x3f800000u;
    at<uint64_t>(b + 0x118u) = 0x0ull;
    at<uint64_t>(b + 0x120u) = 0x6400000000008001ull;
    at<uint64_t>(b + 0x128u) = 0x434310ull;
    at<uint64_t>(b + 0x130u) = 0x156ull;
    at<uint64_t>(b + 0x138u) = 0x0ull;
    at<uint64_t>(b + 0x140u) = 0x0ull;
    at<uint64_t>(b + 0x148u) = 0x0ull;
    at<uint64_t>(b + 0x150u) = 0x0ull;
    at<uint64_t>(b + 0x158u) = 0x0ull;
    at<uint64_t>(b + 0x160u) = 0x4400000000008001ull;
    at<uint64_t>(b + 0x168u) = 0x4410ull;
    at<uint64_t>(b + 0x170u) = 0x46ull;
    at<uint64_t>(b + 0x178u) = 0x0ull;
    at<uint64_t>(b + 0x180u) = 0x0ull;
    at<uint64_t>(b + 0x188u) = 0x0ull;
    at<uint64_t>(b + 0x190u) = 0x5400000000008001ull;
    at<uint64_t>(b + 0x198u) = 0x41410ull;
    at<uint64_t>(b + 0x1a0u) = 0x49ull;
    at<uint64_t>(b + 0x1a8u) = 0x0ull;
    at<uint64_t>(b + 0x1b0u) = 0x0ull;
    at<uint64_t>(b + 0x1b8u) = 0x0ull;
    at<uint64_t>(b + 0x1c0u) = 0x0ull;
    at<uint64_t>(b + 0x1d0u) = 0x7400000000008001ull;
    at<uint64_t>(b + 0x1d8u) = 0x4124120ull;
    at<uint64_t>(b + 0x1e0u) = 0x59ull;
    at<uint32_t>(b + 0x1e8u) = 0x0u;
    at<uint32_t>(b + 0x1ecu) = 0x0u;
    at<uint32_t>(b + 0x1f0u) = 0x0u;
    at<uint32_t>(b + 0x1f4u) = 0x0u;
    at<uint64_t>(b + 0x1f8u) = 0x0ull;
    at<uint32_t>(b + 0x200u) = 0x0u;
    at<uint32_t>(b + 0x204u) = 0x0u;
    at<uint32_t>(b + 0x208u) = 0x0u;
    at<uint32_t>(b + 0x20cu) = 0x0u;
    at<uint64_t>(b + 0x210u) = 0x0ull;
    at<uint64_t>(b + 0x220u) = 0x8400000000008001ull;
    at<uint64_t>(b + 0x228u) = 0x42424120ull;
    at<uint64_t>(b + 0x230u) = 0x53ull;
    at<uint32_t>(b + 0x238u) = 0x0u;
    at<uint32_t>(b + 0x23cu) = 0x0u;
    at<uint32_t>(b + 0x240u) = 0x0u;
    at<uint32_t>(b + 0x244u) = 0x3f800000u;
    at<uint64_t>(b + 0x248u) = 0x0ull;
    at<uint32_t>(b + 0x250u) = 0x0u;
    at<uint32_t>(b + 0x254u) = 0x0u;
    at<uint64_t>(b + 0x258u) = 0x0ull;
    at<uint32_t>(b + 0x260u) = 0x0u;
    at<uint32_t>(b + 0x264u) = 0x0u;
    at<uint64_t>(b + 0x268u) = 0x0ull;
    at<uint64_t>(b + 0x270u) = 0x6400000000008001ull;
    at<uint64_t>(b + 0x278u) = 0x444410ull;
    at<uint64_t>(b + 0x280u) = 0x44ull;
    at<uint32_t>(b + 0x288u) = 0x0u;
    at<uint32_t>(b + 0x28cu) = 0x3f800000u;
    at<uint64_t>(b + 0x290u) = 0x0ull;
    at<uint64_t>(b + 0x298u) = 0x0ull;
    at<uint64_t>(b + 0x2a0u) = 0x0ull;
    at<uint64_t>(b + 0x2a8u) = 0x0ull;
    at<uint64_t>(b + 0x2b0u) = 0x9400000000008001ull;
    at<uint64_t>(b + 0x2b8u) = 0x414141410ull;
    at<uint64_t>(b + 0x2c0u) = 0x4cull;
    at<uint32_t>(b + 0x2c8u) = 0x0u;
    at<uint32_t>(b + 0x2ccu) = 0x3f800000u;
    at<uint64_t>(b + 0x2d0u) = 0x0ull;
    at<uint32_t>(b + 0x2d8u) = 0x0u;
    at<uint32_t>(b + 0x2dcu) = 0x3f800000u;
    at<uint64_t>(b + 0x2e0u) = 0x0ull;
    at<uint32_t>(b + 0x2e8u) = 0x0u;
    at<uint32_t>(b + 0x2ecu) = 0x3f800000u;
    at<uint64_t>(b + 0x2f0u) = 0x0ull;
    at<uint32_t>(b + 0x2f8u) = 0x0u;
    at<uint32_t>(b + 0x2fcu) = 0x3f800000u;
    at<uint64_t>(b + 0x300u) = 0x0ull;
    at<uint64_t>(b + 0x310u) = 0xa400000000008001ull;
    at<uint64_t>(b + 0x318u) = 0x4242424120ull;
    at<uint64_t>(b + 0x320u) = 0x54ull;
    at<uint32_t>(b + 0x328u) = 0x0u;
    at<uint32_t>(b + 0x32cu) = 0x0u;
    at<uint32_t>(b + 0x330u) = 0x0u;
    at<uint32_t>(b + 0x334u) = 0x3f800000u;
    at<uint64_t>(b + 0x338u) = 0x0ull;
    at<uint32_t>(b + 0x340u) = 0x0u;
    at<uint32_t>(b + 0x344u) = 0x0u;
    at<uint64_t>(b + 0x348u) = 0x0ull;
    at<uint32_t>(b + 0x350u) = 0x0u;
    at<uint32_t>(b + 0x354u) = 0x0u;
    at<uint64_t>(b + 0x358u) = 0x0ull;
    at<uint32_t>(b + 0x360u) = 0x0u;
    at<uint32_t>(b + 0x364u) = 0x0u;
    at<uint64_t>(b + 0x368u) = 0x0ull;
    at<uint64_t>(b + 0x370u) = 0xd400000000008001ull;
    at<uint64_t>(b + 0x378u) = 0x4124124124120ull;
    at<uint64_t>(b + 0x380u) = 0x5cull;
    at<uint32_t>(b + 0x388u) = 0x0u;
    at<uint32_t>(b + 0x38cu) = 0x0u;
    at<uint32_t>(b + 0x390u) = 0x0u;
    at<uint32_t>(b + 0x394u) = 0x3f800000u;
    at<uint64_t>(b + 0x398u) = 0x0ull;
    at<uint32_t>(b + 0x3a0u) = 0x0u;
    at<uint32_t>(b + 0x3a4u) = 0x0u;
    at<uint32_t>(b + 0x3a8u) = 0x0u;
    at<uint32_t>(b + 0x3acu) = 0x3f800000u;
    at<uint64_t>(b + 0x3b0u) = 0x0ull;
    at<uint32_t>(b + 0x3b8u) = 0x0u;
    at<uint32_t>(b + 0x3bcu) = 0x0u;
    at<uint32_t>(b + 0x3c0u) = 0x0u;
    at<uint32_t>(b + 0x3c4u) = 0x3f800000u;
    at<uint64_t>(b + 0x3c8u) = 0x0ull;
    at<uint32_t>(b + 0x3d0u) = 0x0u;
    at<uint32_t>(b + 0x3d4u) = 0x0u;
    at<uint32_t>(b + 0x3d8u) = 0x0u;
    at<uint32_t>(b + 0x3dcu) = 0x3f800000u;
    at<uint64_t>(b + 0x3e0u) = 0x0ull;
}

GA2_END_DISC_NS
