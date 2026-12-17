// Art-free tests of the wave t52 natives with a VU0 sequence (C02733) and the script record parser (C04188), compiled once per disc.
// C02733: the expected matrix comes from running the SDK routine on the normalised direction computed here step by step in single
// precision; the transposed rows and the translation row are computed from the rows the routine left. C04188: real text lines through
// the tokenizer and the integer scanner (character table and reentrancy structure seeded as in the t45 tests), expected record
// bytes written by hand from the listing.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"
#include "test_support.h"
#include "w_strtod_env.h"
#include "w_t36_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSp = 0x00F00000u;
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float bf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }
        void WF(uint32_t a, float f) { W32(a, fb(f)); }
        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
        }

#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        void testView()
        {
            begin();
            struct Case
            {
                float p[4], t[4], up[4];
            };
            const Case cases[] = {
                {{1.5f, -2.0f, 0.25f, 7.0f}, {4.0f, 3.0f, -1.25f, 9.0f}, {0.0f, 1.0f, 0.0f, 0.0f}},
                {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 5.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 0.0f}},
                {{-3.0f, 2.5f, 8.0f, 1.0f}, {-3.0f, -2.5f, 8.0f, 1.0f}, {1.0f, 0.0f, 0.0f, 0.0f}},
                {{2.0f, 2.0f, 2.0f, 1.0f}, {2.0f, 2.0f, 2.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 0.0f}}, // zero length: 1 / 0 gives the largest float
                {{100.0f, 50.0f, -25.0f, 1.0f}, {-60.0f, 10.0f, 33.0f, 1.0f}, {0.25f, 1.0f, 0.5f, 0.0f}},
            };
            const uint32_t self = 0x00800000u, expected = 0x00810000u, zd = 0x00811000u;
            for (const Case &c : cases)
            {
                std::memset(mem(self), 0, 0x400);
                std::memset(mem(expected), 0, 0x200);
                for (uint32_t i = 0; i < 0x1C0u / 4u; ++i)
                    W32(self + 0x20 + 4 * i, 0xEEEEEEEEu);
                for (uint32_t i = 0; i < 4; ++i)
                {
                    WF(self + 4 * i, c.p[i]);
                    WF(self + 0x1C0 + 4 * i, c.t[i]);
                    WF(self + 0x1B0 + 4 * i, c.up[i]);
                }
                // the normalised direction: d = target - position, |d|^2 = ((dx*dx + dy*dy) + dz*dz), q = 1 / sqrt(|.|)
                const float d[3] = {c.t[0] - c.p[0], c.t[1] - c.p[1], c.t[2] - c.p[2]};
                const float xx = d[0] * d[0], yy = d[1] * d[1], zz = d[2] * d[2];
                const float sum = (xx + yy) + zz;
                const float len = std::sqrt(std::fabs(sum));
                const float inv = len != 0.0f ? 1.0f / len : 3.402823466e+38f;
                for (uint32_t i = 0; i < 3; ++i)
                    WF(zd + 4 * i, d[i] * inv);
                W32(zd + 12, 0u);
                sceVu0CameraMatrix(gptr<float>(expected), gptr<float>(self), gptr<float>(zd), gptr<float>(self + 0x1B0));
                // the routine must leave the camera matrix of that direction at self + 0x20
                Game_BuildInverseView_C02733(gptr<void>(self));
                bool camera = true;
                for (uint32_t i = 0; i < 16; ++i)
                    camera = camera && R32(self + 0x20 + 4 * i) == R32(expected + 4 * i);
                GA2T_CHECK(camera);
                // the words behind the rows are untouched
                GA2T_CHECK(R32(self + 0xA0) == 0xEEEEEEEEu && R32(self + 0x100) == 0xEEEEEEEEu);
                float M[4][4];
                for (uint32_t r = 0; r < 4; ++r)
                    for (uint32_t k = 0; k < 4; ++k)
                        M[r][k] = bf(R32(self + 0x20 + 0x10 * r + 4 * k));
                // rows 0x60 .. 0x80: the transposed 3x3 part with w = 0
                for (uint32_t i = 0; i < 3; ++i)
                {
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 0) == fb(M[0][i]));
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 4) == fb(M[1][i]));
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 8) == fb(M[2][i]));
                    GA2T_CHECK(R32(self + 0x60 + 0x10 * i + 12) == 0u);
                }
                // row 0x90: 0 - ((row0[k] * Tx + row1[k] * Ty) + row2[k] * Tz) for k = x, y, z; w = M[3][3]
                const float T[3] = {M[3][0], M[3][1], M[3][2]};
                for (uint32_t k = 0; k < 3; ++k)
                {
                    const float nr0 = bf(R32(self + 0x60 + 4 * k)), nr1 = bf(R32(self + 0x70 + 4 * k)), nr2 = bf(R32(self + 0x80 + 4 * k));
                    float acc = nr0 * T[0];
                    acc = acc + nr1 * T[1];
                    const float v = acc + nr2 * T[2];
                    GA2T_CHECK(R32(self + 0x90 + 4 * k) == fb(0.0f - v));
                }
                GA2T_CHECK(R32(self + 0x9C) == fb(M[3][3]));
                // the registers the original leaves: vf5 = the translation row, vf6 .. vf8 = the new rows
                float lanes[4];
                const auto vf = [&](unsigned n, unsigned lane) {
                    _mm_storeu_ps(lanes, ::ga2::g_env.ctx->vu0_vf[n]);
                    return fb(lanes[lane]);
                };
                for (uint32_t k = 0; k < 4; ++k)
                {
                    GA2T_CHECK(vf(5, k) == fb(M[3][k]));
                    GA2T_CHECK(vf(6, k) == R32(self + 0x60 + 4 * k));
                    GA2T_CHECK(vf(7, k) == R32(self + 0x70 + 4 * k));
                    GA2T_CHECK(vf(8, k) == R32(self + 0x80 + 4 * k));
                    GA2T_CHECK(vf(4, k) == R32(self + 0x90 + 4 * k));
                }
                GA2T_CHECK(vf(9, 0) == 0u && vf(9, 1) == 0u && vf(9, 2) == 0u && vf(9, 3) == fb(M[3][3]));
            }
        }
#endif

        // ------------------------------------------------------------------------------------------------ C04188
        constexpr uint32_t kText = 0x00C40000u, kRec = 0x00C41000u, kCursor = 0x00C41100u;

        struct Result
        {
            int32_t ret;
            uint8_t rec[0x40];
            int32_t cursor;
        };
        Result parse(const std::string &text, bool withRecord, int32_t cursor)
        {
            std::memset(mem(kText), 0, 0x200);
            std::memcpy(mem(kText), text.c_str(), text.size() + 1);
            std::memset(mem(kRec), 0xEE, 0x40);
            W32(kCursor, static_cast<uint32_t>(cursor));
            Result r{};
            r.ret = Game_ParseScriptRecord_C04188(gptr<char>(kText), gptr<void>(withRecord ? kRec : 0u), gptr<int32_t>(kCursor));
            std::memcpy(r.rec, mem(kRec), 0x40);
            r.cursor = static_cast<int32_t>(R32(kCursor));
            return r;
        }
        uint16_t half(const Result &r, uint32_t off) { return static_cast<uint16_t>(r.rec[off] | (r.rec[off + 1] << 8)); }
        bool untouched(const Result &r, uint32_t from, uint32_t to)
        {
            for (uint32_t i = from; i < to; ++i)
                if (r.rec[i] != 0xEE)
                    return false;
            return true;
        }

        void testRecord()
        {
            begin();
            // the character table (entry c + 1 for character c) and the reentrancy structure the number scanner uses
            uint8_t *table = mem(kData_CtypeTable - 1);
            for (int c = 9; c <= 13; ++c)
                table[1 + c] = 0x28;
            table[1 + ' '] = 0x88;
            for (int c = '0'; c <= '9'; ++c)
                table[1 + c] = 0x04;
            const uint32_t reent = 0x00500000u;
            W32(kData_ReentVar, reent);
            W32(reent, 0u);
            // Libc_strtol (through C04187) runs its guest body and charges scheduler time: serve it inside a runtime
            strtodenv::seedDivisionTables();
            ::t36test::RuntimeScope scope(*::ga2::g_env.ctx);

            // relative, positive sign: the word at the cursor grows by 5
            Result r = parse("abc 7 L 300 +5", true, 100);
            GA2T_CHECK(r.ret == 1);
            GA2T_CHECK(r.rec[0] == 'a' && r.rec[1] == 'b' && r.rec[2] == 'c' && r.rec[3] == 0xEE); // exactly the token length is copied
            GA2T_CHECK(r.rec[0x23] == 0 && r.rec[0x24] == 7 && r.rec[0x25] == 0 && half(r, 0x26) == 300 && half(r, 0x28) == 105);
            GA2T_CHECK(r.cursor == 105);
            // the mode letters C and R, a negative number is relative
            r = parse("abc 7 C 300 -5", true, 100);
            GA2T_CHECK(r.ret == 1 && r.rec[0x25] == 1 && half(r, 0x28) == 95 && r.cursor == 95);
            r = parse("abc 7 R 300 -5", true, -2);
            GA2T_CHECK(r.ret == 1 && r.rec[0x25] == 2 && half(r, 0x28) == static_cast<uint16_t>(-7) && r.cursor == -7);
            // absolute value: the halfword is stored and the cursor word becomes its sign extension
            r = parse("abc 7 L 300 40", true, 100);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 40 && r.cursor == 40);
            r = parse("abc 7 L 300 40000", true, 100);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 40000 && r.cursor == -25536);
            r = parse("abc 7 L 300 70000", true, 100);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 4464 && r.cursor == 4464);
            r = parse("abc 7 L 300 0", true, 100);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 0 && r.cursor == 0);
            // the cursor sum is cut to a halfword too
            r = parse("abc 7 L 300 +70000", true, 100);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == static_cast<uint16_t>(70100) && r.cursor == static_cast<int16_t>(70100));
            // the first integer: low byte; the second: low halfword
            r = parse("abc 263 L 65537 1", true, 0);
            GA2T_CHECK(r.ret == 1 && r.rec[0x24] == 7 && half(r, 0x26) == 1);
            // the third integer missing: the halfword at the cursor goes to +0x28 and the cursor is left alone
            r = parse("abc 7 L 300", true, 0x12345678);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 0x5678 && r.cursor == 0x12345678);
            r = parse("abc 7 L 300 xyz", true, 0x00018001);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 0x8001 && r.cursor == 0x00018001);
            r = parse("abc 7 L 300 ; 5", true, 9);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 9 && r.cursor == 9);
            // the name token: quoted with a blank, at most 0x24 bytes, the byte +0x23 cleared
            r = parse("\"a b\" 7 L 300 1", true, 0);
            GA2T_CHECK(r.ret == 1 && r.rec[0] == 'a' && r.rec[1] == ' ' && r.rec[2] == 'b' && r.rec[3] == 0xEE);
            for (uint32_t len : {35u, 36u, 37u, 50u})
            {
                const std::string name(len, 'n');
                r = parse(name + " 7 L 300 1", true, 0);
                const uint32_t copied = len < 37u ? len : 0x24u; // 0x24 bytes cover +0x23, which is cleared afterwards
                const uint32_t kept = copied < 0x23u ? copied : 0x23u;
                GA2T_CHECK(r.ret == 1 && untouched(r, kept, 0x23) && r.rec[kept - 1] == 'n' && r.rec[0] == 'n' && r.rec[0x23] == 0);
            }
            // tokens after a failing one: nothing more is stored
            r = parse("abc 7 X 300 5", true, 0);
            GA2T_CHECK(r.ret == 0 && r.rec[0x24] == 7 && r.rec[0x25] == 0xEE && untouched(r, 0, 0x23) && untouched(r, 0x26, 0x40));
            r = parse("abc x L 1 1", true, 0); // no digits: the second token is "x", not a mode letter
            GA2T_CHECK(r.ret == 0 && untouched(r, 0, 0x40));
            r = parse("abc 7 L", true, 0);
            GA2T_CHECK(r.ret == 0 && r.rec[0x24] == 7 && r.rec[0x25] == 0 && untouched(r, 0x26, 0x40) && untouched(r, 0, 0x23));
            r = parse("abc 7", true, 0);
            GA2T_CHECK(r.ret == 0 && r.rec[0x24] == 7 && untouched(r, 0, 0x24) && untouched(r, 0x25, 0x40));
            r = parse("abc", true, 0);
            GA2T_CHECK(r.ret == 0 && untouched(r, 0, 0x40));
            r = parse("", true, 0);
            GA2T_CHECK(r.ret == 0 && untouched(r, 0, 0x40));
            r = parse("   ; abc 7 L 3 4", true, 0);
            GA2T_CHECK(r.ret == 0 && untouched(r, 0, 0x40));
            r = parse("abc 7 L 300 5 trailing", true, 3);
            GA2T_CHECK(r.ret == 1 && half(r, 0x28) == 5 && r.cursor == 5);
            // no record: only the tokens are walked, nothing is stored and the cursor word stays
            r = parse("abc 7 L 300 +5", false, 100);
            GA2T_CHECK(r.ret == 1 && untouched(r, 0, 0x40) && r.cursor == 100);
            r = parse("abc 7 X 300 5", false, 100); // the mode letter is only examined when there is a record
            GA2T_CHECK(r.ret == 1 && untouched(r, 0, 0x40) && r.cursor == 100);
            r = parse("abc 7 L 300", false, 100);
            GA2T_CHECK(r.ret == 1 && untouched(r, 0, 0x40) && r.cursor == 100);
        }
    } // namespace

    int runWT52Vu()
    {
        begin();
        const int before = counters().failures;
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        testView();
#endif
        testRecord();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT52Vu);
} // namespace tests
GA2_END_DISC_NS
