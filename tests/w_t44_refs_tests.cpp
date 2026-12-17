// Art-free tests of the wave t44 reference updates. Every function is run from a prepared state and compared with a model written from
// its instruction listing (the callees' documented effects: Common_ReplaceReference_C00617 stores the value at +0x28 of an object whose
// word +8 is zero and adds one to the word +0x18 of the value, Cg_SetBit30 sets or clears bit 30 of the word +0x10).
#include "ga2gen.h"

#include "ga2/ee.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kRegion = 0x00800000u;
        constexpr uint32_t kRegionSize = 0x00100000u;
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x100 apart
        constexpr uint32_t kVals = 0x00860000u; // referenced values, 0x100 apart
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t obj(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }
        uint32_t fbits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
        }
        // 32 objects (no reference held, a marker in the flag word) and 32 referenced values (counter word +0x18).
        void fillObjects()
        {
            for (uint32_t k = 0; k < 32; ++k)
            {
                W32(obj(k) + 0x10, 0x00000010u + k);
                W32(val(k) + 0x18, 5u + k);
            }
        }
        // Runs `model` on the prepared state, restores it and runs `run`; true when both leave the same bytes.
        bool sameAsModel(const std::function<void()> &model, const std::function<void()> &run, int *changed = nullptr)
        {
            const auto before = snap();
            model();
            const auto expected = snap();
            restore(before);
            run();
            const auto got = snap();
            if (changed)
            {
                *changed = 0;
                for (size_t i = 0; i < before.size(); ++i)
                    *changed += before[i] != expected[i];
            }
            return got == expected;
        }
        void repl(uint32_t o, uint32_t v)
        {
            if (o == 0 || R32(o + 8) != 0)
                return;
            W32(o + 0x28, v);
            if (v != 0)
                W32(v + 0x18, R32(v + 0x18) + 1u);
        }
        void bit30(uint32_t o, bool on)
        {
            if (o == 0)
                return;
            W32(o + 0x10, on ? (R32(o + 0x10) | 0x40000000u) : (R32(o + 0x10) & 0xBFFFFFFFu));
        }

        // C04153
        void testSlotReferences()
        {
            begin();
            struct Case
            {
                int32_t index;     // word +0xbc
                int32_t b4, b8;    // words +0xb4, +0xb8
                uint32_t flag;     // word +0xc4
                float f1, f2;      // floats +0xc8, +0xcc
                uint32_t present;  // bit k: the object word r+0x58+4k is set
            };
            const Case cases[] = {
                {0, 37, 12, 1, 1.0f, 2.0f, 31}, {1, -37, 12, 1, 3.0f, 2.0f, 31}, {2, 5, 3, 0, 1.0f, 2.0f, 31}, {0, 5, 3, 0, 3.0f, 2.0f, 31},
                {1, 99, 10, 1, 1.0f, 2.0f, 31}, {1, 99, 11, 1, 1.0f, 2.0f, 31}, {1, 99, 11, 0, 1.0f, 2.0f, 31}, {0, 99, 9, 1, 2.0f, 2.0f, 31},
                {0, 99, 10, 0, 5.0f, 2.0f, 31}, {2, -9, -1, 1, 1.0f, 2.0f, 31}, {2, -99, 0, 1, 1.0f, 2.0f, 31}, {0, 12, 13, 1, 1.0f, 2.0f, 0},
                {0, 12, 13, 1, 1.0f, 2.0f, 1}, {1, 12, 13, 1, 1.0f, 2.0f, 2}, {1, 12, 13, 1, 1.0f, 2.0f, 4}, {2, 12, 13, 0, 1.0f, 2.0f, 4},
                {2, 12, 13, 1, 1.0f, 2.0f, 8}, {0, 12, 13, 1, 1.0f, 2.0f, 16}, {0, -90, -2147483647 - 1, 1, 1.0f, 2.0f, 31},
                {1, 12, 2147483647, 1, 5.0f, 2.0f, 31},
            };
            for (const Case &c : cases)
            {
                std::memset(mem(kRegion), 0, kRegionSize);
                fillObjects();
                W32(kSelf + 0x48, 0x1234u);
                W32(kSelf + 0xBC, static_cast<uint32_t>(c.index));
                W32(kSelf + 0xB4, static_cast<uint32_t>(c.b4));
                W32(kSelf + 0xB8, static_cast<uint32_t>(c.b8));
                W32(kSelf + 0xC4, c.flag);
                W32(kSelf + 0xC8, fbits(c.f1));
                W32(kSelf + 0xCC, fbits(c.f2));
                for (uint32_t k = 0; k < 10; ++k)
                    W32(kSelf + 0x8C + 4 * k, val(k));
                // the values picked by negative remainders live before +0x8c
                for (uint32_t k = 1; k < 10; ++k)
                    W32(kSelf + 0x8C - 4 * k, val(10 + k));
                const uint32_t rec = kSelf + 4u + 28u * static_cast<uint32_t>(c.index);
                for (uint32_t k = 0; k < 5; ++k)
                    if (c.present >> k & 1u)
                        W32(rec + 0x58 + 4 * k, obj(k));
                int changed = 0;
                const bool same = sameAsModel(
                    [&] {
                        const auto pick = [&](int32_t i) { return R32(kSelf + 0x8C + 4u * static_cast<uint32_t>(i)); };
                        if (R32(rec + 0x58))
                            repl(R32(rec + 0x58), pick(c.b4 % 10));
                        if (R32(rec + 0x5C))
                            repl(R32(rec + 0x5C), pick(c.b4 / 10));
                        if (R32(rec + 0x60))
                        {
                            if (c.flag)
                                repl(R32(rec + 0x60), pick(static_cast<int32_t>(static_cast<uint32_t>(c.b8) - 1u) % 10));
                            bit30(R32(rec + 0x60), c.flag != 0);
                        }
                        if (R32(rec + 0x64))
                            repl(R32(rec + 0x64), pick(c.b8 % 10));
                        if (R32(rec + 0x68))
                        {
                            bool on;
                            if (c.f1 < c.f2)
                                on = c.flag != 0 && static_cast<int32_t>(static_cast<uint32_t>(c.b8) - 1u) >= 10;
                            else
                                on = c.b8 >= 10;
                            bit30(R32(rec + 0x68), on);
                        }
                    },
                    [&] { Game_UpdateSlotReferences_C04153(gptr<void>(kSelf)); }, &changed);
                GA2T_CHECK(same);
                GA2T_CHECK(c.present != 31u || changed > 0);
            }
        }
    } // namespace

    int runWT44RefsTests()
    {
        const int before = counters().failures;
        testSlotReferences();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT44RefsTests);
} // namespace tests
GA2_END_DISC_NS
