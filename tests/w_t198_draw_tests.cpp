// t198: the three quad draws. The memory below the stacks after the native equals the memory after the listing's steps
// written out here with literal arguments.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_p.h"
#include "ga2/data_addr_wave_t198.h"
#include "test_support.h"
#include "w_t162_support.h"

#include <cmath>
#include <cstring>
#include <functional>
#include <initializer_list>
#include <vector>
#include <climits>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t162test;

    namespace
    {
        constexpr uint32_t kBuffer198 = 0x00c00000u, kTexture198 = 0x00610000u, kImage198 = 0x01e00000u,
                           kScratch198 = 0x01e10000u;

        uint32_t bitsOf198(float f)
        {
            uint32_t bits;
            std::memcpy(&bits, &f, 4u);
            return bits;
        }

        void seedDraw198(uint32_t width, uint32_t height)
        {
            const uint32_t block = kData_StateBlock_7f8d20;
            std::memset(mem(block), 0, 0x70u);
            std::memset(mem(kBuffer198), 0, 0x400u);
            put32(block + 0x60u + 8u, kBuffer198);
            put32(block + 0x60u + 0xcu, kBuffer198 + 0x10u);
            std::memset(mem(kTexture198), 0, 0x80u);
            const uint64_t descriptor = (8ull << 26) | (6ull << 30); // sizes 256 and 64
            std::memcpy(mem(kTexture198), &descriptor, 8u);
            put16(kTexture198 + 0x54u, width);
            put16(kTexture198 + 0x56u, height);
            mem(kTexture198 + 0x5au)[0] = 0x10u;
        }

        // runs both on the same start; `line` names a difference
        void same198(uint32_t width, uint32_t height, const std::function<uint32_t()> &native,
                     const std::function<uint32_t()> &model, int line)
        {
            World w;
            GA2T_CHECK(w.env.ok);
            if (!w.env.ok)
                return;
            seedDraw198(width, height);
            const std::vector<uint8_t> start(mem(0), mem(0) + kImage198);
            const uint32_t got = native();
            const std::vector<uint8_t> after(mem(0), mem(0) + kImage198);
            std::memcpy(mem(0), start.data(), kImage198);
            const uint32_t want = model();
            GA2T_CHECK(got == want && got != 0u);
            GA2T_CHECK(std::memcmp(mem(got), after.data() + got, 0x40u) == 0);
            if (std::memcmp(mem(0), after.data(), kImage198) != 0)
            {
                size_t i = 0;
                while (after[i] == mem(0)[i])
                    ++i;
                std::fprintf(stderr, "t198 line %d: first difference at %zx: got %02x want %02x\n", line, i, after[i],
                             mem(0)[i]);
                GA2T_CHECK(false);
            }
            else
                GA2T_CHECK(true);
        }

        void rectangleCases198()
        {
            struct Size
            {
                uint32_t width, height;
            };
            for (const Size size : {Size{256u, 64u}, Size{0xffffu, 1u}})
                for (const uint32_t colour : {0x80402010u, 0xffffffffu, 0x00000000u, 0x01fe7f03u})
                {
                    const uint32_t r = (((colour >> 16u) & 0xffu) + 1u) / 2u, g = (((colour >> 8u) & 0xffu) + 1u) / 2u,
                                   b = ((colour & 0xffu) + 1u) / 2u, a = ((colour >> 24u) + 1u) / 2u;
                    const float x = 10.25f, y = 20.5f, wide = 30.0f, high = 40.0f;
                    same198(
                        size.width, size.height,
                        [&] { return Common_DrawQuad_C00519(kTexture198, colour, 0x1234u, x, y, wide, high).addr; },
                        [&] {
                            (void)Axl_SetRasterTextureState_C04711(kTexture198, 0);
                            Axl_SetRecordBytes_2cf4a0(r, g, b, a);
                            Axl_SetRectF(0.0f, 0.0f, static_cast<float>(size.width), static_cast<float>(size.height));
                            Axl_SetRecordCorners4_2cf4a0(0x1234u, 9.75f, 20.0f, 39.75f, 60.0f);
                            return Axl_CopyRecordTail_C04798().addr;
                        },
                        __LINE__);
                    same198(
                        size.width, size.height,
                        [&] { return Common_DrawQuad_C00519(0u, colour, 0x1234u, x, y, wide, high).addr; },
                        [&] {
                            Axl_SetRecordBytes_2cf4e0(r, g, b, a);
                            Axl_SetRecordCorners4_2cf4e0(0x1234u, 9.75f, 20.0f, 39.75f, 60.0f);
                            return Axl_CopyFloatBlock3ToPacket().addr;
                        },
                        __LINE__);
                }
        }

        // corners (left, top) (left, bottom) (right, top) (right, bottom) around the origin, turned by the matrix the
        // three rotations of the unit matrix give and moved by (x - 0.5, y - 0.5)
        void model198(uint64_t texture, uint32_t colour, float x, float y, float width, float height, float originX,
                      float originY, float angleZ, float angleX, float angleY, bool three)
        {
            const gptr<float> m(kScratch198);
            sceVu0UnitMatrix(m);
            sceVu0RotMatrixZ(m, m, Axl_WrapAngle(angleZ));
            if (three)
            {
                sceVu0RotMatrixX(m, m, Axl_WrapAngle(angleX));
                sceVu0RotMatrixY(m, m, Axl_WrapAngle(angleY));
            }
            const float local[16]{-originX,       -originY,        0.0f, 1.0f, -originX,       height - originY, 0.0f, 1.0f,
                                  width - originX, -originY,       0.0f, 1.0f, width - originX, height - originY, 0.0f, 1.0f};
            std::memcpy(mem(kScratch198 + 0x40u), local, sizeof local);
            sceVu0MulMatrix(gptr<float>(kScratch198 + 0x40u), m, gptr<float>(kScratch198 + 0x40u));
            float p[16];
            std::memcpy(p, mem(kScratch198 + 0x40u), sizeof p);
            for (int i = 0; i < 4; ++i)
            {
                p[4 * i] += x - 0.5f;
                p[4 * i + 1] += y - 0.5f;
            }
            const uint32_t r = (((colour >> 16u) & 0xffu) + 1u) / 2u, g = (((colour >> 8u) & 0xffu) + 1u) / 2u,
                           b = ((colour & 0xffu) + 1u) / 2u, a = ((colour >> 24u) + 1u) / 2u;
            if (texture != 0u)
            {
                (void)Axl_SetRasterTextureState_C04711(texture, 0);
                Axl_SetRecordBytes_2cf690(r, g, b, a);
                const float u = static_cast<float>(Axl_GetU16_54(gptr<void>(kTexture198))) / 256.0f;
                const float v = static_cast<float>(Axl_GetU16_56(gptr<void>(kTexture198))) / 64.0f;
                Axl_SetFloatBlock_2cf690(0.0f, 0.0f, 0.0f, v, u, 0.0f, u, v, 1.0f);
                Axl_SetRecordCorners8_2cf690(9u, 9u, 9u, 9u, p[0], p[1], p[4], p[5], p[8], p[9], p[12], p[13]);
            }
            else
            {
                Axl_SetRecordBytes_2cf5f0(r, g, b, a);
                Axl_SetRecordCorners8_2cf5f0(9u, 9u, 9u, 9u, p[0], p[1], p[4], p[5], p[8], p[9], p[12], p[13]);
            }
            std::memset(mem(kScratch198), 0, 0x80u);
        }

        void rotatedCases198()
        {
            const float x = 100.0f, y = 50.0f, width = 64.0f, height = 32.0f, originX = 16.0f, originY = 8.0f;
            for (const uint64_t texture : {0ull, static_cast<unsigned long long>(kTexture198)})
                for (const float angle : {0.0f, 1.0f, 7.5f, -4.0f})
                {
                    same198(
                        128u, 16u,
                        [&] {
                            return Common_DrawRotatedQuad_C00520(texture, 0x80ff4003u, 9u, x, y, width, height, originX,
                                                                 originY, angle)
                                .addr;
                        },
                        [&] {
                            model198(texture, 0x80ff4003u, x, y, width, height, originX, originY, angle, 0.0f, 0.0f, false);
                            return texture != 0u ? Axl_CopyFloatBlock6ToPacket().addr : Axl_CopyRecordToPacket_C04783().addr;
                        },
                        __LINE__);
                    same198(
                        128u, 16u,
                        [&] {
                            return Common_DrawSpunQuad_C00521(texture, 0x80ff4003u, 9u, x, y, width, height, originX,
                                                              originY, angle * 0.5f, angle * 0.25f, angle)
                                .addr;
                        },
                        [&] {
                            model198(texture, 0x80ff4003u, x, y, width, height, originX, originY, angle, angle * 0.5f,
                                     angle * 0.25f, true);
                            return texture != 0u ? Axl_CopyFloatBlock6ToPacket().addr : Axl_CopyRecordToPacket_C04783().addr;
                        },
                        __LINE__);
                }
        }

        // ---------------------------------------------------------------- C00281
        struct Glyph198
        {
            uint32_t u, v, w;
        };
        Glyph198 glyph198(uint32_t entry) { return {3u * entry, 5u + entry, entry == 17u ? 11u : 4u + entry % 5u}; }

        void numberCases198()
        {
            struct Case
            {
                int32_t value, minDigits;
                uint32_t flags;
                std::vector<uint32_t> entries; // drawn right to left
                uint32_t width;
            };
            // a separator is entry 12 (width 6: 7 units), the minus sign entry 13
            const Case cases[] = {
                {0, 0, 0u, {16u}, 9u},
                {7, 3, 0u, {23u, 16u, 16u}, 29u},
                {10, -5, 0u, {16u, 17u}, 19u},
                {100, 2, 3u, {16u, 16u, 17u}, 29u},
                {1234567, 0, 0x10u, {23u, 22u, 21u, 12u, 20u, 19u, 18u, 12u, 17u}, 83u},
                {123, 0, 0x14u, {19u, 18u, 17u}, 29u},
                {-45, 0, 1u, {21u, 20u, 13u}, 19u},
                {-1000, 0, 0x12u, {16u, 16u, 16u, 12u, 17u, 13u}, 46u},
                {INT32_MIN, 0, 0u, {8u, 13u}, 19u}, // stays negative: one digit, -8, and 10 more units
                {5, 0, 2u, {21u}, 9u},
            };
            for (const Case &c : cases)
                for (const int32_t size : {18, 27})
                {
                    const float scale = static_cast<float>(size) / 18.0f, x = 200.0f, y = 40.0f;
                    const float total = static_cast<float>(c.width) * scale;
                    const auto seed = [] {
                        put32(kData_Ptr_NumberTexture_t198, kTexture198);
                        for (uint32_t e = 0; e < 26u; ++e)
                        {
                            const Glyph198 g = glyph198(e);
                            put32(kData_Tab_NumberGlyphs_t198 + 12u * e, g.u);
                            put32(kData_Tab_NumberGlyphs_t198 + 12u * e + 4u, g.v);
                            put32(kData_Tab_NumberGlyphs_t198 + 12u * e + 8u, g.w);
                        }
                    };
                    same198(
                        256u, 64u,
                        [&] {
                            seed();
                            const float r = Common_DrawNumber_C00281(0x445566u, size, 0x99u, c.flags, c.minDigits, c.value, x, y);
                            GA2T_CHECK(bitsOf198(r) == bitsOf198(total));
                            return get32(kData_StateBlock_7f8d20 + 0x6cu);
                        },
                        [&] {
                            seed();
                            (void)Axl_SetRasterTextureState_C04711(kTexture198, 0);
                            float at = x;
                            if ((c.flags & 3u) == 0u)
                                at = x + total;
                            if ((c.flags & 3u) == 2u)
                                at = x + total * 0.5f;
                            for (const uint32_t entry : c.entries)
                            {
                                const Glyph198 g = glyph198(entry);
                                const float wide = static_cast<float>(g.w) * scale;
                                float left = at - wide;
                                if (entry != 12u)
                                    left = (at - scale * 9.0f) +
                                           static_cast<float>(9 - static_cast<int32_t>(g.w)) * 0.5f * scale;
                                const uint64_t clamp = 0xaull | (static_cast<uint64_t>(g.u) << 4) |
                                                       (static_cast<uint64_t>(g.u + g.w - 1u) << 14) |
                                                       (static_cast<uint64_t>(g.v) << 24) |
                                                       (static_cast<uint64_t>(g.v + 17u) << 34);
                                (void)Gs_SetClamp(0u, clamp);
                                Axl_SetRect(static_cast<int32_t>(g.u), static_cast<int32_t>(g.v),
                                            static_cast<int32_t>(g.w), 18);
                                Axl_SetRecordCorners4_2cf4a0(0x445566u, left, y, left + wide, y + scale * 18.0f);
                                (void)Axl_CopyRecordTail_C04798();
                                at = at - (entry == 12u ? static_cast<float>(g.w + 1u) * scale : scale * 10.0f);
                            }
                            return get32(kData_StateBlock_7f8d20 + 0x6cu);
                        },
                        __LINE__);
                }
        }
    }

    int runW198Number()
    {
        const int before = counters().failures;
        numberCases198();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198Number);

    int runW198QuadDraws()
    {
        const int before = counters().failures;
        rectangleCases198();
        rotatedCases198();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW198QuadDraws);
}
GA2_END_DISC_NS
