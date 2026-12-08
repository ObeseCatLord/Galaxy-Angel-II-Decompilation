// Small functions of the game proper (wave t19): byte / word setters on the game object whose offsets moved between the discs,
// a bit map accessor, a range test, field clearing and initialisation, an empty virtual function and two thin wrappers.
// Every number that differs between the discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t19.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace vu0 = ::ga2::vu0;
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;
    using vu0::Vec;
    using vu0::XYZW;
}

// orig eigou-1 0x00162d10; cluster C01591
// Stores the byte value at self + 0x9345 + 3 * idx when idx is below 8 (signed, all 64 bits) and not -1.
void Game_SetByteStride3At9345(gptr<void> self, int64_t idx, uint8_t value)
{
    const int64_t v0 = (idx < 8) ? idx : -1;
    if (v0 == -1)
        return;
    const uint32_t lo = static_cast<uint32_t>(v0);
    const uint32_t addr = (lo * 3u) + self.addr + 0x9345u;
    at<uint8_t>(addr) = value;
}

// orig zettai 0x0015a2b0, mugen-1 0x00160c68, mugen-2 0x0015bd50, eigou-2 0x001616e0; cluster C06794
// Maps idx: below 6 (zettai, mugen-2) / below 8 (mugen-1, eigou-2) as it is; 0x33 .. 0x38 (32-bit difference, unsigned) to
// idx - 0x2d (idx - 0x2b); otherwise -1. Unless that is -1 stores the byte value at self + 3 * mapped + 0x89e5 (0x8555).
void Game_SetByteStride3Mapped(gptr<void> self, int64_t idx, uint8_t value)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int64_t kLimit = 8;
    constexpr uint32_t kBias = 0x2Bu;
    constexpr uint32_t kOff = 0x8555u;
#else
    constexpr int64_t kLimit = 6;
    constexpr uint32_t kBias = 0x2Du;
    constexpr uint32_t kOff = 0x89E5u;
#endif
    const uint32_t lo = static_cast<uint32_t>(idx);
    const bool inRange = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(lo - 0x33u))) < 6u;
    int64_t mapped;
    if (idx < kLimit)
        mapped = idx;
    else
        mapped = inRange ? static_cast<int64_t>(static_cast<int32_t>(lo - kBias)) : -1;
    if (mapped == -1)
        return;
    const uint32_t m = static_cast<uint32_t>(mapped);
    at<uint8_t>(m * 3u + self.addr + kOff) = value;
}

// orig zettai 0x00165c38, mugen-1 0x00170238, mugen-2 0x001676d8, eigou-1 0x00173f08, eigou-2 0x00170d58; cluster C01741
// Stores value at the word index idx of the table at +0x71c (+0xbc0 mugen-1 and eigou-2, +0xdac eigou-1).
void Game_SetWordIndexed71C(gptr<void> self, int32_t idx, uint32_t value)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kOff = 0xBC0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOff = 0xDAC;
#else
    constexpr uint32_t kOff = 0x71C;
#endif
    field<uint32_t>(self, (static_cast<uint32_t>(idx) << 2) + kOff) = value;
}

// orig zettai 0x001aac30, mugen-1 0x001b8da0, mugen-2 0x001ac6d0, eigou-1 0x001be808, eigou-2 0x001b9938; cluster C02702
// CSLGCameraViewManager vtable slot 2 (name hint of db/clusters.tsv): does nothing (jr ra).
void CSLGCameraViewManager_vfn_2()
{
}

// orig mugen-1 0x00160378, eigou-1 0x00162470, eigou-2 0x00160df0; cluster C01571
// A bit map of 32-bit words at self + 8: sets (set != 0, all 64 bits) or clears bit idx. 0 when idx (unsigned, all 64 bits)
// is not below 0x200 (0x3e8 on eigou-1), else 1.
uint32_t Game_SetBitInMap8(gptr<void> self, uint64_t idx, int64_t set)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint64_t kLimit = 0x3E8;
#else
    constexpr uint64_t kLimit = 0x200;
#endif
    if (!(idx < kLimit))
        return 0u;
    const int32_t lo = static_cast<int32_t>(static_cast<uint32_t>(idx));
    const uint32_t word = self.addr + 8u + (static_cast<uint32_t>((lo < 0 ? lo + 0x1F : lo) >> 5) << 2);
    const uint32_t bit = 1u << (static_cast<uint32_t>(idx) & 31u);
    if (set != 0)
        field<uint32_t>(gptr<void>(word), 0) = field<uint32_t>(gptr<void>(word), 0) | bit;
    else
        field<uint32_t>(gptr<void>(word), 0) = field<uint32_t>(gptr<void>(word), 0) & ~bit;
    return 1u;
}

// orig zettai 0x001d3d58, mugen-1 0x001ebf88, mugen-2 0x001d57f8, eigou-1 0x001f5f78, eigou-2 0x001ecb68; cluster C03355
// 1 when idx is not negative (signed, all 64 bits) and below the count word kData_Word_2cd9c4 (compared unsigned with the
// word sign-extended to 64 bits), else 0.
uint32_t Game_IsIndexBelowCount2CD9C4(int64_t idx)
{
    if (idx < 0)
        return 0u;
    const uint64_t limit = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(at<uint32_t>(kData_Word_2cd9c4))));
    return static_cast<uint64_t>(idx) < limit ? 1u : 0u;
}

// orig zettai 0x001d3e90, mugen-1 0x001ec0c0, mugen-2 0x001d5930, eigou-1 0x001f60b0, eigou-2 0x001ecca0; cluster C03357
// Initialises a block: words +0x50 = 0, +0x54 = -1, +0x58 .. +0x68 = 0; the identity matrix at +0 (rows at +0, +0x10, +0x20,
// +0x30) and the vector (0, 0, 0, 1) of vf0 at +0x40. Leaves vf4 .. vf7 as the original does.
void Game_InitIdentityBlock(gptr<void> self)
{
    field<uint32_t>(self, 0x50) = 0u;
    field<uint32_t>(self, 0x54) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x58) = 0u;
    field<uint32_t>(self, 0x5C) = 0u;
    field<uint32_t>(self, 0x60) = 0u;
    field<uint32_t>(self, 0x64) = 0u;
    field<uint32_t>(self, 0x68) = 0u;
    const Vec vf0 = vu0::reg(0);
    Vec vf4 = vu0::sub<XYZW>(vu0::reg(4), vf0, vf0);
    vf4 = vu0::add<vu0::W>(vf4, vf4, vf0);
    const Vec vf5 = vu0::mr32<XYZW>(vu0::reg(5), vf4);
    const Vec vf6 = vu0::mr32<XYZW>(vu0::reg(6), vf5);
    const Vec vf7 = vu0::mr32<XYZW>(vu0::reg(7), vf6);
    vu0::sqc2(self.addr + 0x30u, vf4);
    vu0::sqc2(self.addr + 0x20u, vf5);
    vu0::sqc2(self.addr + 0x10u, vf6);
    vu0::sqc2(self.addr, vf7);
    vu0::sqc2(self.addr + 0x40u, vf0);
    vu0::set(4, vf4);
    vu0::set(5, vf5);
    vu0::set(6, vf6);
    vu0::set(7, vf7);
}

// orig zettai 0x001593c0, mugen-1 0x0015f7d0, mugen-2 0x0015ae58, eigou-1 0x00161850, eigou-2 0x00160200; cluster C01544
// Clears a group of words of the object (offsets relative to the object plus 0x10000; the listing's constants are the
// negative offsets noted): zettai four words, the other discs nine or four words plus words at +0 / +4 / +8; mugen-2 also
// stores 1 at +4.
void Game_ClearFields1544(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI)
    field<uint32_t>(self, 0x10000u - 0x74A4u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x74B0u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x74ACu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x74A8u) = 0u;
#elif GA2_DISC_IS(MUGEN_1)
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6258u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6254u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6250u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x624Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6248u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6270u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6268u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6260u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x625Cu) = 0u;
    field<uint32_t>(self, 0) = 0u;
#elif GA2_DISC_IS(EIGOU_1)
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0x10000u - 0x5144u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x5140u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x513Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x5138u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x5134u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x515Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x5154u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x514Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x5148u) = 0u;
    field<uint32_t>(self, 0) = 0u;
#elif GA2_DISC_IS(MUGEN_2)
    field<uint32_t>(self, 0x10000u - 0x74A8u) = 0u;
    field<uint32_t>(self, 4) = 1u;
    field<uint32_t>(self, 0x10000u - 0x74A4u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x74A0u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x749Cu) = 0u;
    field<uint32_t>(self, 0) = 0u;
#else // EIGOU_2
    field<uint32_t>(self, 8) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6254u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6250u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x624Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6248u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6244u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x626Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6264u) = 0u;
    field<uint32_t>(self, 0x10000u - 0x625Cu) = 0u;
    field<uint32_t>(self, 0x10000u - 0x6258u) = 0u;
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 4) = 0u;
#endif
}

// orig zettai 0x001f8358, mugen-1 0x00211908, mugen-2 0x001f9e00, eigou-1 0x0021dfa0, eigou-2 0x00212668; cluster C03949
// Initialises an object: +0 = the address kData_Vtbl_2d6308, +4 = +0x10 .. +0x20 = 0, +0x24 = the word kData_Word_7eb988,
// the sixteen words +0x28 .. +0x64 = 0, +0x68 = +0x78 = +0x7c = 0, +0x74 = -1 and +0x80 = 0 (+0x84 = 0 too except on zettai
// and mugen-2).
void Game_InitObject2D6308(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0) = kData_Vtbl_2d6308;
    field<uint32_t>(self, 0x14) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<uint32_t>(self, 0x1C) = 0u;
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x24) = at<uint32_t>(kData_Word_7eb988);
    for (uint32_t i = 0; i < 16u; ++i)
        field<uint32_t>(self, 0x28u + i * 4u) = 0u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    field<uint32_t>(self, 0x80) = 0u;
    field<uint32_t>(self, 0x74) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x68) = 0u;
    field<uint32_t>(self, 0x78) = 0u;
    field<uint32_t>(self, 0x7C) = 0u;
#else
    field<uint32_t>(self, 0x84) = 0u;
    field<uint32_t>(self, 0x74) = 0xFFFFFFFFu;
    field<uint32_t>(self, 0x68) = 0u;
    field<uint32_t>(self, 0x78) = 0u;
    field<uint32_t>(self, 0x7C) = 0u;
    field<uint32_t>(self, 0x80) = 0u;
#endif
}
GA2_END_DISC_NS
