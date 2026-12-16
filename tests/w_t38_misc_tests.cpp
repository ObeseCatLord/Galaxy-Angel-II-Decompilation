// Tests of the wave t38 large natives: the object reset C01917 and the section name scan C04185
// (art-free, synthetic guest memory; expected values from the instruction listings).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t38.h"
#include "ga2/data_addr_wave_t7.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"
#include "test_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::floatFromBits;
        using ::ga2::gptr;
        using ::ga2::types::CIdxRead;
        using ::ga2::types::IdxData;
        using ::ga2::types::IdxKey;
        using ::ga2::types::IdxSection;

        uint32_t rd(uint32_t a) { return at<uint32_t>(a); }
        void wr(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
        uint32_t bitsOf(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        constexpr uint32_t kFill = 0x5A5A5A5Au;
        constexpr uint32_t kOne = 0x3F800000u;
    } // namespace

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW38ResetLargeObject()
    {
        const int before = counters().failures;
        constexpr uint32_t self = 0x00810000u, t0 = 0x00A00000u, t1 = 0x00A01000u, limit = 0xC00u;
        installArena();
        R5900Context &ctx = installContext();
        ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        for (uint32_t off = 0; off < 0x1000; off += 4)
            wr(self + off, kFill);
        for (uint32_t t = 0; t < 0x100; ++t)
            at<uint8_t>(kData_Table_2fe718 + t) = static_cast<uint8_t>(t); // the identity: table slot t is word t
        std::map<uint32_t, uint32_t> init, want;
        auto preset = [&](uint32_t off, uint32_t v) {
            wr(self + off, v);
            init[off] = v;
        };
        auto z = [&](uint32_t off) { want[off] = 0u; };
        auto v = [&](uint32_t off, uint32_t x) { want[off] = x; };
        auto q = [&](uint32_t off) { // sqc2 $vf0: (0, 0, 0, 1.0)
            v(off, 0u);
            v(off + 4, 0u);
            v(off + 8, 0u);
            v(off + 12, kOne);
        };
        auto identity = [&](uint32_t base) { // the rows (1,0,0,0) at base .. (0,0,0,1) at base + 0x30
            for (uint32_t r = 0; r < 4; ++r)
                for (uint32_t c = 0; c < 4; ++c)
                    v(base + 0x10 * r + 4 * c, r == c ? kOne : 0u);
        };
        for (uint32_t i = 0; i < 4; ++i)
            preset(0x190 + 4 * i, 0xA0A0A0A1u + i);
        preset(0x200, 0x11111111u);
        preset(0x218, 0x33333333u);
        preset(0x24C, 0x40200000u);
        preset(0x3C, 0xFFFFFFFFu);
        uint32_t slot0, slot1;
#if GA2_DISC_IS(EIGOU_1)
        slot0 = 0xB24;
        slot1 = 0xB28;
        preset(0x258, 0x40000000u);
        preset(0x260, 0x40800000u);
#else
        slot0 = 0xA1C;
        slot1 = 0xA20;
        preset(0x20C, 0x22222222u);
        preset(0x240, 0x3FC00000u);
        preset(0x254, 0x40400000u);
#endif
        wr(self + slot0, t0);
        wr(self + slot1, t1);
        for (uint32_t t = 0; t < 0x100; ++t)
        {
            wr(t0 + 4 * t, kFill);
            wr(t1 + 4 * t, kFill);
        }
        Game_ResetLargeObject_C01917(gptr<void>(self));

        // the listing's stores
        v(0x160, 1u);
        for (uint32_t o : {0x1B0u, 0x1B4u, 0x1B8u, 0x1BCu, 0x1C8u, 0x1CCu, 0x1D0u, 0x1D4u})
            z(o);
        v(0x1C0, kOne);
        v(0x1C4, kOne);
        q(0x1E0);
        q(0x1F0);
        v(0x3C, 0xFFFFFFFEu);
#if GA2_DISC_IS(EIGOU_1)
        v(0x208, 0x11111111u);
        v(0x21C, 0x33333333u);
        v(0x250, 0x40200000u);
        v(0x25C, 0x40000000u);
        v(0x264, 0x40800000u);
        for (uint32_t o : {0x228u, 0x240u, 0x254u, 0x290u, 0x294u, 0x2B4u, 0x2B8u, 0x2BCu, 0x2C0u, 0x2C4u, 0x2C8u, 0x320u, 0x324u,
                           0x328u, 0x32Cu, 0x330u, 0x350u, 0x354u, 0x36Cu, 0x390u, 0x398u, 0x3A0u, 0x3B0u, 0x3F4u, 0x3F8u, 0x3FCu,
                           0x720u, 0x740u, 0x744u, 0x748u, 0x74Cu, 0x750u, 0x938u})
            z(o);
        q(0x2A0);
        q(0x340);
        q(0x370);
        q(0x730);
        v(0x358, 1u);
        v(0x39C, 1u);
        v(0x3AC, 1u);
        v(0x93C, 1u);
        for (uint32_t i = 0; i < 4; ++i)
            v(0x380 + 4 * i, 0xA0A0A0A1u + i); // the quad word copy of +0x190
        for (uint32_t o = 0x400; o <= 0x720; o += 4) // 0x65 words from +0x400 and 0x65 words from +0x590
            z(o);
        // Game_ResetLodModelList_C02330 on the list at +0x790
        v(0x790 + 0x5C, 1u);
        v(0x790 + 0x60, 1u);
        v(0x790 + 0x64, 0xFFFFFFFFu);
        v(0x790 + 0x68, 1u);
        v(0x790 + 0xD8, 0x40000000u);
        identity(0x870);
        identity(0x8B0);
        identity(0x8F0);
#else
        v(0x204, 0x11111111u);
        v(0x210, 0x22222222u);
        v(0x21C, 0x33333333u);
        v(0x244, 0x3FC00000u);
        v(0x250, 0x40200000u);
        v(0x258, 0x40400000u);
        for (uint32_t o : {0x234u, 0x248u, 0x284u, 0x288u, 0x2A4u, 0x2A8u, 0x2ACu, 0x2B0u, 0x2B4u, 0x2B8u, 0x30Cu, 0x310u, 0x314u,
                           0x318u, 0x31Cu, 0x330u, 0x334u, 0x348u, 0x370u, 0x378u, 0x380u, 0x38Cu, 0x3C4u, 0x3C8u, 0x3CCu, 0x660u,
                           0x664u, 0x668u, 0x66Cu, 0x670u})
            z(o);
        q(0x290);
        q(0x320);
        q(0x350);
        q(0x650);
        v(0x338, 1u);
        v(0x37C, 1u);
        v(0x848, 1u);
        v(0x84C, 1u);
        for (uint32_t i = 0; i < 4; ++i)
            v(0x360 + 4 * i, 0xA0A0A0A1u + i);
        for (uint32_t o = 0x3D0; o <= 0x648; o += 4) // 0x50 words from +0x3d0 and 0x50 words from +0x50c
            z(o);
        v(0x6B0 + 0x5C, 1u);
        v(0x6B0 + 0x60, 1u);
        v(0x6B0 + 0x64, 0xFFFFFFFFu);
        v(0x6B0 + 0x68, 1u);
        v(0x6B0 + 0xC0, 0x40000000u);
        identity(0x780);
        identity(0x7C0);
        identity(0x800);
#endif
        for (uint32_t off = 0; off < limit; off += 4)
        {
            if (off == slot0 || off == slot1)
                continue;
            uint32_t expect = kFill;
            if (want.count(off))
                expect = want[off];
            else if (init.count(off))
                expect = init[off];
            if (rd(self + off) != expect)
                std::fprintf(stderr, "C01917 +0x%x: %08x, expected %08x\n", off, rd(self + off), expect);
            GA2T_CHECK(rd(self + off) == expect);
        }
        // the two index tables: slot 0 is cleared, the first 99 slots get 0x80000060, the others 0x8016ffff
        for (uint32_t table : {t0, t1})
        {
            GA2T_CHECK(rd(table) == 0u);
            for (uint32_t t = 1; t < 0x100; ++t)
                GA2T_CHECK(rd(table + 4 * t) == (t < 0x64 ? 0x80000060u : 0x8016FFFFu));
        }
        // vf4 .. vf7 keep the rows of the last matrix
        GA2T_CHECK(::ga2::vu0::lane<3>(::ga2::vu0::reg(4)) == 1.0f && ::ga2::vu0::lane<0>(::ga2::vu0::reg(4)) == 0.0f);
        GA2T_CHECK(::ga2::vu0::lane<2>(::ga2::vu0::reg(5)) == 1.0f && ::ga2::vu0::lane<3>(::ga2::vu0::reg(5)) == 0.0f);
        GA2T_CHECK(::ga2::vu0::lane<1>(::ga2::vu0::reg(6)) == 1.0f && ::ga2::vu0::lane<2>(::ga2::vu0::reg(6)) == 0.0f);
        GA2T_CHECK(::ga2::vu0::lane<0>(::ga2::vu0::reg(7)) == 1.0f && ::ga2::vu0::lane<1>(::ga2::vu0::reg(7)) == 0.0f);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38ResetLargeObject);
#endif

    // C04185: the bracketed section name scan.
    int runW38FindSectionName()
    {
        const int before = counters().failures;
        constexpr uint32_t text = 0x00800100u, outLength = 0x00800000u;
        struct Case
        {
            const char *text;
            int offset; // the name's offset in the text, -1: not found
            int length;
        };
        const Case cases[] = {
            {"[abc]", 1, 3},
            {"  \t [ab]x", 5, 2},
            {"[a]", 1, 1},
            {"[]", -1, 0},
            {"[ ]", 1, 1},
            {"abc", -1, 0},
            {"", -1, 0},
            {" ", -1, 0},
            {";[a]", -1, 0},
            {"//[a]", -1, 0},
            {"/[a]", -1, 0},
            {"\r[a]", -1, 0},
            {"\n[a]", -1, 0},
            {" ;[a]", -1, 0},
            {"[ab", -1, 0},
            {"[ab;c]", -1, 0},
            {"[a//b]", -1, 0},
            {"[a\r]", -1, 0},
            {"[a/b]", 1, 3},
            {"[a;]", -1, 0},
            {"[a]]", 1, 1},
            {"[[a]", 1, 2},
            {"x[a]", -1, 0},
            {"[\x81]]z", 1, 2}, // the lead byte 0x81 takes the ']' that follows as its trail byte
            {"[\x83\x41]", 1, 2},
            {"[\xE0]]]", 1, 2},
        };
        for (const Case &c : cases)
        {
            installArena();
            installContext();
            std::memcpy(mem(text), c.text, std::strlen(c.text) + 1);
            wr(outLength, kFill);
            const gptr<const char> r = Game_FindSectionName_C04185(gptr<const char>(text), gptr<int32_t>(outLength));
            if (c.offset < 0)
            {
                GA2T_CHECK(r.addr == 0u);
                GA2T_CHECK(rd(outLength) == kFill);
            }
            else
            {
                GA2T_CHECK(r.addr == text + static_cast<uint32_t>(c.offset));
                GA2T_CHECK(rd(outLength) == static_cast<uint32_t>(c.length));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW38FindSectionName);
} // namespace tests
GA2_END_DISC_NS
