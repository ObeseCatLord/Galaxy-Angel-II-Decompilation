// Art-free tests of the larger wave t15 natives (compiled once per disc): the keyed text state, the slide state from a bit word,
// the threshold scan over the entry table and the eigou-1 axis preparation. Per-disc offsets are read from the instruction
// listings (the dossiers). Expected values come from small reference models written here from the listings' control flow
// (not from the sources under test); the 64-bit argument widths are tested with non-zero upper halves.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t12.h"
#include "ga2/data_addr_wave_t15.h"
#include "test_support.h"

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
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kBuf = 0x00840000u;
        constexpr uint32_t kEntries = 0x00850000u;
        constexpr uint32_t kRing = 0x00860000u;
        constexpr uint32_t kOuts = 0x00870000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        float f_of(uint32_t b) { float v; std::memcpy(&v, &b, 4); return v; }
        uint32_t b_of(float f) { uint32_t v; std::memcpy(&v, &f, 4); return v; }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        // a small deterministic generator
        struct Lcg
        {
            uint32_t s;
            uint32_t next() { s = s * 1664525u + 1013904223u; return s >> 8; }
        };

        // ------------------------------------------------------------------------------------------------ C01379
        // listings: base word (the first of the six state words) and the text buffer offset
#if GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kBase = 0xE4C, kText = 0xF70;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBase = 0x10BC, kText = 0x11E0;
#elif GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kBase = 0xE50, kText = 0xF74;
#else
        constexpr uint32_t kBase = 0xD10, kText = 0xE34;
#endif

        void testKeyedText()
        {
            struct Case { int32_t cur; uint32_t w0, w8; int32_t w12; int64_t k1, k2; bool store; };
            const Case cases[] = {
                {1, 9, 9, 7, 1, 7, false},                    // both keys equal: ignored
                {1, 9, 9, 7, 1, 8, true},                     // second key differs
                {1, 9, 9, 7, 2, 7, true},                     // first key differs
                {4, 9, 9, 7, 4, 7, false},                    // equal, and the current key is 4
                {4, 4, 8, 1, 4, 8, false},                    // cur == 4, word 0 and word 8 equal the keys
                {4, 3, 9, 1, 3, 9, false},                    // cur == 4, word 0 equal k1 (3) and word 8 equal k2
                {4, 3, 10, 1, 3, 9, true},                    // cur == 4, word 0 equal, word 8 differs
                {4, 2, 9, 1, 3, 9, true},                     // cur == 4, word 0 differs
                {5, 3, 9, 1, 3, 9, true},                     // cur != 4: the word 0 / word 8 pair is not consulted
                {1, 9, 9, 7, 0x100000001ll, 7, true},         // the first key is compared with all 64 bits
                {1, 9, 9, 7, 1, 0x100000007ll, true},         // so is the second
                {-1, 9, 9, -1, -1, -1, false},                // sign-extended equal
                {-1, 9, 9, -1, 0xFFFFFFFFll, -1, true},       // +2^32-1 is not -1
                {-1, 9, 9, -1, -1, 0xFFFFFFFFll, true},
                {0, 0, 0, 0, 0, 0, false},
            };
            std::vector<std::string> texts;
            texts.push_back("Hello");
            texts.push_back("");
            texts.push_back(std::string(300, 'x'));
            texts.push_back(std::string(0xFE, 'y'));
            texts.push_back(std::string(0xFD, 'z'));
            for (const Case &c : cases)
            {
                for (const std::string &t : texts)
                {
                    installArena();
                    for (uint32_t off = 0; off < 0x1400; off += 4)
                        W32(kSelf + off, 0x5A5A0000u + off);
                    W32(kSelf + kBase, c.w0);
                    W32(kSelf + kBase + 4, static_cast<uint32_t>(c.cur));
                    W32(kSelf + kBase + 8, c.w8);
                    W32(kSelf + kBase + 0xC, static_cast<uint32_t>(c.w12));
                    std::memset(mem(kSelf + kText), 0xCC, 0x110);
                    std::memcpy(mem(kBuf), t.c_str(), t.size() + 1);
                    const std::vector<uint8_t> before(mem(kSelf), mem(kSelf) + 0x1400);
                    Game_SetKeyedTextState(gptr<void>(kSelf), c.k1, c.k2, 0x11111111u, 0x22222222u, 0x33333333u, gptr<const char>(kBuf));
                    std::vector<uint8_t> expect = before;
                    if (c.store)
                    {
                        const uint32_t k1 = static_cast<uint32_t>(c.k1), k2 = static_cast<uint32_t>(c.k2);
                        std::memcpy(&expect[kBase + 4], &k1, 4);
                        std::memcpy(&expect[kBase + 0xC], &k2, 4);
                        const uint32_t v[3] = {0x11111111u, 0x22222222u, 0x33333333u};
                        std::memcpy(&expect[kBase + 0x10], v, 12);
                        std::memset(&expect[kText], 0, 0x100);
                        const size_t n = t.size() < 0xFE ? t.size() : 0xFE;
                        std::memcpy(&expect[kText], t.data(), n);
                    }
                    GA2T_CHECK(std::memcmp(mem(kSelf), expect.data(), 0x1400) == 0);
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C03413
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kLowW = 0x40 / 4, kCopyW = 0x54 / 4, kEndW = 0x44 / 4;
#else
        constexpr uint32_t kLowW = 0x3C / 4, kCopyW = 0x50 / 4, kEndW = 0x40 / 4;
#endif

        // The listing's control flow as a model over the object's words.
        void modelSlide(uint32_t *w, uint32_t bits, const uint32_t fl[4])
        {
            const uint32_t low = bits & 0xF, sel0 = bits & 0xF0000, t0 = low & 3;
            const uint32_t w0 = w[0];
            w[kLowW] = low;
            w[0] = w0 & ~2u;
            if (t0 == 0)
            {
                w[kLowW] = 0;
                w[0] = w0 & ~3u;
                return;
            }
            const bool bit0 = (low & 1) != 0;
            if (bit0)
            {
                w[0x34 / 4] = 0x3F800000u;
#if GA2_DISC_IS(EIGOU_1)
                if (w[0xC / 4] & 0x2000000u)
                    w[0x34 / 4] = 0x3F333333u;
#endif
            }
            if (low & 2)
            {
                const uint32_t f2 = w[0x1C / 4], f3 = w[0x20 / 4];
                w[0x2C / 4] = f2;
                w[0x30 / 4] = f3;
                uint32_t s = sel0;
                if (s != 0x10000 && s != 0x20000 && s != 0x30000 && s != 0x40000)
                    s = f_of(f2) < 320.0f ? 0x10000u : 0x20000u;
                if (s == 0x10000)
                    w[0x2C / 4] = bit0 ? b_of(f_of(w[0x2C / 4]) - 64.0f) : fl[0];
                else if (s == 0x20000)
                    w[0x2C / 4] = bit0 ? b_of(f_of(w[0x2C / 4]) + 64.0f) : fl[1];
                else if (s == 0x30000)
                    w[0x30 / 4] = bit0 ? b_of(f_of(w[0x30 / 4]) - 128.0f) : fl[2];
                else
                    w[0x30 / 4] = bit0 ? b_of(f_of(w[0x30 / 4]) + 128.0f) : fl[3];
                w[kCopyW] = f2;
                w[kCopyW + 1] = f3;
                w[kCopyW + 2] = 0;
            }
            w[kEndW] = t0 == 3 ? 2u : 6u;
            w[kEndW + 1] = 0x3F000000u;
            w[kEndW + 2] = t0 == 3 ? 0x3ECCCCCCu : 0x3E999999u;
        }

        void testSlide()
        {
            const uint32_t fl[4] = {0x41100000u, 0x41200000u, 0x41300000u, 0x41400000u}; // 9, 10, 11, 12
            const float f2s[] = {0.0f, 100.0f, 319.99f, 320.0f, 320.5f, 1000.0f, -50.0f};
            const uint32_t w0s[] = {0u, 0xFFFFFFFFu, 3u, 0x2000000u, 0x80000001u};
            const uint32_t wCs[] = {0u, 0x2000000u, 0xFDFFFFFFu};
            for (uint32_t selv = 0; selv < 16; ++selv)
            {
                for (uint32_t low = 0; low < 16; ++low)
                {
                    for (float f2 : f2s)
                    {
                        for (uint32_t w0 : w0s)
                        {
                            const uint32_t wC = wCs[(low + selv) % 3];
                            // the bit word: selector, low bits, and junk in the bits that are masked off (and the upper half)
                            const uint32_t bits = (selv << 16) | low | ((low & 1) ? 0xFFF0u : 0x0AA0u);
                            installArena();
                            uint32_t w[0x40];
                            for (uint32_t i = 0; i < 0x40; ++i)
                                w[i] = 0xA5000000u + i * 0x111u;
                            w[0] = w0;
                            w[0xC / 4] = wC;
                            w[0x1C / 4] = b_of(f2);
                            w[0x20 / 4] = b_of(f2 * 2.0f + 1.0f);
                            w[0x2C / 4] = b_of(500.0f);
                            w[0x30 / 4] = b_of(600.0f);
                            std::memcpy(mem(kSelf), w, sizeof w);
                            for (uint32_t i = 0; i < 4; ++i)
                                W32(kData_Floats4_2cd9f8 + 4 * i, fl[i]);
                            uint32_t expect[0x40];
                            std::memcpy(expect, w, sizeof w);
                            modelSlide(expect, bits, fl);
                            Game_SetSlideStateFromBits(gptr<void>(kSelf), bits);
                            GA2T_CHECK(std::memcmp(mem(kSelf), expect, sizeof expect) == 0);
                            // the upper half of the argument register is ignored: the function takes 32 bits
                        }
                    }
                }
            }
        }

        // ------------------------------------------------------------------------------------------------ C06825
        struct Entry { uint32_t word0, key; uint8_t d, e, flags; };

        void writeEntries(const std::vector<Entry> &es)
        {
            W32(kSelf + 0xC, kEntries);
            W32(kSelf + 0x10, kEntries + 32u * static_cast<uint32_t>(es.size()));
            for (size_t i = 0; i < es.size(); ++i)
            {
                const uint32_t a = kEntries + 32u * static_cast<uint32_t>(i);
                for (uint32_t b = 0; b < 32; ++b)
                    *mem(a + b) = static_cast<uint8_t>(0x80 + b);
                W32(a, es[i].word0);
                W32(a + 4, es[i].key);
                *mem(a + 0xD) = es[i].d;
                *mem(a + 0xE) = es[i].e;
                *mem(a + 0xF) = es[i].flags;
            }
        }

        // ring object: 16 records of 8 bytes (key, value); the index word at +0x84
        struct RingModel { uint32_t keys[16], vals[16]; };

        void testSelectRange()
        {
            if constexpr (!kOnDisc_Game_SelectEntryRangeByThreshold)
                return;
            const int32_t thresholds[6] = {0, 1, 1, 1, 2, 2};
            Lcg rng{12345u};
            for (uint32_t trial = 0; trial < 600; ++trial)
            {
                installArena();
                const uint32_t count = rng.next() % 9;
                std::vector<Entry> es;
                for (uint32_t i = 0; i < count; ++i)
                {
                    Entry e;
                    e.word0 = 0x1000u + (rng.next() % 4);
                    e.key = 0x2000u + (rng.next() % 6);
                    e.d = static_cast<uint8_t>(rng.next() % 200);
                    e.e = static_cast<uint8_t>(rng.next() % 4);
                    e.flags = static_cast<uint8_t>(rng.next() % 16);
                    if (trial % 7 == 0)
                        e.e = static_cast<uint8_t>(0x80 + rng.next() % 4); // bytes above 0x7f: compared as 0..255 values
                    es.push_back(e);
                }
                writeEntries(es);
                // the ring: key k (0x2000 + k) at record (3k + trial) % 16 with the value 0x1000 + (k + trial) % 5 (some do not match word 0)
                RingModel ring;
                for (uint32_t i = 0; i < 16; ++i)
                {
                    ring.keys[i] = 0x9000u + i; // none matches
                    ring.vals[i] = 0;
                }
                for (uint32_t k = 0; k < 6; ++k)
                {
                    if ((k + trial) % 4 == 3)
                        continue; // this key is absent from the ring
                    const uint32_t r = (3 * k + trial) % 16;
                    ring.keys[r] = 0x2000u + k;
                    ring.vals[r] = 0x1000u + (k + trial) % 5;
                }
                for (uint32_t i = 0; i < 16; ++i)
                {
                    W32(kRing + i * 8, ring.keys[i]);
                    W32(kRing + i * 8 + 4, ring.vals[i]);
                }
                W32(kRing + 0x84, trial % 16);
                for (uint32_t i = 0; i < 6; ++i)
                    W32(kData_Table6_2e0260 + 4 * i, static_cast<uint32_t>(thresholds[i]));
                const uint64_t selChoices[] = {0, 1, 2, 3, 4, 5, 6, 7, 0x100000000ull, 0x100000001ull, 0xFFFFFFFFFFFFFFFFull, 0x8000000000000000ull};
                const uint64_t sel = selChoices[trial % 12 < 6 ? (trial % 12) : (trial % 12)];
                const bool useRing = (trial % 3) != 0;
                const uint64_t ringArg = useRing ? ((trial % 5 == 0) ? (0x100000000ull | kRing) : kRing) : 0ull;
                const bool useSum = (trial % 4) != 0;
                W32(kOuts + 0, 0xDEADBEEFu);
                W32(kOuts + 4, 0xDEADBEEFu);
                W32(kOuts + 8, 0xDEADBEEFu);
                const std::vector<uint8_t> entriesBefore(mem(kEntries), mem(kEntries) + 32 * count + 32);

                // ---- the model
                std::vector<uint8_t> entriesExpect = entriesBefore;
                int32_t expectRet = 0;
                uint32_t expFirst = 0xDEADBEEFu, expEnd = 0xDEADBEEFu, expSum = 0xDEADBEEFu;
                uint32_t expRingIdx = trial % 16;
                if (sel < 6)
                {
                    const int32_t thr = thresholds[sel];
                    int32_t best = -1, bestIdx = -1, endIdx = static_cast<int32_t>(count);
                    for (uint32_t i = 0; i < count; ++i)
                    {
                        const int32_t e = es[i].e;
                        if (thr < e)
                        {
                            endIdx = static_cast<int32_t>(i);
                            break;
                        }
                        if (best < e)
                        {
                            best = e;
                            bestIdx = static_cast<int32_t>(i);
                        }
                    }
                    if (bestIdx >= 0)
                    {
                        expFirst = static_cast<uint32_t>(bestIdx);
                        expEnd = static_cast<uint32_t>(endIdx);
                        uint32_t sum = 0;
                        int32_t counted = 0;
                        bool bit1 = false;
                        for (int32_t i = bestIdx; i < endIdx; ++i)
                        {
                            uint8_t &fl = entriesExpect[32 * i + 0xF];
                            fl = static_cast<uint8_t>(fl & 0xF7);
                            sum += es[i].d;
                            bool keep = true;
                            if ((fl & 1) && (fl & 4))
                                keep = false;
                            else if (ringArg != 0)
                            {
                                // Game_FindRingEntry: the record whose key is the entry's key (keys are unique here)
                                for (uint32_t r = 0; r < 16; ++r)
                                {
                                    if (ring.keys[r] == es[i].key)
                                    {
                                        expRingIdx = r;
                                        if (ring.vals[r] == es[i].word0)
                                        {
                                            keep = false;
                                            fl = static_cast<uint8_t>(fl | 8);
                                        }
                                        break;
                                    }
                                }
                            }
                            if (keep)
                            {
                                if (fl & 2)
                                    bit1 = true;
                                counted += es[i].d;
                            }
                        }
                        expSum = sum;
                        expectRet = bit1 ? -1 : counted;
                    }
                }
                const int32_t ret = Game_SelectEntryRangeByThreshold(gptr<void>(kSelf), sel, gptr<uint32_t>(kOuts), gptr<uint32_t>(kOuts + 4),
                                                                     useSum ? gptr<int32_t>(kOuts + 8) : gptr<int32_t>(0u), ringArg);
                GA2T_CHECK(ret == expectRet);
                GA2T_CHECK(R32(kOuts) == expFirst && R32(kOuts + 4) == expEnd);
                GA2T_CHECK(R32(kOuts + 8) == (useSum ? expSum : 0xDEADBEEFu));
                GA2T_CHECK(std::memcmp(mem(kEntries), entriesExpect.data(), entriesExpect.size()) == 0);
                GA2T_CHECK(R32(kRing + 0x84) == expRingIdx);
            }
        }

        // ------------------------------------------------------------------------------------------------ C01280
        void testAxisScales()
        {
            if constexpr (!kOnDisc_Game_SetupAxisScalesFromTables)
                return;
            beginCtx();
            Lcg rng{777u};
            const int64_t flags[] = {0, 1, -1, 0x100000000ll, 7, static_cast<int64_t>(0x8000000000000000ull)};
            for (uint32_t trial = 0; trial < 120; ++trial)
            {
                installArena();
                const uint32_t k = trial % 3;
                const int32_t n = 1 + static_cast<int32_t>(rng.next() % 3);
                const uint32_t x = rng.next() % 3;
                const int32_t a = static_cast<int32_t>(rng.next() % 15) - 5;
                const int64_t flag = flags[trial % 6];
                const int32_t c = 80; // kData_Word_2e74c0 is the word 4 of the range-high table (0x2e74b0): 80 below
                W32(kSelf + 0x1AC, k);
                W32(kSelf + 0x100 + 4 * k, static_cast<uint32_t>(n));
                W32(kSelf + 0x118 + 4 * k, x);
                W32(kSelf + 0x130 + 4 * k, static_cast<uint32_t>(a));
                for (uint32_t i = 0; i < 0x200; ++i)
                {
                    W32(kSelf + 4 + 0x410 + 4 * i, static_cast<uint32_t>(static_cast<int32_t>((i * 37 + trial * 11) % 200) - 80));
                    W32(kSelf + 4 + 0x530 + 4 * i, static_cast<uint32_t>(static_cast<int32_t>((i * 13 + trial * 5) % 9) - 3));
                }
                for (uint32_t i = 0; i < 6; ++i)
                {
                    W32(kData_RangeLow_2fa998 + 4 * i, 0u);
                    W32(kData_RangeHigh_2fa9b0 + 4 * i, 80u); // scale 80 / 80 = 1.0: the callee stores the values as floats
                }
                W32(kSelf + 0x96C, kBuf);
                GA2T_CHECK(R32(kData_Word_2e74c0) == static_cast<uint32_t>(c)); // the word read by the function is the high bound of axis 4
                Game_SetupAxisScalesFromTables(gptr<void>(kSelf), flag);
                for (uint32_t i = 0; i < 6; ++i)
                {
                    const uint32_t idx = 6 * x + 12 * static_cast<uint32_t>(n - 1) + i;
                    int32_t av = a;
                    if (flag != 0)
                        av += static_cast<int32_t>(R32(kSelf + 4 + 0x530 + 4 * idx));
                    const int32_t v = static_cast<int32_t>(R32(kSelf + 4 + 0x410 + 4 * idx));
                    float f1 = static_cast<float>(av - 2) * f_of(0x3DCCCCCCu);
                    int32_t expA, expB;
                    if (i == 4)
                    {
                        f1 = 1.0f - f1;
                        float f0 = static_cast<float>(v) * f1;
                        f0 = f0 >= 0.0f ? f0 + 0.5f : f0 - 0.5f;
                        expB = c - v;
                        expA = c - static_cast<int32_t>(f0);
                    }
                    else
                    {
                        f1 = f1 + 1.0f;
                        float f0 = static_cast<float>(v) * f1;
                        f0 = f0 >= 0.0f ? f0 + 0.5f : f0 - 0.5f;
                        expB = v;
                        expA = static_cast<int32_t>(f0);
                    }
                    // the callee (Game_SetupAxisScales) leaves (A[i] - 0) * 1.0 at +0x34 and (B[i] - 0) * 1.0 at +0x30 of entry i
                    GA2T_CHECK(RF(kBuf + 0xC + 8 * i + 0x34) == static_cast<float>(expA));
                    GA2T_CHECK(RF(kBuf + 0xC + 8 * i + 0x30) == static_cast<float>(expB));
                }
            }
        }
    }

    int runWt15State()
    {
        installArena();
        const int before = counters().failures;
        testKeyedText();
        testSlide();
        testSelectRange();
        testAxisScales();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt15State);
} // namespace tests
GA2_END_DISC_NS
