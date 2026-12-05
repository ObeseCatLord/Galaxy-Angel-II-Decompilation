// Art-free tests of Game_StepTwoTimersAndCounter (wave t7, compiled once per disc) against a model written from the instruction listings
// of the two code forms (zettai and mugen-2; mugen-1, eigou-1 and eigou-2). The random generator is the finished native's
// (state array at kData_RngState_7fd890); the model reads the same array to predict the values the calls return.
#include "ga2gen.h"

#include "ga2/data_addr_n5_c.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        uint32_t bitsOf(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float fromBits(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kT1 = 0x98, kT2 = 0x9C, kCnt = 0xA0, kHalf = 0x36;
#else
        constexpr uint32_t kT1 = 0xA4, kT2 = 0xA8, kCnt = 0xAC, kHalf = 0x42;
#endif

        struct State
        {
            uint32_t flags;
            float t1, t2;
            uint32_t cnt;
            int16_t half;
        };

        void testStep()
        {
            const uint32_t flagsList[] = {0u, 1u, 2u, 3u, 8u, 9u, 0x10u, 0x11u, 0x12u, 0x13u, 0x1bu, 0x80000000u, 0x80000001u};
            const float t1s[] = {0.0f, 0.05f, 0.09f, 0.2f, 1.9f, 2.0f, 2.5f, -3.0f};
            const float dts[] = {0.0f, 0.02f, 0.05f, 0.5f};
            const float t2s[] = {0.0f, 0.05f, 0.1f, 0.12f, 1.0f};
            const int16_t halves[] = {0, 1, 2, 3, 7, -1, -5, 100};
            const uint32_t cnts[] = {0u, 5u, 0x7fffffffu, 0xfffffff0u};
            int combos = 0;
            installArena();
            for (uint32_t flags : flagsList)
            {
                for (float t1 : t1s)
                {
                    for (float dt : dts)
                    {
                        for (float t2 : t2s)
                        {
                            const int16_t half = halves[(combos) % 8];
                            const uint32_t cnt = cnts[(combos / 3) % 4];
                            ++combos;
                            // the generator: state word 0 is the position, the words after it the values
                            const uint32_t st = kData_RngState_7fd890;
                            for (uint32_t i = 0; i < 0x210; ++i)
                                W32(st + 4 * i, 0x9e3779b1u * (i + 3u) + 0x7f4a7c15u);
                            const uint32_t k0 = 11 + static_cast<uint32_t>(combos % 40);
                            W32(st, k0);
                            uint32_t used = 0;
                            auto rnd = [&]() -> uint32_t { return R32(st + 4 * (k0 + used + 2u)) >> 1; };
                            // the object
                            std::memset(mem(kObj), 0, 0x100);
                            W32(kObj, flags);
                            W32(kObj + kT1, bitsOf(t1));
                            W32(kObj + kT2, bitsOf(t2));
                            W32(kObj + kCnt, cnt);
                            W16(kObj + kHalf, static_cast<uint16_t>(half));
                            // the model
                            float m1 = t1, m2 = t2;
                            uint32_t mc = cnt;
                            const float two = 2.0f;
                            auto restart = [&](uint32_t r) {
                                float x = static_cast<float>(static_cast<int32_t>(r));
                                x = x * fromBits(0x30000000u);
                                return fromBits(0xC0400000u) - x;
                            };
                            auto counterStep = [&]() {
                                const uint32_t r = rnd();
                                ++used;
                                const int32_t h = half;
                                const int32_t rem = static_cast<int32_t>(r) % h;
                                const uint32_t sum = mc + static_cast<uint32_t>(rem) + 1u;
                                mc = static_cast<uint32_t>(static_cast<int32_t>(sum) % (h + 1));
                            };
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
                            if (flags & 2u)
                            {
                                m1 = m1 + dt;
                                if (fromBits(0x3DCCCCCCu) <= m1)
                                    m1 = fromBits(0x3DCCCCCCu);
                            }
                            else
                            {
                                m1 = m1 + dt;
                                if (two < m1)
                                {
                                    m1 = restart(rnd());
                                    ++used;
                                }
                            }
                            if (!(flags & 1u))
                                mc = 0;
                            if (half >= 2 && (flags & 1u))
                            {
                                m2 = m2 + dt;
                                if (fromBits(0x3DEEEEEEu) <= m2)
                                {
                                    m2 = 0.0f;
                                    counterStep();
                                }
                            }
#else
                            {
                                float lim = 0.0f;
                                bool limited = false;
                                if (flags & 2u) { lim = fromBits(0x3DCCCCCCu); limited = true; }
                                else if (flags & 0x10u) { lim = fromBits(0x3D088888u); limited = true; }
                                m1 = m1 + dt;
                                if (limited)
                                {
                                    if (lim < m1)
                                        m1 = lim;
                                }
                                else if (two < m1)
                                {
                                    m1 = restart(rnd());
                                    ++used;
                                }
                                if ((flags & 9u) == 0)
                                    mc = 0;
                                if (!(flags & 8u) && half >= 2 && (flags & 1u))
                                {
                                    m2 = m2 + dt;
                                    if (fromBits(0x3DEEEEEEu) <= m2)
                                    {
                                        m2 = 0.0f;
                                        counterStep();
                                    }
                                }
                            }
#endif
                            Game_StepTwoTimersAndCounter(gptr<void>(kObj), dt);
                            GA2T_CHECK(bitsOf(fromBits(R32(kObj + kT1))) == bitsOf(m1));
                            GA2T_CHECK(R32(kObj + kT2) == bitsOf(m2));
                            GA2T_CHECK(R32(kObj + kCnt) == mc);
                            GA2T_CHECK(R32(kObj) == flags);
                            GA2T_CHECK(R32(st) == k0 + used);
                        }
                    }
                }
            }
        }
    } // namespace

    int runWt7Timers()
    {
        const int before = counters().failures;
        testStep();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt7Timers);
} // namespace tests
GA2_END_DISC_NS
