// Art-free test of the wave t103 native C03866 (src/game/w_t103_camera.cpp). The model below is the listing's arithmetic in the
// listing's order on host single floats (-ffp-contract=off); the rotation matrix comes from the real sceVu0RotMatrixZ / X / Y called
// on a scratch buffer (their own tests cover them), Axl_Cos is the real native. Floats are compared bit for bit.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t103.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        float F(uint32_t bits) { float f; std::memcpy(&f, &bits, 4); return f; }
        uint32_t B(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        constexpr uint32_t kSelf = 0x00800000u, kTable = 0x00810000u, kSlots = 0x00811000u, kGens = 0x00812000u, kNodes = 0x00813000u,
                           kScratch = 0x00840000u;
        uint32_t node(uint32_t k) { return kNodes + 0x400u * k; }
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        void buildTable()
        {
            W32(kTable + 4, kSlots);
            W32(kTable + 8, kSlots + 16u);
            W32(kTable + 0x14, kGens);
            for (uint32_t k = 0; k < 4; ++k)
            {
                W32(kSlots + 4u * k, node(k));
                W32(kGens + 4u * k, 0x10u + k);
            }
            W32(kData_Word_2b64c0_t103, kTable);
        }
        float rnd(Rng &rng, float range) { return (static_cast<float>(rng.below(2000001)) / 1000000.0f - 1.0f) * range; }

        struct Result
        {
            float follow[3];       // +0x110, +0x114, +0x118
            uint32_t word124;
            float out[4];          // +0 .. +0xC
            float rows[4][4];      // the matrix at +0xD0
            ::ga2::vu0::Vec vf[10];
            ::ga2::vu0::Vec acc;
        };

        // The listing's arithmetic. `p` the node position, `f` the follow position, `word` the word +0x124.
        void model(const float p[3], const float f[3], uint32_t word, uint64_t snapReg, float w11c, Result &r)
        {
            const float dist = ::ga2::fdivS(F(0x41B80000u), Axl_Cos(F(0x3EC4980Cu)));
            const float tenth = F(0x3DCCCCCCu);
            float x = f[0], y = f[1], z = f[2];
            uint32_t w = word;
            const bool direct = (word == 0) || snapReg != 0;
            if (direct)
            {
                x = p[0];
                z = p[2];
            }
            else
            {
                x = x + (p[0] - x) * tenth;
                z = z + (p[2] - z) * tenth;
                const float dx = p[0] - x, dz = p[2] - z;
                if ((dx * dx) + (dz * dz) < F(0x38D1B717u))
                {
                    x = p[0];
                    z = p[2];
                    w = 0;
                }
            }
            if (snapReg != 0)
                y = p[1];
            else
            {
                y = y + (p[1] - y) * tenth;
                if (std::fabs(y - p[1]) < F(0x3C23D70Au))
                    y = p[1];
            }
            r.follow[0] = x;
            r.follow[1] = y;
            r.follow[2] = z;
            r.word124 = w;
            // matrix: identity * Rz(0) then Rx(-1.1866) then Ry(0) through the real callees on a scratch buffer
            const float one = 1.0f, zero = 0.0f;
            const float ident[16] = {one, zero, zero, zero, zero, one, zero, zero, zero, zero, one, zero, zero, zero, zero, one};
            // vf7 = (1,0,0,0) is the first row, vf6 the second, vf5 the third, vf4 the fourth: row 0 at +0, row 3 at +0x30
            std::memcpy(mem(kScratch), ident, sizeof ident);
            sceVu0RotMatrixZ(gptr<float>(kScratch), gptr<float>(kScratch), F(0));
            sceVu0RotMatrixX(gptr<float>(kScratch), gptr<float>(kScratch), F(0xBF97E9D7u));
            sceVu0RotMatrixY(gptr<float>(kScratch), gptr<float>(kScratch), F(0));
            std::memcpy(r.rows, mem(kScratch), 64);
            const float v[4] = {zero, zero, -dist, one};
            float acc3[4];
            for (int l = 0; l < 4; ++l)
            {
                float a = r.rows[0][l] * v[0];
                a = a + r.rows[1][l] * v[1];
                a = a + r.rows[2][l] * v[2];
                acc3[l] = a;
                r.out[l] = a + r.rows[3][l] * v[3];
            }
            float res[4];
            for (int l = 0; l < 4; ++l)
                res[l] = r.out[l];
            const float pos[4] = {x, y, z, w11c};
            for (int l = 0; l < 3; ++l)
                r.out[l] = pos[l] + res[l];
            r.out[3] = w11c;
            r.vf[4] = _mm_setr_ps(r.out[0], r.out[1], r.out[2], r.out[3]);
            r.vf[5] = _mm_setr_ps(res[0], res[1], res[2], res[3]);
            r.vf[6] = _mm_setr_ps(r.rows[2][0], r.rows[2][1], r.rows[2][2], r.rows[2][3]);
            r.vf[7] = _mm_setr_ps(r.rows[3][0], r.rows[3][1], r.rows[3][2], r.rows[3][3]);
            r.vf[8] = _mm_setr_ps(v[0], v[1], v[2], v[3]);
            r.vf[9] = r.vf[5];
            r.acc = _mm_setr_ps(acc3[0], acc3[1], acc3[2], acc3[3]);
        }
        bool sameBits(::ga2::vu0::Vec a, ::ga2::vu0::Vec b)
        {
            uint32_t x[4], y[4];
            std::memcpy(x, &a, 16);
            std::memcpy(y, &b, 16);
            return std::memcmp(x, y, 16) == 0;
        }
    } // namespace

    int runW103FollowNode()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        Rng rng(0xC03866u);
        for (unsigned round = 0; round < 600; ++round)
        {
            env.reseed();
            buildTable();
            const uint32_t kind = rng.below(6);
            float p[3] = {rnd(rng, 100.0f), rnd(rng, 100.0f), rnd(rng, 100.0f)};
            float f[3] = {rnd(rng, 100.0f), rnd(rng, 100.0f), rnd(rng, 100.0f)};
            if (kind == 1) // x / z almost at the node: the convergence test fires
            {
                f[0] = p[0] + rnd(rng, 0.005f);
                f[2] = p[2] + rnd(rng, 0.005f);
            }
            if (kind == 2) // y almost at the node
                f[1] = p[1] + rnd(rng, 0.05f);
            if (kind == 3) // everything at the node
            {
                f[0] = p[0];
                f[1] = p[1];
                f[2] = p[2];
            }
            static const uint32_t words[] = {0u, 1u, 0xFFFFFFFBu, 0x80000000u};
            const uint32_t word = words[rng.below(4)];
            static const uint64_t snaps[] = {0ull, 1ull, 0x100000000ull, 0xFFFFFFFF00000000ull, 0x8000000000000000ull};
            const uint64_t snapReg = snaps[rng.below(5)];
            const float w11c = rnd(rng, 10.0f);
            const bool resolved = kind != 5;
            for (int l = 0; l < 3; ++l)
            {
                W32(node(1) + 0x50u + 4u * l, B(p[l]));
                W32(kSelf + 0x110u + 4u * l, B(f[l]));
            }
            W32(kSelf + 0x11C, B(w11c));
            W32(kSelf + 0x124, word);
            W32(kSelf + 0x120, resolved ? handleOf(1) : 0u);
            for (uint32_t o = 0xD0; o < 0x110; o += 4)
                W32(kSelf + o, 0x5A5A5A5Au);
            W32(kSelf + 0x10, 0x11111111u);
            W32(kSelf + 0x14, 0x22222222u);
            W32(kSelf + 0x18, 0x33333333u);
            Result expected{};
            if (resolved)
            {
                // the scratch buffer is outside the compared region: build the model first, then restore the VU0 state it disturbed
                model(p, f, word, snapReg, w11c, expected);
                for (unsigned i = 0; i < 10; ++i)
                    ::ga2::vu0::set(i, i == 0 ? _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f) : _mm_setzero_ps());
                ::ga2::vu0::setAcc(_mm_setzero_ps());
            }
            const auto nodeImage = snap(node(1), 0x100);
            Game_FollowRaHandleNode_C03866(gptr<void>(kSelf), snapReg);
            GA2T_CHECK(R32(kSelf + 0x14) == 0u && R32(kSelf + 0x18) == 0u && R32(kSelf + 0x10) == 0xBF97E9D7u);
            GA2T_CHECK(snap(node(1), 0x100) == nodeImage);
            GA2T_CHECK(R32(kData_Word_2b64c0_t103) == kTable);
            if (!resolved)
            {
                // no node: nothing but the angle words changes
                for (int l = 0; l < 3; ++l)
                    GA2T_CHECK(R32(kSelf + 0x110u + 4u * l) == B(f[l]));
                GA2T_CHECK(R32(kSelf + 0x124) == word);
                GA2T_CHECK(R32(kSelf + 0xD0) == 0x5A5A5A5Au && R32(kSelf + 0x0) == 0u);
                continue;
            }
            for (int l = 0; l < 3; ++l)
                GA2T_CHECK(R32(kSelf + 0x110u + 4u * l) == B(expected.follow[l]));
            GA2T_CHECK(R32(kSelf + 0x11C) == B(w11c));
            GA2T_CHECK(R32(kSelf + 0x124) == expected.word124);
            for (int l = 0; l < 4; ++l)
                GA2T_CHECK(R32(kSelf + 4u * l) == B(expected.out[l]));
            for (int row = 0; row < 4; ++row)
                for (int l = 0; l < 4; ++l)
                    GA2T_CHECK(R32(kSelf + 0xD0u + 16u * row + 4u * l) == B(expected.rows[row][l]));
            for (unsigned i = 4; i < 10; ++i)
                GA2T_CHECK(sameBits(::ga2::vu0::reg(i), expected.vf[i]));
            GA2T_CHECK(sameBits(::ga2::vu0::acc(), expected.acc));
        }
        // an empty table word: the table is created from the default heap (C00059(0x144c), C00077) and nothing resolves
        env.reseed();
        W32(kSelf + 0x120, handleOf(1));
        Game_FollowRaHandleNode_C03866(gptr<void>(kSelf), 0u);
        const uint32_t block = R32(kData_Word_2b64c0_t103);
        const auto heap = t57env::heapImage57();
        const auto image = snap(block, 0x144C);
        env.reseed();
        const gptr<void> modelBlock = C00059(0x144Cu);
        Common_InitRaHandleTables_C00077(modelBlock);
        W32(kData_Word_2b64c0_t103, modelBlock.addr); // the word sits inside the heap image window
        GA2T_CHECK(modelBlock.addr == block);
        GA2T_CHECK(t57env::heapImage57() == heap);
        GA2T_CHECK(snap(block, 0x144C) == image);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW103FollowNode);
} // namespace tests
GA2_END_DISC_NS
