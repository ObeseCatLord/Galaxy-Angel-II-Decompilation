// Art-free tests of the two plg vertex packet writers of wave t50 (C04948 with a mode, C04973 without). The expected word
// streams are written out in this file from the listings: the chunk sizes, the section headers, the vertex word picks, the
// 4096 scaled and raw fixed point conversions (cvt.w.s truncation with saturation, the 2^31 adjustment) and the packed
// bytes, on random vertices that include negative, large, saturating and exact integer floats.
#include "ga2gen.h"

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
        constexpr uint32_t kStack = 0x01c00000u;
        constexpr uint32_t kBuf = 0x00c00000u;
        constexpr uint32_t kCur = kBuf + 0x100u, kRec = kBuf + 0x200u, kVerts = kBuf + 0x4000u, kDst = kBuf + 0x40000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }

        // truncation toward zero with saturation (CVT.W.S), written with doubles
        uint32_t sat(float x)
        {
            const double d = x;
            if (d >= 2147483648.0)
                return 0x7fffffffu;
            if (d <= -2147483648.0)
                return 0x80000000u;
            return static_cast<uint32_t>(static_cast<int32_t>(d));
        }
        // c.le.s 2^31, x: convert x - 2^31 and set bit 31; else convert x
        uint32_t fixedRaw(float x)
        {
            if (2147483648.0f <= x)
                return sat(x - 2147483648.0f) | 0x80000000u;
            return sat(x);
        }
        uint32_t fixedScaled(float x) { return fixedRaw(x * 4096.0f); }

        float randomFloat(Rng &rng)
        {
            switch (rng.below(8))
            {
            case 0: return static_cast<float>(static_cast<int32_t>(rng.below(20001)) - 10000) / 16.0f;
            case 1: return 524288.0f + static_cast<float>(rng.below(100000)); // x 4096 is at least 2^31
            case 2: return 1.0e10f;
            case 3: return -1.0e9f;
            case 4: return static_cast<float>(rng.below(300));
            case 5: return 2147483648.0f + static_cast<float>(rng.below(1000)) * 1024.0f; // raw path at and above 2^31
            case 6: return 0.0f;
            default: return -static_cast<float>(rng.below(5000)) / 8.0f;
            }
        }

        struct Vertices
        {
            std::vector<std::vector<uint32_t>> w; // 28 words each
            float f(uint32_t v, uint32_t off) const { float x; std::memcpy(&x, &w[v][off / 4], 4); return x; }
            uint32_t byteAt(uint32_t v, uint32_t off) const { return w[v][off / 4] & 0xffu; }
        };

        Vertices makeVertices(uint32_t n, Rng &rng)
        {
            Vertices v;
            v.w.assign(n, std::vector<uint32_t>(28));
            for (uint32_t i = 0; i < n; ++i)
                for (uint32_t k = 0; k < 28; ++k)
                {
                    const bool isFloat = (k >= 4 && k < 12) || (k >= 20 && k < 24);
                    v.w[i][k] = isFloat ? fb(randomFloat(rng)) : rng.next() * 2654435761u;
                }
            return v;
        }

        void pairs(std::vector<uint32_t> &out, const Vertices &v, uint32_t from, uint32_t n, uint32_t a, uint32_t b, uint32_t c,
                   uint32_t d)
        {
            for (uint32_t i = from; i < from + n; ++i)
            {
                out.push_back((fixedScaled(v.f(i, a)) << 16) | (fixedScaled(v.f(i, b)) & 0xffffu));
                out.push_back((fixedScaled(v.f(i, c)) << 16) | (fixedScaled(v.f(i, d)) & 0xffffu));
            }
        }

        void packed(std::vector<uint32_t> &out, const Vertices &v, uint32_t from, uint32_t n)
        {
            for (uint32_t i = from; i < from + n; ++i)
                out.push_back((fixedRaw(v.f(i, 0x2c)) << 24) | (fixedRaw(v.f(i, 0x20)) & 0xffu) |
                              ((fixedRaw(v.f(i, 0x24)) & 0xffu) << 8) | ((fixedRaw(v.f(i, 0x28)) & 0xffu) << 16));
        }

        void endWord(std::vector<uint32_t> &out, uint64_t &flag)
        {
            out.push_back(0x01000404u);
            if (flag != 0)
                out.push_back(0x17000000u);
            else
            {
                out.push_back(0x14000000u);
                flag = 1;
            }
        }

        std::vector<uint32_t> model48(uint32_t count, uint32_t rec4, const Vertices &v, uint64_t flag, int64_t mode)
        {
            std::vector<uint32_t> out;
            if (!(static_cast<uint32_t>(mode) - 1u < 2u))
                return out;
            uint32_t remaining = count;
            uint32_t chunk = 0, base = 0;
            while (remaining != 0)
            {
                const uint32_t overlap = chunk != 0 ? 2u : 0u;
                const uint32_t n = (remaining < 0x2bu ? remaining : 0x2au) + overlap;
                const uint32_t from = base - overlap;
                out.insert(out.end(), {0x01000404u, 0x6c018000u, rec4, 0u, chunk, n, 0x01000104u, (n << 16) | 0x6c008001u});
                for (uint32_t i = from; i < from + n; ++i)
                    out.insert(out.end(), {v.w[i][0], v.w[i][1], v.w[i][2], v.w[i][3]});
                out.push_back((n << 16) | 0x6d008002u);
                pairs(out, v, from, n, 0x14, 0x10, 0x1c, 0x18);
                if (mode == 1)
                {
                    out.push_back((n << 16) | 0x64008003u);
                    for (uint32_t i = from; i < from + n; ++i)
                        out.insert(out.end(), {v.w[i][12], v.w[i][13]});
                }
                else
                {
                    out.push_back((n << 16) | 0x6c008003u);
                    for (uint32_t i = from; i < from + n; ++i)
                        out.insert(out.end(), {v.w[i][12], v.w[i][13], v.w[i][16], v.w[i][17]});
                }
                out.push_back((n << 16) | 0x6e00c004u);
                packed(out, v, from, n);
                endWord(out, flag);
                remaining -= remaining < 0x2bu ? remaining : 0x2au;
                base += 0x2au;
                ++chunk;
            }
            return out;
        }

        std::vector<uint32_t> model73(uint32_t count, uint32_t rec4, const Vertices &v, uint64_t flag)
        {
            std::vector<uint32_t> out;
            uint32_t remaining = count;
            uint32_t chunk = 0;
            while (remaining != 0)
            {
                const uint32_t n = remaining < 0x24u ? remaining : 0x23u;
                const uint32_t from = 0x23u * chunk;
                out.insert(out.end(), {0x01000404u, 0x6c018000u, rec4, (chunk & 1u) << 5, chunk, n, 0x01000106u,
                                       (n << 16) | 0x6c008001u});
                for (uint32_t i = from; i < from + n; ++i)
                    out.insert(out.end(), {v.w[i][0], v.w[i][1], v.w[i][2], v.w[i][3]});
                out.push_back((n << 16) | 0x6d008002u);
                pairs(out, v, from, n, 0x14, 0x10, 0x1c, 0x18);
                out.push_back((n << 16) | 0x64008003u);
                for (uint32_t i = from; i < from + n; ++i)
                    out.insert(out.end(), {v.w[i][12], v.w[i][13]});
                out.push_back((n << 16) | 0x6e00c004u);
                packed(out, v, from, n);
                out.push_back((n << 16) | 0x6d008005u);
                pairs(out, v, from, n, 0x54, 0x50, 0x5c, 0x58);
                out.push_back((n << 16) | 0x6e00c006u);
                for (uint32_t i = from; i < from + n; ++i)
                {
                    const uint32_t b60 = v.byteAt(i, 0x60), b64 = v.byteAt(i, 0x64), b68 = v.byteAt(i, 0x68), b6c = v.byteAt(i, 0x6c);
                    out.push_back((b6c << 26) | ((b60 << 2) & 0xffu) | ((b64 << 10) & 0xfc00u) | (((b68 << 2) & 0xffu) << 16));
                }
                endWord(out, flag);
                remaining -= n;
                ++chunk;
            }
            return out;
        }

        void writeCase(bool plain, uint32_t count, uint64_t flag, int64_t mode, uint32_t seed)
        {
            Rng rng(seed);
            R5900Context &cpu = installContext();
            cpu.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            const uint32_t total = count + 4;
            const Vertices v = makeVertices(total, rng);
            for (uint32_t i = 0; i < total; ++i)
                for (uint32_t k = 0; k < 28; ++k)
                    W32(kVerts + i * 0x70u + k * 4u, v.w[i][k]);
            const uint32_t rec4 = rng.next();
            W32(kRec + 4u, rec4);
            W32(kRec + 8u, kVerts);
            W32(kRec + 0xcu, count);
            W32(kCur, kDst);
            for (uint32_t i = 0; i < 0x20000u; ++i)
                *mem(kDst - 0x100u + i) = 0xcd;
            std::vector<uint32_t> expect;
            if (plain)
            {
                Axl_BuildPlgVertexPackets_C04973(gptr<void>(kCur), gptr<void>(kRec), flag);
                expect = model73(count, rec4, v, flag);
            }
            else
            {
                Axl_BuildPlgVertexPackets_C04948(gptr<void>(kCur), gptr<void>(kRec), flag, mode);
                expect = model48(count, rec4, v, flag, mode);
            }
            GA2T_CHECK(R32(kCur) == kDst + 4u * static_cast<uint32_t>(expect.size()));
            bool same = true;
            for (uint32_t i = 0; i < expect.size(); ++i)
                same = same && R32(kDst + i * 4u) == expect[i];
            GA2T_CHECK(same);
            bool untouched = true;
            for (uint32_t i = 0; i < 0x100u; ++i)
                untouched = untouched && *mem(kDst - 0x100u + i) == 0xcd;
            for (uint32_t i = 0; i < 0x100u; ++i)
                untouched = untouched && *mem(kDst + 4u * static_cast<uint32_t>(expect.size()) + i) == 0xcd;
            GA2T_CHECK(untouched);
            GA2T_CHECK(R32(kRec + 0xcu) == count && R32(kRec + 8u) == kVerts);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(cpu.r[29])) == kStack);
        }

        void testPlg()
        {
            uint32_t seed = 3000;
            const uint64_t flags[] = {0ull, 1ull, 0x100000000ull, ~0ull};
            const uint32_t counts48[] = {0u, 1u, 2u, 0x29u, 0x2au, 0x2bu, 0x2cu, 0x54u, 0x55u, 0x7eu, 0x7fu};
            const int64_t modes[] = {1, 2, 0, 3, -1, 0x100000001ll, 0x100000002ll, 0x100000000ll, 0x7fffffffll};
            for (uint32_t c : counts48)
                for (int64_t m : modes)
                    for (uint64_t f : flags)
                        writeCase(false, c, f, m, ++seed);
            const uint32_t counts73[] = {0u, 1u, 2u, 0x22u, 0x23u, 0x24u, 0x25u, 0x46u, 0x47u, 0x48u, 0x69u, 0x6au};
            for (uint32_t c : counts73)
                for (uint64_t f : flags)
                    writeCase(true, c, f, 0, ++seed);
        }
    } // namespace

    int runW50Plg()
    {
        installArena();
        const int before = counters().failures;
        testPlg();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW50Plg);
} // namespace tests
GA2_END_DISC_NS
