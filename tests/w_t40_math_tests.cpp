// Art-free synthetic tests for wave t40: VU0 routines, text copies, rectangle rescale and the pool record.
#include "w_t40_env.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t40;

    namespace
    {
        void putVec(uint32_t addr, float x, float y, float z, float w)
        {
            const float v[4]{x, y, z, w};
            std::memcpy(::ga2test::mem(addr), v, 16);
        }
        float dot(const float *a, const float *b) { return (a[0] * b[0] + a[1] * b[1]) + a[2] * b[2]; }
    }

    int runWT40VuTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // C00065: segment A (0,0,0) - B (10,0,0), radius 1
        {
            const uint32_t pt = 0xc10000u, a = 0xc10010u, b = 0xc10020u;
            putVec(a, 0, 0, 0, 1);
            putVec(b, 10, 0, 0, 1);
            const auto test = [&](float x, float y, float z) {
                putVec(pt, x, y, z, 1);
                f.enter(kAddr_Common_PointNearSegment_C00065);
                const uint32_t r = Common_PointNearSegment_C00065(1.0f, gptr<const void>(pt), gptr<const void>(a), gptr<const void>(b));
                GA2T_CHECK(f.returned(kAddr_Common_PointNearSegment_C00065 + 0x134u) && f.reg(2u) == r);
                return r;
            };
            GA2T_CHECK(test(-0.5f, 0.5f, 0) == 1u);   // before A: 0.5 <= 1
            GA2T_CHECK(test(-2.0f, 0, 0) == 0u);      // before A: 4 > 1
            GA2T_CHECK(test(-1.0f, 0, 0) == 1u);      // exactly the radius
            GA2T_CHECK(test(10.5f, 0.5f, 0) == 1u);   // beyond B
            GA2T_CHECK(test(12.0f, 0, 0) == 0u);
            GA2T_CHECK(test(10.0f, 1.0f, 0) == 1u);   // AB.AP == AB.AB: beyond-B arm, distance 1
            GA2T_CHECK(test(5.0f, 0.9f, 0) == 1u);    // along the segment
            GA2T_CHECK(test(5.0f, 1.1f, 0) == 0u);
            GA2T_CHECK(test(5.0f, 0, 0.9f) == 1u);
            // the registers the listing leaves: the last compare outcome and the float registers
            test(5.0f, 0.9f, 0);
            GA2T_CHECK(fbits(f.ctx->f[2]) == fbits(1.0f)); // radius * radius
        }

        // C00076: look-at matrix, expected values from the listing's single-precision steps
        {
            const uint32_t out = 0xc11000u, eye = 0xc11100u, target = 0xc11110u, up = 0xc11120u;
            const float e[4]{1.0f, 2.0f, 3.0f, 1.0f}, t[4]{2.0f, 4.0f, 7.0f, 1.0f}, u[4]{0.25f, 1.0f, -0.5f, 0.0f};
            putVec(eye, e[0], e[1], e[2], e[3]);
            putVec(target, t[0], t[1], t[2], t[3]);
            putVec(up, u[0], u[1], u[2], u[3]);
            for (uint32_t i = 0; i != 16u; ++i)
                wr(out + 4u * i, 0xcccccccc);
            f.enter(kAddr_Common_LookAtMatrix_C00076);
            Common_LookAtMatrix_C00076(gptr<void>(out), gptr<const void>(eye), gptr<const void>(target), gptr<const void>(up));
            GA2T_CHECK(f.returned(kAddr_Common_LookAtMatrix_C00076 + 0x188u));
            const auto normalize = [](const float *v, float *r) {
                const float len = std::sqrt(std::fabs(dot(v, v)));
                const float q = 1.0f / len;
                r[0] = v[0] * q;
                r[1] = v[1] * q;
                r[2] = v[2] * q;
            };
            const auto cross = [](const float *a, const float *b, float *r) { // a x b
                r[0] = a[1] * b[2] - a[2] * b[1];
                r[1] = a[2] * b[0] - a[0] * b[2];
                r[2] = a[0] * b[1] - a[1] * b[0];
            };
            const float d[3]{t[0] - e[0], t[1] - e[1], t[2] - e[2]};
            float fwd[3], rawRight[3], right[3], newUp[3];
            normalize(d, fwd);
            cross(fwd, u, rawRight);
            normalize(rawRight, right);
            cross(right, fwd, newUp);
            const float expected[16]{-right[0], newUp[0], fwd[0], 0.0f, -right[1], newUp[1], fwd[1], 0.0f,
                                     -right[2], newUp[2], fwd[2], 0.0f, dot(right, e), -dot(newUp, e), -dot(fwd, e), 1.0f};
            for (uint32_t i = 0; i != 16u; ++i)
                GA2T_CHECK(rd(out + 4u * i) == fbits(expected[i]));
            GA2T_CHECK(fbits(f.ctx->f[1]) == fbits(1.0f)); // mtc1 of 0x3f800000
            GA2T_CHECK(f.reg(1u) == 0x3f800000u);
            f.enter(0u);
            Common_LookAtMatrix_C00076(gptr<void>(out), gptr<const void>(eye), gptr<const void>(target), gptr<const void>(up));
            GA2T_CHECK(rd(out + 0x3c) == fbits(1.0f) && rd(out + 0xc) == 0u);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40VuTests);

    int runWT40TextTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;
        const uint32_t src = 0xc20000u, dst = 0xc20400u;
        const auto fill = [&](uint8_t v) {
            for (uint32_t i = 0; i != 0x40u; ++i)
                wb(dst + i, v);
        };

        // C00172: '\' to '/', Shift-JIS pairs kept, -1 when the capacity runs out
        {
            const auto call = [&](const char *s, int64_t cap) {
                put(src, s);
                fill(0x77u);
                f.enter(kAddr_Sjis_CopyPathSlashes_C00172);
                const int32_t r = Sjis_CopyPathSlashes_C00172(gptr<char>(dst), gptr<const char>(src), cap);
                GA2T_CHECK(f.returned(kAddr_Sjis_CopyPathSlashes_C00172 + 0x100u));
                GA2T_CHECK(f.reg(2u) == static_cast<uint64_t>(static_cast<int64_t>(r)));
                return r;
            };
            GA2T_CHECK(call("dir\\file", 16) == 8);
            GA2T_CHECK(std::memcmp(::ga2test::mem(dst), "dir/file", 9) == 0 && rb(dst + 9) == 0x77u);
            GA2T_CHECK(call("dir\\file", 9) == 8 && rb(dst + 8) == 0u);
            GA2T_CHECK(call("dir\\file", 8) == -1 && rb(dst + 6) == 'l' && rb(dst + 7) == 0x77u);
            GA2T_CHECK(call("", 1) == 0 && rb(dst) == 0u);
            GA2T_CHECK(call("abc", 0) == -1 && rb(dst) == 0x77u);
            GA2T_CHECK(call("abc", -5) == -1);
            GA2T_CHECK(call("abc", 0x100000000ll) == 3); // positive 64-bit value with a zero low word
            GA2T_CHECK(call("abc", 0x100000004ll) == 3);
            // the pair 0x81 0x5c is a lead byte plus a trail byte: the trail '\' stays
            const char pair[]{static_cast<char>(0x81), 0x5c, 'x', 0};
            GA2T_CHECK(call(pair, 10) == 3 && rb(dst) == 0x81u && rb(dst + 1) == 0x5cu && rb(dst + 2) == 'x');
            GA2T_CHECK(call(pair, 3) == -1); // 'x' needs index 2 + 1 < 3
            GA2T_CHECK(call(pair, 2) == -1); // the pair itself needs 0 + 2 < 2
            f.enter(0u);
            put(src, "a\\b");
            GA2T_CHECK(Sjis_CopyPathSlashes_C00172(gptr<char>(dst), gptr<const char>(src), 4) == 3 && rb(dst + 1) == '/');
        }

        // C00169: device prefix (6 characters + NUL at kData_Str_C00169_prefix), then the lower-cased path
        {
            const uint32_t prefix = perDisc(0x2d8c80u, 0x2f5490u, 0x2da800u, 0x303710u, 0x2f6590u);
            std::memcpy(::ga2test::mem(prefix), "ab:cd/", 7);
            const auto call = [&](const char *s, int64_t cap) {
                put(src, s);
                std::memcpy(::ga2test::mem(prefix), "ab:cd/", 7);
                fill(0x77u);
                f.enter(kAddr_Common_BuildLowerPath_C00169);
                const int32_t r = Common_BuildLowerPath_C00169(gptr<char>(dst), gptr<const char>(src), cap);
                GA2T_CHECK(f.returned(kAddr_Common_BuildLowerPath_C00169 + 0x1a0u));
                GA2T_CHECK(f.reg(2u) == static_cast<uint64_t>(static_cast<int64_t>(r)));
                return r;
            };
            GA2T_CHECK(call("Hello\\World", 32) == 17);
            GA2T_CHECK(std::memcmp(::ga2test::mem(dst), "ab:cd/hello/world", 18) == 0);
            GA2T_CHECK(call("ab:cd/Foo", 32) == 9 && std::memcmp(::ga2test::mem(dst), "ab:cd/foo", 10) == 0);
            GA2T_CHECK(call("ab:cd/", 7) == 6 && rb(dst + 6) == 0u);
            GA2T_CHECK(call("ab:cd/x", 7) == -1);       // 'x' needs 6 + 1 < 7
            GA2T_CHECK(call("x", 6) == -1 && rb(dst) == 0x77u); // SLTIU cap, 7: nothing written
            GA2T_CHECK(call("ab:cd/x", 6) == -1);
            GA2T_CHECK(call("x", 0x100000007ll) == 7 && rb(dst + 6) == 'x'); // whole register: 2^32 + 7 >= 7
            GA2T_CHECK(call("x", -1) == -1);            // SLTIU sees a huge value, the signed SLT then fails
            const char text[]{'A', static_cast<char>(0x83), 0x5c, 'Z', '\\', static_cast<char>(0x80), 0};
            GA2T_CHECK(call(text, 32) == 12);
            GA2T_CHECK(rb(dst + 6) == 'a' && rb(dst + 7) == 0x83u && rb(dst + 8) == 0x5cu && rb(dst + 9) == 'z' &&
                       rb(dst + 10) == '/' && rb(dst + 11) == 0x80u && rb(dst + 12) == 0u);
            GA2T_CHECK(call(text, 12) == -1);
            f.enter(0u);
            put(src, "Q");
            GA2T_CHECK(Common_BuildLowerPath_C00169(gptr<char>(dst), gptr<const char>(src), 32) == 7 && rb(dst + 6) == 'q');
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40TextTests);

    int runWT40PoolTests()
    {
        GEnv f;
        const int before = ::ga2test::counters().failures;

        // C00570: rescale from object `from` (54/56 = width/height) to `to`
        {
            const uint32_t from = 0xc30000u, to = 0xc30100u;
            const uint32_t pos[2]{0xc30200u, 0xc30204u}, size[2]{0xc30208u, 0xc3020cu};
            const auto setup = [&](uint32_t fw, uint32_t fh, uint32_t tw, uint32_t th) {
                std::memcpy(::ga2test::mem(from + 0x54), &fw, 2);
                std::memcpy(::ga2test::mem(from + 0x56), &fh, 2);
                std::memcpy(::ga2test::mem(to + 0x54), &tw, 2);
                std::memcpy(::ga2test::mem(to + 0x56), &th, 2);
                wr(pos[0], fbits(100.0f));
                wr(pos[1], fbits(50.0f));
                wr(size[0], fbits(30.0f));
                wr(size[1], fbits(12.0f));
            };
            const auto run = [&](float sx, float sy, uint64_t center) {
                f.enter(kAddr_Common_RescaleRect_C00570);
                Common_RescaleRect_C00570(sx, sy, gptr<void>(from), gptr<void>(to), center, gptr<float>(pos[0]), gptr<float>(pos[1]),
                                          gptr<float>(size[0]), gptr<float>(size[1]));
                GA2T_CHECK(f.returned(kAddr_Common_RescaleRect_C00570 + 0x18cu));
            };
            // width 640 -> 320 (ratio 0.5), height 480 -> 480; not centred: position and size scaled
            setup(640, 480, 320, 480);
            run(0.5f, 0.25f, 0u);
            GA2T_CHECK(rd(pos[0]) == fbits(50.0f) && rd(size[0]) == fbits(15.0f));
            GA2T_CHECK(rd(pos[1]) == fbits(50.0f) && rd(size[1]) == fbits(12.0f));
            // centred: the size scales, the position moves by half the difference times the step
            setup(640, 480, 800, 360);
            run(0.5f, 0.25f, 0x100000000ull);
            GA2T_CHECK(rd(size[0]) == fbits(30.0f * (800.0f / 640.0f)));
            GA2T_CHECK(rd(pos[0]) == fbits(100.0f + 80.0f * 0.5f)); // (800 - 640) / 2 = 80
            GA2T_CHECK(rd(size[1]) == fbits(12.0f * (360.0f / 480.0f)));
            GA2T_CHECK(rd(pos[1]) == fbits(50.0f + (-60.0f) * 0.25f)); // (360 - 480) / 2 = -60
            // an odd difference truncates toward zero: (321 - 640) / 2 = -159, (480 - 479) / 2 = 0
            setup(640, 479, 321, 480);
            run(1.0f, 1.0f, 1u);
            GA2T_CHECK(rd(pos[0]) == fbits(100.0f + (-159.0f) * 1.0f));
            GA2T_CHECK(rd(pos[1]) == fbits(50.0f + 0.0f * 1.0f));
            GA2T_CHECK(rd(size[0]) == fbits(30.0f * (321.0f / 640.0f)) && rd(size[1]) == fbits(12.0f * (480.0f / 479.0f)));
            setup(10, 20, 10, 20); // equal sizes: nothing is touched
            run(2.0f, 2.0f, 1u);
            GA2T_CHECK(rd(pos[0]) == fbits(100.0f) && rd(size[1]) == fbits(12.0f));
            f.enter(0u);
            setup(10, 20, 20, 20);
            Common_RescaleRect_C00570(1.0f, 1.0f, gptr<void>(from), gptr<void>(to), 0u, gptr<float>(pos[0]), gptr<float>(pos[1]),
                                      gptr<float>(size[0]), gptr<float>(size[1]));
            GA2T_CHECK(rd(pos[0]) == fbits(200.0f) && rd(size[0]) == fbits(60.0f));
        }

        // C00580: a 0x80-byte record out of the fixed pool
        {
            const uint32_t pool = perDisc(0x2b6690u, 0x2d2b90u, 0x2b8190u, 0x2e0c10u, 0x2d3c10u);
            const uint32_t src = 0xc31000u, rec = 0xc32000u, rec2 = 0xc32100u;
            const auto setup = [&](uint32_t count) {
                for (uint32_t i = 0; i != 0x80u; i += 4u)
                    wr(src + i, 0x1000u + i);
                for (uint32_t i = 0; i != 0x100u; i += 4u)
                    wr(rec + i, 0xeeeeeeeeu);
                wr(pool + 0xc, count);
                wr(pool + 0x10, rec);
                wr(rec, rec2);
            };
            setup(2u);
            wr(src + 0x10, 0xabcd00f7u);
            f.enter(kAddr_Common_NewRecordFromPool_C00580);
            GA2T_CHECK(Common_NewRecordFromPool_C00580(gptr<void>(0u), gptr<const void>(src), 0u).addr == rec);
            GA2T_CHECK(f.returned(kAddr_Common_NewRecordFromPool_C00580 + 0x120u) && f.reg(2u) == rec);
            GA2T_CHECK(rd(rec) == 0u && rd(rec + 4) == 0u && rd(rec + 8) == 0x1008u && rd(rec + 0xc) == 0x100cu);
            GA2T_CHECK(rd(rec + 0x10) == ((0xabcd00f7u & 0xf0u) | 0x40000000u) && rd(rec + 0x14) == 0u);
            GA2T_CHECK(rd(rec + 0x18) == 0x1018u && rd(rec + 0x7c) == 0x107cu && rd(rec + 0x80) == 0xeeeeeeeeu);
            GA2T_CHECK(rd(pool + 0xc) == 1u && rd(pool + 0x10) == rec2);
            setup(1u);
            wr(src + 0x10, 0x0000000fu);
            f.enter(kAddr_Common_NewRecordFromPool_C00580);
            GA2T_CHECK(Common_NewRecordFromPool_C00580(gptr<void>(0u), gptr<const void>(src + 1u), 0x100000000ull).addr == rec);
            GA2T_CHECK(f.returned(kAddr_Common_NewRecordFromPool_C00580 + 0x120u));
            // misaligned source (src + 1): the bytes move as they are
            GA2T_CHECK(rb(rec + 8) == 0x10u && rb(rec + 9) == 0x00u && rd(rec + 0x10) == 0x60000000u);
            setup(0u);
            f.enter(kAddr_Common_NewRecordFromPool_C00580);
            GA2T_CHECK(Common_NewRecordFromPool_C00580(gptr<void>(0u), gptr<const void>(src), 1u).addr == 0u);
            GA2T_CHECK(f.returned(kAddr_Common_NewRecordFromPool_C00580 + 0x120u) && f.reg(2u) == 0u);
            GA2T_CHECK(rd(rec) == rec2 && rd(rec + 8) == 0xeeeeeeeeu);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT40PoolTests);
} // namespace tests
GA2_END_DISC_NS
