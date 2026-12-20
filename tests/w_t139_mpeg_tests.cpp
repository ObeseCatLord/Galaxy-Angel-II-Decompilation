// t139: art-free test of C05291 (Mpeg_getAllRefs_C05291, src/sdk/w_t139_mpeg.cpp). The decoder context, the reference pictures, the vector
// words (t1), the field selects (t2) and the dual prime input (t3) are built in guest memory from a seed; the natives Mpeg_getRef0
// (C05293) and _dualPrimeVector (C05290) run for real. The expected state comes from an oracle: the same world is built again and the
// calls the original must make (the decompiled function's structure: which reference picture, which vector words, which flags, in what
// order) are made directly on it; the context region and the pictures must then be byte for byte the same, as must the frame's saved
// registers. The error mode (C05289, a message through the formatter) is not exercised: UNVERIFIED in the source.
#include "ga2gen.h"

#include "w_t128_support.h"

#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kC = 0x00a00000u, kCSize = 0x1000u, kPic = 0x00b00000u, kVec = 0x00b10000u, kSel = 0x00b11000u, kIn = 0x00b12000u,
                           kOracleOut = 0x00b13000u, kBase = 0x00c00000u;
        constexpr uint32_t kPics = 3;
        constexpr uint32_t picAt(uint32_t i) { return kPic + 0x100u * i; }

        struct Rng
        {
            uint64_t s;
            uint32_t next()
            {
                s = s * 6364136223846793005ull + 1442695040888963407ull;
                return static_cast<uint32_t>(s >> 33);
            }
            uint32_t below(uint32_t n) { return next() % n; }
        };

        struct Setup
        {
            uint32_t flags;
            int64_t mode;
            uint64_t a1, a2;
        };

        // the same world for the same seed; returns the call parameters
        Setup build(uint64_t seed)
        {
            Rng r{seed};
            for (uint32_t o = 0; o < kCSize; o += 4u)
                put32(kC + o, 0x6d6d0000u + o);
            const uint32_t row = r.below(2u);
            put32(kC + 0x820u, row);
            put32(kC + 0x830u, r.below(0x1000u) * 0x20u);
            put32(kC + 0x87cu, r.below(2u));
            static const uint32_t kinds160[3] = {0u, 2u, 3u};
            put32(kC + 0x160u, kinds160[r.below(3u)]);
            put32(kC + 0x130u, r.below(2u));
            put32(kC + 0x184u, r.below(4u) == 0u ? 1u + r.below(2u) : 3u);
            put32(kC + 0x188u, r.below(2u));
            put32(kC + row * 0x140u + 0x5a0u, kBase + 0x1000u * r.below(8u));
            put32(kC + row * 0x140u + 0x6ccu, 0x31u + r.below(100u)); // the slot counter the function clears
            for (uint32_t off : {0x1c8u, 0x1ccu, 0x1d8u, 0x1dcu, 0x1e8u, 0x1ecu})
                put32(kC + off, picAt(r.below(kPics)));
            for (uint32_t i = 0; i < kPics; ++i)
            {
                put32(picAt(i), kBase + 0x40000u + 0x8000u * r.below(8u));
                put32(picAt(i) + 0x10u, 1u + r.below(8u));
            }
            for (uint32_t i = 0; i < 8u; ++i)
            {
                const int32_t v = static_cast<int32_t>(r.below(260u)) - 50;
                put32(kVec + 4u * i, static_cast<uint32_t>(v));
            }
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kSel + 4u * i, r.below(2u));
            for (uint32_t i = 0; i < 4u; ++i)
                put32(kIn + 4u * i, r.below(64u));
            Setup s{};
            const uint32_t bits = r.below(4u);
            s.flags = (r.next() & 0xfffffff0u) | ((bits & 1u) != 0u ? 8u : 0u) | ((bits & 2u) != 0u ? 4u : 0u);
            s.mode = 1 + r.below(3u);
            if (s.mode == 3 && get32(kC + 0x184u) != 3u)
                s.flags &= ~4u; // chroma of a field picture has no mode 3: the error path (UNVERIFIED)
            if (s.mode == 3 && (s.flags & 8u) != 0u && get32(kC + 0x184u) == 3u)
                s.flags &= ~4u; // six descriptors would run the row's slot area into the next row's words (the original's layout holds four)
            s.a1 = r.below(120u);
            s.a2 = r.below(120u);
            return s;
        }

        int32_t rd(uint32_t a) { return static_cast<int32_t>(get32(a)); }

        // the original's calls, in the shape of the decompiled function (stack words p9 .. p12 from the listing)
        void oracle(const Setup &s)
        {
            const gptr<void> ctx(kC);
            const auto G = [&](uint32_t pic, int32_t a2, int32_t a3, int32_t t0, int32_t t1, int32_t p9, int32_t p10, int32_t p11, int32_t p12) {
                Mpeg_getRef0(ctx, gptr<void>(pic), a2, a3, t0, t1, static_cast<int32_t>(s.a1), static_cast<int32_t>(s.a2), p9, p10, p11, p12);
            };
            const int32_t mode = static_cast<int32_t>(s.mode);
            const uint32_t t4 = s.flags & 8u;
            const int32_t row = rd(kC + 0x820u);
            put32(kC + static_cast<uint32_t>(row) * 0x140u + 0x6ccu, 0u);
            int32_t s0 = 0;
            const uint32_t pic1c8 = get32(kC + 0x1c8u), pic1cc = get32(kC + 0x1ccu);
            const int32_t v184 = rd(kC + 0x184u);
            const int32_t vec[8] = {rd(kVec), rd(kVec + 4), rd(kVec + 8), rd(kVec + 12), rd(kVec + 16), rd(kVec + 20), rd(kVec + 24), rd(kVec + 28)};
            const int32_t sel[4] = {rd(kSel), rd(kSel + 4), rd(kSel + 8), rd(kSel + 12)};
            if (t4 != 0u || rd(kC + 0x160u) == 2)
            {
                s0 = 1;
                if (v184 == 3)
                {
                    if (mode == 2 || t4 == 0u)
                        G(pic1c8, 0, 0, 0, 0x10, vec[0], vec[1], 0, 0);
                    else if (mode == 1)
                    {
                        G(pic1c8, sel[0], 0, 0, 8, vec[0], vec[1] >> 1, mode, 0);
                        G(pic1c8, sel[2], 1, 0, 8, vec[4], vec[5] >> 1, mode, 0);
                    }
                    else
                    {
                        _dualPrimeVector(ctx, gptr<void>(kOracleOut), gptr<void>(kIn), static_cast<int64_t>(vec[0]), static_cast<int64_t>(vec[1] >> 1));
                        G(pic1c8, 0, 0, 0, 8, vec[0], vec[1] >> 1, 1, 0);
                        G(pic1c8, 1, 0, 0, 8, rd(kOracleOut), rd(kOracleOut + 4), 1, 1);
                        G(pic1c8, 1, 1, 0, 8, vec[0], vec[1] >> 1, 1, 0);
                        G(pic1c8, 0, 1, 0, 8, rd(kOracleOut + 8), rd(kOracleOut + 12), 1, 1);
                    }
                }
                else
                {
                    const uint32_t refs[4] = {get32(kC + 0x1d8u), get32(kC + 0x1e8u), get32(kC + 0x1dcu), get32(kC + 0x1ecu)};
                    const uint32_t field2 = v184 == 2 ? 1u : 0u;
                    uint32_t index = 0u; // uVar9
                    if (rd(kC + 0x160u) == 2 && rd(kC + 0x130u) != 0)
                        index = field2 != static_cast<uint32_t>(sel[0]) ? 1u : 0u;
                    if (mode == 1 || t4 == 0u)
                        G(refs[index * 2u + static_cast<uint32_t>(sel[0])], 0, 0, 0, 0x10, vec[0], vec[1], 0, 0);
                    else if (mode == 2)
                    {
                        G(refs[index * 2u + static_cast<uint32_t>(sel[0])], 0, 0, 0, 8, vec[0], vec[1], 0, 0);
                        index = 0u;
                        if (rd(kC + 0x160u) == 2 && rd(kC + 0x130u) != 0)
                            index = field2 != static_cast<uint32_t>(sel[2]) ? 1u : 0u;
                        G(refs[index * 2u + static_cast<uint32_t>(sel[2])], 0, 0, 8, 8, vec[4], vec[5], 0, 0);
                    }
                    else
                    {
                        const uint32_t has130 = rd(kC + 0x130u) != 0 ? 1u : 0u;
                        _dualPrimeVector(ctx, gptr<void>(kOracleOut), gptr<void>(kIn), static_cast<int64_t>(vec[0]), static_cast<int64_t>(vec[1]));
                        G(refs[field2], 0, 0, 0, 0x10, vec[0], vec[1], 0, 0);
                        // the second call: the reference word at (has130 * 2 + (field2 == 0 ? 1 : 0)) in the four-word table
                        const uint32_t second = has130 * 2u + (field2 == 0u ? 1u : 0u);
                        G(refs[second], 0, 0, 0, 0x10, rd(kOracleOut), rd(kOracleOut + 4), 0, 1);
                    }
                }
            }
            if ((s.flags & 4u) != 0u)
            {
                if (v184 == 3)
                {
                    if (mode == 2)
                        G(pic1cc, 0, 0, 0, 0x10, vec[2], vec[3], 0, s0);
                    else
                    {
                        G(pic1cc, sel[1], 0, 0, 8, vec[2], vec[3] >> 1, 1, s0);
                        G(pic1cc, sel[3], 1, 0, 8, vec[6], vec[7] >> 1, 1, s0);
                    }
                }
                else if (mode == 1)
                    G(sel[1] == 0 ? get32(kC + 0x1dcu) : get32(kC + 0x1ecu), 0, 0, 0, 0x10, vec[2], vec[3], 0, s0);
                else
                {
                    G(sel[1] == 0 ? get32(kC + 0x1dcu) : get32(kC + 0x1ecu), 0, 0, 0, 8, vec[2], vec[3], 0, s0);
                    G(sel[3] == 0 ? get32(kC + 0x1dcu) : get32(kC + 0x1ecu), 0, 0, 8, 8, vec[6], vec[7], 0, s0);
                }
            }
        }

        std::vector<uint8_t> snapshot()
        {
            std::vector<uint8_t> image(mem(kC), mem(kC) + kCSize);
            for (uint32_t i = 0; i < kPics; ++i)
                image.insert(image.end(), mem(picAt(i)), mem(picAt(i)) + 0x20u);
            return image;
        }
        bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    }

    int runW139MpegGetAllRefs()
    {
        EnvGuard guard;
        const int before = counters().failures;
        unsigned byCase[4][2][2] = {};
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return counters().failures - before;
            for (unsigned iteration = 0; iteration < 300u; ++iteration)
            {
                const uint64_t seed = 0x5eed0000ull + iteration * 7919ull + (guest ? 0u : 1u);
                std::vector<uint8_t> expected, got;
                env.prepare();
                {
                    const Setup s = build(seed);
                    oracle(s);
                    expected = snapshot();
                }
                const Setup s = build(seed);
                invoke<&Mpeg_getAllRefs_C05291>(env, guest, kAddr_Mpeg_getAllRefs_C05291, uint64_t{0xabcd000000000000ull | kC}, s.a1, s.a2,
                                                static_cast<uint64_t>(0x1357000000000000ull | s.flags), s.mode, uint64_t{kVec}, uint64_t{kSel},
                                                uint64_t{kIn});
                got = snapshot();
                byCase[s.mode][(s.flags & 8u) != 0u][(s.flags & 4u) != 0u]++;
                if (got != expected)
                {
                    std::printf("t139 getAllRefs case %u (%s): mode %lld flags %x differ\n", iteration, guest ? "guest" : "c++", static_cast<long long>(s.mode), s.flags);
                    for (size_t i = 0; i < got.size() && i < expected.size(); i += 4)
                        if (std::memcmp(&got[i], &expected[i], 4) != 0)
                        {
                            uint32_t g, e;
                            std::memcpy(&g, &got[i], 4);
                            std::memcpy(&e, &expected[i], 4);
                            std::printf("  +0x%zx: got %08x want %08x\n", i, g, e);
                            break;
                        }
                }
                GA2T_CHECK(got == expected);
                // the frame (0xf0): s0 +0x50, s1 +0x60, s2 +0x70, s3 +0x80, s4 +0x90, s5 +0xa0, s6 +0xb0, s7 +0xc0, fp +0xd0, ra +0xe0
                for (unsigned r = 0; r < 8u; ++r)
                    GA2T_CHECK(get64(kStack - 0xF0u + 0x50u + 0x10u * r) == pattern(16u + r));
                GA2T_CHECK(get64(kStack - 0xF0u + 0xD0u) == pattern(30u) && get64(kStack - 0xF0u + 0xE0u) == kReturn);
                GA2T_CHECK(get32(kStack - 0xF0u + 0x40u) == static_cast<uint32_t>(s.flags));
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        }
        std::printf("[t139] getAllRefs: cases by mode / luma / chroma:");
        for (int m = 1; m <= 3; ++m)
            std::printf(" m%d: %u %u %u %u;", m, byCase[m][0][0], byCase[m][0][1], byCase[m][1][0], byCase[m][1][1]);
        std::printf("\n");
        return counters().failures - before;
    }
    GA2T_REGISTER(runW139MpegGetAllRefs);
}
GA2_END_DISC_NS
