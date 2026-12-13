// Single-access leaf natives: each body implements one load/store in the JR delay slot.
#include "ga2gen.h"

#if GA2_DISC_IS(ZETTAI)
#define GA2_SINGLE_ACCESS_OFFSET(z, m1, m2, e1, e2) (z)
#elif GA2_DISC_IS(MUGEN_1)
#define GA2_SINGLE_ACCESS_OFFSET(z, m1, m2, e1, e2) (m1)
#elif GA2_DISC_IS(MUGEN_2)
#define GA2_SINGLE_ACCESS_OFFSET(z, m1, m2, e1, e2) (m2)
#elif GA2_DISC_IS(EIGOU_1)
#define GA2_SINGLE_ACCESS_OFFSET(z, m1, m2, e1, e2) (e1)
#else
#define GA2_SINGLE_ACCESS_OFFSET(z, m1, m2, e1, e2) (e2)
#endif

GA2_BEGIN_DISC_NS
namespace { using ::ga2::gptr; }

// orig zettai 0x102898, mugen-1 0x1028f8, mugen-2 0x102920, eigou-1 0x1028f8, eigou-2 0x1028f8; cluster C00034
// signed word load from the observed JR delay slot.
int32_t Common_GetWord_C00034(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x10u, 0x10u, 0x10u, 0x10u, 0x10u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x102ca8, mugen-1 0x102d08, mugen-2 0x102d30, eigou-1 0x102d08, eigou-2 0x102d08; cluster C00040
// signed word load from the observed JR delay slot.
int32_t Common_GetWord_C00040(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x30u, 0x30u, 0x30u, 0x30u, 0x30u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x102cb0, mugen-1 0x102d10, mugen-2 0x102d38, eigou-1 0x102d10, eigou-2 0x102d10; cluster C00041
// signed word load from the observed JR delay slot.
int32_t Common_GetWord_C00041(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x34u, 0x34u, 0x34u, 0x34u, 0x34u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x117408, mugen-1 0x1174e0, mugen-2 0x117488, eigou-1 0x1174e0, eigou-2 0x1174e0; cluster C00409
// zero store in the observed JR delay slot.
void Common_ClearWord_C00409(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x108u, 0x108u, 0x108u, 0x108u, 0x108u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x1175b0, mugen-1 0x117688, mugen-2 0x117630, eigou-1 0x117688, eigou-2 0x117688; cluster C00414
// a1 word store in the observed JR delay slot.
void Common_SetWord_C00414(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x20u, 0x20u, 0x20u, 0x20u, 0x20u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x13e770, mugen-1 0x140758, mugen-2 0x13f320, eigou-1 0x140368, eigou-2 0x141588; cluster C01054
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01054(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x1cu, 0x1cu, 0x1cu, 0x1cu, 0x1cu);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x13ebf8, mugen-1 0x140b30, mugen-2 0x13f7a8, eigou-1 0x140740, eigou-2 0x141960; cluster C01068
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01068(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x1cu, 0x1cu, 0x1cu, 0x1cu, 0x1cu);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x13f008, mugen-1 0x140d88, mugen-2 0x13fbb8, eigou-1 0x140998, eigou-2 0x141bb8; cluster C01076
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01076(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x1cu, 0x1cu, 0x1cu, 0x1cu, 0x1cu);
    return ::ga2::load<int32_t>(address);
}

// orig mugen-1 0x141118, eigou-1 0x140d28, eigou-2 0x141f48; cluster C01086
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01086(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x0u, 0x1cu, 0x0u, 0x1cu, 0x1cu);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x158788, mugen-1 0x15ebd8, mugen-2 0x15a220, eigou-1 0x160c38, eigou-2 0x15f608; cluster C01522
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01522(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x74u, 0x74u, 0x74u, 0x74u, 0x74u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x159360, mugen-1 0x15f778, mugen-2 0x15adf8, eigou-1 0x1617f8, eigou-2 0x1601a8; cluster C01540
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01540(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x1f4u, 0x1f4u, 0x1f4u, 0x254u, 0x1f4u);
    return ::ga2::load<int32_t>(address);
}

// orig mugen-1 0x16f4b0, eigou-1 0x173178, eigou-2 0x16ffd0; cluster C01692
// a1 word store in the observed JR delay slot.
void Game_SetWord_C01692(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x0u, 0x554u, 0x0u, 0x5fcu, 0x554u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1655b8, mugen-1 0x16f888, mugen-2 0x167058, eigou-1 0x173558, eigou-2 0x1703a8; cluster C01707
// a1 word store in the observed JR delay slot.
void Game_SetWord_C01707(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x458u, 0x460u, 0x458u, 0x500u, 0x460u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x16bc00, mugen-1 0x1765c8, mugen-2 0x16d6a0, eigou-1 0x17a288, eigou-2 0x1770e8; cluster C01857
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01857(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x60u, 0x60u, 0x60u, 0x60u, 0x60u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x16c028, mugen-1 0x1769f0, mugen-2 0x16dac8, eigou-1 0x17a6b0, eigou-2 0x177510; cluster C01864
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C01864(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x60u, 0x60u, 0x60u, 0x60u, 0x60u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x16ccf8, mugen-1 0x177698, mugen-2 0x16e798, eigou-1 0x17b360, eigou-2 0x1781b8; cluster C01898
// zero store in the observed JR delay slot.
void Game_ClearWord_C01898(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x188u, 0x188u, 0x188u, 0x188u, 0x188u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig mugen-1 0x179a98, eigou-1 0x17d760, eigou-2 0x17a5b8; cluster C01911
// zero store in the observed JR delay slot.
void Game_ClearWord_C01911(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x0u, 0x268u, 0x0u, 0x268u, 0x268u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x17c2f8, mugen-1 0x187018, mugen-2 0x17dd98, eigou-1 0x18af40, eigou-2 0x187b38; cluster C02095
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02095(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x9c4u, 0xab4u, 0x9c4u, 0xbb4u, 0xab4u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x17c9f8, mugen-1 0x187728, mugen-2 0x17e498, eigou-1 0x18b670, eigou-2 0x188248; cluster C02109
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02109(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x9c0u, 0xab0u, 0x9c0u, 0xbb0u, 0xab0u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x188970, mugen-1 0x195fa8, mugen-2 0x18a410, eigou-1 0x19b658, eigou-2 0x196b08; cluster C02267
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02267(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x64u, 0x64u, 0x64u, 0x64u, 0x64u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x188978, mugen-1 0x195fb0, mugen-2 0x18a418, eigou-1 0x19b660, eigou-2 0x196b10; cluster C02268
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02268(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x6cu, 0x6cu, 0x6cu, 0x6cu, 0x6cu);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1889c8, mugen-1 0x196000, mugen-2 0x18a468, eigou-1 0x19b6b0, eigou-2 0x196b60; cluster C02271
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C02271(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x68u, 0x68u, 0x68u, 0x68u, 0x68u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x189318, mugen-1 0x196948, mugen-2 0x18adb8, eigou-1 0x19bff8, eigou-2 0x1974a8; cluster C02278
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02278(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x64u, 0x64u, 0x64u, 0x64u, 0x64u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x189320, mugen-1 0x196950, mugen-2 0x18adc0, eigou-1 0x19c000, eigou-2 0x1974b0; cluster C02279
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02279(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x68u, 0x68u, 0x68u, 0x68u, 0x68u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x189a70, mugen-1 0x1970a0, mugen-2 0x18b510, eigou-1 0x19c750, eigou-2 0x197c00; cluster C02295
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02295(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x7cu, 0x7cu, 0x7cu, 0x7cu, 0x7cu);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x190788, mugen-1 0x19de68, mugen-2 0x192228, eigou-1 0x1a3308, eigou-2 0x19e9f0; cluster C02357
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02357(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x60u, 0x60u, 0x60u, 0x60u, 0x60u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x194e28, mugen-1 0x1a2cd8, mugen-2 0x1968c8, eigou-1 0x1a8230, eigou-2 0x1a3860; cluster C02385
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C02385(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0xbcu, 0xfcu, 0xbcu, 0xfcu, 0xfcu);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1a07c0, mugen-1 0x1ae468, mugen-2 0x1a2260, eigou-1 0x1b3ee8, eigou-2 0x1aeff0; cluster C02552
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C02552(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x94u, 0x94u, 0x94u, 0x94u, 0x94u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1a07c8, mugen-1 0x1ae470, mugen-2 0x1a2268, eigou-1 0x1b3ef0, eigou-2 0x1aeff8; cluster C02553
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02553(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x98u, 0x98u, 0x98u, 0x98u, 0x98u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1a2fd8, mugen-1 0x1b0a80, mugen-2 0x1a4a78, eigou-1 0x1b6548, eigou-2 0x1b1618; cluster C02586
// zero store in the observed JR delay slot.
void Game_ClearWord_C02586(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x150u, 0x150u, 0x150u, 0x150u, 0x150u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x1a4208, mugen-1 0x1b1b10, mugen-2 0x1a5ca8, eigou-1 0x1b75d8, eigou-2 0x1b26a8; cluster C02610
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02610(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1a4210, mugen-1 0x1b1b18, mugen-2 0x1a5cb0, eigou-1 0x1b75e0, eigou-2 0x1b26b0; cluster C02611
// a1 word store in the observed JR delay slot.
void Game_SetWord_C02611(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x7cu, 0x7cu, 0x7cu, 0x7cu, 0x7cu);
    ::ga2::store<uint32_t>(address, value);
}

// orig mugen-1 0x1bb670, eigou-1 0x1c10d8, eigou-2 0x1bc208; cluster C02734
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C02734(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x0u, 0x184u, 0x0u, 0x184u, 0x184u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1bf3f0, mugen-1 0x1c2e78, mugen-2 0x1c0e90, eigou-1 0x1ca418, eigou-2 0x1c3a10; cluster C02957
// zero store in the observed JR delay slot.
void Game_ClearWord_C02957(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x1cc050, mugen-1 0x1e3b58, mugen-2 0x1cdaf0, eigou-1 0x1eda98, eigou-2 0x1e4738; cluster C03237
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C03237(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x14cu, 0x14cu, 0x14cu, 0x14cu, 0x14cu);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1e1448, mugen-1 0x1f9a28, mugen-2 0x1e2ef0, eigou-1 0x2041b8, eigou-2 0x1fa608; cluster C03621
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C03621(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x9cu, 0xa0u, 0x9cu, 0xc8u, 0xa0u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1e5f40, mugen-1 0x1fe620, mugen-2 0x1e79e8, eigou-1 0x208e58, eigou-2 0x1ff200; cluster C03697
// a1 word store in the observed JR delay slot.
void Game_SetWord_C03697(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x318u, 0x318u, 0x318u, 0x318u, 0x318u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1f0290, mugen-1 0x2096b8, mugen-2 0x1f1d48, eigou-1 0x215ce0, eigou-2 0x20a418; cluster C03859
// a1 word store in the observed JR delay slot.
void Game_SetWord_C03859(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x7cu, 0x7cu, 0x7cu, 0x7cu, 0x7cu);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1f02e8, mugen-1 0x209710, mugen-2 0x1f1da0, eigou-1 0x215d38, eigou-2 0x20a470; cluster C03863
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C03863(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x88u, 0x88u, 0x88u, 0x88u, 0x88u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1f0878, mugen-1 0x209ca0, mugen-2 0x1f2330, eigou-1 0x2162c8, eigou-2 0x20aa00; cluster C03875
// a1 word store in the observed JR delay slot.
void Game_SetWord_C03875(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x124u, 0x124u, 0x124u, 0x124u, 0x124u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x1f0880, mugen-1 0x209ca8, mugen-2 0x1f2338, eigou-1 0x2162d0, eigou-2 0x20aa08; cluster C03876
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C03876(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x124u, 0x124u, 0x124u, 0x124u, 0x124u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1fc500, mugen-1 0x215ab0, mugen-2 0x1fdfa8, eigou-1 0x222428, eigou-2 0x216810; cluster C04023
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C04023(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x10u, 0x10u, 0x10u, 0x10u, 0x10u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1fc8b0, mugen-1 0x215e60, mugen-2 0x1fe358, eigou-1 0x2227d8, eigou-2 0x216bc0; cluster C04031
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C04031(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0xcu, 0xcu, 0xcu, 0xcu, 0xcu);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x1ff258, mugen-1 0x2188f8, mugen-2 0x200d00, eigou-1 0x2254f8, eigou-2 0x219968; cluster C04076
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C04076(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x50u, 0x50u, 0x50u, 0x50u, 0x50u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x2007d8, mugen-1 0x219e78, mugen-2 0x202280, eigou-1 0x226a78, eigou-2 0x21aee8; cluster C04101
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C04101(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x48u, 0x48u, 0x48u, 0x48u, 0x48u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x201bf0, mugen-1 0x21b2e0, mugen-2 0x203698, eigou-1 0x227f98, eigou-2 0x21c350; cluster C04122
// signed word load from the observed JR delay slot.
int32_t Game_GetWord_C04122(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x201bf8, mugen-1 0x21b2e8, mugen-2 0x2036a0, eigou-1 0x227fa0, eigou-2 0x21c358; cluster C04123
// a1 word store in the observed JR delay slot.
void Game_SetWord_C04123(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x78u, 0x78u, 0x78u, 0x78u, 0x78u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x246da8, mugen-1 0x2609a8, mugen-2 0x248858, eigou-1 0x26d6e8, eigou-2 0x261a18; cluster C05100
// zero store in the observed JR delay slot.
void Unknown_ClearWord_C05100(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x50u, 0x50u, 0x50u, 0x50u, 0x50u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x27e490, mugen-1 0x299ff0, mugen-2 0x27ff50, eigou-1 0x2a6d70, eigou-2 0x29b070; cluster C06094
// signed word load from the observed JR delay slot.
int32_t Unknown_GetWord_C06094(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x10u, 0x10u, 0x10u, 0x10u, 0x10u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x286dc0, mugen-1 0x2a2d50, eigou-1 0x2afca0, eigou-2 0x2a3dd0; cluster C06303
// signed word load from the observed JR delay slot.
int32_t Unknown_GetWord_C06303(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x18u, 0x18u, 0x0u, 0x18u, 0x18u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x2902a0, mugen-1 0x2ac7d8, mugen-2 0x291db0, eigou-1 0x2ba820, eigou-2 0x2ad858; cluster C06498
// zero store in the observed JR delay slot.
void Game_ClearWord_C06498(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x4u, 0x4u, 0x4u, 0x4u, 0x4u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x2903d0, mugen-1 0x2ac908, mugen-2 0x291ee0, eigou-1 0x2ba950, eigou-2 0x2ad988; cluster C06503
// zero store in the observed JR delay slot.
void Game_ClearWord_C06503(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x4u, 0x4u, 0x4u, 0x4u, 0x4u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x2906e8, mugen-1 0x2acc10, mugen-2 0x2921f8, eigou-1 0x2bac58, eigou-2 0x2adc90; cluster C06513
// zero store in the observed JR delay slot.
void Game_ClearWord_C06513(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x4u, 0x4u, 0x4u, 0x4u, 0x4u);
    ::ga2::store<uint32_t>(address, 0u);
}

// orig zettai 0x128e58, mugen-1 0x1296d0, mugen-2 0x129518, eigou-2 0x1296d0; cluster C06711
// signed word load from the observed JR delay slot.
int32_t Common_GetWord_C06711(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x8u, 0x8u, 0x8u, 0x0u, 0x8u);
    return ::ga2::load<int32_t>(address);
}

// orig zettai 0x165220, mugen-2 0x166cc0; cluster C06818
// a1 word store in the observed JR delay slot.
void Game_SetWord_C06818(gptr<void> self, uint32_t value)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x544u, 0x0u, 0x544u, 0x0u, 0x0u);
    ::ga2::store<uint32_t>(address, value);
}

// orig zettai 0x28f090, mugen-1 0x2ab5f0, mugen-2 0x290ba0, eigou-2 0x2ac670; cluster C07281
// signed word load from the observed JR delay slot.
int32_t Unknown_GetWord_C07281(gptr<void> self)
{
    const uint32_t address = self.addr + GA2_SINGLE_ACCESS_OFFSET(0x9b0u, 0xaa0u, 0x9b0u, 0x0u, 0xaa0u);
    return ::ga2::load<int32_t>(address);
}

GA2_END_DISC_NS
#undef GA2_SINGLE_ACCESS_OFFSET
