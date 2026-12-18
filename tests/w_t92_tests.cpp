// Art-free tests of wave t92 (compiled once per disc): the libmpeg half-pel helpers _rix_011 (C05312), _rix_111 (C05314) and
// _ri0_111 (C05315), the map walk C03225 and (eigou-1) the scene object reset from a script record C02931. The expected images are
// made by byte level models written from the listings' arithmetic in a different shape from the natives: every row sum is made
// from a plain 32 / 16 byte window of the two source quadwords (pixel + its right neighbour), not with funnel shifts.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t88.h"
#include "ga2/data_addr_wave_t92.h"
#include "ga2/field.h"
#include "test_support.h"

#include <array>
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
        struct CtxGuard92
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard92()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void randomise(uint32_t address, uint32_t size, uint32_t seed)
        {
            Rng rng(seed);
            for (uint32_t i = 0; i < size; ++i)
                *mem(address + i) = static_cast<uint8_t>(rng.next());
        }
        R5900Context &beginCtx()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
            c.r[31] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00123450u));
            return c;
        }

        // ------------------------------------------------------------------------------------------ the half-pel models
        constexpr uint32_t kWindow = 0x00800000u, kWindowSize = 0x4000u, kBlock = 0x00810000u;

        struct Params
        {
            uint32_t dst, offsetWord, stride, a1, a2;
            int32_t rows1, rows2;
        };

        // The byte image of the window the models work on.
        struct Image
        {
            std::vector<uint8_t> bytes;
            Image() : bytes(mem(kWindow), mem(kWindow) + kWindowSize) {}
            uint8_t at(uint32_t address) const { return bytes[address - kWindow]; }
            uint16_t half(uint32_t address) const
            {
                return static_cast<uint16_t>(at(address) | (at(address + 1) << 8));
            }
            void putHalf(uint32_t address, uint16_t v)
            {
                bytes[address - kWindow] = static_cast<uint8_t>(v);
                bytes[address - kWindow + 1] = static_cast<uint8_t>(v >> 8);
            }
        };

        // 16 pixels of a row from two quadwords: byte (off + j) of the 32 byte window first-quad ++ second-quad plus its right
        // neighbour byte (off + j + 1) (the neighbour of the last pixel is the second quadword's byte off).
        std::array<uint16_t, 16> rowSums16(const Image &image, uint32_t a1, uint32_t a2, uint32_t off)
        {
            uint8_t window[32];
            for (uint32_t k = 0; k < 16; ++k)
            {
                window[k] = image.at((a1 & ~0xFu) + k);
                window[16 + k] = image.at((a2 & ~0xFu) + k);
            }
            std::array<uint16_t, 16> sums{};
            for (uint32_t j = 0; j < 16; ++j)
                sums[j] = static_cast<uint16_t>(window[off + j] + window[off + j + 1]);
            return sums;
        }

        // _rix_011 / _rix_111 on the byte image
        void modelRix(Image &image, const Params &p, bool average)
        {
            const uint32_t off = p.offsetWord & 0xFu;
            uint32_t a1 = p.a1, a2 = p.a2, dst = p.dst;
            auto previous = rowSums16(image, a1, a2, off);
            uint16_t bias = 2;
            auto group = [&](int32_t rows) {
                do
                {
                    a1 += p.stride;
                    a2 += p.stride;
                    const auto current = rowSums16(image, a1, a2, off);
                    --rows;
                    uint16_t out[16];
                    for (uint32_t j = 0; j < 16; ++j)
                        out[j] = static_cast<uint16_t>(static_cast<uint16_t>(previous[j] + current[j] + bias) >> 2);
                    previous = current;
                    if (average)
                    {
                        for (uint32_t j = 0; j < 16; ++j)
                            out[j] = static_cast<uint16_t>(static_cast<uint16_t>(out[j] + image.half((dst & ~0xFu) + 2 * j) + 1) >> 1);
                        bias = 1; // the register that held 2 is rebuilt as 1
                    }
                    for (uint32_t j = 0; j < 16; ++j)
                        image.putHalf((dst & ~0xFu) + 2 * j, out[j]);
                    dst += p.stride * 2u;
                } while (rows > 0);
            };
            if (p.rows1 != 0)
                group(p.rows1);
            a1 += 0x80u;
            a2 += 0x80u;
            if (p.rows2 != 0)
                group(p.rows2);
        }

        // 8 pixels of a row: two doublewords (at a1 and a2, used as they are) make a 16 byte window read cyclically from off.
        std::array<uint16_t, 8> rowSums8(const Image &image, uint32_t a1, uint32_t a2, uint32_t off)
        {
            uint8_t window[16];
            for (uint32_t k = 0; k < 8; ++k)
            {
                window[k] = image.at(a1 + k);
                window[8 + k] = image.at(a2 + k);
            }
            std::array<uint16_t, 8> sums{};
            for (uint32_t j = 0; j < 8; ++j)
                sums[j] = static_cast<uint16_t>(window[(off + j) & 15] + window[(off + j + 1) & 15]);
            return sums;
        }

        // _ri0_111 on the byte image: two passes (the second at dst + 0x80, sources + 0x40), each with the first row group and, when
        // the low halfword of the second count is not zero, the second group
        void modelRi0(Image &image, const Params &p, bool average)
        {
            const uint32_t off = p.offsetWord & 0xFu;
            for (uint32_t pass = 0; pass < 2; ++pass)
            {
                uint32_t dst = p.dst + 0x80u * pass, a1 = p.a1 + 0x40u * pass, a2 = p.a2 + 0x40u * pass;
                auto previous = rowSums8(image, a1, a2, off);
                auto group = [&](int32_t rows) {
                    do
                    {
                        a1 += p.stride;
                        a2 += p.stride;
                        const auto current = rowSums8(image, a1, a2, off);
                        --rows;
                        for (uint32_t j = 0; j < 8; ++j)
                        {
                            uint16_t q = static_cast<uint16_t>(static_cast<uint16_t>(previous[j] + current[j] + 2) >> 2);
                            if (!average)
                            {
                                image.putHalf((dst & ~0xFu) + 2 * j, q);
                                continue;
                            }
                            uint16_t w = static_cast<uint16_t>(q + image.half((dst & ~0xFu) + 2 * j));
                            if (static_cast<int16_t>(w) > 0)
                                w = static_cast<uint16_t>(w + 1);
                            image.putHalf((dst & ~0xFu) + 2 * j, static_cast<uint16_t>(w >> 1));
                        }
                        previous = current;
                        dst += p.stride * 2u;
                    } while (rows > 0);
                };
                if (p.rows1 != 0)
                    group(p.rows1);
                a1 += 0x140u;
                a2 += 0x140u;
                if ((static_cast<uint32_t>(p.rows2) & 0xFFFFu) != 0u)
                    group(p.rows2);
            }
        }

        void writeParams(const Params &p)
        {
            W32(kBlock + 0, p.dst);
            W32(kBlock + 4, p.offsetWord);
            W32(kBlock + 8, static_cast<uint32_t>(p.rows1));
            W32(kBlock + 0xC, static_cast<uint32_t>(p.rows2));
            W32(kBlock + 0x10, p.stride);
            W32(kBlock + 0x14, p.a1);
            W32(kBlock + 0x18, p.a2);
        }

        std::vector<Params> halfpelCases(bool eightWide)
        {
            const uint32_t src = kWindow + 0x100u, out = kWindow + 0x2400u;
            std::vector<Params> cases;
            // dst, offsetWord, stride, a1, a2, rows1, rows2
            cases.push_back({out, 0u, 0x30u, src, src + 0x10u, 1, 0});
            cases.push_back({out, 3u, 0x30u, src, src + 0x10u, 3, 0});
            cases.push_back({out, 0x15u, 0x40u, src + 8u, src + 0x18u, 2, 2});   // only the low four bits of the byte offset count
            cases.push_back({out + 0x400u, 8u, 0x20u, src + 0x200u, src + 0x210u, 0, 2});
            cases.push_back({out, 15u, 0x30u, src, src + 0x10u, 2, -1});         // a negative second count still runs once
            cases.push_back({out + 8u, 1u, 0x48u, src, src + 0x28u, -3, 1});       // a negative count runs once; separate a2
            cases.push_back({out, 7u, 0x20u, src, src + 0x10u, 0, 0});           // nothing past the first row sums
            if (eightWide) // the low halfword of 0x10000 is zero: the second group is skipped (the other two would run 0x10000 rows)
                cases.push_back({out, 5u, 0x20u, src, src + 0x10u, 4, 0x10000});
            cases.push_back({src + 0x180u, 2u, 0x10u, src, src + 0x10u, 3, 2});  // the destination overlaps the sources
            if (!eightWide)
                cases.push_back({out, 4u, 0x30u, src, src + 0x10u, 1, 2});
            return cases;
        }
    }

    // ------------------------------------------------------------------------------------------------ C05312 / C05314 / C05315
    int runW92Halfpel()
    {
        CtxGuard92 guard;
        const int before = counters().failures;
        for (int kind = 0; kind < 4; ++kind)
        {
            const std::vector<Params> cases = halfpelCases(kind >= 2);
            uint32_t seed = 0x5312u + 0x10u * static_cast<uint32_t>(kind);
            for (const Params &p : cases)
            {
                beginCtx();
                randomise(kWindow, kWindowSize, ++seed);
                // the other registers' values: saturating-looking bytes among random ones
                for (uint32_t k = 0; k < 64; ++k)
                    *mem(kWindow + 0x100u + k * 5u) = static_cast<uint8_t>(k % 3 == 0 ? 0xFF : (k % 3 == 1 ? 0 : 0x80));
                Params q = p;
                if (kind >= 2)
                {
                    q.a1 &= ~7u;
                    q.a2 &= ~7u;
                }
                writeParams(q);
                Image expected;
                const auto blockBefore = snap(kBlock, 0x20);
                if (kind == 0)
                    modelRix(expected, q, false);
                else if (kind == 1)
                    modelRix(expected, q, true);
                else
                    modelRi0(expected, q, kind == 2);
                if (kind == 0)
                    _rix_011(gptr<void>(kBlock));
                else if (kind == 1)
                    _rix_111(gptr<void>(kBlock));
                else if (kind == 2)
                    _ri0_111(gptr<void>(kBlock));
                else
                    _ri0_011(gptr<void>(kBlock));
                GA2T_CHECK(std::memcmp(mem(kWindow), expected.bytes.data(), kWindowSize) == 0);
                GA2T_CHECK(snap(kBlock, 0x20) == blockBefore);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92Halfpel);

    // ------------------------------------------------------------------------------------------------ C03225
    // A binary tree shaped like std::map's: header (+4 root, +8 leftmost, +0xc rightmost), nodes with +4 parent, +8 left, +0xc right
    // and the value pointer at +0x14. Nothing may be written (the callee only reads) and the walk must end.
    int runW92MapWalk()
    {
        CtxGuard92 guard;
        const int before = counters().failures;
        constexpr uint32_t kSelf = 0x00800000u, kHeader = 0x00801000u, kNodes = 0x00802000u, kValues = 0x00810000u;
        for (uint32_t count = 0; count <= 14; ++count)
        {
            for (uint32_t shape = 0; shape < 4; ++shape)
            {
                beginCtx();
                randomise(kValues, 0x4000, 0x3225u + count);
                W32(kSelf + 8, kHeader);
                std::memset(mem(kHeader), 0, 0x20);
                // node i lives at kNodes + 0x40 * i; shape 0: ascending chain to the right, 1: descending chain to the left,
                // 2: random insertion order, 3: balanced by repeated halving
                std::vector<uint32_t> order(count);
                for (uint32_t i = 0; i < count; ++i)
                    order[i] = shape == 1 ? count - 1 - i : i;
                if (shape == 2)
                {
                    Rng rng(0x7000u + count);
                    for (uint32_t i = count; i > 1; --i)
                        std::swap(order[i - 1], order[rng.below(i)]);
                }
                if (shape == 3)
                {
                    order.clear();
                    std::vector<std::pair<int, int>> ranges{{0, static_cast<int>(count) - 1}};
                    for (size_t r = 0; r < ranges.size(); ++r)
                    {
                        const auto [lo, hi] = ranges[r];
                        if (lo > hi)
                            continue;
                        const int mid = (lo + hi) / 2;
                        order.push_back(static_cast<uint32_t>(mid));
                        ranges.push_back({lo, mid - 1});
                        ranges.push_back({mid + 1, hi});
                    }
                }
                auto node = [&](uint32_t key) { return kNodes + 0x40u * key; };
                uint32_t root = 0;
                for (const uint32_t key : order)
                {
                    const uint32_t n = node(key);
                    std::memset(mem(n), 0, 0x40);
                    W32(n + 0x14, kValues + 0x100u * key);
                    if (root == 0)
                    {
                        root = n;
                        W32(n + 4, kHeader);
                        continue;
                    }
                    uint32_t at = root;
                    for (;;)
                    {
                        const uint32_t atKey = (at - kNodes) / 0x40u;
                        const uint32_t slot = key < atKey ? 8u : 0xCu;
                        if (R32(at + slot) == 0)
                        {
                            W32(at + slot, n);
                            W32(n + 4, at);
                            break;
                        }
                        at = R32(at + slot);
                    }
                }
                if (count == 0)
                {
                    W32(kHeader + 8, kHeader);
                    W32(kHeader + 0xC, kHeader);
                }
                else
                {
                    W32(kHeader + 4, root);
                    W32(kHeader + 8, node(0));
                    W32(kHeader + 0xC, node(count - 1));
                }
                const auto before1 = snap(kSelf, 0x20000);
                Game_ForEachNodeSkipVectorElementLoops_C03225(gptr<void>(kSelf));
                GA2T_CHECK(snap(kSelf, 0x20000) == before1);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92MapWalk);


    // ------------------------------------------------------------------------------------------------ C05278
    int runW92FindMaskedRecord()
    {
        CtxGuard92 guard;
        const int before = counters().failures;
        // the table address of each disc's listing (lui + addiu)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTable = 0x2d19c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTable = 0x2edfc8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTable = 0x2d34c8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTable = 0x2fc0c8u;
#else
        constexpr uint32_t kTable = 0x2ef088u;
#endif
        static_assert(kData_Table_2d19c8_t92 == kTable);
        constexpr uint32_t kIndex = 0x00800000u, kField = 0x00800010u;
        constexpr uint64_t k24 = 24;
        struct Rec
        {
            uint64_t value, mask;
        };
        // a mask kind the function looks at, or not: 0xffff000000, 0xff00000000, 0xffffffffff, others
        const uint64_t kinds[] = {0xFFFFull << k24, 0xFF00ull << k24, 0xFFFFFFFFFFull, 0xFFFFFFFFFFFFull, 0, 0xFFFF000001ull,
                                  0xFF00000001ull};
        const uint64_t bd[] = {0xBD20ull << k24, 0xBD80ull << k24, 0xBD88ull << k24, 0xBD90ull << k24, 0xBDA0ull << k24,
                               0xBD00ull << k24, 0xBDFFull << k24, 0xE000ull << k24, 0xC000ull << k24, 0x1234ull << k24};
        Rng rng(0x5278u);
        for (uint32_t round = 0; round < 400; ++round)
        {
            beginCtx();
            Rec recs[10];
            for (Rec &r : recs)
            {
                r.mask = kinds[rng.below(7)];
                r.value = rng.below(3) == 0 ? (static_cast<uint64_t>(rng.next()) << 20) & 0xFFFFFFFFFFull : bd[rng.below(10)];
            }
            // a value for which some record usually matches: take a record and complete it with random field bits
            uint64_t value = (static_cast<uint64_t>(rng.next()) << 32 | rng.next());
            if (round % 3 != 0)
            {
                const Rec &r = recs[rng.below(10)];
                value = (value & ~0xFFFFFFFFFFFFull) | r.value | (rng.next() & 0xFFFFFFu & ~static_cast<uint32_t>(r.mask));
                if (r.mask == 0xFFFFFFFFFFull)
                    value = (value & ~0xFFFFFFFFFFull) | (r.value & 0xFFFFFF0000ull) | (rng.next() & 0xFFFFu);
                if (rng.below(4) == 0)
                    value ^= 1ull << (24 + rng.below(16));
                if (rng.below(2) == 0)
                    value |= static_cast<uint64_t>(rng.next()) << 40; // bits above the 40 bit address
            }
            for (uint32_t i = 0; i < 10; ++i)
            {
                std::memcpy(mem(kTable + 16 * i), &recs[i].value, 8);
                std::memcpy(mem(kTable + 16 * i + 8), &recs[i].mask, 8);
            }
            W32(kIndex, 0x77777777u);
            W32(kField, 0x66666666u);
            // the model: the first record whose masked value equals it; the stored field is (value >> shift) & fieldMask
            int32_t expectIndex = -1;
            uint32_t expectField = 0;
            for (uint32_t i = 0; i < 10 && expectIndex < 0; ++i)
            {
                const uint64_t a = recs[i].value;
                uint64_t m = 0, fm = 0, sh = 0;
                bool considered = true;
                if (recs[i].mask == (0xFFFFull << k24))
                {
                    sh = 24;
                    if (a == (0xBD20ull << k24)) { m = 0xFFE0ull << k24; fm = 0x1F; }
                    else if (a == (0xBD80ull << k24) || a == (0xBD88ull << k24) || a == (0xBD90ull << k24) || a == (0xBDA0ull << k24)) { m = 0xFFF8ull << k24; fm = 7; }
                    else { m = 0xFFFFull << k24; fm = 0; }
                }
                else if (recs[i].mask == (0xFF00ull << k24))
                {
                    sh = 32;
                    if (a == (0xE000ull << k24)) { m = 0xF000ull << k24; fm = 0xF; }
                    else if (a == (0xC000ull << k24)) { m = 0xE000ull << k24; fm = 0x1F; }
                    else { m = 0xFF00ull << k24; fm = 0; }
                }
                else if (recs[i].mask == 0xFFFFFFFFFFull)
                {
                    m = 0xFFFFFF0000ull; fm = 0xFFFF; sh = 0;
                }
                else
                    considered = false;
                if (considered && (value & m) == a)
                {
                    expectIndex = static_cast<int32_t>(i);
                    expectField = static_cast<uint32_t>((value >> sh) & fm);
                }
            }
            const int32_t got = Sce_FindMaskedRecord_C05278(gptr<uint32_t>(kIndex), gptr<int32_t>(kField), value);
            GA2T_CHECK(got == (expectIndex >= 0 ? 1 : 0));
            GA2T_CHECK(R32(kIndex) == (expectIndex >= 0 ? static_cast<uint32_t>(expectIndex) : 0x77777777u));
            GA2T_CHECK(R32(kField) == (expectIndex >= 0 ? expectField : 0x66666666u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92FindMaskedRecord);

    // ------------------------------------------------------------------------------------------------ C06030
    int runW92RebootNotify()
    {
        CtxGuard92 guard;
        const int before = counters().failures;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTable = 0x2d3590u, kCount = 0x2d3594u, kBuffer = 0x836508u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTable = 0x2efb90u, kCount = 0x2efb94u, kBuffer = 0x554048u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTable = 0x2d5090u, kCount = 0x2d5094u, kBuffer = 0x838188u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTable = 0x2fdc90u, kCount = 0x2fdc94u, kBuffer = 0x5628c8u;
#else
        constexpr uint32_t kTable = 0x2f0c50u, kCount = 0x2f0c54u, kBuffer = 0x5554c8u;
#endif
        constexpr uint32_t kEie = 0x00010000u, kUserTable = 0x00900000u;
        struct Case
        {
            int64_t index;
            int32_t count;
            bool interrupts;
            int32_t result;
            uint32_t entry; // 0: nothing written
        };
        const int32_t kBad = static_cast<int32_t>(0x80000069u);
        const Case cases[] = {
            {0, 4, true, 0, kUserTable}, {3, 4, true, 0, kUserTable + 0x30}, {4, 4, true, kBad, 0}, {3, 4, false, 0, kUserTable + 0x30},
            {0, 0, true, kBad, 0}, {5, -1, true, 0, kUserTable + 0x50},            // a negative count word is a huge unsigned limit
            {0x100000000ll, 0x7FFFFFFF, true, kBad, 0},                            // upper bits count in the unsigned compare
            {0x80000000ll, -1, true, 0, kUserTable},                                // the entry offset is made in 32 bits (0x80000000 << 4 is 0)
            {INT64_MIN | 5, 1, true, 0, kBuffer + 5 * 0x10},                       // negative: masked with 0x7fffffff, the 0x20 entry buffer
            {-1, 1, true, kBad, 0},                                                // 0x7fffffff is not below 0x20
            {static_cast<int64_t>(0xFFFFFFFF80000000ull) | 0x1F, 1, false, 0, kBuffer + 0x1F * 0x10},
            {static_cast<int64_t>(0xFFFFFFFF80000020ull), 1, true, kBad, 0},
        };
        for (const Case &c : cases)
        {
            R5900Context &ctx = beginCtx();
            ctx.r[28] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00123450));
            if (c.interrupts)
                ctx.cop0_status |= kEie;
            else
                ctx.cop0_status &= ~kEie;
            std::memset(mem(kUserTable), 0x55, 0x40);
            std::memset(mem(kBuffer), 0x55, 0x200);
            W32(kTable, kUserTable);
            W32(kCount, static_cast<uint32_t>(c.count));
            const auto tableBefore = snap(kUserTable, 0x100);
            const auto bufferBefore = snap(kBuffer, 0x200);
            const int32_t got = sceSifAddRebootNotifyHandler(c.index, 0xAAAA0001u, 0xBBBB0002u);
            GA2T_CHECK(got == c.result);
            GA2T_CHECK(((ctx.cop0_status & kEie) != 0u) == c.interrupts);
            auto expectTable = tableBefore;
            auto expectBuffer = bufferBefore;
            if (c.entry != 0u)
            {
                std::vector<uint8_t> *image = c.entry >= kBuffer && c.entry < kBuffer + 0x200 ? &expectBuffer : &expectTable;
                const uint32_t base = image == &expectBuffer ? kBuffer : kUserTable;
                const uint32_t words[3] = {0xAAAA0001u, 0xBBBB0002u, 0x00123450u};
                std::memcpy(image->data() + (c.entry - base), words, 12);
            }
            GA2T_CHECK(snap(kUserTable, 0x100) == expectTable);
            GA2T_CHECK(snap(kBuffer, 0x200) == expectBuffer);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92RebootNotify);

#if GA2_DISC_IS(EIGOU_1)
    // ------------------------------------------------------------------------------------------------ C02931
    int runW92ResetFromScript()
    {
        CtxGuard92 guard;
        const int before = counters().failures;
        static_assert(kData_GamePtr_2cca6c_t92 == 0x2f7070u);
        constexpr uint32_t kRecord = 0x00800000u, kInner = 0x00800100u, kBytes = 0x00800200u, kGame = 0x00900000u;
        constexpr uint32_t kObjectA = 0x00910000u, kObjectB = 0x00911000u, kObjectC = 0x00912000u;
        struct Case
        {
            int8_t index;
            int32_t fallback;
            uint32_t expectedObject; // 0: the call resets guest address 0
        };
        // the game's table at +0x178: entry 1 is object A, entry 3 object B, entry 5 object C (entry 0: none)
        const Case cases[] = {{1, 3, kObjectA}, {3, 5, kObjectB}, {0, 3, 0}, {-1, 3, kObjectB}, {-128, 5, kObjectC},
                              {-1, 0, 0}, {-1, -4, 0}, {5, 0, kObjectC}};
        const float values[3] = {1.5f, -2.25f, 1.0e-3f};
        for (const Case &c : cases)
        {
            beginCtx();
            std::memset(mem(kObjectA), 0x44, 0x800);
            std::memset(mem(kObjectB), 0x44, 0x800);
            std::memset(mem(kObjectC), 0x44, 0x800);
            std::memset(mem(0), 0x44, 0x800);
            W32(kData_GamePtr_2cca6c_t92, kGame);
            std::memset(mem(kGame), 0x66, 0x1000);
            W32(kGame + 0x5FC, static_cast<uint32_t>(c.fallback));
            W32(kGame + 0x178 + 4 * 1, kObjectA);
            W32(kGame + 0x178 + 4 * 3, kObjectB);
            W32(kGame + 0x178 + 4 * 5, kObjectC);
            W32(kGame + 0x178 + 4 * 0, 0u);
            // the script record: *(self) = inner, inner + 8 = byte block; the byte at +2 is the index, the floats start at +4
            W32(kRecord, kInner);
            W32(kInner + 8, kBytes);
            *mem(kBytes + 2) = static_cast<uint8_t>(c.index);
            for (uint32_t k = 0; k < 3; ++k)
                W32(kBytes + 4 + 4 * k, ::ga2::bitsOfFloat(values[k]));
            const auto gameBefore = snap(kGame, 0x1000);
            const uint32_t slots[] = {kObjectA, kObjectB, kObjectC};
            std::vector<uint8_t> expectedBytes[3];
            for (int s = 0; s < 3; ++s)
                expectedBytes[s] = snap(slots[s], 0x800);
            std::vector<uint8_t> expectedLow = snap(0, 0x800);
            auto resetImage = [&](std::vector<uint8_t> &image, uint32_t self) {
                auto set32 = [&](uint32_t off, uint32_t v) { std::memcpy(&image[off], &v, 4); };
                set32(0x35C, 1u);
                set32(0x370, ::ga2::bitsOfFloat(values[0]));
                set32(0x374, ::ga2::bitsOfFloat(values[1]));
                set32(0x378, ::ga2::bitsOfFloat(values[2]));
                for (const uint32_t o : {0x720u, 0x240u, 0x36Cu, 0x360u})
                    set32(o, 0u);
                set32(0x368, self);
                set32(0x354, 1u); // the step of phase 1
            };
            for (int s = 0; s < 3; ++s)
                if (c.expectedObject == slots[s])
                    resetImage(expectedBytes[s], slots[s]);
            if (c.expectedObject == 0)
                resetImage(expectedLow, 0u);
            GA2T_CHECK(Game_ResetSceneObjectFromScript_C02931(gptr<void>(kRecord)) == 0);
            for (int s = 0; s < 3; ++s)
                GA2T_CHECK(snap(slots[s], 0x800) == expectedBytes[s]);
            GA2T_CHECK(snap(0, 0x800) == expectedLow);
            GA2T_CHECK(snap(kGame, 0x1000) == gameBefore);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92ResetFromScript);
#endif
}
GA2_END_DISC_NS
