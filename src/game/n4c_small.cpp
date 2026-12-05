// Small accessors of the game proper and a point-in-triangle test (N4, group C). Vtable slots of CLODModel and
// CEnemyUnitModel return the address of a member inside another object (the original adds a constant to a pointer word).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x001586c8, mugen-1 0x0015eb18, mugen-2 0x0015a160, eigou-1 0x00160b78, eigou-2 0x0015f548; cluster 1519
// Bit 0 of the word at +0x6c.
uint32_t Game_GetBit0OfWord6C(gptr<void> self)
{
    return field<uint32_t>(self, 0x6c) & 1u;
}

// orig zettai 0x001905a0, mugen-1 0x0019dc68, mugen-2 0x00192040, eigou-1 0x001a3108, eigou-2 0x0019e7f0; cluster 2349
// The word at +0x90 of the object the pointer at +0x14 points to.
uint32_t Game_GetWord90ViaLink14(gptr<void> self)
{
    return field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 0x90);
}

// orig zettai 0x001905b0, mugen-1 0x0019dc78, mugen-2 0x00192050, eigou-1 0x001a3118, eigou-2 0x0019e800; cluster 2350
// The word at +0x8c of the object the pointer at +0x14 points to.
uint32_t Game_GetWord8CViaLink14(gptr<void> self)
{
    return field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 0x8c);
}

// orig zettai 0x001a2140, mugen-1 0x001afbc8, mugen-2 0x001a3be0, eigou-1 0x001b5690, eigou-2 0x001b0760; cluster 2568
// The word at +0x20 when the word at +0x24 is not zero, else 0.
uint32_t Game_GetWord20IfWord24(gptr<void> self)
{
    if (field<uint32_t>(self, 0x24) == 0)
        return 0u;
    return field<uint32_t>(self, 0x20);
}

// orig zettai 0x001d1f78, mugen-1 0x001ea038, mugen-2 0x001d3a18, eigou-1 0x001f3ff0, eigou-2 0x001eac18; cluster 3316
// Bit 1 of the word at +0.
uint32_t Game_GetBit1OfWord0(gptr<void> self)
{
    return (field<int32_t>(self, 0) >> 1) & 1;
}

// orig zettai 0x001e0fb0, mugen-1 0x001f9618, mugen-2 0x001e2a58, eigou-1 0x00203da0, eigou-2 0x001fa1f8; cluster 3610
// Bit 4 of the word at +0x48.
uint32_t Game_GetBit4OfWord48(gptr<void> self)
{
    return (field<int32_t>(self, 0x48) >> 4) & 1;
}

// orig zettai 0x001e10e8, mugen-1 0x001f9750, mugen-2 0x001e2b90, eigou-1 0x00203ed8, eigou-2 0x001fa330; cluster 3613
// Bit 6 of the word at +0x48.
uint32_t Game_GetBit6OfWord48(gptr<void> self)
{
    return (field<int32_t>(self, 0x48) >> 6) & 1;
}

// orig zettai 0x0028b4f0, mugen-1 0x002a7780, mugen-2 0x0028d000, eigou-1 0x002b5630, eigou-2 0x002a8800; cluster 6390
// CLODModel vtable slot 8: the pointer word at +4 plus 0x64.
gptr<void> CLODModel_GetAddr64(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0x64u);
}

// orig zettai 0x0028b500, mugen-1 0x002a7790, mugen-2 0x0028d010, eigou-1 0x002b5640, eigou-2 0x002a8810; cluster 6391
// CLODModel vtable slot 9: element idx (4 bytes each) of the array at 0x68 behind the pointer word at +4.
gptr<void> CLODModel_GetAddr68Elem(gptr<void> self, uint32_t idx)
{
    const uint32_t base = field<uint32_t>(self, 4);
    return gptr<void>(base + (idx << 2) + 0x68u);
}

// orig zettai 0x0028b538, mugen-1 0x002a77c8, mugen-2 0x0028d048, eigou-1 0x002b5678, eigou-2 0x002a8848; cluster 6394
// CLODModel vtable slot 12: the pointer word at +4 plus 0xd0.
gptr<void> CLODModel_GetAddrD0(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0xd0u);
}

// orig zettai 0x0028b578, mugen-1 0x002a7808, mugen-2 0x0028d088, eigou-1 0x002b56b8, eigou-2 0x002a8888; cluster 6397
// CLODModel vtable slot 15: the pointer word at +4 plus 0x90.
gptr<void> CLODModel_GetAddr90(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(self, 4) + 0x90u);
}

// orig zettai 0x0028f680, mugen-1 0x002abbb0, mugen-2 0x00291190, eigou-1 0x002b9bf8, eigou-2 0x002acc30; cluster 6470
// CEnemyUnitModel vtable slot 8: the word at +8 of the object the pointer at +0x14 points to, plus 0x64.
gptr<void> CEnemyUnitModel_GetAddr64(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 8) + 0x64u);
}

// orig zettai 0x0028f690, mugen-1 0x002abbc0, mugen-2 0x002911a0, eigou-1 0x002b9c08, eigou-2 0x002acc40; cluster 6471
// CEnemyUnitModel vtable slot 9: element idx (4 bytes each) of the array at 0x68 behind the word at +8 of the object the
// pointer at +0x14 points to.
gptr<void> CEnemyUnitModel_GetAddr68Elem(gptr<void> self, uint32_t idx)
{
    const uint32_t base = field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 8);
    return gptr<void>(base + (idx << 2) + 0x68u);
}

// orig zettai 0x0028f6c8, mugen-1 0x002abbf8, mugen-2 0x002911d8, eigou-1 0x002b9c40, eigou-2 0x002acc78; cluster 6474
// CEnemyUnitModel vtable slot 12: as slot 8 with 0xd0.
gptr<void> CEnemyUnitModel_GetAddrD0(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 8) + 0xd0u);
}

// orig zettai 0x0028f6f8, mugen-1 0x002abc28, mugen-2 0x00291208, eigou-1 0x002b9c70, eigou-2 0x002acca8; cluster 6477
// CEnemyUnitModel vtable slot 15: as slot 8 with 0x90.
gptr<void> CEnemyUnitModel_GetAddr90(gptr<void> self)
{
    return gptr<void>(field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x14)), 8) + 0x90u);
}

// orig zettai 0x001672a0, mugen-1 0x00171c38, mugen-2 0x00168d40, eigou-1 0x00175908, eigou-2 0x00172758; cluster 1772
// Edge function of the point (px, py) against the segment (x0, y0) - (x1, y1): (x1 - x0) * (py - y0) + (y1 - y0) * (x0 - px),
// every operation in the original's order.
float Math_Orient2D(float x0, float y0, float x1, float y1, float px, float py)
{
    float f15 = y1 - y0;
    float f16 = x0 - px;
    float f0 = x1 - x0;
    const float f17 = py - y0;
    f15 = f15 * f16;
    f0 = f0 * f17;
    return f0 + f15;
}

// orig zettai 0x001671c0, mugen-1 0x00171b58, mugen-2 0x00168c60, eigou-1 0x00175828, eigou-2 0x00172678; cluster 1771
// Point-in-triangle test: the three vertices are 16 bytes apart in tri (x at +0, y at +8 of each); the point (px, py) is
// inside (1) when the edge functions of AB, BC and CA do not differ in sign from the first (the product with the first
// is not negative), else 0. a0 is not used by the original.
uint32_t Game_PointInTriangle(uint32_t unk_a0, gptr<float> tri, float px, float py)
{
    const float f22 = Math_Orient2D(field<float>(tri, 0x0), field<float>(tri, 0x8), field<float>(tri, 0x10),
                                    field<float>(tri, 0x18), px, py);
    float f0 = Math_Orient2D(field<float>(tri, 0x10), field<float>(tri, 0x18), field<float>(tri, 0x20),
                             field<float>(tri, 0x28), px, py);
    f0 = f22 * f0;
    if (f0 < 0.0f)
        return 0u;
    f0 = Math_Orient2D(field<float>(tri, 0x20), field<float>(tri, 0x28), field<float>(tri, 0x0), field<float>(tri, 0x8),
                       px, py);
    f0 = f22 * f0;
    if (f0 < 0.0f)
        return 0u;
    return 1u;
}
GA2_END_DISC_NS
