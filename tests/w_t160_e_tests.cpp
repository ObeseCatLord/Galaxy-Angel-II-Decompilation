// t160: unpacking the frame block (C04239). The expected memory is built from the block's layout in words: `count` records of
// 9 words, the fixed tables, a header, three lists and a trailer.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t160.h"
#include "w_t160_support.h"

#include <cstdio>
#include <map>
#include <vector>

#define V160(address) kData_V##address##_C04239_t160

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t160test;

    namespace
    {
        // the bytes the model changes, by guest address
        struct Model
        {
            std::map<uint32_t, uint8_t> bytes;
            uint8_t get(uint32_t at) const
            {
                const auto found = bytes.find(at);
                return found != bytes.end() ? found->second : *mem(at);
            }
            void b(uint32_t at, uint32_t v) { bytes[at] = static_cast<uint8_t>(v); }
            void h(uint32_t at, uint32_t v)
            {
                b(at, v);
                b(at + 1u, v >> 8);
            }
            void w(uint32_t at, uint32_t v)
            {
                h(at, v);
                h(at + 2u, v >> 16);
            }
            uint32_t h16(uint32_t at) const { return get(at) | (get(at + 1u) << 8); }
        };
    }

    int runW160Unpack()
    {
        const int before = counters().failures;
        struct Case
        {
            std::vector<uint32_t> slots; // one per record
            std::vector<uint32_t> low;   // id bits 0..1 per record
            int32_t extra, triples;
            uint32_t phase;
            uint8_t keep, hold, skip;
            bool unchanged;
        };
        const Case cases[]{
            {{}, {}, 0, 0, 2u, 0u, 0u, 0u, false},
            {{5u}, {0u}, 3, 2, 1u, 1u, 1u, 1u, false},
            {{7u, 47u, 7u}, {2u, 0u, 3u}, -1, -5, 0u, 0u, 1u, 0u, false},
            {{0u, 1u, 2u, 3u}, {0u, 1u, 0u, 0u}, 5, 1, 2u, 1u, 0u, 1u, false},
            {{9u}, {1u}, 0, 0, 2u, 0u, 0u, 0u, true},
        };
        const uint32_t s = V160(7eca00);
        for (const bool guest : {false, true})
            for (const Case &c : cases)
            {
                World w;
                GA2T_CHECK(w.env.ok);
                if (!w.env.ok)
                    return counters().failures - before;
                const uint32_t n = static_cast<uint32_t>(c.slots.size());
                const uint32_t extra = c.extra > 0 ? static_cast<uint32_t>(c.extra) : 0u;
                const uint32_t triples = c.triples > 0 ? static_cast<uint32_t>(c.triples) : 0u;
                const uint32_t t = 9u * n, header = t + 48u, list = header + extra, marks = list + 48u, counted = marks + 34u;
                const uint32_t end = counted + 3u * triples;
                std::vector<uint32_t> words(end + 16u);
                for (uint32_t i = 0; i < words.size(); ++i)
                    words[i] = (i + 1u) * 0x9E3779B1u;
                words[0] = (words[0] & ~0xFFu) | n;
                for (uint32_t k = 0; k < n; ++k)
                {
                    const uint32_t id = (words[9u * k + 1u] & ~0x3F3u) | (c.slots[k] << 4) | c.low[k];
                    words[9u * k + 1u] = k == 0u ? id | 0x80000000u : id & 0x7FFFFFFFu; // both signs for the sra fields
                    words[9u * k + 4u] = k % 2u == 0u ? (words[9u * k + 4u] & 0x7FFFFF00u) : words[9u * k + 4u] | 0x800000FFu;
                }
                words[header + 19u] = static_cast<uint32_t>(c.extra);
                words[counted] = static_cast<uint32_t>(c.triples);
                for (uint32_t i = 0; i < words.size(); ++i)
                    put32(s + 4u * i, words[i]);

                const uint32_t id = words[9u * n + 1u]; // record `count`
                const uint32_t seen = c.unchanged ? id : id ^ 1u;
                put32(V160(2ce124), seen);
                put32(V160(2ce420), c.phase);
                put32(V160(2ce424), 0x1234u);
                put32(V160(2cdc18), 0x55u);
                put32(V160(2cdc54), 0x66u);
                put32(V160(2cdc58), 0x67u);
                *mem(V160(2ce128)) = c.keep;
                *mem(V160(2ce129)) = c.hold;
                *mem(V160(2ce12a)) = c.skip;
                for (uint32_t i = 0; i < 48u; ++i)
                {
                    *mem(V160(7ed708) + i) = static_cast<uint8_t>(i % 7u);      // states 0..6
                    *mem(V160(7ed738) + i) = static_cast<uint8_t>(1u + i % 3u); // timers
                    *mem(V160(7ed798) + i) = static_cast<uint8_t>((i + 11u) % 48u);
                    put16(V160(2cdcf0) + 2u * i, static_cast<uint16_t>(i % 2u == 0u ? 0x8000u + i : i + 1u));
                    for (uint32_t row = 0; row < 3u; ++row)
                        *mem(V160(2ce130) + i % 16u + 16u * row) = static_cast<uint8_t>((i + row) % 6u);
                }

                Model m;
                m.w(V160(2cdc18), 0u);
                if (c.phase == 2u)
                {
                    m.w(V160(2ce420), 0u);
                    m.w(V160(2ce424), 0u);
                }
                m.w(V160(2cdc54), 0u);
                m.w(V160(2cdc60), id);
                if (!c.unchanged)
                {
                    m.w(V160(2ce124), id);
                    for (uint32_t i = 0; i < 48u; ++i)
                    {
                        const uint32_t state = m.get(V160(7ed708) + i);
                        const uint32_t timer = m.get(V160(7ed738) + i);
                        uint32_t next = state;
                        if (state == 5u)
                        {
                            m.b(V160(7ed738) + i, timer - 1u);
                            next = timer == 1u ? 0u : 5u;
                        }
                        else if (state == 1u)
                        {
                            m.b(V160(7ed738) + i, 3u);
                            next = 0u;
                        }
                        else if (state == 2u)
                            next = 5u;
                        m.b(V160(7ed708) + i, next);
                        m.b(V160(2ce160) + i, 0xFFu);
                    }
                    for (uint32_t k = 0; k < n; ++k)
                    {
                        const uint32_t *r = &words[9u * k];
                        const uint32_t word = r[1], slot = c.slots[k];
                        const int32_t signedWord = static_cast<int32_t>(word);
                        const uint32_t state = m.get(V160(7ed708) + slot) == 3u ? 4u : 1u;
                        m.b(V160(7ed708) + slot, state);
                        m.b(V160(7ed7f8) + slot, (word >> 2) & 3u);
                        if (c.low[k] != 0u)
                        {
                            m.w(V160(2cdc54), c.low[k]);
                            m.w(V160(2cdc58), slot);
                        }
                        m.w(V160(7ed888) + 4u * slot, r[2] & 0x00FFFFFFu);
                        m.h(V160(7ed828) + 2u * slot, static_cast<uint32_t>(signedWord >> 16));
                        m.w(V160(7ed588) + 4u * slot, r[3]);
                        m.b(V160(7ed7c8) + slot, r[4] >> 31);
                        m.b(V160(7ed768) + slot, r[4]);
                        if ((r[4] & 0xFFu) == 0u)
                            m.b(V160(2ce160) + m.get(V160(7ed798) + slot), slot);
                        m.b(V160(7ed798) + slot, (word >> 10) & 0x3Fu);
                        m.w(V160(7edac0) + 4u * slot, r[5]);
                        m.w(V160(7edb80) + 4u * slot, r[6]);
                        m.w(V160(7edc40) + 4u * slot, state == 1u ? r[7] : 0u);
                        const uint32_t previous = m.h16(V160(2cdcf0) + 2u * slot);
                        m.h(V160(2cdc90) + 2u * slot, r[8]);
                        m.h(V160(2cdcf0) + 2u * slot, (previous & 0x8000u) != 0u ? previous & 0x7FFFu : r[8] >> 16);
                        m.w(V160(7ed648) + 4u * slot, r[9]);
                    }
                    for (uint32_t i = 0; i < 48u; ++i)
                    {
                        const uint32_t state = m.get(V160(7ed708) + i);
                        if (state == 4u || state == 3u)
                            m.b(V160(7ed708) + i, state == 4u ? 3u : 0u);
                    }
                    m.w(V160(2cdc5c), words[t + 2u]);
                    m.w(V160(2cdc44), words[t + 3u]);
                    if (c.keep == 0u)
                        m.w(V160(2cdc48), words[t + 4u]);
                    else
                        m.b(V160(2ce128), 0u);
                    m.w(V160(2cdc40), words[t + 5u]);
                    for (uint32_t row = 0; row < 3u; ++row)
                        for (uint32_t i = 0; i < 16u; ++i)
                        {
                            const uint32_t at = V160(2ce130) + 16u * row + i;
                            const uint32_t value = (words[t + 6u + row] >> (30u - 2u * i)) & 3u;
                            m.b(at, value != 0u ? value : m.get(at) == 3u ? 4u : 0u);
                        }
                    m.w(V160(2ce080), words[t + 9u]);
                    m.w(V160(7ed948), words[t + 10u]);
                    m.w(V160(2ce084), words[t + 11u]);
                    const uint32_t tables[4]{V160(7ed950), V160(7ed978), V160(7ed9c8), V160(7ed9a0)};
                    for (uint32_t k = 0; k < 4u; ++k)
                        for (uint32_t i = 0; i < 9u; ++i)
                            m.w(tables[k] + 4u * i, words[t + 12u + 9u * k + i]);
                    const uint32_t *h = &words[header];
                    m.w(V160(2ce0ec), h[2]);
                    m.w(V160(7edab0), h[0]);
                    m.w(V160(7edab4), h[1]);
                    m.w(V160(2ce0e0), static_cast<uint32_t>(static_cast<int32_t>(h[3]) >> 8));
                    m.w(V160(2ce0dc), h[3] & 0xFFu);
                    m.w(V160(2ce0d8), h[4]);
                    m.w(V160(2ce0d4), h[5]);
                    m.w(V160(7edab8), h[6]);
                    m.w(V160(7edabc), h[7]);
                    if (c.hold == 0u)
                        m.w(V160(2cdc50), h[8]);
                    else
                        m.b(V160(2ce129), 0u);
                    if (c.skip != 0u)
                        m.b(V160(2ce12a), 0u);
                    else
                        m.w(V160(2cdc4c), h[9]);
                    m.b(V160(2ce0d2), (h[10] >> 2) & 1u);
                    m.b(V160(2ce0d1), (h[10] >> 1) & 1u);
                    m.b(V160(2ce0d0), h[10] & 1u);
                    const uint32_t singles[8]{V160(2ce0f0), V160(2ce104), V160(2ce0fc), V160(2ce100),
                                              V160(2ce108), V160(2ce10c), V160(2ce110), V160(2ce114)};
                    for (uint32_t i = 0; i < 8u; ++i)
                        m.w(singles[i], h[11u + i]);
                    for (uint32_t i = 0; i < extra; ++i)
                        m.w(V160(7ed9f0) + 4u * i, words[header + 20u + i]);
                    m.w(V160(2ce118), words[list + 21u]);
                    for (uint32_t i = 0; i < 48u; ++i)
                        m.w(V160(2ce310) + 4u * i, words[list + 22u + i]);
                    m.w(V160(2cdc30), words[marks + 23u]);
                    m.w(V160(2cdc30) + 4u, words[marks + 24u]);
                    for (uint32_t i = 0; i < 8u; ++i)
                        m.w(V160(2cdc70) + 4u * i, words[marks + 25u + i]);
                    m.w(V160(2cdc64), words[marks + 33u]);
                    m.w(V160(2cdc04), static_cast<uint32_t>(c.triples));
                    for (uint32_t i = 0; i < triples; ++i)
                    {
                        m.w(V160(7ed200) + 8u + 12u * i, words[counted + 1u + 3u * i]);
                        m.w(V160(7ed200) + 12u * i, words[counted + 2u + 3u * i]);
                        m.w(V160(7ed200) + 4u + 12u * i, words[counted + 3u + 3u * i]);
                    }
                    m.b(V160(2cdc68), words[end + 1u]);
                    m.w(V160(2cdc10), words[end + 2u]);
                    m.w(V160(2cdc14), end + 2u);
                    m.w(V160(2ce0e4), words[end + 3u]);
                    m.w(V160(2ce0e8), words[end + 4u]);
                }

                // every byte of the two static ranges: what the model changed, and nothing else
                struct Range
                {
                    uint32_t first, last;
                    std::vector<uint8_t> expected;
                };
                Range ranges[]{{V160(2cdc04), V160(2ce424) + 4u, {}}, {V160(7ed200), V160(7edc40) + 0x100u, {}}};
                for (Range &r : ranges)
                    for (uint32_t at = r.first; at < r.last; ++at)
                        r.expected.push_back(m.get(at));
                w.env.prepare();
                invoke<&Game_UnpackFrameBlock_C04239>(w.env, guest, kAddr_Game_UnpackFrameBlock_C04239);
                for (const Range &r : ranges)
                    for (uint32_t at = r.first; at < r.last; ++at)
                    {
                        const uint8_t expected = r.expected[at - r.first];
                        if (*mem(at) != expected)
                        {
                            std::printf("t160 unpack: at %08x got %02x expected %02x\n", at, *mem(at), expected);
                            GA2T_CHECK(*mem(at) == expected);
                            break;
                        }
                    }
                GA2T_CHECK(std::memcmp(mem(s), words.data(), 4u * words.size()) == 0);
                GA2T_CHECK(!guest || w.env.preserved());
                GA2T_CHECK(get(w.env.ctx, 29u) == kStack);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW160Unpack);
} // namespace tests
GA2_END_DISC_NS
