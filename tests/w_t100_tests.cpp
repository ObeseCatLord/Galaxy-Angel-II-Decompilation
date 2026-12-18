// Art-free tests of the wave t100 natives (compiled once per disc): the omake page slots C01173 (eigou-1) and C01164, the static
// destruction stub C01253, the pool initialiser stub C00845 (a0 == 0 path), the slot header reset C01620, the seeker C02888 and the
// camera matrix wrapper C00769. Expected values come from the instruction listings (dossiers) and the documented effects of the
// callees (Common_ReplaceReference_C00617 stores the value at +0x28 of an object whose word +8 is zero and adds one to the word
// +0x18 of the value; Cg_SetBit30 sets or clears bit 30 of the word +0x10; Cg_SetColorBytes stores the colour word at +0x38); the
// callees run for real on the same memory image. The per-disc numbers are the listings' constants, not the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t9.h"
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
        constexpr uint32_t kRegion = 0x00800000u, kRegionSize = 0x00100000u, kSelf = 0x00800000u, kObjs = 0x00840000u, kVals = 0x00860000u;
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t obj(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }
        constexpr uint32_t L100(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }

        struct CtxGuard
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            c.pc = 0x00400100u; // not an entry: C++ calls
        }
        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }
        // 32 objects (kind 0, no reference held, a marker in the flag word) and 32 referenced values (counter word +0x18).
        void fillObjects()
        {
            for (uint32_t k = 0; k < 32; ++k)
            {
                W32(obj(k) + 0x10, 0x00000010u + k);
                W32(val(k) + 0x18, 5u + k);
            }
        }
        // Runs `model` on the prepared state, restores it and runs `run`; true when both leave the same bytes (`changed`: bytes the
        // model changed).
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
    } // namespace

#if GA2_DISC_IS(EIGOU_1)
    // ---------------------------------------------------------------------------------------------------- C01173
    // The slot only runs Game_UpdateReferencesAndColors_C01109 on self (listing of C01109, eigou-1): the model below is that one.
    int runWT100OmakeChapterSelectVfn6()
    {
        const int before = counters().failures;
        begin();
        for (uint32_t flag : {0u, 5u})
            for (uint32_t sel : {1u, 3u})
            {
                std::memset(mem(kRegion), 0, kRegionSize);
                fillObjects();
                W32(kSelf + 4, 0x2222u);
                W32(kSelf + 0x98, 1u);
                W32(kSelf + 0x9C, 0u);
                W32(kSelf + 0x94, sel);
                W32(kSelf + 0x28, obj(0));
                W32(kSelf + 0x2C, obj(1));
                W32(kSelf + 0x30, obj(2));
                W32(kSelf + 0x40, obj(3));
                W32(kSelf + 0x44, obj(4));
                for (uint32_t k = 0; k < 3; ++k)
                    W32(kSelf + 0x1C + 4 * k, obj(8 + k));
                for (uint32_t k = 0; k < 6; ++k)
                    W32(kSelf + 0x4C + 4 * k, val(k));
                W32(kSelf + 0x64, val(6));
                W32(kSelf + 0x68, val(7));
                W32(kSelf + 0x7C, val(8));
                W32(kSelf + 0x80, val(9));
                W32(kSelf + 0xB64, flag);
                W32(kSelf + 0xB68, obj(12));
                W32(kSelf + 0xB6C, obj(13));
                W32(kSelf + 0xB70, val(10));
                W32(kSelf + 0xB74, val(11));
                int changed = 0;
                const bool same = sameAsModel(
                    [&] {
                        for (uint32_t pass = 0; pass < 2; ++pass)
                        {
                            repl(R32(kSelf + 0x28 + 0x18 * pass), R32(kSelf + 0x64 + 4 * R32(kSelf + 0x98)));
                            repl(R32(kSelf + 0x2C + 0x18 * pass), R32(kSelf + 0x7C + 4 * R32(kSelf + 0x9C)));
                        }
                        for (uint32_t j = 0; j < 3; ++j)
                        {
                            const uint32_t hit = R32(kSelf + 0x94) == j ? 1u : 0u;
                            repl(R32(kSelf + 0x1C + 4 * j), R32(kSelf + 0x4C + 4 * (2 * j + hit)));
                            const uint32_t color = ((hit != 0 ? 0xFFu : 0xC0u) << 24) | 0x00FFFFFFu;
                            const uint32_t o = R32(kSelf + 0x28 + 4 * j);
                            if (R32(o + 8) <= 2)
                                W32(o + 0x38, color);
                        }
                        if (R32(kSelf + 0xB64) != 0)
                        {
                            repl(R32(kSelf + 0xB68), R32(kSelf + 0xB74));
                            repl(R32(kSelf + 0xB6C), R32(kSelf + 0xB70));
                        }
                        else
                        {
                            repl(R32(kSelf + 0xB68), R32(kSelf + 0xB70));
                            repl(R32(kSelf + 0xB6C), R32(kSelf + 0xB74));
                        }
                    },
                    [&] { Game_OmakeChapterSelectPageVfn6_C01173(gptr<void>(kSelf)); }, &changed);
                GA2T_CHECK(same);
                GA2T_CHECK(changed > 10);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100OmakeChapterSelectVfn6);
#endif

    // ---------------------------------------------------------------------------------------------------- C01164
    int runWT100OmakeTopPageVfn6()
    {
        const int before = counters().failures;
        begin();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
        // The callee of the listing is C01113: seven objects from +0x18, pairs from +0x38, the flag object +0x34, the selector +0x8C
        // and the values from +0x70; it returns 1 unless the flag object is frozen (word +8 set) on the replaced path.
        constexpr int32_t kObjects = 7;
        constexpr uint32_t kSelector = 0x8C, kPairs = 0x38, kFlagObject = 0x34, kValues = 0x70;
        for (uint32_t gate : {0u, 1u, 0x80000000u})
            for (int32_t selector : {-1, 0, 1, 3, 6, 7, 0x40000000})
                for (uint32_t frozen : {0u, 1u})
                {
                    std::memset(mem(kRegion), 0, kRegionSize);
                    fillObjects();
                    W32(kSelf + 4, 0x4321u);
                    W32(kSelf + 8, gate);
                    for (int32_t i = 0; i < kObjects; ++i)
                    {
                        const uint32_t u = static_cast<uint32_t>(i);
                        W32(kSelf + 0x18 + 4u * u, obj(u));
                        W32(kSelf + kPairs + 8u * u, val(u));
                        W32(kSelf + kPairs + 8u * u + 4, val(u + 10u));
                    }
                    const uint32_t flagObj = obj(20);
                    W32(kSelf + kFlagObject, flagObj);
                    if (frozen != 0u)
                        W32(flagObj + 8, 1u);
                    for (uint32_t k = 0; k < 8; ++k)
                        W32(kSelf + kValues + 4u * k, (k == 0 || k == 3 || k == 6) ? val(20u + k) : 0u);
                    W32(kSelf + kSelector, static_cast<uint32_t>(selector));
                    uint32_t expected = 0, got = 0;
                    int changed = 0;
                    const bool same = sameAsModel(
                        [&] {
                            for (int32_t i = 0; i < kObjects; ++i)
                            {
                                const uint32_t pair = kSelf + kPairs + 8u * static_cast<uint32_t>(i);
                                repl(R32(kSelf + 0x18 + 4u * static_cast<uint32_t>(i)), (gate != 0u && selector == i) ? R32(pair + 4) : R32(pair));
                            }
                            const uint32_t entry = selector >= 0 ? R32(kSelf + kValues + static_cast<uint32_t>(selector) * 4u) : 0u;
                            if (selector >= 0 && entry != 0u)
                            {
                                bit30(flagObj, true);
                                expected = R32(flagObj + 8) == 0u ? 1u : 0u; // the replacement's result: stored or refused
                                repl(flagObj, entry);
                            }
                            else
                            {
                                bit30(flagObj, false);
                                expected = 1u;
                            }
                        },
                        [&] { got = Game_OmakeTopPageVfn6_C01164(gptr<void>(kSelf)); }, &changed);
                    GA2T_CHECK(same);
                    GA2T_CHECK(got == expected);
                    GA2T_CHECK(changed > 0);
                }
#else
        // The callee of the listing is C01167: entries i < count, the reference of entry i takes the selected value when the word +8
        // is not zero and the selector word equals i, else the plain value; v0 is 0 afterwards.
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 2, kSelector = 0x30, kRefs = 0x18, kPlain = 0x20, kPlainStep = 8, kPicked = 0x24, kPickedStep = 8;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 5, kSelector = 0x74, kRefs = 0x1C, kPlain = 0x34, kPlainStep = 4, kPicked = 0x70, kPickedStep = 0;
#else
        constexpr uint32_t kCount = 3, kSelector = 0x3C, kRefs = 0x18, kPlain = 0x24, kPlainStep = 8, kPicked = 0x28, kPickedStep = 8;
#endif
        for (uint32_t gate : {0u, 1u})
            for (int32_t selector : {-1, 0, 1, 2, static_cast<int32_t>(kCount) - 1, static_cast<int32_t>(kCount), 100})
            {
                std::memset(mem(kRegion), 0, kRegionSize);
                fillObjects();
                W32(kSelf + 4, 0x4321u);
                W32(kSelf + 8, gate);
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    W32(kSelf + kRefs + 4 * i, obj(i));
                    W32(kSelf + kPlain + kPlainStep * i, val(i));
                    W32(kSelf + kPicked + kPickedStep * i, val(i + 10u));
                }
                W32(kSelf + kSelector, static_cast<uint32_t>(selector));
                uint32_t got = 0xFFFFFFFFu;
                int changed = 0;
                const bool same = sameAsModel(
                    [&] {
                        for (uint32_t i = 0; i < kCount; ++i)
                            repl(R32(kSelf + kRefs + 4 * i),
                                 (gate != 0u && selector == static_cast<int32_t>(i)) ? R32(kSelf + kPicked + kPickedStep * i) : R32(kSelf + kPlain + kPlainStep * i));
                    },
                    [&] { got = Game_OmakeTopPageVfn6_C01164(gptr<void>(kSelf)); }, &changed);
                GA2T_CHECK(same);
                GA2T_CHECK(got == 0u);
                GA2T_CHECK(changed >= static_cast<int>(kCount));
            }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100OmakeTopPageVfn6);

    // ---------------------------------------------------------------------------------------------------- C01253
    int runWT100StaticDestroyPriorityFFFF()
    {
        const int before = counters().failures;
        CtxGuard guard;
        installArena();
        ::ga2::g_env.ctx = nullptr; // the plain (guest-free) paths of the callees
        const uint32_t objs[3] = {kData_Obj0_C01239, kData_Obj1_C01239, kData_Obj2_C01239};
        for (const uint32_t index : {0x10u, 0x40u})
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
            W32(kData_Word_C01239, 0xAAAAAAAAu);
            for (const uint32_t o : objs)
                W32(o, index); // an index of 8 or more: the record lookup finds nothing and the slot is reset to -1
            Game_StaticDestroyPriorityFFFF_C01253();
            GA2T_CHECK(R32(kData_Word_C01239) == 0xAAAAAAAAu); // the destruction half leaves the initialised word alone
            for (const uint32_t o : objs)
                GA2T_CHECK(R32(o) == 0xFFFFFFFFu);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100StaticDestroyPriorityFFFF);

    // ---------------------------------------------------------------------------------------------------- C00845
    int runWT100GlobalDtorInitPools()
    {
        const int before = counters().failures;
        CtxGuard guard;
        installArena();
        ::ga2::g_env.ctx = nullptr;
        // Common_InitPools(0, 0xffff) writes nothing: a counting loop over the item table only (no stores in its listing)
        const uint32_t base = 0x00100000u, size = 0x00300000u;
        for (uint32_t i = 0; i < size / 4u; ++i)
            W32(base + 4u * i, 0x9E3779B9u * (i + 1u));
        W32(kData_ItemTable_2b6958 + 0x10, 0x1234u);
        const std::vector<uint8_t> before_(mem(base), mem(base) + size);
        Common_GlobalDtor_InitPools_C00845();
        GA2T_CHECK(std::memcmp(before_.data(), mem(base), size) == 0);
        GA2T_CHECK(R32(kData_ItemTable_2b6958 + 0x10) == 0x1234u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100GlobalDtorInitPools);

    // ---------------------------------------------------------------------------------------------------- C01620
    int runWT100ClearAxlSlotHeader()
    {
        const int before = counters().failures;
        installArena();
        const uint32_t a = kData_AxlBss - 0x2410u, b = kData_AxlBss - 0x240Cu;
        W32(a - 4, 0x11111111u);
        W32(a, 0x22222222u);
        W32(b, 0x33333333u);
        W32(b + 4, 0x44444444u);
        Game_ClearAxlSlotHeader_C01620();
        GA2T_CHECK(R32(a) == 0u && R32(b) == 0u);
        GA2T_CHECK(R32(a - 4) == 0x11111111u && R32(b + 4) == 0x44444444u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100ClearAxlSlotHeader);

    // ---------------------------------------------------------------------------------------------------- C02888
    namespace
    {
        // the lui / lw pair of each listing
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_2b68f4_t100 == L100(0x2B, 0x68F4));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_2b68f4_t100 == L100(0x2D, 0x2DF4));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_2b68f4_t100 == L100(0x2C, -0x7C0C));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_2b68f4_t100 == L100(0x2E, 0x0E74));
#else
        static_assert(kData_Ptr_2b68f4_t100 == L100(0x2D, 0x3E74));
#endif
    } // namespace

    int runWT100SeekStreamIfGlobalHasWord4()
    {
        const int before = counters().failures;
        constexpr uint32_t kObject = 0x00810000u, kPtr = 0x00820000u, kStream = 0x00830000u, kTable = 0x00840000u;
        for (const uint32_t word4 : {0u, 1u, 0x80000000u, 0xFFFFFFFFu})
            for (const uint32_t first : {0x20u, 0xFFFFFFF0u, 0u})
            {
                begin();
                W32(kData_Ptr_2b68f4_t100, kObject);
                W32(kObject + 4, word4);
                W32(kPtr, kStream);          // self: a pointer to the word naming the stream
                W32(kStream + 4, 0x00100000u);
                W32(kStream + 8, kTable);
                W32(kStream + 0x10, 0x1234u);
                W32(kTable + 4, first);      // table word 0 lives at +4
                W32(kTable + 8, 0x77u);
                GA2T_CHECK(Game_SeekStreamIfGlobalHasWord4_C02888(gptr<void>(kPtr)) == 0);
                GA2T_CHECK(R32(kPtr) == kStream && R32(kStream + 4) == 0x00100000u && R32(kTable + 4) == first);
                if (word4 != 0u)
                {
                    GA2T_CHECK(R32(kStream + 8) == 0x00100000u + first && R32(kStream + 0x10) == 0u);
                }
                else
                {
                    GA2T_CHECK(R32(kStream + 8) == kTable && R32(kStream + 0x10) == 0x1234u);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100SeekStreamIfGlobalHasWord4);

    // ---------------------------------------------------------------------------------------------------- C00769
    int runWT100Vu0CameraMatrix()
    {
        const int before = counters().failures;
        CtxGuard guard;
        begin();
        auto fb = [](float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; };
        constexpr uint32_t out = 0x00800000u, expected = 0x00800100u, p = 0x00800200u, zd = 0x00800300u, yd = 0x00800400u;
        struct Case { float p[4], zd[4], yd[4]; };
        const Case cases[] = {
            {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}},
            {{1.5f, -2.0f, 0.25f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}},
            {{100.0f, 50.0f, -25.0f, 1.0f}, {0.6f, 0.0f, 0.8f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}},
            {{2.0f, 3.0f, 4.0f, 1.0f}, {3.0f, -4.0f, 12.0f, 0.0f}, {0.0f, 0.0f, 1.0f, 0.0f}},
            {{-3.0f, 2.5f, 8.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 0.0f}, {0.0f, 1.0f, 0.0f, 0.0f}}, // along the up vector
        };
        for (const Case &c : cases)
        {
            for (uint32_t i = 0; i < 0x200u / 4u; ++i)
                W32(out + 4 * i, 0xEEEEEEEEu);
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(p + 4 * i, fb(c.p[i]));
                W32(zd + 4 * i, fb(c.zd[i]));
                W32(yd + 4 * i, fb(c.yd[i]));
            }
            Common_Vu0CameraMatrix_C00769(gptr<float>(out), gptr<float>(p), gptr<float>(zd), gptr<float>(yd));
            GA2T_CHECK(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29]) == static_cast<int64_t>(kSp));
            // the matrix of the SDK routine for the same arguments (the wrapper passes a0..a3 through unchanged)
            sceVu0CameraMatrix(gptr<float>(expected), gptr<float>(p), gptr<float>(zd), gptr<float>(yd));
            bool same = true;
            for (uint32_t i = 0; i < 16; ++i)
                same = same && R32(out + 4 * i) == R32(expected + 4 * i);
            GA2T_CHECK(same);
            GA2T_CHECK(R32(out + 0x40) == 0xEEEEEEEEu); // nothing past the 16 words
            // looking along +z with y up: the rotation is the identity and the translation row is minus the position
            if (c.zd[0] == 0.0f && c.zd[1] == 0.0f && c.zd[2] == 1.0f)
            {
                const float m[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0.0f - c.p[0], 0.0f - c.p[1], 0.0f - c.p[2], 1}; // 0 - x as the matrix routine computes it (no negative zero)
                for (uint32_t i = 0; i < 16; ++i)
                    GA2T_CHECK(R32(out + 4 * i) == fb(m[i]));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100Vu0CameraMatrix);
} // namespace tests
GA2_END_DISC_NS
