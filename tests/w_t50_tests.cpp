// Art-free tests of wave t50 (compiled once per disc): the Axl packet builders (C04967, C04924, C04975, C04952), the two
// view-row builders on VU0 (C04750, C04749), the colour quadruple store (C04791),
// the host path builder (C04820) and the block descriptor builder (C04644), on synthetic guest memory. Expected values are
// written out from the instruction listings (word layouts, masks, unsigned division) in plain code in this file, not by
// calling the function twice. The per-disc data addresses are the ones the listings of each disc compute (lui/addiu pairs),
// independent of the generated headers, which they also check.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t50.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <string>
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

        // Data addresses as the listings compute them (lui/addiu or lui/lbu pairs).
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t eP170 = 0x7fe170u, eP1f0 = 0x7fe1f0u, eBlk = 0x2cf6f0u, eStr = 0x2eb5b8u;
        constexpr uint32_t eWord = 0x7f8f00u; // selector 3 word of C04624 (0x7f8df0 + 0x110)
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t eP170 = 0x51bcb0u, eP1f0 = 0x51bd30u, eBlk = 0x2ebcf0u, eStr = 0x308d58u;
        constexpr uint32_t eWord = 0x516a40u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t eP170 = 0x7ffdf0u, eP1f0 = 0x7ffe70u, eBlk = 0x2d11f0u, eStr = 0x2ed258u;
        constexpr uint32_t eWord = 0x7fab80u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t eP170 = 0x52a530u, eP1f0 = 0x52a5b0u, eBlk = 0x2f9df0u, eStr = 0x3175c8u;
        constexpr uint32_t eWord = 0x5252c0u;
#else // EIGOU_2
        constexpr uint32_t eP170 = 0x51d130u, eP1f0 = 0x51d1b0u, eBlk = 0x2ecdb0u, eStr = 0x30a1e8u;
        constexpr uint32_t eWord = 0x517ec0u;
#endif
        constexpr uint32_t eFlags = kData_AxlBss + 0x1d90u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        uint32_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        float bf(uint32_t b) { float f; std::memcpy(&f, &b, 4); return f; }

        // A fresh machine context with a guest stack; the arena is cleared once per group by its run function, every case writes
        // what it reads (and a canary around what it must leave alone).
        R5900Context &begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            return c;
        }
        uint64_t sp(const R5900Context &c) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[29])); }

        void fillCanary(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                *mem(a + i) = v;
        }
        bool canary(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                if (*mem(a + i) != v)
                    return false;
            return true;
        }

        // ---------------------------------------------------------------------------------------------------- C04967
        void testMultitex()
        {
            Rng rng(11);
            constexpr uint32_t kOut = kBuf + 0x1000u, kSrc = kBuf + 0x2000u;
            const uint32_t words[] = {0u, 1u, 2u, 3u, 0xfffffffeu, 0xffffffffu, 0x80000001u};
            for (uint32_t w : words)
            {
                R5900Context &cpu = begin();
                for (uint32_t i = 0; i < 16; ++i)
                    *mem(eP170 + i) = static_cast<uint8_t>(0xa0 + i);
                for (uint32_t i = 0; i < 0x40; ++i)
                    *mem(kSrc + i) = static_cast<uint8_t>(rng.next());
                // the four words whose bit 20 is replaced: all-ones and all-zero bits both
                W32(kSrc + 0x04u, 0xffffffffu);
                W32(kSrc + 0x14u, 0u);
                W32(kSrc + 0x24u, 0x00100000u);
                W32(kSrc + 0x34u, 0xffefffffu);
                W32(eWord, w);
                fillCanary(kOut - 0x20u, 0x120u, 0xcc);
                const int32_t r = Axl_BuildMultitexBlock_C04967(gptr<void>(kOut), gptr<void>(kSrc));
                std::vector<uint8_t> expect(0x50);
                for (uint32_t i = 0; i < 16; ++i)
                    expect[i] = static_cast<uint8_t>(0xa0 + i);
                for (uint32_t i = 0; i < 0x40; ++i)
                    expect[0x10 + i] = *mem(kSrc + i);
                for (uint32_t off : {0x14u, 0x24u, 0x34u, 0x44u})
                {
                    uint32_t v;
                    std::memcpy(&v, &expect[off], 4);
                    v = (v & 0xffefffffu) | ((w & 1u) << 20);
                    std::memcpy(&expect[off], &v, 4);
                }
                GA2T_CHECK(r == 0x14);
                GA2T_CHECK(std::memcmp(mem(kOut), expect.data(), 0x50) == 0);
                GA2T_CHECK(canary(kOut - 0x20u, 0x20u, 0xcc) && canary(kOut + 0x50u, 0xb0u, 0xcc));
                GA2T_CHECK(sp(cpu) == kStack);
            }
        }

        // ---------------------------------------------------------------------------------------------------- C04924
        // The words C04924 must append, from the listing: chunks of at most 0x4a of the count rounded down to even.
        std::vector<uint32_t> modelUnpack(uint32_t count, uint32_t tagWord, const std::vector<std::vector<uint32_t>> &verts, uint64_t flag)
        {
            std::vector<uint32_t> out;
            uint32_t remaining = count - (count & 1u);
            uint32_t index = 0;
            while (remaining != 0)
            {
                const uint32_t n = remaining < 0x4bu ? remaining : 0x4au;
                const uint32_t pairs = n >> 1;
                out.push_back(((pairs * 3u + 1u) << 16) | 0x6c008000u);
                out.push_back(pairs | 0x8000u);
                out.push_back((tagWord << 15) | 0x30004000u);
                out.push_back(0x441u);
                out.push_back(0u);
                for (uint32_t p = 0; p < pairs; ++p)
                {
                    const auto &v0 = verts[index], &v1 = verts[index + 1];
                    for (uint32_t k = 8; k < 12; ++k)
                        out.push_back(v0[k]);
                    for (uint32_t k = 0; k < 4; ++k)
                        out.push_back(v0[k]);
                    for (uint32_t k = 0; k < 4; ++k)
                        out.push_back(v1[k]);
                    index += 2;
                }
                if (flag != 0)
                    out.push_back(0x17000000u);
                else
                {
                    out.push_back(0x14000000u);
                    flag = 1;
                }
                remaining -= n;
            }
            return out;
        }

        void unpackCase(uint32_t count, uint64_t flag, uint32_t seed)
        {
            Rng rng(seed);
            begin();
            constexpr uint32_t kCur = kBuf + 0x100u, kRec = kBuf + 0x200u, kVerts = kBuf + 0x4000u, kDst = kBuf + 0x20000u;
            const uint32_t total = count + 2;
            std::vector<std::vector<uint32_t>> verts(total, std::vector<uint32_t>(28));
            for (uint32_t i = 0; i < total; ++i)
                for (uint32_t k = 0; k < 28; ++k)
                {
                    verts[i][k] = rng.next() * 2654435761u;
                    W32(kVerts + i * 0x70u + k * 4u, verts[i][k]);
                }
            const uint32_t tagWord = rng.next();
            W32(kRec + 4u, tagWord);
            W32(kRec + 8u, kVerts);
            W32(kRec + 0xcu, count);
            W32(kCur, kDst);
            fillCanary(kDst - 0x40u, 0x8000u, 0xcc);
            Axl_BuildVertexUnpackPackets_C04924(gptr<void>(kCur), gptr<void>(kRec), flag);
            const std::vector<uint32_t> expect = modelUnpack(count, tagWord, verts, flag);
            GA2T_CHECK(R32(kCur) == kDst + 4u * static_cast<uint32_t>(expect.size()));
            bool same = true;
            for (uint32_t i = 0; i < expect.size(); ++i)
                same = same && R32(kDst + i * 4u) == expect[i];
            GA2T_CHECK(same);
            GA2T_CHECK(canary(kDst + 4u * static_cast<uint32_t>(expect.size()), 0x100u, 0xcc));
            GA2T_CHECK(canary(kDst - 0x40u, 0x40u, 0xcc));
            GA2T_CHECK(R32(kRec + 0xcu) == count && R32(kRec + 4u) == tagWord);
        }

        void testUnpack()
        {
            uint32_t seed = 100;
            for (uint32_t count : {0u, 1u, 2u, 3u, 4u, 0x49u, 0x4au, 0x4bu, 0x4cu, 0x4du, 0x94u, 0x95u, 0x96u, 0xe0u, 0x101u})
                for (uint64_t flag : {0ull, 1ull, 0x100000000ull, 0xffffffff00000000ull, ~0ull})
                    unpackCase(count, flag, ++seed);
        }

        // ------------------------------------------------------------------------------------- C04975 and C04952
        int32_t codeOf(int32_t selector)
        {
            switch (selector)
            {
            case 1: return 0;
            case 2: return 1;
            case 3: return 3;
            case 18:
            case 34: return 2;
            case 19: return 4;
            case 35: return 5;
            default: return -1;
            }
        }

        void selectedCase(bool second, int32_t selector, uint64_t special, uint32_t flags, uint32_t word)
        {
            R5900Context &cpu = begin();
            constexpr uint32_t kOut = kBuf + 0x800u;
            W32(eFlags, flags);
            W32(eWord, word);
            for (uint32_t i = 0; i < 16; ++i)
                *mem(second ? eP170 + i : eP1f0 + i) = static_cast<uint8_t>(0x30 + i);
            fillCanary(kOut - 0x40u, 0x200u, 0xdd);
            const int32_t r = second ? Axl_BuildSelectedPacket_C04952(gptr<void>(kOut), selector, special)
                                     : Axl_BuildSelectedPacket_C04975(gptr<void>(kOut), selector, special);
            GA2T_CHECK(sp(cpu) == kStack);
            const int32_t code = codeOf(selector);
            if (code < 0)
            {
                GA2T_CHECK(r == 0);
                GA2T_CHECK(canary(kOut - 0x40u, 0x200u, 0xdd));
                return;
            }
            uint32_t f = (flags & ~7u) | static_cast<uint32_t>(code);
            std::vector<uint32_t> w;
            if (!second)
            {
                if (special != 0)
                    f = (f & ~0x20u) | ((word & 1u) << 5);
                w = {0u, (f << 15) | 0x30004000u, 0x412u, 0u, 0u, 0x30000000u, 0x412u, 0u, 0x8000u,
                     (((f & ~7u) | 5u) << 15) | 0x30004000u, 0x412u, 0u};
            }
            else
            {
                f = (f & ~0x20u) | ((word & 1u) << 5);
                const uint32_t f0 = f & ~0x200u;           // tag 0: bit 9 clear
                const uint32_t f1 = f0 | 0x200u;           // tag 1: bit 9 set
                const uint32_t f2 = (f0 & ~7u) | 5u;       // tag 2: code 5, bit 9 clear
                const uint32_t f3 = ((f2 | 0x200u) & ~7u) | 5u; // tag 3: code 5, bit 9 set
                w = {0u, (f0 << 15) | 0x30004000u, 0x412u, 0u, 0u, (f1 << 15) | 0x30004000u, 0x412u, 0u,
                     0u, (f2 << 15) | 0x30004000u, 0x412u, 0u, 0u, (f3 << 15) | 0x30004000u, 0x412u, 0u};
            }
            std::vector<uint8_t> bytes;
            if (special != 0)
                for (uint32_t i = 0; i < 16; ++i)
                    bytes.push_back(static_cast<uint8_t>(0x30 + i));
            for (uint32_t v : w)
                for (uint32_t b = 0; b < 4; ++b)
                    bytes.push_back(static_cast<uint8_t>(v >> (8 * b)));
            GA2T_CHECK(r == static_cast<int32_t>(bytes.size() / 4));
            GA2T_CHECK(std::memcmp(mem(kOut), bytes.data(), bytes.size()) == 0);
            GA2T_CHECK(canary(kOut - 0x40u, 0x40u, 0xdd));
            GA2T_CHECK(canary(kOut + static_cast<uint32_t>(bytes.size()), 0x100u, 0xdd));
        }

        void testSelected()
        {
            const uint32_t flagValues[] = {0u, 0x89abcdefu, 0xffffffffu, 0x00000207u, 0x7fffffffu};
            const uint32_t wordValues[] = {0u, 1u, 0xfffffffeu, 0xffffffffu};
            for (int second = 0; second < 2; ++second)
                for (int32_t selector = -2; selector <= 40; ++selector)
                    for (uint64_t special : {0ull, 1ull, 0x100000000ull, ~0ull})
                        for (uint32_t flags : flagValues)
                            for (uint32_t word : wordValues)
                                selectedCase(second != 0, selector, special, flags, word);
            selectedCase(true, static_cast<int32_t>(0x80000001u), 1ull, 0u, 0u);
            selectedCase(false, static_cast<int32_t>(0xffffffffu), 1ull, 0u, 0u);
        }

        // ------------------------------------------------------------------------------- C04750 and C04749
        constexpr float kC9 = 2.7557319e-06f, kC7 = -1.984127e-04f, kC5 = 8.3333333e-03f, kC3 = -1.6666667e-01f;

        float rnd(Rng &rng) { return static_cast<float>(static_cast<int32_t>(rng.below(2000)) - 1000) / 250.0f; }

        void matrixCase(bool six, float a, float b, float c, float d, uint32_t srcAddr, uint32_t seed)
        {
            Rng rng(seed);
            R5900Context &cpu = begin();
            W32(kData_AxlSinCoefs + 0, fb(kC9));
            W32(kData_AxlSinCoefs + 4, fb(kC7));
            W32(kData_AxlSinCoefs + 8, fb(kC5));
            W32(kData_AxlSinCoefs + 12, fb(kC3));
            constexpr uint32_t kOut = kBuf + 0x300u, kSrcBase = kBuf + 0x600u;
            float m[4][4];
            for (uint32_t r = 0; r < 4; ++r)
                for (uint32_t k = 0; k < 4; ++k)
                {
                    m[r][k] = rnd(rng);
                    W32(kSrcBase + r * 16u + k * 4u, fb(m[r][k]));
                }
            fillCanary(kOut - 0x20u, 0x240u, 0xee);
            // the rows before the multiplication, from the listings' stores (sines and cosines of the Axl natives; they
            // are computed first because they leave their own values in vf4..vf7)
            const float ca = Axl_Cos(a), sa = Axl_Sin(a), cb = Axl_Cos(b), sb = Axl_Sin(b);
            for (unsigned n = 4; n <= 9; ++n)
                cpu.vu0_vf[n] = _mm_set1_ps(static_cast<float>(n) + 0.25f);
            cpu.vu0_acc = _mm_set1_ps(77.5f);
            if (six)
                Axl_BuildViewRows6_C04749(gptr<void>(kOut), gptr<void>(srcAddr), a, b, c, d);
            else
                Axl_BuildViewRows5_C04750(gptr<void>(kOut), gptr<void>(srcAddr), a, b, c);

            float rows[6][4] = {};
            rows[0][0] = -ca;
            rows[0][2] = -sa;
            rows[1][0] = ca;
            rows[1][2] = -sa;
            rows[2][1] = -cb;
            rows[2][2] = -sb;
            rows[3][1] = cb;
            rows[3][2] = -sb;
            if (six)
            {
                rows[4][2] = 1.0f;
                rows[4][3] = -d;
                rows[5][2] = -1.0f;
                rows[5][3] = c;
            }
            else
            {
                rows[4][2] = -1.0f;
                rows[4][3] = c;
            }
            const uint32_t n = six ? 6 : 5;
            float last[4] = {}, lastAcc[4] = {}, lastRow[4] = {};
            bool same = true;
            for (uint32_t r = 0; r < n; ++r)
            {
                const float x = rows[r][0], y = rows[r][1], z = rows[r][2], w = rows[r][3];
                for (uint32_t l = 0; l < 4; ++l)
                {
                    // column l of the transposed matrix: source row l; the sums in the VU0 order
                    float acc = m[l][0] * x;
                    float t = m[l][1] * y;
                    acc = acc + t;
                    t = m[l][2] * z;
                    acc = acc + t;
                    float res = acc;
                    t = m[l][3] * w;
                    res = res + t;
                    same = same && R32(kOut + r * 16u + l * 4u) == fb(res);
                    if (r == n - 1)
                    {
                        last[l] = res;
                        lastAcc[l] = acc;
                        lastRow[l] = rows[r][l];
                    }
                }
            }
            GA2T_CHECK(same);
            GA2T_CHECK(canary(kOut - 0x20u, 0x20u, 0xee));
            GA2T_CHECK(canary(kOut + n * 16u, 0x100u, 0xee));
            GA2T_CHECK(sp(cpu) == kStack);
            // the VU0 registers left behind: vf4..vf7 the columns, vf8 the last row as loaded, vf9 its product, ACC before w
            auto lanesIs = [](__m128 v, const float f[4]) {
                uint32_t l[4];
                std::memcpy(l, &v, 16);
                return l[0] == fb(f[0]) && l[1] == fb(f[1]) && l[2] == fb(f[2]) && l[3] == fb(f[3]);
            };
            for (uint32_t k = 0; k < 4; ++k)
            {
                const float col[4] = {m[0][k], m[1][k], m[2][k], m[3][k]};
                GA2T_CHECK(lanesIs(cpu.vu0_vf[4 + k], col));
            }
            GA2T_CHECK(lanesIs(cpu.vu0_vf[8], lastRow));
            GA2T_CHECK(lanesIs(cpu.vu0_vf[9], last));
            GA2T_CHECK(lanesIs(cpu.vu0_acc, lastAcc));
        }

        void testMatrices()
        {
            const float angles[][4] = {{0.3f, 1.1f, 2.5f, 0.75f}, {-2.0f, 4.0f, -1.25f, 100.5f}, {0.0f, 0.0f, 0.0f, 0.0f},
                                       {7.5f, -9.0f, 3.0e5f, -4.5f}, {1.5707964f, -1.5707964f, 0.125f, 1.0f}};
            uint32_t seed = 500;
            for (const auto &p : angles)
                for (int six = 0; six < 2; ++six)
                {
                    matrixCase(six != 0, p[0], p[1], p[2], p[3], kBuf + 0x600u, ++seed);
                    matrixCase(six != 0, p[0], p[1], p[2], p[3], kBuf + 0x600u + 8u, ++seed); // lq ignores the low four bits
                }
        }

        // ---------------------------------------------------------------------------------------------------- C04791
        void testRgba()
        {
            begin();
            fillCanary(eBlk, 0x100u, 0x5a);
            Axl_StoreFourRgba_C04791(0x80, 0x81, 0x82, 0x83, 0x90, 0x91, 0x92, 0x93, 0xa0, 0xa1, 0xa2, 0xa3, 0xb0, 0xb1, 0xb2, 0xb3);
            const uint32_t offs[16] = {0x20, 0x21, 0x22, 0x23, 0x38, 0x39, 0x3a, 0x3b, 0x50, 0x51, 0x52, 0x53, 0x68, 0x69, 0x6a, 0x6b};
            const uint8_t v[16] = {0x80, 0x81, 0x82, 0x83, 0x90, 0x91, 0x92, 0x93, 0xa0, 0xa1, 0xa2, 0xa3, 0xb0, 0xb1, 0xb2, 0xb3};
            for (uint32_t i = 0; i < 0x100; ++i)
            {
                int hit = -1;
                for (int k = 0; k < 16; ++k)
                    if (offs[k] == i)
                        hit = k;
                GA2T_CHECK(*mem(eBlk + i) == (hit >= 0 ? v[hit] : 0x5a));
            }
            Axl_StoreFourRgba_C04791(1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 16);
            GA2T_CHECK(*mem(eBlk + 0x20) == 1 && *mem(eBlk + 0x6b) == 16 && *mem(eBlk + 0x50) == 9 && *mem(eBlk + 0x68) == 13);
        }

        // ---------------------------------------------------------------------------------------------------- C04820
        struct PathResult
        {
            uint32_t ret;
            bool written; // "host0:" copied
            std::string out;
        };

        // The listing's logic on std::string.
        PathResult modelPath(const std::string &p, uint64_t size)
        {
            PathResult r{0, false, ""};
            size_t dev = 0;
            if (!p.empty() && p[0] != '/' && p[0] != '\\')
            {
                if (p[0] == ':')
                    dev = 1;
                else
                {
                    for (size_t i = 1;; ++i)
                    {
                        const char c = i < p.size() ? p[i] : '\0';
                        if (c == '/' || c == '\\' || c == '\0')
                            break;
                        if (c == ':')
                        {
                            dev = i + 1;
                            break;
                        }
                    }
                }
            }
            if (size < 7)
                return r;
            r.written = true;
            int32_t len = static_cast<int32_t>(p.size());
            if (len >= 2 && p[len - 2] == ';' && p[len - 1] == '1')
                len -= 2;
            const int32_t n = len - static_cast<int32_t>(dev);
            if (!(static_cast<int64_t>(n + 6) < static_cast<int64_t>(size)))
                return r;
            if (static_cast<int32_t>(static_cast<uint32_t>(size) - 6u) < n)
                return r;
            std::string s = "host0:";
            for (int32_t i = 0; i < n; ++i)
            {
                char c = p[dev + i];
                if (c == '\\')
                    c = '/';
                s.push_back(c);
            }
            r.ret = 1;
            r.out = s;
            return r;
        }

        void pathCase(const std::string &p, uint64_t size)
        {
            R5900Context &cpu = begin();
            constexpr uint32_t kPath = kBuf + 0x100u, kOut = kBuf + 0x400u;
            for (uint32_t i = 0; i < 8; ++i)
                *mem(eStr + i) = static_cast<uint8_t>("host0:\0X"[i]);
            for (uint32_t i = 0; i < p.size(); ++i)
                *mem(kPath + i) = static_cast<uint8_t>(p[i]);
            *mem(kPath + static_cast<uint32_t>(p.size())) = 0;
            fillCanary(kOut - 0x20u, 0x100u, 0x99);
            const uint32_t r = Axl_BuildHostPath_C04820(gptr<void>(kOut), gptr<const char>(kPath), size);
            const PathResult e = modelPath(p, size);
            GA2T_CHECK(r == e.ret);
            GA2T_CHECK(sp(cpu) == kStack);
            GA2T_CHECK(canary(kOut - 0x20u, 0x20u, 0x99));
            if (!e.written)
            {
                GA2T_CHECK(canary(kOut, 0xe0u, 0x99));
                return;
            }
            if (e.ret == 0)
            {
                // only the "host0:" copy (with its terminator) was written
                GA2T_CHECK(std::memcmp(mem(kOut), "host0:", 7) == 0);
                GA2T_CHECK(canary(kOut + 7u, 0xd9u, 0x99));
                return;
            }
            GA2T_CHECK(std::memcmp(mem(kOut), e.out.c_str(), e.out.size() + 1) == 0);
            GA2T_CHECK(canary(kOut + static_cast<uint32_t>(e.out.size()) + 1u, 0x60u, 0x99));
            GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(kPath))) == p);
        }

        void testPath()
        {
            const std::vector<std::string> paths = {
                "",           "a",           "/",           "\\",         ":",          ":x",          "cdrom0:\\DATA\\A.BIN;1",
                "cdrom0:/x",  "dev:",        "dev:a\\b\\c", "a\\b/c",     "/abs\\x",    "\\x:y",       "x/y:z",
                "abc;1",      "abc;2",       "abc;",        ";1",         "d:;1",       "a:b:c",       "host0:file.bin",
                "FILE.TXT;1", "dir\\sub\\f", "x:\\y\\z;1",    "abcdefghij", "q:abcdefghij;1"};
            const uint64_t sizes[] = {0u, 1u, 6u, 7u, 8u, 9u, 12u, 13u, 14u, 15u, 16u, 20u, 21u, 22u, 23u, 40u, 0x100u, 0x7fffffffu,
                                      0x80000000u, 0xffffffffu, 0x100000000ull, 0x100000010ull, 0x100000006ull, 0x1ffffffffull,
                                      0xffffffff00000040ull};
            for (const auto &p : paths)
                for (uint64_t s : sizes)
                    pathCase(p, s);
        }

        // ---------------------------------------------------------------------------------------------------- C04644
        uint64_t field14(uint32_t x) { return static_cast<uint64_t>(((x << 4) + 8u) & 0x3fffu); }

        void descriptorCase(uint32_t total, uint32_t w8, uint32_t wc, uint32_t h1c, uint32_t seed)
        {
            Rng rng(seed);
            R5900Context &cpu = begin();
            constexpr uint32_t kRec = kBuf + 0x100u, kOut = kBuf + 0x1000u;
            W32(kRec + 8u, w8);
            W32(kRec + 0xcu, wc);
            W32(kRec + 0x18u, total);
            *mem(kRec + 0x1cu) = static_cast<uint8_t>(h1c);
            *mem(kRec + 0x1du) = static_cast<uint8_t>(h1c >> 8);
            const uint32_t blocks = total >> 6;
            const uint32_t descs = blocks + ((total & 0x3fu) != 0 ? 1u : 0u);
            const uint32_t span = (descs + 2u) * 0x40u;
            for (uint32_t i = 0; i < span; ++i)
                *mem(kOut + i) = static_cast<uint8_t>(rng.next());
            std::vector<uint8_t> before(mem(kOut), mem(kOut) + span);
            const uint32_t recHalf1c = R16(kRec + 0x1cu);
            const int32_t r = Axl_BuildBlockDescriptors_C04644(gptr<void>(kOut), gptr<void>(kRec));
            GA2T_CHECK(r == static_cast<int32_t>(descs << 2));
            GA2T_CHECK(sp(cpu) == kStack);
            auto old64 = [&](uint32_t off) { uint64_t v; std::memcpy(&v, &before[off], 8); return v; };
            const uint32_t pitch = w8 << 6;
            bool same = true;
            for (uint32_t i = 0; i < blocks; ++i)
            {
                const uint32_t d = i * 0x40u;
                const uint32_t q1 = (i * pitch) / total, q2 = ((i + 1u) * pitch) / total;
                same = same && R64(kOut + d + 0x00u) == ((old64(d + 0x00u) & 0xffffffffc000c000ull) | field14(q1) | 0x80000ull);
                same = same && R64(kOut + d + 0x08u) == 3u;
                same = same && R16(kOut + d + 0x10u) == ((i << 10) & 0xffffu);
                same = same && R16(kOut + d + 0x12u) == 0u;
                same = same && R32(kOut + d + 0x14u) == 0u;
                same = same && R64(kOut + d + 0x18u) == 5u;
                same = same && R64(kOut + d + 0x20u) == ((old64(d + 0x20u) & 0xffffffffc000c000ull) | field14(q2) | (field14(wc) << 16));
                same = same && R64(kOut + d + 0x28u) == 3u;
                same = same && R16(kOut + d + 0x30u) == (((i + 1u) * 0x400u) & 0xffffu);
                same = same && R16(kOut + d + 0x32u) == ((recHalf1c << 4) & 0xffffu);
                same = same && R32(kOut + d + 0x34u) == 0u;
                same = same && R64(kOut + d + 0x38u) == 5u;
            }
            if ((total & 0x3fu) != 0)
            {
                const uint32_t d = blocks * 0x40u;
                const uint32_t q = (static_cast<uint32_t>(d) * w8) / total; // (blocks * 64) * rec8, low word, divided by the total
                same = same && R64(kOut + d + 0x00u) == ((old64(d + 0x00u) & 0xffffffffc000c000ull) | field14(q) | 0x80000ull);
                same = same && R64(kOut + d + 0x08u) == 3u;
                same = same && R16(kOut + d + 0x10u) == ((blocks << 10) & 0xffffu);
                same = same && R16(kOut + d + 0x12u) == 0u;
                same = same && R32(kOut + d + 0x14u) == 0u;
                same = same && R64(kOut + d + 0x18u) == 5u;
                same = same && R64(kOut + d + 0x20u) == ((old64(d + 0x20u) & 0xffffffffc000c000ull) | field14(w8) | (field14(wc) << 16));
                same = same && R64(kOut + d + 0x28u) == 3u;
                same = same && R16(kOut + d + 0x30u) == ((total << 4) & 0xffffu);
                same = same && R16(kOut + d + 0x32u) == ((recHalf1c << 4) & 0xffffu);
                same = same && R32(kOut + d + 0x34u) == 0u;
                same = same && R64(kOut + d + 0x38u) == 5u;
            }
            GA2T_CHECK(same);
            // nothing beyond the descriptors changed
            GA2T_CHECK(std::memcmp(mem(kOut + descs * 0x40u), before.data() + descs * 0x40u, 0x80u) == 0);
        }

        void testDescriptors()
        {
            uint32_t seed = 900;
            const uint32_t totals[] = {0u, 1u, 63u, 64u, 65u, 127u, 128u, 130u, 200u, 0x1000u, 0x1005u, 4096u + 63u};
            const uint32_t sizes[] = {1u, 3u, 0x10u, 0x100u, 0x12345u, 0xfffffu, 0xffffffffu};
            for (uint32_t t : totals)
                for (uint32_t w8 : sizes)
                {
                    descriptorCase(t, w8, sizes[(w8 + t) % 7], 0x1234u + t, ++seed);
                    descriptorCase(t, w8, 0xffffffffu, 0xffffu, ++seed);
                }
        }
    } // namespace

    int runW50Packets()
    {
        installArena();
        const int before = counters().failures;
        testMultitex();
        testUnpack();
        testSelected();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW50Packets);

    int runW50Matrices()
    {
        installArena();
        const int before = counters().failures;
        testMatrices();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW50Matrices);

    int runW50Small()
    {
        installArena();
        const int before = counters().failures;
        testRgba();
        testPath();
        testDescriptors();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW50Small);
} // namespace tests
GA2_END_DISC_NS
