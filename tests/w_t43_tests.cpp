// Art-free synthetic tests for wave t43; expected values are worked out by hand from the instruction listings.
#include "ga2gen.h"

#include <cstdint>

#include "ga2/data_addr_wave_t43.h"
#include "test_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace
    {
        uint32_t rd(uint32_t a)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(a), 4);
            return v;
        }
        void wr(uint32_t a, uint32_t v) { std::memcpy(::ga2test::mem(a), &v, 4); }
        uint32_t fb(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, 4);
            return b;
        }
        void wf(uint32_t a, float f) { std::memcpy(::ga2test::mem(a), &f, 4); }

        struct SeekCase
        {
            int32_t size, pos;
            int64_t offset, whence;
            int32_t expectPos;
        };
    }

    int runWT43SmallTests()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;

        // C04483: seek
        {
            const uint32_t f = 0xc00000u;
            const SeekCase cases[] = {
                {100, 7, -5, 0, 0},        {100, 7, 10, 0, 10},         {100, 7, 150, 0, 100},
                {100, 7, 100, 0, 100},     {100, 7, 0x100000000ll + 10, 0, 100},
                {100, 50, 20, 1, 70},      {100, 50, 70, 1, 100},       {100, 50, 50, 1, 100},
                {100, 50, -20, 1, 30},     {100, 50, -80, 1, 0},        {100, -1, -5, 1, -6},
                {100, 50, 0x100000000ll + 5, 1, 100},
                {100, 50, 5, 2, 100},      {100, 50, -30, 2, 70},       {100, 50, -150, 2, 0},
                {100, 50, 0, 2, 100},      {100, 50, -100, 2, 0},
                {100, 50, 5, 3, 50},       {100, 50, 5, -1, 50},        {100, 50, 5, 0x100000001ll, 50},
                {100, 50, 5, 0x100000000ll, 50},
            };
            for (const SeekCase &c : cases)
            {
                wr(f + 0xc, 0xffffffffu);
                wr(f + 0x14, static_cast<uint32_t>(c.size));
                wr(f + 0x18, static_cast<uint32_t>(c.pos));
                wr(f + 0x1c, 0u);
                GA2T_CHECK(Common_SeekMemFile_C04483(gptr<void>(f), c.offset, c.whence) == 0);
                GA2T_CHECK(rd(f + 0x18) == static_cast<uint32_t>(c.expectPos));
                GA2T_CHECK(rd(f + 0xc) == 0xfffffffdu && rd(f + 0x1c) == 0xffffffffu);
            }
            wr(f + 0x14, 0u);
            wr(f + 0x18, 33u);
            GA2T_CHECK(Common_SeekMemFile_C04483(gptr<void>(f), 5, 0) == -1);
            GA2T_CHECK(rd(f + 0x18) == 33u && rd(f + 0x1c) == 0xffffffffu);
        }

        // C00553: lowest key
        {
            const uint32_t obj = 0xc10000u, table = 0xc11000u, slots = 0xc12000u, o[3] = {0xc13000u, 0xc13100u, 0xc13200u};
            auto setup = [&](uint32_t f0, uint32_t f1, uint32_t f2, int32_t k0, int32_t k1, int32_t k2) {
                std::memset(::ga2test::mem(obj), 0, 0x100);
                wr(obj + 8, 4u);
                wr(obj + 0x28, table);
                wr(obj + 0x2c, slots);
                wr(table + 0x14, 3u);
                const uint32_t fl[3] = {f0, f1, f2};
                const int32_t k[3] = {k0, k1, k2};
                for (uint32_t i = 0; i < 3; ++i)
                {
                    wr(table + 0x18 + i * 0x40 + 0x28, fl[i]);
                    wr(table + 0x18 + i * 0x40 + 0x2c, static_cast<uint32_t>(k[i]));
                    wr(slots + i * 4, o[i]);
                    wr(o[i] + 0x10, 0xffffffffu);
                }
            };
            setup(2, 2, 2, 7, 3, 3);
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), obj) == 3);
            GA2T_CHECK(rd(o[0] + 0x10) == 0xfeffffffu && rd(o[1] + 0x10) == 0xffffffffu && rd(o[2] + 0x10) == 0xfeffffffu);
            setup(2, 1, 2, 7, 1, -4); // flag bit 1 missing on entry 1 (untouched); negative key never wins
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), 0xabc00000000ull | obj) == 7);
            GA2T_CHECK(rd(o[0] + 0x10) == 0xffffffffu && rd(o[1] + 0x10) == 0xffffffffu && rd(o[2] + 0x10) == 0xfeffffffu);
            setup(2, 2, 2, -1, -2, -3);
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), obj) == -1);
            GA2T_CHECK(rd(o[0] + 0x10) == 0xfeffffffu && rd(o[1] + 0x10) == 0xfeffffffu && rd(o[2] + 0x10) == 0xfeffffffu);
            setup(0, 0, 0, 5, 6, 7);
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), obj) == -1 && rd(o[0] + 0x10) == 0xffffffffu);
            wr(slots + 4, 0u); // null slot is skipped
            setup(2, 2, 2, 5, 1, 7);
            wr(slots + 4, 0u);
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), obj) == 5);
            wr(obj + 8, 3u);
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), obj) == -1);
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), 0u) == -1);
            wr(obj + 8, 4u);
            // the upper half of the register makes it non-zero even when the low word is 0
            GA2T_CHECK(Common_SelectLowestKey_C00553(gptr<void>(0u), 0x100000000ull) == -1);
        }

        // C00075: segment against plane
        {
            ::ga2test::installContext();
            const uint32_t out = 0xc20000u, plane = 0xc20100u, p0 = 0xc20200u, p1 = 0xc20300u;
            auto vec = [&](uint32_t a, float x, float y, float z, float w) {
                wf(a, x);
                wf(a + 4, y);
                wf(a + 8, z);
                wf(a + 12, w);
            };
            vec(out, 9, 9, 9, 9);
            vec(p0, 0, 0, 0, 1);
            vec(p1, 0, 0, 4, 1);
            vec(plane, 0, 0, 1, -2);
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 1u);
            GA2T_CHECK(rd(out) == fb(0) && rd(out + 4) == fb(0) && rd(out + 8) == fb(2) && rd(out + 12) == fb(1));
            // arbitrary floats, steps in the listing's order
            vec(p0, 1.1f, 2.2f, 3.3f, 1.0f);
            vec(p1, 4.4f, 5.5f, -6.6f, 1.0f);
            vec(plane, 0.3f, 0.7f, -0.2f, -3.0f);
            const float d0 = 4.4f - 1.1f, d1 = 5.5f - 2.2f, d2 = -6.6f - 3.3f, d3 = 1.0f - 1.0f;
            float n = 1.1f * 0.3f;
            n = n + 2.2f * 0.7f;
            n = n + 3.3f * -0.2f;
            n = n + 1.0f * -3.0f;
            float dn = d0 * 0.3f;
            dn = dn + d1 * 0.7f;
            dn = dn + d2 * -0.2f;
            dn = dn + d3 * -3.0f;
            const float t = (-n) / dn;
            const bool inside = 0.0f <= t && t <= 1.0f;
            GA2T_CHECK(inside);
            vec(out, 9, 9, 9, 9);
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 1u);
            GA2T_CHECK(rd(out) == fb(d0 * t + 1.1f) && rd(out + 4) == fb(d1 * t + 2.2f) && rd(out + 8) == fb(d2 * t + 3.3f) &&
                       rd(out + 12) == fb(1.0f));
            // t = 1 and t = 0 are inside; beyond either end and a parallel segment are not (out untouched)
            vec(p0, 0, 0, 0, 1);
            vec(p1, 0, 0, 4, 1);
            vec(plane, 0, 0, 1, -4); // t = 1
            vec(out, 9, 9, 9, 9);
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 1u);
            GA2T_CHECK(rd(out + 8) == fb(4) && rd(out + 12) == fb(1));
            vec(plane, 0, 0, 1, 0); // t = 0: p0 on the plane
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 1u);
            GA2T_CHECK(rd(out + 8) == fb(0));
            vec(plane, 0, 0, 1, -5); // t = 1.25
            vec(out, 9, 9, 9, 9);
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 0u && rd(out) == fb(9));
            vec(plane, 0, 0, 1, 1); // t = -0.25
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 0u && rd(out) == fb(9));
            vec(plane, 1, 0, 0, 0); // parallel: denominator 0
            GA2T_CHECK(Common_SegmentPlaneIntersect_C00075(gptr<float>(out), gptr<const float>(plane), gptr<const float>(p0), gptr<const float>(p1)) == 0u && rd(out) == fb(9));
        }

        // C00083: queue a handle object
        {
            const uint32_t self = 0xc30000u, slots = 0xc31000u, gens = 0xc32000u, objA = 0xc33000u, objB = 0xc33200u;
            std::memset(::ga2test::mem(self), 0, 0x2000);
            wr(self + 4, slots);
            wr(self + 8, slots + 16);
            wr(self + 0x14, gens);
            wr(gens + 4, 5u);
            wr(gens + 8, 6u);
            wr(slots + 4, objA);
            wr(slots + 8, objB);
            const uint32_t hA = 0x50001u, hB = 0x60002u;
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), 0u, 1u) == 0);
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), 0x70001u, 1u) == 0);
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), 0x50003u, 1u) == 0); // slot holds no node
            const uint32_t list = self + 0x1430u;
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), hA, 0x1234u) == 1);
            GA2T_CHECK(rd(objA + 0x38) == 0x1234u && rd(objA + 0x3c) == 4u);
            GA2T_CHECK(rd(list) == objA + 0x28 && rd(list + 4) == objA + 0x28 && rd(list + 8) == 1u && rd(objA + 0x28) == 0u);
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), hA, 0x99u) == 1); // already queued
            GA2T_CHECK(rd(objA + 0x38) == 0x99u && rd(list + 8) == 1u);
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), hB, 7u) == 1);
            GA2T_CHECK(rd(list) == objA + 0x28 && rd(list + 4) == objB + 0x28 && rd(list + 8) == 2u);
            GA2T_CHECK(rd(objA + 0x28) == objB + 0x28 && rd(objB + 0x28) == 0u);
            // flagged object (bit 1 of +0x3c) is not queued but marked
            wr(objB + 0x3c, 2u);
            wr(list + 8, 5u);
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), hB, 8u) == 1);
            GA2T_CHECK(rd(objB + 0x3c) == 6u && rd(list + 8) == 5u && rd(list + 4) == objB + 0x28);
            // head set but tail empty: the node goes in front
            wr(objB + 0x3c, 0u);
            wr(list + 4, 0u);
            wr(list, 0xc34000u);
            wr(list + 8, 1u);
            GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(self), hB, 9u) == 1);
            GA2T_CHECK(rd(objB + 0x28) == 0xc34000u && rd(list) == objB + 0x28 && rd(list + 4) == 0u && rd(list + 8) == 2u);
        }

        // C00039 / C00130 / C00302: the paths that reach no callee
        {
            const uint32_t pool = 0xc40000u;
            wr(pool + 0x10, 1u);
            wr(pool + 0x18, 9u);
            wr(pool + 0x1c, 0u);
            Common_FreePoolPages_C00039(gptr<void>(pool));
            GA2T_CHECK(rd(pool + 0x1c) == 0u);
            wr(pool + 0x10, 0u);
            wr(pool + 0x1c, 9u);
            Common_FreePoolPages_C00039(gptr<void>(pool));
            wr(pool + 0x1c, 0x80000000u);
            Common_FreePoolPages_C00039(gptr<void>(pool)); // unsigned compare: not below 9
            GA2T_CHECK(rd(pool + 0x1c) == 0x80000000u);

            const uint32_t rec = 0xc41000u;
            std::memset(::ga2test::mem(rec), 0, 0x40);
            Common_ReleaseRecordTable_C00130(gptr<void>(rec), 0u); // empty table, null payload: nothing to release
            GA2T_CHECK(rd(rec + 4) == 0u && rd(rec + 8) == 0u);

            const uint32_t obj = 0xc42000u;
            std::memset(::ga2test::mem(obj), 0, 0x80);
            wr(obj + 0x38, 0u);
            GA2T_CHECK(Common_DestroyArrayObject_C00302(gptr<void>(obj), 0u) == 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(rd(obj) == kData_Vtbl_C00302_A);
            GA2T_CHECK(kData_Vtbl_C00302_A == (GA2_DISC_IS(ZETTAI) ? 0x2d3d68u : 0x2d5868u));
#else
            GA2T_CHECK(rd(obj) == kData_Vtbl_C00302_B);
            GA2T_CHECK(kData_Vtbl_C00302_B == (GA2_DISC_IS(MUGEN_1) ? 0x2f0368u : GA2_DISC_IS(EIGOU_1) ? 0x2fe468u : 0x2f1428u));
#endif
        }

        // C00202: ARZ header
        {
            const uint32_t st = 0xc50000u, src = 0xc51000u;
            auto hdr = [&](const char *magic, uint32_t unpacked) {
                std::memset(::ga2test::mem(src), 0, 0x40);
                std::memcpy(::ga2test::mem(src), magic, 4);
                wr(src + 4, unpacked);
            };
            auto clear = [&] { std::memset(::ga2test::mem(st), 0xee, 0x40); };
            clear();
            hdr("ARZ0", 0x11223344u);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 1u);
            GA2T_CHECK(rd(st) == 0u && rd(st + 0x24) == 12u && rd(st + 0x28) == 0x11223344u && rd(st + 0x18) == 8u &&
                       rd(st + 0x20) == src && rd(st + 0x1c) == 0u);
            clear();
            hdr(" 3;0", 0x80000001u);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 8) == 1u && rd(st + 0x28) == 0x80000001u);
            clear();
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 7) == 1u && rd(st + 0x28) == 0xffffffffu && rd(st + 0x24) == 7u);
            clear();
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 0x100000000ll + 5) == 1u);
            GA2T_CHECK(rd(st + 0x28) == 0x80000001u && rd(st + 0x24) == 5u);
            clear();
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 3) == 0u && rd(st) == 0xffffffffu && rd(st + 0x24) == 0xeeeeeeeeu);
            clear();
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), -9) == 0u && rd(st) == 0xffffffffu);
            clear();
            hdr("ARZ2", 0);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 0u && rd(st) == 2u && rd(st + 0x24) == 0xeeeeeeeeu);
            hdr("ARZc", 0);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 0u && rd(st) == 12u);
            hdr("ARZg", 0);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 0u && rd(st) == 0xffffffffu);
            hdr("ARX0", 0);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 0u && rd(st) == 0xffffffffu);
            hdr(" 3:0", 0);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 0u && rd(st) == 0xffffffffu);
            hdr("ARZ1", 0);
            GA2T_CHECK(Arz_Open_C00202(gptr<void>(st), gptr<const uint8_t>(src), 12) == 1u && rd(st) == 1u && rd(st + 0x24) == 12u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT43SmallTests);
} // namespace tests
GA2_END_DISC_NS
