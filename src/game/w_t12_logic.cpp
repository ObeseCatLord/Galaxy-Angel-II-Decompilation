// Small decision functions and initialisers of the game proper (wave t12): the state remap of C01370, the flag-to-mask
// builder and the counter step of the posteffect/mapattr area, the matrix buffer reset, the id range maps of mugen-1 and
// eigou, the random pair and the axis scale set-up. Names are descriptive (the objects' classes are not decompiled).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t12.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    float floatFromBits(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }
}

// orig zettai 0x00153a70, mugen-1 0x001579f0, mugen-2 0x00154368, eigou-1 0x001599a0, eigou-2 0x00158860; cluster C01370
// Remaps the word at +0xa98 (+0xbd4 mugen-1, +0xbd8 eigou-2, +0xe40 eigou-1) of the 0x30 byte entry idx: 0 and 1 give 0, 2 gives 3,
// 3 gives 2, 4 gives 1, anything else (unsigned) 0. The jump table (read from every disc's data) has the five targets
// ret 0, ret 0, ret 3, ret 2, ret 1.
uint32_t Game_RemapEntryState(gptr<void> self, int32_t idx)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kState = 0xe40u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kState = 0xbd4u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kState = 0xbd8u;
#else
    constexpr uint32_t kState = 0xa98u;
#endif
    const uint32_t v = field<uint32_t>(self, static_cast<uint32_t>(idx) * 0x30u + kState);
    if (!(v < 5u))
        return 0u;
    switch (v)
    {
    case 2:
        return 3u;
    case 3:
        return 2u;
    case 4:
        return 1u;
    default:
        return 0u;
    }
}

// orig zettai 0x00165768, mugen-1 0x0016fa30, mugen-2 0x00167208, eigou-1 0x00173700, eigou-2 0x00170550; cluster C01717
// Builds the mask word from the flag word: starts at -1, then clears bits for each flag set (1: 0xfffffe01, 2: and 0xfffffe03,
// 0x40: and 0xffffff43, 4: and 0xffffff0f, 8: and 0xffffff2f, 0x100: and 0xffffff01). Flags at +0x700 and mask at +0x704
// (+0xba4/+0xba8 on mugen-1 and eigou-2, +0xd90/+0xd94 on eigou-1).
void Game_BuildMaskFromFlags(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFlags = 0xd90u, kMask = 0xd94u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFlags = 0xba4u, kMask = 0xba8u;
#else
    constexpr uint32_t kFlags = 0x700u, kMask = 0x704u;
#endif
    const uint32_t flags = field<uint32_t>(self, kFlags);
    field<uint32_t>(self, kMask) = 0xffffffffu;
    if ((flags & 1u) != 0u)
        field<uint32_t>(self, kMask) = 0xfffffe01u;
    if ((flags & 2u) != 0u)
        field<uint32_t>(self, kMask) = field<uint32_t>(self, kMask) & 0xfffffe03u;
    if ((flags & 0x40u) != 0u)
        field<uint32_t>(self, kMask) = field<uint32_t>(self, kMask) & 0xffffff43u;
    if ((flags & 4u) != 0u)
        field<uint32_t>(self, kMask) = field<uint32_t>(self, kMask) & 0xffffff0fu;
    if ((flags & 8u) != 0u)
        field<uint32_t>(self, kMask) = field<uint32_t>(self, kMask) & 0xffffff2fu;
    if ((flags & 0x100u) != 0u)
        field<uint32_t>(self, kMask) = field<uint32_t>(self, kMask) & 0xffffff01u;
}

// orig zettai 0x00165888, mugen-1 0x0016fb50, mugen-2 0x00167328, eigou-1 0x00173820, eigou-2 0x00170670; cluster C01719
// Counter step: a zero argument (the whole 64-bit register) decrements the counter at +0x718; when the counter is then zero
// the word at +0x5f8 is set to (argument == 0); a non-zero argument increments the counter. Counter and word offsets:
// 0x718/0x5f8 (zettai, mugen-2), 0xbbc/0xa84 (mugen-1, eigou-2), 0xda8/0xb90 (eigou-1).
void Game_StepCounterAndSetFlag(gptr<void> self, int64_t arg)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCounter = 0xda8u, kFlag = 0xb90u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCounter = 0xbbcu, kFlag = 0xa84u;
#else
    constexpr uint32_t kCounter = 0x718u, kFlag = 0x5f8u;
#endif
    const uint32_t isZero = arg == 0 ? 1u : 0u;
    if (arg == 0)
        field<uint32_t>(self, kCounter) = field<uint32_t>(self, kCounter) - 1u;
    const uint32_t count = field<uint32_t>(self, kCounter);
    if (count == 0u)
        field<uint32_t>(self, kFlag) = isZero;
    if (arg != 0)
        field<uint32_t>(self, kCounter) = count + 1u;
}

// orig zettai 0x0016f040, mugen-1 0x00179958, mugen-2 0x00170ae0, eigou-1 0x0017d620, eigou-2 0x0017a478; cluster C01908
// When the ready word (+0x1fc; +0x20c on mugen-1 and the eigous) is zero: copies the 64 byte matrix the pointer at +0x19c
// (+0x1a0) names into each of the n slots (n = the word at +0x17c) of the buffer the pointer at +0x1f0 (+0x200) names (lq/sq
// copies: the matrix address is aligned down) and clears the float of each slot in the array at +0x1f4 (+0x204); then clears
// the word at +0x234 (+0x244), sets the ready word to 1 and clears the word at +0x208 (+0x218).
void Game_ResetMatrixBuffers(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kReady = 0x1fcu, kDst = 0x1f0u, kSrc = 0x19cu, kFloats = 0x1f4u, kClear1 = 0x234u, kClear2 = 0x208u;
#else
    constexpr uint32_t kReady = 0x20cu, kDst = 0x200u, kSrc = 0x1a0u, kFloats = 0x204u, kClear1 = 0x244u, kClear2 = 0x218u;
#endif
    constexpr uint32_t kCount = 0x17cu;
    if (field<uint32_t>(self, kReady) != 0u)
        return;
    if (field<int32_t>(self, kCount) > 0)
    {
        int32_t i = 0;
        do
        {
            const uint32_t dst = field<uint32_t>(self, kDst) + (static_cast<uint32_t>(i) << 6);
            const uint32_t src = field<uint32_t>(self, kSrc);
            uint64_t q[8];
            for (uint32_t k = 0; k < 4; ++k)
            {
                const uint32_t a = (src + 0x10u * k) & ~0xfu; // lq ignores the low four address bits
                q[2 * k] = field<uint64_t>(gptr<void>(a), 0);
                q[2 * k + 1] = field<uint64_t>(gptr<void>(a), 8);
            }
            for (uint32_t k = 0; k < 4; ++k)
            {
                const uint32_t a = (dst + 0x10u * k) & ~0xfu; // sq likewise
                field<uint64_t>(gptr<void>(a), 0) = q[2 * k];
                field<uint64_t>(gptr<void>(a), 8) = q[2 * k + 1];
            }
            const uint32_t floats = field<uint32_t>(self, kFloats);
            const int32_t n = field<int32_t>(self, kCount);
            field<uint32_t>(gptr<void>(floats), static_cast<uint32_t>(i) << 2) = 0u;
            i = i + 1;
            if (!(i < n))
                break;
        } while (true);
    }
    field<uint32_t>(self, kClear1) = 0u;
    field<uint32_t>(self, kReady) = 1u;
    field<uint32_t>(self, kClear2) = 0u;
}

// orig mugen-1 0x0017bc40, eigou-1 0x0017faa0, eigou-2 0x0017c760; cluster C01930
// Maps an id to the first id of its range: mugen-1 and eigou-2: 0 -> 0, 1..7 -> 1, 10..0x31 -> 10, 0x32 -> 0x32,
// 0x33..0x38 -> 0x33, 0x3c..0x45 -> 0x3c, 0x46..0x4f -> 0x46, else -1. eigou-1: 0 -> 0, 1..13 -> 1, 0x14..0x3b -> 0x14,
// 0x3c -> 0x3c, 0x3d..0x42 -> 0x3d, 0x46..0x59 -> 0x46, 0x5a..0x63 -> 0x5a, else -1.
int32_t Game_MapIdToRangeStart(int32_t id)
{
    const uint32_t a = static_cast<uint32_t>(id);
    if (id == 0)
        return 0;
#if GA2_DISC_IS(EIGOU_1)
    if (a - 1u < 0xdu)
        return 1;
    if (a - 0x14u < 0x28u)
        return 0x14;
    if (id == 0x3c)
        return 0x3c;
    if (a - 0x3du < 6u)
        return 0x3d;
    if (a - 0x46u < 0x14u)
        return 0x46;
    return (a - 0x5au < 0xau) ? 0x5a : -1;
#else
    if (a - 1u < 7u)
        return 1;
    if (a - 0xau < 0x28u)
        return 0xa;
    if (id == 0x32)
        return 0x32;
    if (a - 0x33u < 6u)
        return 0x33;
    if (a - 0x3cu < 0xau)
        return 0x3c;
    return (a - 0x46u < 0xau) ? 0x46 : -1;
#endif
}

// orig eigou-1 0x00192598; cluster C02183
// Classifies an id: 0x5a gives 2; 0, 1, 0x3c, 0x3d and 0x46 give 0; everything else gives 1.
uint32_t Game_ClassifyId(int32_t id)
{
    if (id == 0x5a)
        return 2u;
    if (id == 1 || id == 0x46 || id == 0 || id == 0x3c || id == 0x3d)
        return 0u;
    return 1u;
}

// orig zettai 0x00181750, mugen-1 0x0018ccc8, mugen-2 0x001831f0, eigou-1 0x001922b8, eigou-2 0x0018d7e8; cluster C02173
// Draws a random number (Axl_NextRandomFromGlobalState): the float at +0x36c (+0x3c8 mugen-1 and eigou-2, +0x3f8 eigou-1)
// gets +1e-6 (0x358637bd) and the float after it is set to (random & 15) * 0.1 (0x3dcccccc) + 1.5.
void Game_RandomizeFloatPair(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFirst = 0x3f8u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kFirst = 0x3c8u;
#else
    constexpr uint32_t kFirst = 0x36cu;
#endif
    const uint32_t r = Axl_NextRandomFromGlobalState();
    float f0 = static_cast<float>(static_cast<int32_t>(r & 0xfu));
    float f1 = field<float>(self, kFirst);
    f0 = f0 * floatFromBits(0x3dccccccu);
    f1 = f1 + floatFromBits(0x358637bdu);
    f0 = f0 + floatFromBits(0x3fc00000u);
    field<float>(self, kFirst) = f1;
    field<float>(self, kFirst + 4u) = f0;
}

// orig mugen-1 0x0014cee0, eigou-1 0x0014e380, eigou-2 0x0014daf8; cluster C01271
// For each of six axes: scale = 80 / (high - low) (words of kData_RangeHigh_2fa9b0 and kData_RangeLow_2fa998, as floats). The entry at
// +0xc + 8 * axis has its two words copied 0x60 bytes up, and its words at +0x34 and +0x30 become (a1[axis] - low) * scale and
// (a2[axis] - low) * scale. Finally the word at +0x9c is cleared.
void Game_SetupAxisScales(gptr<void> self, gptr<int32_t> a1, gptr<int32_t> a2)
{
    const float eighty = floatFromBits(0x42a00000u);
    uint32_t entry = self.addr + 0xcu;
    for (uint32_t i = 0; i < 6u; ++i)
    {
        const uint32_t off = i << 2;
        const int32_t low = at<int32_t>(kData_RangeLow_2fa998 + off);
        const int32_t high = at<int32_t>(kData_RangeHigh_2fa9b0 + off);
        const int32_t v2 = a2[i];
        const int32_t v1 = a1[i];
        const float f1 = static_cast<float>(high - low);
        const float f4 = static_cast<float>(v2 - low);
        const float f0 = static_cast<float>(v1 - low);
        const uint32_t w0 = field<uint32_t>(gptr<void>(entry), 0);
        const uint32_t w1 = field<uint32_t>(gptr<void>(entry), 4);
        const float scale = ::ga2::fdivS(eighty, f1);
        field<uint32_t>(gptr<void>(entry), 0x60) = w0;
        field<uint32_t>(gptr<void>(entry), 0x64) = w1;
        field<float>(gptr<void>(entry), 0x34) = f0 * scale;
        field<float>(gptr<void>(entry), 0x30) = f4 * scale;
        entry += 8u;
    }
    field<uint32_t>(self, 0x9c) = 0u;
}
GA2_END_DISC_NS
