// Art-free tests of the median-cut colour quantiser C00979 (wave t136), compiled once per disc. The expected results come from a
// model written in a different shape from the native: whole colour sets as vectors, boxes as lists of entry indices, the
// weighted averages and the value ranges recomputed from scratch after every cut. Two cases are also worked out by hand
// from the listing. The real callees run (the hash table builders C00976 / C00977, C00978, memset, qsort with C00985, and the heap
// allocator C00022 / C00024 on a seeded default heap).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t136.h"
#include "w_t36_support.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kSrc = 0x00b00000u, kOut = 0x00b40000u, kWork = 0x00a00000u, kHeapBlock = 0x00c00000u;
        constexpr uint32_t kHeapBlockSize = 0x40000u, kStack = 0x01fc0000u, kRa = 0x12345678u;

        struct Entry
        {
            uint8_t c[4];
            uint32_t weight;
            int group;
        };

        struct Scene
        {
            int mode;                      // 0: words, 1: R, G, B bytes
            std::vector<uint32_t> keys;    // pixel values (mode 1: 24 bit)
            int64_t maxColours;
        };

        struct Env
        {
            R5900Context *old = ::ga2::g_env.ctx;
            R5900Context &ctx;
            struct PlainScope
            {
                PS2Runtime runtime;
                PS2Runtime *old = ::ga2::g_env.runtime;
                PlainScope() { ::ga2::g_env.runtime = &runtime; }
                ~PlainScope() { ::ga2::g_env.runtime = old; }
            };
            PlainScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            PS2Runtime::RecompiledFunction oldCompare{};
            bool hadCompare = false;
            static void compareHandler(uint8_t *arena, R5900Context *c, PS2Runtime *rt)
            {
                ::ga2::abi::callin<&Common_CompareRecordWords_C00985, 0u>(arena, c, rt);
            }
            Env() : ctx(boot())
            {
                hadCompare = scope.runtime.hasFunction(kAddr_Common_CompareRecordWords_C00985);
                if (hadCompare)
                    oldCompare = scope.runtime.lookupFunction(kAddr_Common_CompareRecordWords_C00985);
                GA2T_CHECK(scope.runtime.registerFunction(kAddr_Common_CompareRecordWords_C00985, &compareHandler));
            }
            ~Env()
            {
                scope.runtime.registerFunction(kAddr_Common_CompareRecordWords_C00985, oldCompare);
                ::ga2::g_env.ctx = old;
            }
            void reseed(bool heap)
            {
                installArena();
                if (heap)
                    seedHeap(kData_Heap_C00979, kHeapBlock, kHeapBlockSize);
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack);
                set(ctx, 31u, kRa);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
            }
        };

        uint32_t lumaOf(uint32_t word)
        {
            return (word & 0xFFu) * 0xBADu + ((word >> 8) & 0xFFu) * 0x16EAu + ((word >> 16) & 0xFFu) * 0x479u;
        }

        // the unique colours of the pixels in the order of first appearance, with their counts
        std::vector<Entry> uniqueEntries(const Scene &s)
        {
            std::vector<uint32_t> order;
            std::vector<Entry> entries;
            for (uint32_t key : s.keys)
            {
                const uint32_t word = s.mode == 1 ? (0x80000000u | (key & 0xFFFFFFu)) : key;
                size_t at = 0;
                while (at < order.size() && order[at] != word)
                    ++at;
                if (at == order.size())
                {
                    order.push_back(word);
                    Entry e{{static_cast<uint8_t>(word), static_cast<uint8_t>(word >> 8), static_cast<uint8_t>(word >> 16),
                             static_cast<uint8_t>(word >> 24)},
                            0u, 0};
                    entries.push_back(e);
                }
                ++entries[at].weight;
            }
            return entries;
        }

        struct BoxStats
        {
            uint32_t total = 0;
            uint32_t avg[4] = {0, 0, 0, 0};
            int lo[4] = {255, 255, 255, 255}, hi[4] = {0, 0, 0, 0};
        };

        BoxStats statsOf(const std::vector<Entry> &entries, int group)
        {
            BoxStats b;
            uint32_t sum[4] = {0, 0, 0, 0};
            for (const Entry &e : entries)
            {
                if (e.group != group)
                    continue;
                b.total += e.weight;
                for (int ch = 0; ch < 4; ++ch)
                {
                    sum[ch] += e.c[ch] * e.weight;
                    b.lo[ch] = std::min<int>(b.lo[ch], e.c[ch]);
                    b.hi[ch] = std::max<int>(b.hi[ch], e.c[ch]);
                }
            }
            if (b.total != 0u)
                for (int ch = 0; ch < 4; ++ch)
                    b.avg[ch] = sum[ch] / b.total;
            return b;
        }

        struct Expect
        {
            uint64_t result = 0;
            std::vector<uint32_t> out;        // the 256 output words
            std::vector<uint32_t> palette;    // the palette words before sorting
            std::vector<Entry> entries;       // with the final groups
            std::vector<BoxStats> boxes;
            bool cut = false;
            bool ambiguous = false;           // two different palette words with equal sort keys
        };

        Expect model(const Scene &s)
        {
            Expect x;
            x.entries = uniqueEntries(s);
            const int64_t n = static_cast<int64_t>(x.entries.size());
            if (s.maxColours >= n)
            {
                for (const Entry &e : x.entries)
                    x.palette.push_back(e.c[0] | (static_cast<uint32_t>(e.c[1]) << 8) | (static_cast<uint32_t>(e.c[2]) << 16) |
                                        (static_cast<uint32_t>(e.c[3]) << 24));
                x.result = static_cast<uint64_t>(n);
            }
            else
            {
                x.cut = true;
                int boxCount = 1;
                for (int64_t cutNo = 0; cutNo < s.maxColours - 1; ++cutNo)
                {
                    int bestBox = -1;
                    int64_t bestScore = -1;
                    for (int b = 0; b < boxCount; ++b)
                    {
                        const BoxStats st = statsOf(x.entries, b);
                        if (st.total == 0u)
                            continue;
                        for (int ch = 0; ch < 4; ++ch)
                        {
                            const int64_t score = static_cast<int32_t>(static_cast<uint32_t>(st.hi[ch] - st.lo[ch]) * st.total);
                            if (bestScore < score)
                            {
                                bestScore = score;
                                bestBox = b;
                            }
                        }
                    }
                    const BoxStats st = statsOf(x.entries, bestBox);
                    int channel = 0, widest = -1;
                    for (int ch = 0; ch < 4; ++ch)
                        if (widest < st.hi[ch] - st.lo[ch])
                        {
                            widest = st.hi[ch] - st.lo[ch];
                            channel = ch;
                        }
                    for (Entry &e : x.entries)
                        if (e.group == bestBox && e.c[channel] > st.avg[channel])
                            e.group = boxCount;
                    ++boxCount;
                }
                for (int b = 0; b < boxCount; ++b)
                {
                    const BoxStats st = statsOf(x.entries, b);
                    x.boxes.push_back(st);
                    x.palette.push_back((st.avg[0] & 0xFFu) | ((st.avg[1] & 0xFFu) << 8) | ((st.avg[2] & 0xFFu) << 16) |
                                        ((st.avg[3] & 0xFFu) << 24));
                }
                x.result = static_cast<uint64_t>(s.maxColours);
                if (s.maxColours <= 0)
                    x.palette.clear();
            }
            std::vector<uint32_t> sorted = x.palette;
            std::stable_sort(sorted.begin(), sorted.end(), [](uint32_t a, uint32_t b) {
                const uint32_t la = lumaOf(a), lb = lumaOf(b);
                return la != lb ? la < lb : (a >> 24) < (b >> 24);
            });
            for (size_t i = 0; i + 1 < sorted.size(); ++i)
                if (lumaOf(sorted[i]) == lumaOf(sorted[i + 1]) && (sorted[i] >> 24) == (sorted[i + 1] >> 24) && sorted[i] != sorted[i + 1])
                    x.ambiguous = true;
            x.out.assign(256, 0u);
            if (x.result < 0x8000000000000000ull)
                for (size_t i = 0; i < sorted.size() && i < 256; ++i)
                    x.out[i] = sorted[i];
            return x;
        }

        // the scene in guest memory
        void load(const Scene &s)
        {
            for (size_t i = 0; i < s.keys.size(); ++i)
            {
                if (s.mode == 1)
                {
                    mem(kSrc)[3 * i] = static_cast<uint8_t>(s.keys[i]);
                    mem(kSrc)[3 * i + 1] = static_cast<uint8_t>(s.keys[i] >> 8);
                    mem(kSrc)[3 * i + 2] = static_cast<uint8_t>(s.keys[i] >> 16);
                }
                else
                    put32(kSrc + 4u * static_cast<uint32_t>(i), s.keys[i]);
            }
            std::memset(mem(kWork), 0x5a, 0x10000u + 16u * static_cast<uint32_t>(s.keys.size()));
            std::memset(mem(kOut), 0xee, 0x440u);
        }

        uint64_t call(const Scene &s, uint64_t work, int64_t mode)
        {
            return Common_QuantizeColours_C00979(gptr<void>(kOut), gptr<const void>(kSrc), mode, static_cast<int32_t>(s.keys.size()),
                                                 s.maxColours, work);
        }

        uint32_t entryAddress(uint32_t index) { return get32(kData_Word_C00979_table) + 16u * index; }

        // memory after a call with the work block at kWork against the model
        void verify(const Scene &s, const Expect &x, uint64_t result, uint32_t line)
        {
            const int before = ::ga2test::counters().failures;
            GA2T_CHECK(result == x.result);
            bool outOk = true;
            for (uint32_t i = 0; i < 256; ++i)
                outOk = outOk && get32(kOut + 4u * i) == x.out[i];
            GA2T_CHECK(outOk);
            GA2T_CHECK(get32(kOut + 0x400u) == 0xeeeeeeeeu);
            const uint32_t count = static_cast<uint32_t>(s.keys.size());
            const uint32_t boxes = kWork + 16u * count + 0x4000u, palette = boxes + 0xA000u, records = palette + 0x400u;
            GA2T_CHECK(get32(kData_Word_C00979_table) == kWork && get32(kData_Word_C00979_count) == x.entries.size());
            for (uint32_t i = 0; i < x.entries.size(); ++i)
            {
                GA2T_CHECK(get32(entryAddress(i) + 4u) == x.entries[i].weight);
                if (x.cut)
                    GA2T_CHECK(static_cast<int>(get32(entryAddress(i) + 0xCu)) == x.entries[i].group);
                else
                    GA2T_CHECK(get32(entryAddress(i) + 0xCu) == 0x5a5a5a5au);
            }
            if (!x.cut)
            {
                for (uint32_t i = 0; i < 256; ++i)
                    GA2T_CHECK(get32(palette + 4u * i) == (i < x.palette.size() ? x.palette[i] : 0u));
            }
            else
            {
                for (uint32_t b = 0; b < x.boxes.size(); ++b)
                {
                    const uint32_t rec = boxes + 0xA0u * b;
                    if (x.boxes[b].total == 0u)
                        continue;
                    GA2T_CHECK(get32(rec + 0x18u) == x.boxes[b].total);
                    for (uint32_t ch = 0; ch < 4; ++ch)
                    {
                        GA2T_CHECK(get32(rec + 8u + 4u * ch) == x.boxes[b].avg[ch]);
                        GA2T_CHECK(*mem(rec + ch) == x.boxes[b].hi[ch] && *mem(rec + 4u + ch) == x.boxes[b].lo[ch]);
                    }
                    if (b < x.palette.size())
                        GA2T_CHECK(get32(palette + 4u * b) == x.palette[b]);
                }
            }
            // the sort records of the palette in the final order: (index, luma, alpha) with the palette word's keys
            if (x.result != 0u && x.result < 0x8000000000000000ull)
            {
                const uint32_t n = static_cast<uint32_t>(x.result);
                uint32_t previous = 0;
                for (uint32_t i = 0; i < n; ++i)
                {
                    const uint32_t index = get32(records + 12u * i);
                    GA2T_CHECK(index < n);
                    const uint32_t word = get32(palette + 4u * index);
                    GA2T_CHECK(get32(records + 12u * i + 4u) == lumaOf(word) && get32(records + 12u * i + 8u) == (word >> 24));
                    GA2T_CHECK(get32(kOut + 4u * i) == word);
                    if (i != 0u)
                        GA2T_CHECK(get32(records + 12u * i + 4u) >= previous);
                    previous = get32(records + 12u * i + 4u);
                }
            }
            if (::ga2test::counters().failures != before)
                std::fprintf(stderr, "  (scene check at test line %u, mode %d, %zu pixels, maxColours %lld)\n", line, s.mode,
                             s.keys.size(), static_cast<long long>(s.maxColours));
        }

        struct Lcg
        {
            uint64_t s;
            uint32_t next()
            {
                s = s * 6364136223846793005ull + 1442695040888963407ull;
                return static_cast<uint32_t>(s >> 33);
            }
        };
    }

    int runWT136QuantizeHand()
    {
        const int before = ::ga2test::counters().failures;
        Env env;
        // Worked by hand from the listing: red values 0 (weight 1), 10 (weight 1) and 200 (weight 2). One cut at the
        // average of the red channel, (0 + 10 + 400) / 4 = 102; 200 moves to the new box; the boxes average 5 and 200.
        {
            env.reseed(false);
            Scene s{0, {0x00000000u, 0x0000000Au, 0x000000C8u, 0x000000C8u}, 2};
            load(s);
            const uint64_t r = call(s, kWork, 0);
            GA2T_CHECK(r == 2u);
            GA2T_CHECK(get32(kOut) == 0x00000005u && get32(kOut + 4) == 0x000000C8u && get32(kOut + 8) == 0u);
            GA2T_CHECK(get32(kOut + 0x3fc) == 0u && get32(kOut + 0x400) == 0xeeeeeeeeu);
            GA2T_CHECK(get32(kData_Word_C00979_count) == 3u);
            GA2T_CHECK(get32(entryAddress(0) + 0xC) == 0u && get32(entryAddress(1) + 0xC) == 0u && get32(entryAddress(2) + 0xC) == 1u);
            GA2T_CHECK(get32(entryAddress(2) + 4) == 2u);
            const uint32_t boxes = kWork + 16u * 4u + 0x4000u;
            GA2T_CHECK(get32(boxes + 8) == 5u && get32(boxes + 0xA0 + 8) == 200u && get32(boxes + 0x18) == 2u && get32(boxes + 0xA0 + 0x18) == 2u);
            GA2T_CHECK(*mem(boxes + 0) == 10u && *mem(boxes + 4) == 0u && *mem(boxes + 0xA0) == 200u && *mem(boxes + 0xA0 + 4) == 200u);
            // the palette words sit at +0xa000 and the sort records (index, luma, alpha) after them
            GA2T_CHECK(get32(boxes + 0xA000) == 5u && get32(boxes + 0xA004) == 200u && get32(boxes + 0xA008) == 0x5a5a5a5au);
            GA2T_CHECK(get32(boxes + 0xA400) == 0u && get32(boxes + 0xA404) == 5u * 0xBADu && get32(boxes + 0xA408) == 0u);
            GA2T_CHECK(get32(boxes + 0xA40C) == 1u && get32(boxes + 0xA410) == 200u * 0xBADu && get32(boxes + 0xA414) == 0u);
        }
        // Three colours (mode 1, alpha 0x80): A = (10,10,10), B = (10,10,200), C = (250,0,0); one cut. Red has the widest
        // range (240 * 3 = 720): average (10 + 10 + 250) / 3 = 90 moves C out; box 0 {A, B} averages (10, 10, 105, 0x80), box 1
        // is C. By luma (10 * 2989 + 10 * 5866 + 105 * 1145 = 208775 against 747250) the output is box 0, box 1.
        {
            env.reseed(false);
            Scene s{1, {0x0A0A0Au, 0xC80A0Au, 0x0000FAu}, 2};
            load(s);
            const uint64_t r = call(s, kWork, 1);
            GA2T_CHECK(r == 2u);
            GA2T_CHECK(get32(kOut) == 0x80690A0Au && get32(kOut + 4) == 0x800000FAu && get32(kOut + 8) == 0u);
            GA2T_CHECK(get32(entryAddress(0) + 0xC) == 0u && get32(entryAddress(1) + 0xC) == 0u && get32(entryAddress(2) + 0xC) == 1u);
            const uint32_t palette = kWork + 16u * 3u + 0x4000u + 0xA000u;
            GA2T_CHECK(get32(palette) == 0x80690A0Au && get32(palette + 4) == 0x800000FAu);
        }
        // with at least as many colours as entries the entries are the palette (sorted by luma): 3 entries, 5 allowed
        {
            env.reseed(false);
            Scene s{0, {0x00112233u, 0x00000001u, 0x00112233u, 0xFF000000u}, 5};
            load(s);
            const uint64_t r = call(s, kWork, 0);
            // luma: 0x00112233 -> 0x33 * 0xbad + 0x22 * 0x16ea + 0x11 * 0x479 ; 1 -> 0xbad; 0xff000000 -> 0 (alpha sorts last)
            GA2T_CHECK(r == 3u);
            GA2T_CHECK(get32(kOut) == 0xFF000000u && get32(kOut + 4) == 0x00000001u && get32(kOut + 8) == 0x00112233u && get32(kOut + 12) == 0u);
            const uint32_t palette = kWork + 16u * 4u + 0x4000u + 0xA000u;
            GA2T_CHECK(get32(palette) == 0x00112233u && get32(palette + 4) == 1u && get32(palette + 8) == 0xFF000000u);
            GA2T_CHECK(get32(palette + 12) == 0u && get32(palette + 0x3fc) == 0u);
        }
        // a single colour: one box, no cut; the output is the average colour of all entries
        {
            env.reseed(false);
            Scene s{0, {0x04030201u, 0x08070605u, 0x08070605u}, 1};
            load(s);
            const uint64_t r = call(s, kWork, 0);
            // averages: R (1 + 5 + 5) / 3 = 3, G (2 + 6 + 6) / 3 = 4, B (3 + 7 + 7) / 3 = 5, A (4 + 8 + 8) / 3 = 6
            GA2T_CHECK(r == 1u);
            GA2T_CHECK(get32(kOut) == 0x06050403u && get32(kOut + 4) == 0u);
        }
        // maxColours 0 (and negative): the box is built, nothing is a palette entry, the result is the register
        {
            env.reseed(false);
            Scene s{0, {1u, 2u, 3u}, 0};
            load(s);
            GA2T_CHECK(call(s, kWork, 0) == 0u);
            bool zero = true;
            for (uint32_t i = 0; i < 256; ++i)
                zero = zero && get32(kOut + 4u * i) == 0u;
            GA2T_CHECK(zero && get32(kOut + 0x400) == 0xeeeeeeeeu);
            GA2T_CHECK(get32(entryAddress(0) + 0xC) == 0u && get32(entryAddress(2) + 0xC) == 0u);
        }
        ::ga2::g_env.ctx = nullptr;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT136QuantizeHand);

    int runWT136QuantizeModel()
    {
        const int before = ::ga2test::counters().failures;
        Env env;
        Lcg rng{0x136136136ull};
        int checked = 0;
        for (int round = 0; round < 90; ++round)
        {
            Scene s;
            s.mode = round & 1;
            const uint32_t pool = 2u + rng.next() % 40u;
            std::vector<uint32_t> colours;
            for (uint32_t i = 0; i < pool; ++i)
            {
                uint32_t c = rng.next() * 2654435761u + rng.next();
                if (round % 3 == 0)
                    c &= 0x0F0F0F0Fu; // narrow ranges: many equal values per channel
                colours.push_back(s.mode == 1 ? (c & 0xFFFFFFu) : c);
            }
            const uint32_t pixels = pool + rng.next() % 60u;
            for (uint32_t i = 0; i < pixels; ++i)
                s.keys.push_back(i < pool ? colours[i] : colours[rng.next() % pool]);
            const size_t unique = uniqueEntries(s).size();
            switch (round % 5)
            {
            case 0: s.maxColours = 1; break;
            case 1: s.maxColours = static_cast<int64_t>(unique) + rng.next() % 3; break; // at or above the entries
            case 2: s.maxColours = static_cast<int64_t>(unique) - 1; break;
            default: s.maxColours = 2 + rng.next() % unique; break;
            }
            if (s.maxColours < 1)
                s.maxColours = 1;
            const Expect x = model(s);
            if (x.ambiguous)
                continue;
            env.reseed(false);
            load(s);
            const uint64_t r = call(s, kWork, s.mode);
            verify(s, x, r, __LINE__);
            ++checked;
        }
        GA2T_CHECK(checked > 60);
        ::ga2::g_env.ctx = nullptr;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT136QuantizeModel);

    int runWT136QuantizeEdges()
    {
        const int before = ::ga2test::counters().failures;
        Env env;
        Scene base{0, {0x00030201u, 0x00060504u, 0x00090807u, 0x000C0B0Au, 0x00030201u}, 3};
        const Expect x = model(base);
        GA2T_CHECK(!x.ambiguous);
        // the whole work register is tested: a value with upper bits and a zero low word still counts as a block (it is used
        // as the base address of its low word); the same results as for the plain block
        const uint64_t works[] = {kWork, 0x100000000ull + kWork, 0xffffffff00000000ull + kWork};
        for (uint64_t work : works)
        {
            env.reseed(false);
            load(base);
            const uint64_t r = call(base, work, 0);
            verify(base, x, r, __LINE__);
        }
        // the mode is a whole register: only exactly 0 and 1 select a table builder; anything else returns 0 and touches
        // neither the output nor the block (the table globals keep their old words)
        const int64_t modes[] = {2, -1, 0x100000000ll, 0x100000001ll, static_cast<int64_t>(0x8000000000000000ull)};
        for (int64_t mode : modes)
        {
            env.reseed(false);
            load(base);
            put32(kData_Word_C00979_table, 0x11111111u);
            put32(kData_Word_C00979_count, 0x22222222u);
            const uint64_t r = call(base, kWork, mode);
            GA2T_CHECK(r == 0u);
            GA2T_CHECK(get32(kOut) == 0xeeeeeeeeu && get32(kOut + 0x3fc) == 0xeeeeeeeeu);
            GA2T_CHECK(get32(kData_Word_C00979_table) == 0x11111111u && get32(kData_Word_C00979_count) == 0x22222222u);
            GA2T_CHECK(*mem(kWork) == 0x5au && *mem(kWork + 0x4000u + 16u * 5u) == 0x5au);
        }
        // maxColours is a whole register: a negative one (here -1: fewer than the entries) cuts nothing, returns 0 for 0 and
        // takes the cut path for any value below the entry count
        {
            env.reseed(false);
            Scene s = base;
            s.maxColours = 0;
            load(s);
            GA2T_CHECK(call(s, kWork, 0) == 0u);
        }
        // maxColours exactly the entry count (4 unique): not below, so the entries are the palette
        {
            env.reseed(false);
            Scene s = base;
            s.maxColours = 4;
            const Expect e = model(s);
            load(s);
            const uint64_t r = call(s, kWork, 0);
            verify(s, e, r, __LINE__);
            GA2T_CHECK(r == 4u);
        }
        // a block allocated here (work register zero): the same results, and the block is released again (the next
        // allocation of that size returns the same block)
        for (int variant = 0; variant < 2; ++variant)
        {
            env.reseed(true);
            Scene s = base;
            if (variant == 1)
                s.maxColours = 9; // the entry table path
            const Expect e = model(s);
            load(s);
            const uint64_t r = call(s, 0u, 0);
            GA2T_CHECK(r == e.result);
            bool outOk = true;
            for (uint32_t i = 0; i < 256; ++i)
                outOk = outOk && get32(kOut + 4u * i) == e.out[i];
            GA2T_CHECK(outOk);
            const uint32_t block = get32(kData_Word_C00979_table);
            GA2T_CHECK(block >= kHeapBlock && block < kHeapBlock + kHeapBlockSize);
            const uint32_t again = C00022(gptr<void>(kData_Heap_C00979), 0xF000u + 16u * 5u, 0x10u,
                                          gptr<const char>(kData_Str_C00979_name), gptr<const char>(kData_Str_C00979_file), 1u).addr;
            GA2T_CHECK(again == block);
        }
        // an invalid mode with an allocated block: allocated and released, 0 returned
        {
            env.reseed(true);
            load(base);
            const uint64_t r = call(base, 0u, 5);
            GA2T_CHECK(r == 0u && get32(kOut) == 0xeeeeeeeeu);
            const uint32_t again = C00022(gptr<void>(kData_Heap_C00979), 0xF000u + 16u * 5u, 0x10u,
                                          gptr<const char>(kData_Str_C00979_name), gptr<const char>(kData_Str_C00979_file), 1u).addr;
            GA2T_CHECK(again >= kHeapBlock && again < kHeapBlock + kHeapBlockSize);
        }
        ::ga2::g_env.ctx = nullptr;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT136QuantizeEdges);

    // entered as the guest does (pc at the entry): the same memory and results, and the machine state the original leaves
    int runWT136QuantizeGuestEntry()
    {
        const int before = ::ga2test::counters().failures;
        Env env;
        Lcg rng{0x7a11ull};
        for (int variant = 0; variant < 4; ++variant)
        {
            Scene s;
            s.mode = variant & 1;
            std::vector<uint32_t> colours;
            for (uint32_t i = 0; i < 12; ++i)
                colours.push_back((rng.next() * 40503u) & (s.mode == 1 ? 0xFFFFFFu : 0xFFFFFFFFu));
            for (uint32_t i = 0; i < 30; ++i)
                s.keys.push_back(colours[i < 12 ? i : rng.next() % 12]);
            s.maxColours = variant < 2 ? 5 : 40; // cut / entry table
            const Expect x = model(s);
            if (x.ambiguous)
                continue;
            const bool heap = variant == 1 || variant == 3;
            // the reference run: not entered at the entry
            env.reseed(heap);
            load(s);
            const uint64_t plain = call(s, heap ? 0u : kWork, s.mode);
            const std::vector<uint8_t> arena(mem(0), mem(0) + 0x2000000u);
            // the guest run
            env.reseed(heap);
            load(s);
            env.ctx.pc = kAddr_Common_QuantizeColours_C00979;
            env.ctx.branch_pc = 0x00dec0deu;
            env.ctx.in_delay_slot = true;
            set(env.ctx, 29u, kStack);
            set(env.ctx, 31u, kRa);
            for (unsigned r : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u})
                set(env.ctx, r, 0x1234000000000000ull + r);
            const uint64_t guest = call(s, heap ? 0u : kWork, s.mode);
            GA2T_CHECK(guest == plain);
            GA2T_CHECK(get(env.ctx, 2u) == plain);
            GA2T_CHECK(env.ctx.pc == kRa && env.ctx.branch_pc == kAddr_Common_QuantizeColours_C00979 + 0x598u && !env.ctx.in_delay_slot);
            GA2T_CHECK(get(env.ctx, 29u) == kStack && get(env.ctx, 31u) == kRa);
            for (unsigned r : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 30u})
                GA2T_CHECK(get(env.ctx, r) == 0x1234000000000000ull + r);
            GA2T_CHECK(std::memcmp(arena.data(), mem(0), kStack - 0x1000u) == 0);
            if (!heap)
                verify(s, x, guest, __LINE__);
        }
        ::ga2::g_env.ctx = nullptr;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWT136QuantizeGuestEntry);
}
GA2_END_DISC_NS
