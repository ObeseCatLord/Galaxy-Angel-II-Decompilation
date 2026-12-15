#include "ga2gen.h"

#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t word(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    enum class Cleanup { None, ClearByteAndHalf, ClearBytes, RestoreWord };

    void deleteObject(uint32_t entry, gptr<void> object, uint32_t flags, Cleanup cleanup, uint32_t restore = 0u,
                      uint32_t restoreOffset = 0xc8u)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc != entry)
            ctx = nullptr;
        const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
        const auto put = [&](unsigned reg, uint64_t value) {
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        };
        const bool release = (flags & 1u) != 0u;
        if (ctx)
        {
            if (cleanup == Cleanup::RestoreWord)
                put(2u, word(restore));
            else if (cleanup != Cleanup::None)
                put(2u, get(4u));
            const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
            put(29u, word(frame));
            put(5u, release);
            ::ga2::store<uint64_t>(frame, get(31u));
        }
        switch (cleanup)
        {
        case Cleanup::None:
            break;
        case Cleanup::ClearByteAndHalf:
            ::ga2::store<uint8_t>(object.addr, 0u);
            ::ga2::store<uint16_t>(object.addr + 0x20u, 0u);
            break;
        case Cleanup::ClearBytes:
            ::ga2::store<uint8_t>(object.addr, 0u);
            ::ga2::store<uint8_t>(object.addr + 0x41u, 0u);
            break;
        case Cleanup::RestoreWord:
            ::ga2::store<uint32_t>(object.addr + restoreOffset, restore);
            break;
        }
        if (ctx)
        {
            const uint32_t frame = static_cast<uint32_t>(get(29u));
            put(31u, ::ga2::load<uint64_t>(frame));
            put(29u, word(frame + 0x10u));
            const uint32_t site = cleanup == Cleanup::None ? (release ? 0x14u : 0x24u)
                                                            : (release ? 0x20u : 0x2cu);
            ctx->branch_pc = entry + site;
            ctx->pc = release ? kAddr_C00060 : static_cast<uint32_t>(get(31u));
            ctx->in_delay_slot = false;
        }
        if (release)
            C00060(object);
    }
}

// orig zettai 0x291950, mugen-1 0x2ade00, mugen-2 0x293460, eigou-1 0x2bbe48, eigou-2 0x2aee80; cluster C06529
// Clears the first byte and a halfword, then conditionally releases the object.
void C06529(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06529, self, flags, Cleanup::ClearByteAndHalf);
}

// orig zettai 0x2839b0, mugen-1 0x29f510, mugen-2 0x285470, eigou-1 0x2ac290, eigou-2 0x2a0590; cluster C06179
// Clears two bytes and conditionally releases the object.
void C06179(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06179, self, flags, Cleanup::ClearBytes);
}

// orig zettai 0x1718d8, mugen-1 0x17c390, mugen-2 0x173378, eigou-1 0x1801a0, eigou-2 0x17ceb0; cluster C01950
// Tail-dispatches to the default release wrapper when bit zero is set.
void C01950(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C01950, self, flags, Cleanup::None);
}

// orig zettai 0x132758, mugen-1 0x1330f0, mugen-2 0x132e18, eigou-1 0x133250, eigou-2 0x1330f0; cluster C00910
// Tail-dispatches to the default release wrapper when bit zero is set.
void C00910(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C00910, self, flags, Cleanup::None);
}

// orig zettai 0x118d58, mugen-1 0x118eb0, mugen-2 0x118dd8, eigou-1 0x118eb0, eigou-2 0x118eb0; cluster C00446
// Restores the object word at +0xc8 and conditionally releases the object.
void C00446(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3f98u, 0x2f0598u, 0x2d5a98u, 0x2fe698u, 0x2f1658u};
    deleteObject(kAddr_C00446, self, flags, Cleanup::RestoreWord, original[GA2_DISC]);
}

// orig zettai 0x118878, mugen-1 0x1189d0, mugen-2 0x1188f8, eigou-1 0x1189d0, eigou-2 0x1189d0; cluster C00438
// Restores the word at +0x1c, then releases the object if bit zero is set.
void C00438(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3ea0u, 0x2f04a0u, 0x2d59a0u, 0x2fe5a0u, 0x2f1560u};
    deleteObject(kAddr_C00438, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x1cu);
}

// orig zettai 0x118a78, mugen-1 0x118bd0, mugen-2 0x118af8, eigou-1 0x118bd0, eigou-2 0x118bd0; cluster C00442
// Restores the word at +0x80, then releases the object if bit zero is set.
void C00442(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3f80u, 0x2f0580u, 0x2d5a80u, 0x2fe680u, 0x2f1640u};
    deleteObject(kAddr_C00442, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x80u);
}

// orig zettai 0x11a830, mugen-1 0x11aa80, mugen-2 0x11a8b0, eigou-1 0x11aa80, eigou-2 0x2a8918; cluster C00488
// Restores the word at +0x0, then releases the object if bit zero is set.
void C00488(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3fd8u, 0x2f05d8u, 0x2d5ad8u, 0x2fe6d8u, 0x2f2758u};
    deleteObject(kAddr_C00488, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x13a480, mugen-1 0x13b060, mugen-2 0x13acc8, eigou-1 0x13b1c0, eigou-2 0x13bd78; cluster C00995
// Restores the word at +0x4, then releases the object if bit zero is set.
void C00995(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u};
    deleteObject(kAddr_C00995, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x4u);
}

// orig zettai 0x154280, mugen-1 0x158198, mugen-2 0x154b78, eigou-1 0x15a160, eigou-2 0x159008; cluster C01393
// Restores the word at +0x4, then releases the object if bit zero is set.
void C01393(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u};
    deleteObject(kAddr_C01393, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x4u);
}

// orig zettai 0x1546d8, mugen-1 0x1585f0, mugen-2 0x154fd0, eigou-1 0x15a5b8, eigou-2 0x159460; cluster C01399
// Restores the word at +0x4, then releases the object if bit zero is set.
void C01399(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3c68u, 0x2f0268u, 0x2d5768u, 0x2fe368u, 0x2f1328u};
    deleteObject(kAddr_C01399, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x4u);
}

// orig zettai 0x1a2100, mugen-1 0x1afb88, mugen-2 0x1a3ba0, eigou-1 0x1b5650, eigou-2 0x1b0720; cluster C02566
// Restores the word at +0x0, then releases the object if bit zero is set.
void C02566(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u};
    deleteObject(kAddr_C02566, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x1a4b08, mugen-1 0x1b24e0, mugen-2 0x1a65a8, eigou-1 0x1b7f98, eigou-2 0x1b3078; cluster C02626
// Restores the word at +0x0, then releases the object if bit zero is set.
void C02626(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u};
    deleteObject(kAddr_C02626, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x1a71b0, mugen-1 0x1b4ae8, mugen-2 0x1a8c50, eigou-1 0x1ba5a0, eigou-2 0x1b5680; cluster C02660
// Restores the word at +0x0, then releases the object if bit zero is set.
void C02660(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u};
    deleteObject(kAddr_C02660, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x1aabf8, mugen-1 0x1b8d68, mugen-2 0x1ac698, eigou-1 0x1be7d0, eigou-2 0x1b9900; cluster C02701
// Restores the word at +0x0, then releases the object if bit zero is set.
void C02701(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u};
    deleteObject(kAddr_C02701, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x1acf88, mugen-1 0x1bc6c0, mugen-2 0x1aea28, eigou-1 0x1c2128, eigou-2 0x1bd258; cluster C02757
// Restores the word at +0x0, then releases the object if bit zero is set.
void C02757(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u};
    deleteObject(kAddr_C02757, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x262e90, mugen-1 0x27ea98, mugen-2 0x264940, eigou-1 0x28b818, eigou-2 0x27fb08; cluster C05570
// Restores the word at +0x4, then releases the object if bit zero is set.
void C05570(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d6750u, 0x2f2f68u, 0x2d8298u, 0x3011a8u, 0x2f4028u};
    deleteObject(kAddr_C05570, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x4u);
}

// orig zettai 0x27e258, mugen-1 0x299db8, mugen-2 0x27fd18, eigou-1 0x2a6b38, eigou-2 0x29ae38; cluster C06087
// Restores the word at +0x8, then releases the object if bit zero is set.
void C06087(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3d38u, 0x2f0338u, 0x2d5838u, 0x2fe438u, 0x2f13f8u};
    deleteObject(kAddr_C06087, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x8u);
}

// orig zettai 0x281080, mugen-1 0x29cbe0, mugen-2 0x282b40, eigou-1 0x2a9960, eigou-2 0x29dc60; cluster C06140
// Restores the word at +0x1c, then releases the object if bit zero is set.
void C06140(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3ea0u, 0x2f04a0u, 0x2d59a0u, 0x2fe5a0u, 0x2f1560u};
    deleteObject(kAddr_C06140, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x1cu);
}

// orig zettai 0x281810, mugen-1 0x29d370, mugen-2 0x2832d0, eigou-1 0x2aa0f0, eigou-2 0x29e3f0; cluster C06149
// Restores the word at +0x1c, then releases the object if bit zero is set.
void C06149(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d3ea0u, 0x2f04a0u, 0x2d59a0u, 0x2fe5a0u, 0x2f1560u};
    deleteObject(kAddr_C06149, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x1cu);
}

// orig zettai 0x284710, mugen-1 0x2a04a8, mugen-2 0x2861d0, eigou-1 0x2ad228, eigou-2 0x2a1528; cluster C06202
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06202(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d4080u, 0x2f0680u, 0x2d5b80u, 0x2fe780u, 0x2f1740u};
    deleteObject(kAddr_C06202, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x285d40, mugen-1 0x2a1ba0, mugen-2 0x287800, eigou-1 0x2ae920, eigou-2 0x2a2c20; cluster C06248
// Restores the word at +0x18, then releases the object if bit zero is set.
void C06248(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d4570u, 0x2f0bc0u, 0x2d6070u, 0x2fecc0u, 0x2f1c80u};
    deleteObject(kAddr_C06248, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x18u);
}

// orig zettai 0x286340, mugen-1 0x2a21a0, mugen-2 0x287e00, eigou-1 0x2af0f0, eigou-2 0x2a3220; cluster C06270
// Restores the word at +0x10, then releases the object if bit zero is set.
void C06270(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d4780u, 0x2f0dd0u, 0x2d6280u, 0x2fef60u, 0x2f1e90u};
    deleteObject(kAddr_C06270, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x10u);
}

// orig zettai 0x289fa8, mugen-1 0x2a6250, mugen-2 0x28bab8, eigou-1 0x2b3ff0, eigou-2 0x2a72d0; cluster C06355
// Restores the word at +0x78, then releases the object if bit zero is set.
void C06355(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d4dc8u, 0x2f14c0u, 0x2d6910u, 0x2ff650u, 0x2f2580u};
    deleteObject(kAddr_C06355, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x78u);
}

// orig zettai 0x28b608, mugen-1 0x2a7898, mugen-2 0x28d118, eigou-1 0x2b5748, eigou-2 0x11aa80; cluster C06403
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06403(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d4fa0u, 0x2f1698u, 0x2d6ae8u, 0x2ff828u, 0x2f1698u};
    deleteObject(kAddr_C06403, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x290130, mugen-1 0x2ac668, mugen-2 0x291c40, eigou-1 0x2ba6b0, eigou-2 0x2ad6e8; cluster C06493
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06493(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5900u, 0x2f20d8u, 0x2d7448u, 0x300318u, 0x2f3198u};
    deleteObject(kAddr_C06493, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x294238, mugen-1 0x2b06e8, mugen-2 0x295d48, eigou-1 0x2be730, eigou-2 0x2b1768; cluster C06573
// Restores the word at +0x18, then releases the object if bit zero is set.
void C06573(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d5e78u, 0x2f2690u, 0x2d79c0u, 0x3008d0u, 0x2f3750u};
    deleteObject(kAddr_C06573, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x18u);
}

// orig zettai 0x298440, mugen-1 0x2b48f8, mugen-2 0x299f50, eigou-1 0x2c2968, eigou-2 0x2b5978; cluster C06658
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06658(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u};
    deleteObject(kAddr_C06658, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x2984d8, mugen-1 0x2b4990, mugen-2 0x299fe8, eigou-1 0x2c2a00, eigou-2 0x2b5a10; cluster C06661
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06661(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u};
    deleteObject(kAddr_C06661, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x298890, mugen-1 0x2b4d48, mugen-2 0x29a3a0, eigou-1 0x2c2db8, eigou-2 0x2b5dc8; cluster C06670
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06670(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u};
    deleteObject(kAddr_C06670, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x298928, mugen-1 0x2b4de0, mugen-2 0x29a438, eigou-1 0x2c2e50, eigou-2 0x2b5e60; cluster C06673
// Restores the word at +0x0, then releases the object if bit zero is set.
void C06673(gptr<void> self, uint32_t flags)
{
    constexpr uint32_t original[]{0x2d6788u, 0x2f2fa0u, 0x2d82d0u, 0x3011e0u, 0x2f4060u};
    deleteObject(kAddr_C06673, self, flags, Cleanup::RestoreWord, original[GA2_DISC], 0x0u);
}

// orig zettai 0x128c88, mugen-1 0x129500, mugen-2 0x129348, eigou-1 0x129660, eigou-2 0x129500; cluster C00714
// Releases the object if bit zero is set.
void C00714(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C00714, self, flags, Cleanup::None);
}

// orig zettai 0x1327a0, mugen-1 0x133138, mugen-2 0x132e60, eigou-1 0x133298, eigou-2 0x133138; cluster C00912
// Releases the object if bit zero is set.
void C00912(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C00912, self, flags, Cleanup::None);
}

// orig zettai 0x167d08, mugen-1 0x1726f0, mugen-2 0x1697a8, eigou-1 0x1763c0, eigou-2 0x173210; cluster C01795
// Releases the object if bit zero is set.
void C01795(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C01795, self, flags, Cleanup::None);
}

// orig zettai 0x2047f8, mugen-1 0x21df28, mugen-2 0x2062a0, eigou-1 0x22abe0, eigou-2 0x21ef98; cluster C04178
// Releases the object if bit zero is set.
void C04178(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C04178, self, flags, Cleanup::None);
}

// orig zettai 0x27e4b0, mugen-1 0x29a010, mugen-2 0x27ff70, eigou-1 0x2a6d90, eigou-2 0x29b090; cluster C06097
// Releases the object if bit zero is set.
void C06097(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06097, self, flags, Cleanup::None);
}

// orig zettai 0x27e4e0, mugen-1 0x29a040, mugen-2 0x27ffa0, eigou-1 0x2a6dc0, eigou-2 0x29b0c0; cluster C06098
// Releases the object if bit zero is set.
void C06098(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06098, self, flags, Cleanup::None);
}

// orig zettai 0x285970, mugen-1 0x2a1780, mugen-2 0x287430, eigou-1 0x2ae500, eigou-2 0x2a2800; cluster C06235
// Releases the object if bit zero is set.
void C06235(gptr<void> self, uint32_t flags)
{
    deleteObject(kAddr_C06235, self, flags, Cleanup::None);
}

// orig zettai 0x103ad8, mugen-1 0x103b38, mugen-2 0x103b60, eigou-1 0x103b38, eigou-2 0x103b38; cluster C00063
// Selects the front or back default-heap allocation wrapper.
gptr<void> C00063(uint64_t size, uint64_t direction)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t heap = heaps[GA2_DISC], entry = kAddr_C00063;
    const bool back = direction == 1u;
    const auto allocate = [&] {
        if (back)
            return C00023(gptr<void>(heap), size, 16u, {}, {}, 0u);
        return C00022(gptr<void>(heap), size, 16u, {}, {}, 0u);
    };
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != entry)
        return allocate();

    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
    const uint32_t site = back ? 0x2cu : 0x58u;
    put(29u, word(frame));
    put(2u, 1u);
    ::ga2::store<uint64_t>(frame, get(31u));
    put(3u, get(4u));
    put(4u, heap);
    put(5u, get(3u));
    put(6u, 16u);
    put(7u, 0u);
    put(8u, 0u);
    put(31u, entry + site + 8u);
    put(9u, 0u);
    ctx->pc = back ? kAddr_C00023 : kAddr_C00022;
    ctx->branch_pc = entry + site;
    ctx->in_delay_slot = false;
    ::ga2::abi::spin(8u);
    const auto result = allocate();
    ctx = ::ga2::g_env.ctx;
    const uint32_t stack = static_cast<uint32_t>(get(29u));
    put(31u, ::ga2::load<uint64_t>(stack));
    put(29u, word(stack + 0x10u));
    ctx->pc = static_cast<uint32_t>(get(31u));
    ctx->branch_pc = entry + 0x64u;
    ctx->in_delay_slot = false;
    return result;
}

// orig zettai 0x10e9e0, mugen-1 0x10ea48, mugen-2 0x10ea60, eigou-1 0x10ea48, eigou-2 0x10ea48; cluster C00235
// Detaches a reference and releases the record and its buffers when the count reaches zero.
void C00235(gptr<void> self)
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    constexpr uint32_t files[]{0x2d9658u, 0x2f5e68u, 0x2db1d8u, 0x3040e8u, 0x2f6f68u};
    constexpr uint32_t heap = heaps[GA2_DISC], file = files[GA2_DISC], entry = kAddr_C00235;
    constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, a2 = 6u, a3 = 7u;
    constexpr unsigned record = 16u, owner = 17u, savedHeap = 18u, savedFile = 19u, sp = 29u, ra = 31u;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    std::array<uint64_t, 32> local{};
    local[owner] = word(self.addr);
    const auto get = [&](unsigned reg) {
        return ctx ? static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])) : local[reg];
    };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
        else
            local[reg] = value;
    };
    const auto addr = [&](unsigned reg) { return static_cast<uint32_t>(get(reg)); };
    const auto load = [](uint32_t address) { return word(::ga2::load<uint32_t>(address)); };
    const auto store = [](uint32_t address, uint64_t value) {
        ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    };
    const auto dispatch = [&](uint32_t site, uint32_t target) {
        if (ctx)
        {
            put(ra, entry + site + 8u);
            ctx->branch_pc = entry + (site == 0xa4u ? 0x9cu : site);
            ctx->pc = target;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u);
            ctx = ::ga2::g_env.ctx;
        }
    };
    const auto release = [&](uint32_t site) {
        dispatch(site, kAddr_C00024);
        C00024(gptr<void>(addr(a0)), gptr<void>(addr(a1)), get(a2), get(a3));
        if (ctx)
            ctx = ::ga2::g_env.ctx;
    };
    if (ctx)
    {
        const uint32_t frame = addr(sp) - 0x30u;
        put(sp, word(frame));
        for (unsigned i = 0; i < 4u; ++i)
            ::ga2::store<uint64_t>(frame + 8u * i, get(record + i));
        ::ga2::store<uint64_t>(frame + 0x20u, get(ra));
        put(owner, get(a0));
    }
    put(a1, load(addr(owner) + 4u));
    put(v0, get(a1) & 1u);
    put(v1, word(-2u));
    if (get(v0))
    {
        put(a0, word(-5u));
        store(addr(owner), 0u);
        put(v1, get(a1) & word(-8u));
        put(record, load(addr(owner) + 0x0cu));
        store(addr(owner) + 4u, get(v1));
        put(v0, word(load(addr(record)) - 1u));
        store(addr(record), get(v0));
        if (static_cast<int32_t>(addr(v0)) <= 0)
        {
            put(v0, load(addr(record) + 4u));
            put(a1, get(v0));
            if (get(v0))
            {
                put(v0, heap & 0xffff0000u);
                put(v1, (file + 0x8000u) & 0xffff0000u);
                put(savedHeap, heap);
                put(savedFile, file);
                put(a0, get(savedHeap));
                put(a2, get(savedFile));
                put(a3, 0x11cu);
                release(0x80u);
                put(a0, get(savedHeap));
                put(v0, load(addr(record) + 8u));
                put(a2, get(savedFile));
                put(a3, 0x120u);
                store(addr(record) + 4u, 0u);
                put(a1, get(v0));
                if (get(v0))
                {
                    release(0xa4u);
                    store(addr(record) + 8u, 0u);
                }
                put(a1, load(addr(record) + 0x0cu));
                put(a0, get(savedHeap));
                if (get(a1))
                {
                    put(a2, get(savedFile));
                    put(a3, 0x125u);
                    release(0xc0u);
                    store(addr(record) + 0x0cu, 0u);
                }
            }
            put(a0, get(record));
            dispatch(0xccu, kAddr_C00060);
            C00060(gptr<void>(addr(a0)));
            if (ctx)
                ctx = ::ga2::g_env.ctx;
        }
        store(addr(owner) + 0x0cu, 0u);
    }
    if (ctx)
    {
        const uint32_t frame = addr(sp);
        for (unsigned i = 0; i < 4u; ++i)
            put(record + i, ::ga2::load<uint64_t>(frame + 8u * i));
        put(ra, ::ga2::load<uint64_t>(frame + 0x20u));
        put(sp, word(frame + 0x30u));
        ctx->pc = addr(ra);
        ctx->branch_pc = entry + 0xecu;
        ctx->in_delay_slot = false;
    }
}

// orig zettai 0x101ab0, mugen-1 0x101b10, mugen-2 0x101b38, eigou-1 0x101b10, eigou-2 0x101b10; cluster C00017
// Adds an allocation to the pool and splices its new entries onto the free list.
void C00017(gptr<void> self)
{
    constexpr uint32_t files[]{0x2d7438u, 0x2f3c48u, 0x2d8fc0u, 0x301ec8u, 0x2f4d48u};
    constexpr uint32_t file = files[GA2_DISC], entry = kAddr_C00017;
    auto *ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc != entry)
        ctx = nullptr;
    const auto get = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[reg])); };
    const auto put = [&](unsigned reg, uint64_t value) {
        if (ctx)
            ctx->r[reg] = _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(ctx->r[reg], 8));
    };
    const auto load = [](uint32_t address) { return ::ga2::load<uint32_t>(address); };
    const auto store = [](uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); };
    const uint32_t heap = load(self.addr);
    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(29u)) - 0x10u;
        put(29u, word(frame));
        ::ga2::store<uint64_t>(frame, get(16u));
        put(16u, get(4u));
        ::ga2::store<uint64_t>(frame + 8u, get(31u));
        put(4u, word(heap));
        put(5u, 0x810u);
        put(6u, 0x10u);
        put(7u, file + 0x10u);
        put(8u, file);
        put(9u, 0xcbfu);
        put(10u, 0u);
        put(31u, entry + 0x3cu);
        put(11u, 0u);
        ctx->branch_pc = entry + 0x34u;
        ctx->pc = kAddr_C00013;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
    }
    const auto block = C00013(gptr<void>(heap), 0x810u, 0x10u, gptr<const char>(file + 0x10u),
                               gptr<const char>(file), 0xcbfu, 0u, 0u);
    if (ctx)
        ctx = ::ga2::g_env.ctx;
    const uint32_t first = block.addr + 4u;
    put(4u, word(block.addr));
    put(9u, word(first));
    if (block.addr)
    {
        const uint32_t count = load(self.addr + 0x18u) + 1u;
        const uint32_t previousBlock = load(self.addr + 4u);
        put(13u, word(block.addr + 8u));
        put(14u, word(block.addr + 0xcu));
        store(block.addr, previousBlock);
        put(15u, word(block.addr + 0x10u));
        store(self.addr + 0x18u, count);
        store(self.addr + 4u, block.addr);
        put(12u, word(block.addr + 8u));
        put(11u, word(block.addr + 0xcu));
        put(10u, word(block.addr + 0x10u));
        for (uint32_t i = 0u; i < 102u; ++i)
        {
            const uint32_t item = first + i * 0x14u;
            put(2u, word(item + 4u));
            put(3u, word(item + 8u));
            put(4u, word(item + 12u));
            put(6u, (i + 1u) * 0x14u);
            put(8u, word(100u - i));
            store(item, 0u);
            store(item + 16u, item + 0x14u);
            put(7u, word(item + 0x28u));
            store(item + 4u, 0u);
            put(5u, word(item + 0x14u));
            store(item + 8u, 0u);
            store(item + 12u, 0u);
            if (ctx && i < 101u)
            {
                ctx->branch_pc = entry + 0xb4u;
                ctx->pc = entry + 0x88u;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(32u);
                ctx = ::ga2::g_env.ctx;
            }
        }
        const uint32_t last = first + 0x7f8u;
        store(last, 0u);
        store(last + 4u, 0u);
        const uint32_t previousHead = load(self.addr + 8u);
        put(2u, word(previousHead));
        store(last + 8u, 0u);
        store(last + 16u, previousHead);
        store(last + 12u, 0u);
        store(self.addr + 8u, first);
    }
    if (ctx)
    {
        const uint32_t frame = static_cast<uint32_t>(get(29u));
        put(16u, ::ga2::load<uint64_t>(frame));
        put(31u, ::ga2::load<uint64_t>(frame + 8u));
        put(29u, word(frame + 0x10u));
        ctx->pc = static_cast<uint32_t>(get(31u));
        ctx->branch_pc = entry + 0xe0u;
        ctx->in_delay_slot = false;
    }
}

GA2_END_DISC_NS
