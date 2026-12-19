// t117: art-free test of C02141 (Game_RandomSpreadDirection_C02141, src/game/w_t117_aim.cpp; mugen-1, eigou-1 and eigou-2 only). The two
// vtable callees (C02176, C02178) run for real against one stub handler in the test function table (the child object's slot +0x78) that
// returns the pointers of the two quadwords. The model applies the listing's steps in order with host single floats (the quaternion and
// matrix callees are the oracle for their part; their own tests cover them); the normalisation is the listing's vmul / vaddy / vaddz /
// vsqrt / vdiv / vmulq sequence written out per lane; the random word comes from the generator state the way its listing takes it
// (counter word, the word two further on, shifted right by one). Each case runs as a guest entry (f12 = x, f13 = y, through the real
// call-in thunk) and as a C++ call; the frame words, the output quadword and the random state are compared bit for bit.
#include "ga2gen.h"

#include <cstdio>

#include "ga2/data_addr_n5_c.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "w_t112_support.h"

#include <bit>
#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t112test;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kChildOffset = 0x764u, kDivisorOffset = 0x278u;
#else
        constexpr uint32_t kChildOffset = 0x684u, kDivisorOffset = 0x26Cu;
#endif
        constexpr uint32_t kObj = 0x00900400u, kChild = 0x00901000u, kTable = 0x00901400u, kP1 = 0x00902000u, kP2 = 0x00902100u,
                           kOut = 0x00903000u, kModel = 0x00940000u;
        uint32_t bitsOf(float v) { return std::bit_cast<uint32_t>(v); }
        float floatOf(uint32_t b) { return std::bit_cast<float>(b); }

        struct Lcg
        {
            uint32_t s;
            uint32_t next()
            {
                s = s * 1664525u + 1013904223u;
                return s >> 8;
            }
            float unit() { return static_cast<float>(next() & 0xffffu) / 65536.0f; }
            float range(float lo, float hi) { return lo + (hi - lo) * unit(); }
        };

        struct Vec4
        {
            float v[4];
        };
        // vmul.xyz, vaddy.x, vaddz.x, vsqrt (root of the magnitude), vdiv 1.0f / length (zero: the largest float), vmulq.xyz, w = 0
        Vec4 normalised(Vec4 a)
        {
            float sq = a.v[0] * a.v[0];
            sq = sq + a.v[1] * a.v[1];
            sq = sq + a.v[2] * a.v[2];
            const float length = std::sqrt(std::fabs(sq));
            const float q = ::ga2::vu0::div(1.0f, length);
            return Vec4{{a.v[0] * q, a.v[1] * q, a.v[2] * q, 0.0f}};
        }
        // vmulax / vmadday / vmaddaz / vmaddw: vec times the four rows of the matrix at `matrix` (lane by lane, each product and sum rounded)
        Vec4 rotate(Vec4 a, uint32_t matrix)
        {
            Vec4 out{};
            for (unsigned lane = 0; lane < 4u; ++lane)
            {
                float acc = floatOf(get32(matrix + lane * 4u)) * a.v[0];
                acc = acc + floatOf(get32(matrix + 0x10u + lane * 4u)) * a.v[1];
                acc = acc + floatOf(get32(matrix + 0x20u + lane * 4u)) * a.v[2];
                out.v[lane] = acc + floatOf(get32(matrix + 0x30u + lane * 4u)) * a.v[3];
            }
            return out;
        }
        void storeVec(uint32_t at, Vec4 a)
        {
            for (unsigned lane = 0; lane < 4u; ++lane)
                put32(at + 4u * lane, bitsOf(a.v[lane]));
        }
        Vec4 loadVec(uint32_t at)
        {
            Vec4 a{};
            for (unsigned lane = 0; lane < 4u; ++lane)
                a.v[lane] = floatOf(get32(at + 4u * lane));
            return a;
        }

        void runCase(bool guest, Lcg &rng)
        {
            Fixture f(1);
            GA2T_CHECK(f.ready());
            if (!f.ready())
                return;
            // the object: child at +kChildOffset, its table's slot +0x78 (adjustment 0, handler at +4)
            for (uint32_t offset = 0; offset < 0x800u; offset += 4u)
                put32(kObj + offset, 0x31310000u + offset);
            put32(kObj + kChildOffset, kChild);
            put32(kChild, kTable);
            put16(kTable + 0x78u, 0u);
            put32(kTable + 0x7Cu, stubAddress(0));
            const float divisor = rng.range(0.5f, 4.0f);
            const float multiplier = rng.range(-2.0f, 2.0f);
            put32(kObj + kDivisorOffset, bitsOf(divisor));
            put32(kObj + 0x1B8u, bitsOf(multiplier));
            Vec4 v1{{rng.range(-3, 3), rng.range(-3, 3), rng.range(-3, 3), rng.range(-3, 3)}};
            Vec4 v2{{rng.range(-3, 3), rng.range(-3, 3), rng.range(-3, 3), rng.range(-3, 3)}};
            v1.v[rng.next() % 3u] += 1.5f; // not the zero vector
            v2.v[rng.next() % 3u] -= 1.5f;
            storeVec(kP1, v1);
            storeVec(kP2 + 0x20u, v2);
            g_stubs[0].results = {kP1, kP2};
            const float x = rng.range(-4.0f, 4.0f), y = rng.range(-4.0f, 4.0f);
            // the generator state: counter 5, the result is the word two on, shifted right by one
            const uint32_t st = kData_RngState_7fd890;
            for (uint32_t i = 0; i < 0x210u; ++i)
                put32(st + 4u * i, rng.next() * 256u + i);
            put32(st, 5u);
            const uint32_t word = get32(st + 4u * 7u) >> 1;
            const float f20 = floatOf(0x41234567u), f21 = floatOf(0x42345678u);
            f.ctx.f[20] = f20;
            f.ctx.f[21] = f21;
            // ------------------------------------------------------------ the model, in the listing's order
            float a0 = Libc_Atan2fWrapper_C05484(y, x);
            float t = ::ga2::fdivS(a0, divisor);
            t = t * multiplier;
            float xr = x - t;
            if (!(0.0f < xr))
                xr = 0.0f;
            const float angle2 = Libc_Atan2fWrapper_C05484(y, xr);
            const Vec4 m1 = normalised(v1), m2 = normalised(v2);
            const float scale = floatOf(0x4EFFFFFFu), pi = floatOf(0x40490FDAu);
            float turn = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(word)), scale);
            turn = turn * pi;
            turn = turn + turn;
            const uint32_t mq = kModel, mm = kModel + 0x10u;
            // the axis memory: m2 (w = 0) at +0x100 for the first turn
            storeVec(kModel + 0x100u, m2);
            Axl_QuatIdentity(gptr<float>(mq));
            Axl_AxisAngleToQuat(gptr<float>(mq), gptr<float>(kModel + 0x100u), turn);
            Axl_QuatToMatrix(gptr<float>(mm), gptr<float>(mq));
            Vec4 turned = m1;
            turned.v[3] = 0.0f; // sw zero, 0xC(sp)
            turned = rotate(turned, mm);
            storeVec(kModel + 0x120u, turned);
            Axl_QuatIdentity(gptr<float>(mq));
            Axl_AxisAngleToQuat(gptr<float>(mq), gptr<float>(kModel + 0x120u), angle2);
            Axl_QuatToMatrix(gptr<float>(mm), gptr<float>(mq));
            Vec4 second = m2;
            second.v[3] = 0.0f; // sw zero, 0x1C(sp)
            const Vec4 expected = normalised(rotate(second, mm));
            // ------------------------------------------------------------ the run
            set(f.ctx, 4u, kObj);
            set(f.ctx, 5u, kOut);
            for (uint32_t k = 0; k < 16u; k += 4u)
                put32(kOut + k, 0xdeadbeefu);
            if (guest)
            {
                f.ctx.f[12] = x;
                f.ctx.f[13] = y;
                f.ctx.pc = kAddr_Game_RandomSpreadDirection_C02141;
                ::ga2::abi::callin<&Game_RandomSpreadDirection_C02141, 0u>(::ga2::g_arena, &f.ctx, &f.runtime());
                GA2T_CHECK(f.ctx.pc == static_cast<uint32_t>(kReturn));
            }
            else
            {
                f.ctx.pc = 0x00400100u;
                Game_RandomSpreadDirection_C02141(gptr<void>(kObj), gptr<void>(kOut), x, y);
            }
            for (unsigned lane = 0; lane < 4u; ++lane)
                GA2T_CHECK(get32(kOut + 4u * lane) == bitsOf(expected.v[lane]));
            // the random state: the counter advanced by one, the words untouched
            GA2T_CHECK(get32(st) == 6u);
            // the two vtable calls: the child's adjusted this, then the same again
            GA2T_CHECK(g_stubs[0].seen.size() == 2u);
            // the frame: v1' at +0 (w 0), v2 at +0x10 (w 0), the last quaternion at +0x20, the matrix at +0x30
            const uint32_t sp = kStack - 0xB0u;
            const Vec4 frameV1 = loadVec(sp);
            for (unsigned lane = 0; lane < 4u; ++lane)
                GA2T_CHECK(bitsOf(frameV1.v[lane]) == bitsOf(turned.v[lane]));
            for (unsigned lane = 0; lane < 4u; ++lane)
                GA2T_CHECK(get32(sp + 0x10u + 4u * lane) == bitsOf(second.v[lane]));
            for (unsigned word32 = 0; word32 < 4u; ++word32)
                GA2T_CHECK(get32(sp + 0x20u + 4u * word32) == get32(mq + 4u * word32));
            for (unsigned word32 = 0; word32 < 16u; ++word32)
                GA2T_CHECK(get32(sp + 0x30u + 4u * word32) == get32(mm + 4u * word32));
            // saved registers: s0 +0x70, s1 +0x78, s2 +0x80, s3 +0x88, ra +0x90 and f20 +0x98, f21 +0xa0
            GA2T_CHECK(ld64(sp + 0x70u) == kJunk + 16u && ld64(sp + 0x78u) == kJunk + 17u && ld64(sp + 0x80u) == kJunk + 18u);
            GA2T_CHECK(ld64(sp + 0x88u) == kJunk + 19u && ld64(sp + 0x90u) == kReturn);
            GA2T_CHECK(get32(sp + 0x98u) == bitsOf(f20) && get32(sp + 0xA0u) == bitsOf(f21));
            GA2T_CHECK(bitsOf(f.ctx.f[20]) == bitsOf(f20) && bitsOf(f.ctx.f[21]) == bitsOf(f21));
            GA2T_CHECK(get(f.ctx, 29u) == kStack && get(f.ctx, 31u) == kReturn);
        }
    }

    int runW117RandomSpread()
    {
        const int before = counters().failures;
        const int checksBefore = counters().checks;
        for (const bool guest : {true, false})
        {
            Lcg rng{0x2141u + (guest ? 1u : 0u)};
            for (unsigned k = 0; k < 24u; ++k)
                runCase(guest, rng);
        }
        std::printf("[t117] %s %s: %d checks\n", GA2_DISC_NAME, __func__, counters().checks - checksBefore);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW117RandomSpread);
#endif
}
GA2_END_DISC_NS
