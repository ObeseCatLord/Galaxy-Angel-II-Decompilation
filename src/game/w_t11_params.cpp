// Game-layer function of wave t11 that copies a parameter array into an object: cluster C03790. The mask and the limit
// differ on eigou-1 (listing of each disc).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001ed6e8, mugen-1 0x002067b8, mugen-2 0x001ef1a0, eigou-1 0x002128a0, eigou-2 0x00207420; cluster C03790
// Stores the parameters arr[0 .. count) (kind 0x56 reads from arr[1] on) into self: +0xb0 the low 16 bits of the
// first value (the value itself when negative), +0xb8 its bits 16..23 (0 when negative), +0xb4 the second value (-1 when
// absent), +0xc4 the fourth value clamped to 0 .. 100 (0 .. 200 on eigou-1; 100 / 200 when absent), +0xbc a mode (arr[0] for
// kind 0x56, 2 for kind 0x14, else 0) that replaces the old one unless the old one has the low two bits (three on eigou-1)
// equal to 3 and the new one has them 0, +0xc0 the third value (-1 when absent). Returns 4 when count is not positive, else 0.
// The arguments a1 and a2 are not used.
int32_t Game_StoreEventParams(gptr<void> self, uint32_t unk_a1, uint32_t unk_a2, int32_t kind, int32_t count, gptr<uint32_t> arr)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kMask = 7u;
    constexpr int32_t kLimit = 200;
#else
    constexpr uint32_t kMask = 3u;
    constexpr int32_t kLimit = 100;
#endif
    (void)unk_a1;
    (void)unk_a2;
    if (count <= 0)
        return 4;
    int32_t clamped = kLimit;
    int32_t second = -1;
    const uint32_t base = (kind == 0x56) ? 1u : 0u;
    const int32_t first = field<int32_t>(arr, base * 4u);
    if (static_cast<int32_t>(base + 1u) < count)
        second = field<int32_t>(arr, base * 4u + 4u);
    if (static_cast<int32_t>(base + 3u) < count)
    {
        const int32_t v = field<int32_t>(arr, base * 4u + 0xCu);
        if (v < 0)
            clamped = 0;
        else if (v < kLimit + 1)
            clamped = v;
        else
            clamped = kLimit;
    }
    field<uint32_t>(self, 0xB0) = first < 0 ? static_cast<uint32_t>(first) : (static_cast<uint32_t>(first) & 0xFFFFu);
    const uint32_t bits16 = first < 0 ? 0u : ((static_cast<uint32_t>(first) >> 16) & 0xFFu);
    field<uint32_t>(self, 0xB8) = bits16;
    field<int32_t>(self, 0xB4) = second;
    field<int32_t>(self, 0xC4) = clamped;
    uint32_t mode;
    if (kind == 0x56)
    {
        mode = field<uint32_t>(arr, 0);
        // UNVERIFIED: (mode & kMask) is always below 0x11, so the clearing below never runs
        if (!((mode & kMask) < 0x11u))
            mode &= ~kMask;
    }
    else
    {
        mode = kind == 0x14 ? 2u : 0u;
    }
    const uint32_t old = field<uint32_t>(self, 0xBC);
    if ((old & kMask) == 3u)
    {
        if ((mode & kMask) != 0u)
            field<uint32_t>(self, 0xBC) = mode;
    }
    else
    {
        field<uint32_t>(self, 0xBC) = mode;
    }
    if (static_cast<int32_t>(base + 2u) < count)
        field<uint32_t>(self, 0xC0) = field<uint32_t>(arr, base * 4u + 8u);
    else
        field<uint32_t>(self, 0xC0) = 0xFFFFFFFFu;
    return 0;
}
GA2_END_DISC_NS
