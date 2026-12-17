// Art-free tests of the wave t48 natives (compiled once per disc). Each function runs from a prepared synthetic state and is compared
// with a model written from its instruction listing; the callees' documented effects are modelled here for kind 4 Cg objects without
// parts (Cg_Start, Cg_SetVisible, Cg_SetBits, Cg_SetTime, Cg_GetDuration, Cg_GetEndTime of tests/n1_tests.cpp) and for the reference
// replacer (Common_ReplaceReference_C00617 stores the value at +0x28 of an object whose word +8 is zero and adds one to the word
// +0x18 of the value; Cg_SetBit30 sets or clears bit 30 of the word +0x10). Per-disc offsets are those of the dossier listings.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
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
        constexpr uint32_t kObjs = 0x00840000u; // objects, 0x200 apart (the description of an object at +0x100)
        constexpr uint32_t kVals = 0x00860000u; // referenced values, 0x100 apart
        constexpr uint32_t kText = 0x00890000u;
        constexpr uint32_t kTable = 0x008A0000u;
        constexpr uint32_t kSp = 0x00F00000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        float fromBits(uint32_t b) { float v; std::memcpy(&v, &b, 4); return v; }
        uint32_t toBits(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        uint32_t obj(uint32_t k) { return kObjs + 0x200u * k; }
        uint32_t val(uint32_t k) { return kVals + 0x100u * k; }

        std::vector<uint8_t> snap() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restore(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        void begin()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            std::memset(mem(kRegion), 0, kRegionSize);
        }
        // Runs `model` on the prepared state, restores it and runs `run`; true when both leave the same bytes.
        bool sameAsModel(const std::function<void()> &model, const std::function<void()> &run)
        {
            const auto before = snap();
            model();
            const auto expected = snap();
            restore(before);
            run();
            return snap() == expected;
        }

        const uint32_t kC = 0x3C888888u; // 1/60 (the constant of the Cg time functions)

        // A kind 4 Cg object without parts: description at +0x100 with the halfwords +0xc (duration) and +0xe (end) in 1/60 s.
        uint32_t cg4(uint32_t k, uint32_t flags, uint16_t duration, uint16_t end)
        {
            const uint32_t a = obj(k);
            W32(a + 8, 4u);
            W32(a + 0x10, flags);
            W32(a + 0x28, a + 0x100u);
            W32(a + 0x30, 0x55555555u);
            W32(a + 0x34, 0x66666666u);
            W32(a + 0x100 + 0x14, 0u);
            W16(a + 0x100 + 0xc, duration);
            W16(a + 0x100 + 0xe, end);
            return a;
        }
        // The documented effects on such an object.
        void mStart1(uint32_t a) // Cg_Start(0.0, mode 1)
        {
            const uint32_t f = R32(a + 0x10) & 0xfffffffdu;
            W32(a + 0x34, 0u);
            W32(a + 0x10, f | 0x20000f01u);
            W32(a + 0x30, 0u);
        }
        void mStart2(uint32_t a) // Cg_Start(0.0, mode 2)
        {
            const uint32_t f = R32(a + 0x10);
            if ((f & 0x20000000u) == 0u || (f & 2u) != 0u)
                return;
            W32(a + 0x10, (f & 0xfffffdfau) | 0x502u);
        }
        void mVisible(uint32_t a, bool on)
        {
            const uint32_t f = R32(a + 0x10);
            W32(a + 0x10, on ? ((f | 0x20000000u) | 0x800u) : ((f & 0xdfffffffu) & 0xfffffff8u));
        }
        void mBitsZero(uint32_t a) // Cg_SetBits(bits 0)
        {
            W32(a + 0x10, ((R32(a + 0x10) & 0xfffffdffu) | 0x100u) & 0xfffffbffu);
        }
        float mDuration(uint32_t a) { return static_cast<float>(static_cast<int32_t>(R16(a + 0x100 + 0xc))) * fromBits(kC); }
        float mEnd(uint32_t a) { return static_cast<float>(static_cast<int32_t>(R16(a + 0x100 + 0xe))) * fromBits(kC); }
        void mSetTime(uint32_t a, float t)
        {
            const float dur = mEnd(a); // Cg_SetTime limits to the halfword +0xe
            const float m = !(t < dur) ? dur : t;
            if (m < 0.0f)
                W32(a + 0x30, 0u);
            else if (t < dur)
                W32(a + 0x30, toBits(t));
            else
                W32(a + 0x30, toBits(dur));
            W32(a + 0x10, R32(a + 0x10) | 0x800u);
        }

        // ------------------------------------------------------------------------------------------------ C03339
        void testSwitchCgPair()
        {
            const int64_t flags[] = {1, 0, 2, -1, 0x100000001ll, 0x100000000ll, static_cast<int64_t>(0x8000000000000001ull)};
            const int32_t states[] = {0, 1, 2, 5, -1};
            const uint32_t initial[] = {0u, 0x20000000u, 0x00000100u, 0x20000f03u};
            for (int64_t flag : flags)
                for (int32_t state : states)
                    for (uint32_t f0 : initial)
                        for (uint32_t durationFrames : {90u, 300u})
                        {
                            begin();
                            W32(kSelf + 0x48, 0x1234u);
                            W32(kSelf + 0x70, static_cast<uint32_t>(state));
                            const uint32_t a50 = cg4(1, f0, static_cast<uint16_t>(durationFrames), 120);
                            const uint32_t a4c = cg4(2, f0 ^ 0x20000000u, 30, 60);
                            W32(kSelf + 0x50, a50);
                            W32(kSelf + 0x4C, a4c);
                            const bool same = sameAsModel(
                                [&] {
                                    if (flag == 1)
                                    {
                                        if (state == 1)
                                            return;
                                        if (state == 0)
                                            mStart1(a50);
                                        else
                                        {
                                            mVisible(a50, true);
                                            mSetTime(a50, mDuration(a50));
                                        }
                                        mVisible(a4c, false);
                                        W32(kSelf + 0x70, 1u);
                                    }
                                    else if (flag == 0)
                                    {
                                        if (state == 0)
                                            return;
                                        if (state == 1)
                                        {
                                            mBitsZero(a50);
                                            mVisible(a4c, false);
                                        }
                                        else
                                        {
                                            mStart1(a4c);
                                            mVisible(a50, false);
                                        }
                                        W32(kSelf + 0x70, 0u);
                                    }
                                },
                                [&] { Game_SwitchCgPair_C03339(gptr<void>(kSelf), flag); });
                            GA2T_CHECK(same);
                        }
            // spot checks of the visible results: flag 1, state 0: object +0x50 started, +0x4c hidden, state 1
            begin();
            const uint32_t a50 = cg4(1, 0u, 90, 120);
            const uint32_t a4c = cg4(2, 0x20000000u, 30, 60);
            W32(kSelf + 0x50, a50);
            W32(kSelf + 0x4C, a4c);
            Game_SwitchCgPair_C03339(gptr<void>(kSelf), 1);
            GA2T_CHECK(R32(a50 + 0x10) == 0x20000f01u && R32(a4c + 0x10) == 0u && R32(kSelf + 0x70) == 1u);
            // flag 1, state 2: duration 90 / 60 = 1.5 (as 90 * 1/60) is stored as the time (below the end of 120 frames)
            W32(kSelf + 0x70, 2u);
            Game_SwitchCgPair_C03339(gptr<void>(kSelf), 1);
            GA2T_CHECK(R32(a50 + 0x30) == toBits(90.0f * fromBits(kC)) && R32(kSelf + 0x70) == 1u);
        }

#if GA2_DISC_IS(EIGOU_1)
        // ------------------------------------------------------------------------------------------------ C01133
        void testSoundTestVfn7()
        {
            const uint32_t flagsSet[] = {0u, 0x20000000u, 0x20000002u, 0x00000800u};
            for (uint32_t gate : {0u, 1u, 0x80000000u})
                for (uint32_t f0 : flagsSet)
                    for (int32_t counter : {-1, 0, 3, 9})
                        for (uint32_t visible18 : {0u, 0x20000000u})
                        {
                            begin();
                            W32(kSelf + 4, 0x1234u);
                            W32(kSelf + 0xC, gate);
                            const uint32_t o14 = cg4(1, f0, 10, 20);
                            const uint32_t o18 = cg4(2, f0 ^ visible18, 10, 20);
                            const uint32_t o1c = cg4(3, f0, 10, 20);
                            const uint32_t o3c = cg4(4, 0x20000000u | f0, 10, 20);
                            const uint32_t o40 = cg4(5, f0, 10, 20);
                            W32(kSelf + 0x14, o14);
                            W32(kSelf + 0x18, o18);
                            W32(kSelf + 0x1C, o1c);
                            W32(kSelf + 0x3C, o3c);
                            W32(kSelf + 0x40, o40);
                            W32(kSelf + 0x44, static_cast<uint32_t>(counter));
                            W32(kSelf + 0x48, 12u);
                            W32(kSelf + 0x4C, 2u);
                            W32(kSelf + 0x50, 20u);
                            uint32_t expectResult = 0;
                            uint32_t gotResult = 0;
                            const bool same = sameAsModel(
                                [&] {
                                    if (gate != 0u)
                                    {
                                        mStart1(o14);
                                        mVisible(o18, false);
                                        mVisible(o3c, false);
                                        mVisible(o40, false);
                                    }
                                    else
                                    {
                                        mStart2(o14);
                                        mStart2(o18);
                                        mStart2(o1c);
                                        mVisible(o3c, false);
                                        mVisible(o40, false);
                                    }
                                    expectResult = Game_UpdateCgFadeState_C01134(gptr<void>(kSelf)); // finished slot 8 of the same listing set
                                },
                                [&] { gotResult = COmakeSoundTest_vfn_7(gptr<void>(kSelf)); });
                            GA2T_CHECK(same);
                            GA2T_CHECK(gotResult == expectResult);
                        }
        }
#endif

        // ------------------------------------------------------------------------------------------------ C03654
        void testStepTime()
        {
            struct Counters { int32_t n, k; };
            const Counters counters[] = {{0, 0}, {0, 5}, {4, 0}, {4, 4}, {4, 3}, {4, 1}, {3, 1}, {-4, -1}, {4, -1}, {7, 7}, {7, 2}, {1, 0}, {1, 1}};
            const int64_t flags[] = {0, 1, -1, 0x100000000ll, 2};
            for (uint16_t end : {static_cast<uint16_t>(0), static_cast<uint16_t>(1), static_cast<uint16_t>(2), static_cast<uint16_t>(120), static_cast<uint16_t>(7777)})
                for (const Counters &c : counters)
                    for (int64_t flag : flags)
                    {
                        begin();
                        const uint32_t o = cg4(1, 0x20000000u, 10, end);
                        W32(kSelf + 0x50, 0x1234u);
                        W32(kSelf + 0x5C, o);
                        W32(kSelf + 0xA4, static_cast<uint32_t>(c.k));
                        W32(kSelf + 0xA8, static_cast<uint32_t>(c.n));
                        W32(kSelf + 0xD4, 0x3F800001u);
                        W32(kSelf + 0xD8, 0xAAAAAAAAu);
                        W32(kSelf + 0xDC, 0xBBBBBBBBu);
                        W32(kSelf + 0xE0, 0xCCCCCCCCu);
                        const bool same = sameAsModel(
                            [&] {
                                const float T = mEnd(o);
                                const float lo = fromBits(kC);
                                float v = 0.0f;
                                if (c.n != 0)
                                    v = ::ga2::fdivS(static_cast<float>(c.n - c.k), static_cast<float>(c.n)) * T;
                                const float hi = T - lo;
                                if (c.k != 0 && hi < v)
                                    v = hi;
                                if (c.k != c.n && v < lo)
                                    v = lo;
                                if (flag != 0)
                                {
                                    W32(kSelf + 0xD4, toBits(v));
                                    W32(kSelf + 0xD8, toBits(v));
                                    W32(kSelf + 0xDC, toBits(v));
                                    W32(kSelf + 0xE0, 0x3E800000u);
                                    mSetTime(o, v);
                                }
                                else
                                {
                                    W32(kSelf + 0xDC, R32(kSelf + 0xD4));
                                    W32(kSelf + 0xD8, toBits(v));
                                    W32(kSelf + 0xE0, 0u);
                                }
                            },
                            [&] { Game_StepCgTimeFromCounters_C03654(gptr<void>(kSelf), flag); });
                        GA2T_CHECK(same);
                    }
            // anchored values: n 4, k 1, end 120 frames: ((4 - 1) / 4) * (120 * 1/60) = 0.75 * 120 * c
            begin();
            const uint32_t o = cg4(1, 0x20000000u, 10, 120);
            W32(kSelf + 0x5C, o);
            W32(kSelf + 0xA4, 1u);
            W32(kSelf + 0xA8, 4u);
            Game_StepCgTimeFromCounters_C03654(gptr<void>(kSelf), 0);
            GA2T_CHECK(R32(kSelf + 0xD8) == toBits(0.75f * (120.0f * fromBits(kC))));
            // end 0: k != 0 clamps to end - c = -c, then k != n lifts it to c; k == n == 0 keeps 0
            begin();
            const uint32_t z = cg4(1, 0x20000000u, 10, 0);
            W32(kSelf + 0x5C, z);
            W32(kSelf + 0xA4, 2u);
            W32(kSelf + 0xA8, 4u);
            Game_StepCgTimeFromCounters_C03654(gptr<void>(kSelf), 0);
            GA2T_CHECK(R32(kSelf + 0xD8) == kC);
            W32(kSelf + 0xA4, 0u);
            W32(kSelf + 0xA8, 0u);
            Game_StepCgTimeFromCounters_C03654(gptr<void>(kSelf), 0);
            GA2T_CHECK(R32(kSelf + 0xD8) == 0u);
        }

        // ------------------------------------------------------------------------------------------------ C03907
        void testStoreWordList()
        {
            const int64_t counts[] = {0, 1, 2, 5, 0x3F, 0x40, 0x41, 100, -1, -64, 0x100000005ll, 0x100000000ll, -0x100000001ll,
                                      static_cast<int64_t>(0xFFFFFFFF00000005ull), 0x7FFFFFFF, 0x80000000ll};
            for (int64_t count : counts)
            {
                begin();
                for (uint32_t i = 0; i < 0x50; ++i)
                {
                    W32(kText + 4 * i, 0x1000u + i);
                    W32(kSelf + 0x1644 + 4 * i, 0xEEEE0000u + i);
                }
                W32(kSelf + 0x1744, 0xDDDDDDDDu);
                const bool same = sameAsModel(
                    [&] {
                        if (count < 0x40)
                        {
                            for (int64_t i = 0; i < count; ++i)
                                W32(kSelf + 0x1644 + 4 * static_cast<uint32_t>(i), 0x1000u + static_cast<uint32_t>(i));
                            W32(kSelf + 0x1744, static_cast<uint32_t>(count & 0xffffffffll));
                        }
                    },
                    [&] { Game_StoreWordList_C03907(gptr<void>(kSelf), gptr<void>(kText), count); });
                GA2T_CHECK(same);
            }
            // a negative count with a small low word stores the low word and copies nothing
            begin();
            W32(kText, 0x1111u);
            W32(kSelf + 0x1644, 0x2222u);
            Game_StoreWordList_C03907(gptr<void>(kSelf), gptr<void>(kText), static_cast<int64_t>(0xFFFFFFFF00000005ull));
            GA2T_CHECK(R32(kSelf + 0x1644) == 0x2222u && R32(kSelf + 0x1744) == 5u);
            // count 3: three words copied, the fourth untouched
            W32(kSelf + 0x1644 + 12, 0x3333u);
            W32(kText + 4, 0x4444u);
            Game_StoreWordList_C03907(gptr<void>(kSelf), gptr<void>(kText), 3);
            GA2T_CHECK(R32(kSelf + 0x1644) == 0x1111u && R32(kSelf + 0x1644 + 4) == 0x4444u && R32(kSelf + 0x1644 + 12) == 0x3333u &&
                       R32(kSelf + 0x1744) == 3u);
        }

        // ------------------------------------------------------------------------------------------------ C01146
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOffScale = 0x60, kOffCount = 0x44, kOffLimit = 0x40, kOffTable = 0x58, kStride = 0x7C;
        constexpr uint32_t kOutA = 0x6C, kOutB = 0x70, kOutC = 0x74, kOutD = 0x78;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kOffScale = 0xE4, kOffCount = 0xC4, kOffLimit = 0xC0, kOffTable = 0xD8, kStride = 0x8C;
        constexpr uint32_t kOutA = 0x7C, kOutB = 0x80, kOutC = 0x84, kOutD = 0x88;
#else
        constexpr uint32_t kOffScale = 0x104, kOffCount = 0xE4, kOffLimit = 0xE0, kOffTable = 0xF8, kStride = 0x8C;
        constexpr uint32_t kOutA = 0x7C, kOutB = 0x80, kOutC = 0x84, kOutD = 0x88;
#endif

        void testFillScaleRows()
        {
            const float scales[] = {1.0f, 20.0f, 3.3f, 0.0f, -2.5f, 123.456f, 0.015f, 1.0e30f};
            for (float s : scales)
                for (int32_t n : {0, 1, 2, 3, 6, -1})
                    for (int32_t limit : {0, 1, 4, 5, 9, 12})
                    {
                        begin();
                        // the table is filled with a marker so that untouched bytes are visible
                        for (uint32_t i = 0; i < 0x2000; i += 4)
                            W32(kTable + i, 0xA5A5A5A5u);
                        W32(kSelf + kOffScale, toBits(s));
                        W32(kSelf + kOffCount, static_cast<uint32_t>(n));
                        W32(kSelf + kOffLimit, static_cast<uint32_t>(limit));
                        W32(kSelf + kOffTable, kTable + 0x400u);
                        const bool same = sameAsModel(
                            [&] {
                                const float six = ::ga2::fdivS(s * fromBits(0x40C00000u), fromBits(0x42200000u));
                                const float twentieth = ::ga2::fdivS(s, fromBits(0x41A00000u));
                                const float fifth = ::ga2::fdivS(s, fromBits(0x40A00000u));
                                const float negHalf = (-s) * 0.5f;
                                for (int32_t i = 0; i < 9; ++i)
                                {
                                    const int32_t row = n - 1 + i;
                                    if (row < 0 || row >= limit)
                                        continue;
                                    const float lowEdge = static_cast<float>(i - 11) * twentieth;
                                    const float highEdge = static_cast<float>(i + 3) * twentieth;
                                    const float c = lowEdge < negHalf ? negHalf : lowEdge;
                                    const float d = highEdge < fifth ? fifth : highEdge;
                                    const uint32_t base = kTable + 0x400u + static_cast<uint32_t>(row) * kStride;
                                    W32(base + kOutD, toBits(d));
                                    W32(base + kOutC, toBits(c));
                                    W32(base + kOutA, toBits(six));
                                    W32(base + kOutB, toBits(six));
                                }
                            },
                            [&] { Game_FillScaleRows_C01146(gptr<void>(kSelf)); });
                        GA2T_CHECK(same);
                    }
            // anchored: scale 20, count 1, limit 9: row 0 (i = 0): 20 * 6 / 40 = 3 at A and B, c = max(-11, -10) = -10, d = max(3, 4) = 4
            begin();
            W32(kSelf + kOffScale, toBits(20.0f));
            W32(kSelf + kOffCount, 1u);
            W32(kSelf + kOffLimit, 9u);
            W32(kSelf + kOffTable, kTable);
            Game_FillScaleRows_C01146(gptr<void>(kSelf));
            GA2T_CHECK(R32(kTable + kOutA) == toBits(3.0f) && R32(kTable + kOutB) == toBits(3.0f));
            GA2T_CHECK(R32(kTable + kOutC) == toBits(-10.0f) && R32(kTable + kOutD) == toBits(4.0f));
            // the last row (i = 8): c = max(-3, -10) = -3, d = max(11, 4) = 11
            GA2T_CHECK(R32(kTable + 8 * kStride + kOutC) == toBits(-3.0f) && R32(kTable + 8 * kStride + kOutD) == toBits(11.0f));
        }

        // ------------------------------------------------------------------------------------------------ C03585
        // Writes a byte string (with its terminating zero) at kText and returns the native's count.
        int32_t countLines(const std::vector<uint8_t> &bytes, int64_t width)
        {
            std::memset(mem(kText), 0xEE, 0x100);
            if (!bytes.empty())
                std::memcpy(mem(kText), bytes.data(), bytes.size());
            *mem(kText + static_cast<uint32_t>(bytes.size())) = 0;
            return Game_CountTextLines_C03585(gptr<const char>(kText), width);
        }
        std::vector<uint8_t> str(const char *s) { return std::vector<uint8_t>(s, s + std::strlen(s)); }

        void testCountTextLines()
        {
            begin();
            // hand-worked from the listing (see the notes at each line)
            GA2T_CHECK(countLines(str(""), 0) == 1);                 // the empty text is one line
            GA2T_CHECK(countLines(str(""), 5) == 1);
            GA2T_CHECK(countLines(str("abc"), 0) == 1);
            GA2T_CHECK(countLines(str("abc\ndef"), 0) == 2);
            GA2T_CHECK(countLines(str("abc\n"), 0) == 2);            // a trailing newline counts the empty line after it
            GA2T_CHECK(countLines(str("\n"), 0) == 2);
            GA2T_CHECK(countLines(str("\n\n"), 0) == 3);
            GA2T_CHECK(countLines(str("abcdefg"), 3) == 3);          // cuts at 3, 6, then 1 left
            GA2T_CHECK(countLines(str("abcdefg"), 7) == 1);
            GA2T_CHECK(countLines(str("abcdefg"), 100) == 1);
            GA2T_CHECK(countLines(str("abcdefg"), 1) == 7);
            GA2T_CHECK(countLines(str("ab"), 1) == 2);
            GA2T_CHECK(countLines(str("abcdef\nxyz"), 4) == 3);
            GA2T_CHECK(countLines(str("abcdef\nxyz"), 0) == 2);
            GA2T_CHECK(countLines(str("abcdef\nxyz"), -1) == 2);     // a width <= 0 means no cut
            // the width is the whole register: bit 63 set is negative (no cut), a high word with a low word of 3 is a huge width
            GA2T_CHECK(countLines(str("abcdefg"), static_cast<int64_t>(0xFFFFFFFF00000003ull)) == 1);
            GA2T_CHECK(countLines(str("abcdefg"), 0x100000003ll) == 1);
            GA2T_CHECK(countLines(str("abcdefg"), 0x100000000ll) == 1);
            // Shift-JIS lead bytes skip two bytes: 82 a0 82 a2 'a' 'b' 'c', width 3 cuts inside the second character (position 3)
            GA2T_CHECK(countLines({0x82, 0xA0, 0x82, 0xA2, 'a', 'b', 'c'}, 3) == 3);
            GA2T_CHECK(countLines({0x82, 0xA0, 0x82, 0xA2, 'a', 'b', 'c'}, 0) == 1);
            // a lead byte takes the newline after it as its second byte
            GA2T_CHECK(countLines({0x81, '\n', 'a', 'b', 'c'}, 0) == 1);
            // a lead byte at the end skips the zero that follows: "ab" 81 00 "cd" newline, then the text ends
            {
                std::memset(mem(kText), 0xEE, 0x100);
                const uint8_t raw[] = {'a', 'b', 0x81, 0x00, 'c', 'd', '\n', 0x00};
                std::memcpy(mem(kText), raw, sizeof(raw));
                GA2T_CHECK(Game_CountTextLines_C03585(gptr<const char>(kText), 0) == 2);
            }
            // 0xE0 and 0xFC lead; 0x80, 0xA0, 0xFD do not
            GA2T_CHECK(countLines({0xE0, '\n', 'x'}, 0) == 1);
            GA2T_CHECK(countLines({0xFC, '\n', 'x'}, 0) == 1);
            GA2T_CHECK(countLines({0x80, '\n', 'x'}, 0) == 2);
            GA2T_CHECK(countLines({0xA0, '\n', 'x'}, 0) == 2);
            GA2T_CHECK(countLines({0xFD, '\n', 'x'}, 0) == 2);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1)
        // ------------------------------------------------------------------------------------------------ C01113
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
#if GA2_DISC_IS(EIGOU_1)
        constexpr int32_t kObjects = 8;
        constexpr uint32_t kSelector = 0x9C, kPairs = 0x3C, kFlagObject = 0x38, kValues = 0x7C;
#else
        constexpr int32_t kObjects = 7;
        constexpr uint32_t kSelector = 0x8C, kPairs = 0x38, kFlagObject = 0x34, kValues = 0x70;
#endif
        void testRefreshObjectReferences()
        {
            for (uint32_t gate : {0u, 1u, 0x80000000u})
                for (int32_t selector : {-1, 0, 1, 3, 6, 7, 0x40000000})
                    for (uint32_t entry : {0u, 1u})
                        for (uint32_t frozen : {0u, 1u})
                        {
                            begin();
                            for (uint32_t k = 0; k < 32; ++k)
                            {
                                W32(obj(k) + 0x10, 0x00000010u + k);
                                W32(val(k) + 0x18, 5u + k);
                            }
                            W32(kSelf + 4, 0x4321u);
                            W32(kSelf + 8, gate);
                            for (int32_t i = 0; i < kObjects; ++i)
                            {
                                W32(kSelf + 0x18 + 4u * static_cast<uint32_t>(i), obj(static_cast<uint32_t>(i)));
                                W32(kSelf + kPairs + 8u * static_cast<uint32_t>(i), i == 2 ? 0u : val(static_cast<uint32_t>(i)));
                                W32(kSelf + kPairs + 8u * static_cast<uint32_t>(i) + 4, val(static_cast<uint32_t>(i) + 10u));
                            }
                            if (frozen != 0u)
                                W32(obj(1) + 8, 7u); // the replacer refuses an object whose word +8 is set
                            const uint32_t flagObj = obj(20);
                            W32(kSelf + kFlagObject, flagObj);
                            if (frozen != 0u && entry != 0u)
                                W32(flagObj + 8, 1u);
                            for (uint32_t k = 0; k < 8; ++k)
                                W32(kSelf + kValues + 4u * k, (k == 0 || k == 3 || k == 6) ? val(20u + k) : 0u);
                            W32(kSelf + kSelector, static_cast<uint32_t>(selector));
                            (void)entry;
                            uint32_t expected = 0;
                            uint32_t got = 0;
                            const bool same = sameAsModel(
                                [&] {
                                    for (int32_t i = 0; i < kObjects; ++i)
                                    {
                                        const uint32_t pair = kSelf + kPairs + 8u * static_cast<uint32_t>(i);
                                        const uint32_t value = (gate != 0u && selector == i) ? R32(pair + 4) : R32(pair);
                                        repl(R32(kSelf + 0x18 + 4u * static_cast<uint32_t>(i)), value);
                                    }
                                    const uint32_t entryValue = selector >= 0 ? R32(kSelf + kValues + static_cast<uint32_t>(selector) * 4u) : 0u;
                                    if (selector >= 0 && entryValue != 0u)
                                    {
                                        bit30(flagObj, true);
                                        const bool ok = flagObj != 0u && R32(flagObj + 8) == 0u;
                                        repl(flagObj, entryValue);
                                        expected = ok ? 1u : 0u;
                                    }
                                    else
                                    {
                                        bit30(flagObj, false);
                                        expected = 1u;
                                    }
                                },
                                [&] { got = Game_RefreshObjectReferences_C01113(gptr<void>(kSelf)); });
                            GA2T_CHECK(same);
                            GA2T_CHECK(got == expected);
                        }
        }
#endif
    } // namespace

    int runW48Tests()
    {
        const int before = counters().failures;
        testSwitchCgPair();
#if GA2_DISC_IS(EIGOU_1)
        testSoundTestVfn7();
#endif
        testStepTime();
        testStoreWordList();
        testFillScaleRows();
        testCountTextLines();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1)
        testRefreshObjectReferences();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW48Tests);
} // namespace tests
GA2_END_DISC_NS
