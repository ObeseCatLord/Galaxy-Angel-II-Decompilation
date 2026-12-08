// Art-free tests of the wave t19 natives that do not need the slot scans (compiled once per disc): the small setters and
// accessors, the (1, 0xffff) reset handlers, the wrappers of finished natives and the Cg show / hide functions. Every per-disc
// number below is read from the instruction listings of the dossiers (not from the sources under test); the expected values are
// computed here independently of the sources.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/data_addr_wave_t19.h"
#include "ga2/bits.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00800000u;
        constexpr uint32_t kOther = 0x00840000u;
        constexpr uint32_t kGame = 0x00850000u;
        constexpr uint32_t kObjs = 0x00880000u;
        constexpr uint32_t kBuf = 0x008A0000u;

        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint8_t R8(uint32_t a) { return *mem(a); }
        float RF(uint32_t a) { float v; std::memcpy(&v, mem(a), 4); return v; }
        void WF(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }

        void fillPattern(uint32_t a, uint32_t n, uint32_t seed)
        {
            for (uint32_t i = 0; i < n; ++i)
                *mem(a + i) = static_cast<uint8_t>(seed + i * 7u + (i >> 8));
        }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }

        // The expected memory of [base, base + size): `before` with the listed 32-bit words (or bytes) written in order.
        struct Expect
        {
            uint32_t base;
            std::vector<uint8_t> img;
            Expect(uint32_t b, uint32_t n) : base(b), img(snap(b, n)) {}
            void w32(uint32_t a, uint32_t v) { std::memcpy(&img[a - base], &v, 4); }
            void w8(uint32_t a, uint8_t v) { img[a - base] = v; }
            void wf(uint32_t a, float v) { std::memcpy(&img[a - base], &v, 4); }
            bool same() const { return std::memcmp(mem(base), img.data(), img.size()) == 0; }
        };

        // ---- the data addresses as the listings build them (lui + offset), against the generated header
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kL_Count = 0x2D0000u - 0x263Cu, kL_Vtbl = 0x2D6308u, kL_W988 = 0x7F0000u - 0x4678u;
        constexpr uint32_t kL_F1906 = 0x7F0000u - 0x4BA8u, kL_F3492 = 0x7F0000u - 0x46F8u, kL_F3856 = 0x7F0000u - 0x4690u;
        constexpr uint32_t kL_F1685 = 0x7F0000u - 0x4BF8u, kL_F2028 = 0x7F0000u - 0x4B18u;
        constexpr uint32_t kL_Src = 0x2D0000u - 0x35E0u, kL_Dst = 0x2D0000u - 0x35A8u, kL_Fl = 0x2D0000u - 0x2FF0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kL_Count = 0x2F0000u - 0x600Cu, kL_Vtbl = 0x2F0000u + 0x2B20u, kL_W988 = 0x510000u - 0x6B58u;
        constexpr uint32_t kL_F1906 = 0x510000u - 0x7050u, kL_F3492 = 0x510000u - 0x6BD8u, kL_F3856 = 0x510000u - 0x6B70u;
        constexpr uint32_t kL_F1685 = 0x510000u - 0x70A0u, kL_F2028 = 0x510000u - 0x6FB8u;
        constexpr uint32_t kL_Src = 0x2F0000u - 0x7090u, kL_Dst = 0x2F0000u - 0x7058u, kL_Fl = 0x2F0000u - 0x6A68u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kL_Count = 0x2D0000u - 0xB1Cu, kL_Vtbl = 0x2D0000u + 0x7E50u, kL_W988 = 0x7F0000u - 0x29E8u;
        constexpr uint32_t kL_F1906 = 0x7F0000u - 0x2F20u, kL_F3492 = 0x7F0000u - 0x2A68u, kL_F3856 = 0x7F0000u - 0x2A00u;
        constexpr uint32_t kL_F1685 = 0x7F0000u - 0x2F70u, kL_F2028 = 0x7F0000u - 0x2E88u;
        constexpr uint32_t kL_Src = 0x2D0000u - 0x1AC0u, kL_Dst = 0x2D0000u - 0x1A88u, kL_Fl = 0x2D0000u - 0x14D0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kL_Count = 0x300000u - 0x7F1Cu, kL_Vtbl = 0x300000u + 0xD60u, kL_W988 = 0x510000u + 0x7D38u;
        constexpr uint32_t kL_F1906 = 0x510000u + 0x7830u, kL_F3492 = 0x510000u + 0x7CB8u, kL_F3856 = 0x510000u + 0x7D20u;
        constexpr uint32_t kL_F1685 = 0x510000u + 0x77E0u, kL_F2028 = 0x510000u + 0x78C8u;
        constexpr uint32_t kL_Src = 0x2F0000u + 0x7010u, kL_Dst = 0x2F0000u + 0x7058u, kL_Fl = 0x2F0000u + 0x7648u;
#else
        constexpr uint32_t kL_Count = 0x2F0000u - 0x4F5Cu, kL_Vtbl = 0x2F0000u + 0x3BE0u, kL_W988 = 0x510000u - 0x56D8u;
        constexpr uint32_t kL_F1906 = 0x510000u - 0x5BD0u, kL_F3492 = 0x510000u - 0x5758u, kL_F3856 = 0x510000u - 0x56F0u;
        constexpr uint32_t kL_F1685 = 0x510000u - 0x5C20u, kL_F2028 = 0x510000u - 0x5B38u;
        constexpr uint32_t kL_Src = 0x2F0000u - 0x5FE0u, kL_Dst = 0x2F0000u - 0x5FA8u, kL_Fl = 0x2F0000u - 0x59B8u;
#endif
        // the game object pointer word (listings: zettai lui 0x2d / -0x3594, mugen-1 0x2f / -0x7044, mugen-2 0x2d / -0x1a74,
        // eigou-1 0x2f / 0x7070, eigou-2 0x2f / -0x5f94) and the field offsets of C02896 / C02805
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kL_GamePtr = 0x2D0000u - 0x3594u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kL_GamePtr = 0x2F0000u - 0x7044u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kL_GamePtr = 0x2D0000u - 0x1A74u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kL_GamePtr = 0x2F0000u + 0x7070u;
#else
        constexpr uint32_t kL_GamePtr = 0x2F0000u - 0x5F94u;
#endif

        struct Vec4
        {
            float v[4];
        };
        Vec4 readVec(uint32_t a)
        {
            Vec4 r;
            std::memcpy(r.v, mem(a), 16);
            return r;
        }
        bool eq4(const Vec4 &a, float x, float y, float z, float w) { return a.v[0] == x && a.v[1] == y && a.v[2] == z && a.v[3] == w; }
        bool eqLane(__m128 m, float x, float y, float z, float w)
        {
            alignas(16) float f[4];
            _mm_store_ps(f, m);
            return f[0] == x && f[1] == y && f[2] == z && f[3] == w;
        }

        void beginCtx()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
        }

        // ------------------------------------------------------------------------------------------------ setters
        void testSetters()
        {
            installArena();
            const gptr<void> self(kSelf);
            const std::vector<int64_t> idxs = {0,  1,  2,  3,  5,  6,  7,  8,  9,  10, 11, 12, 13, 14, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37,
                                              0x38, 0x39, 100, -1, -2, -3, 0x100000003LL, static_cast<int64_t>(0xFFFFFFFF00000003ull),
                                              static_cast<int64_t>(0xFFFFFFFF00000034ull), 0x100000034LL, 0x7FFFFFFFFFFFFF00LL};

            // C01591 (eigou-1): a byte at 0x9345 + 3 * idx for idx < 8 (signed 64 bit) and idx != -1
            if constexpr (kOnDisc_Game_SetByteStride3At9345)
            {
                for (int64_t idx : idxs)
                {
                    fillPattern(kSelf, 0x10000, 0x11);
                    Expect e(kSelf - 0x1000u, 0x12000);
                    if (idx < 8 && idx != -1)
                        e.w8(kSelf + 0x9345u + 3u * static_cast<uint32_t>(idx), 0xA5);
                    Game_SetByteStride3At9345(self, idx, 0xA5);
                    GA2T_CHECK(e.same());
                }
            }

            // C06794 (not eigou-1): idx below the limit as it is, 0x33 .. 0x38 mapped by -0x2d (-0x2b), else nothing
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr int64_t kLim = 8, kBias = 0x2B;
            constexpr uint32_t kOff = 0x10000u - 0x7AABu;
#else
            constexpr int64_t kLim = 6, kBias = 0x2D;
            constexpr uint32_t kOff = 0x10000u - 0x761Bu;
#endif
            if constexpr (kOnDisc_Game_SetByteStride3Mapped)
            {
                for (int64_t idx : idxs)
                {
                    fillPattern(kSelf, 0x10000, 0x23);
                    Expect e(kSelf - 0x1000u, 0x12000);
                    bool store = false;
                    int64_t m = -1;
                    if (idx < kLim)
                    {
                        m = idx;
                        store = idx != -1;
                    }
                    else
                    {
                        const int32_t d = static_cast<int32_t>(static_cast<uint32_t>(idx) - 0x33u);
                        if (d >= 0 && d < 6)
                        {
                            m = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(idx) - static_cast<uint32_t>(kBias)));
                            store = true;
                        }
                    }
                    if (store)
                        e.w8(kSelf + kOff + 3u * static_cast<uint32_t>(m), 0x5A);
                    Game_SetByteStride3Mapped(self, idx, 0x5A);
                    GA2T_CHECK(e.same());
                }
                // spot values of the mapping (listing arithmetic): idx 0x33 -> kLim-1+... : 0x33 - bias
                fillPattern(kSelf, 0x10000, 0x23);
                Expect e1(kSelf - 0x1000u, 0x12000);
                e1.w8(kSelf + kOff + 3u * static_cast<uint32_t>(0x35 - kBias), 0x77);
                Game_SetByteStride3Mapped(self, 0x35, 0x77);
                GA2T_CHECK(e1.same());
            }

            // C01741: the word index idx of the table at +0x71c / 0xbc0 / 0xdac (scaled in 32 bits)
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t kTab = 0xBC0;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kTab = 0xDAC;
#else
            constexpr uint32_t kTab = 0x71C;
#endif
            for (int32_t idx : {0, 1, 7, 100, -1, -2, 0x1000, 0x3FFF})
            {
                fillPattern(kSelf, 0x10000, 0x31);
                Expect e(kSelf - 0x1000u, 0x12000);
                e.w32(kSelf + kTab + static_cast<uint32_t>(idx) * 4u, 0xC0FFEE11u);
                Game_SetWordIndexed71C(self, idx, 0xC0FFEE11u);
                GA2T_CHECK(e.same());
            }

            // C02702: does nothing
            fillPattern(kSelf, 0x1000, 0x41);
            {
                const auto before = snap(kSelf, 0x1000);
                CSLGCameraViewManager_vfn_2();
                GA2T_CHECK(std::memcmp(mem(kSelf), before.data(), 0x1000) == 0);
            }
        }

        // ------------------------------------------------------------------------------------------------ bit map, range test
        void testBitsAndRange()
        {
            installArena();
            const gptr<void> self(kSelf);
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint64_t kLim = 0x3E8;
#else
            constexpr uint64_t kLim = 0x200;
#endif
            // C01571 (mugen-1, eigou-1, eigou-2): a bit map of 32 bit words at +8
            if constexpr (kOnDisc_Game_SetBitInMap8)
            {
                fillPattern(kSelf, 0x400, 0x55);
                std::vector<uint8_t> model = snap(kSelf, 0x400);
                for (uint64_t idx = 0; idx < kLim; idx += (idx < 70 ? 1 : 13))
                {
                    for (int64_t set : {static_cast<int64_t>(1), static_cast<int64_t>(0), static_cast<int64_t>(0x100000000LL), static_cast<int64_t>(-1)})
                    {
                        const uint32_t wordOff = 8u + (static_cast<uint32_t>(idx) / 32u) * 4u;
                        uint32_t w;
                        std::memcpy(&w, &model[wordOff], 4);
                        if (set != 0)
                            w |= 1u << (idx % 32u);
                        else
                            w &= ~(1u << (idx % 32u));
                        std::memcpy(&model[wordOff], &w, 4);
                        GA2T_CHECK(Game_SetBitInMap8(self, idx, set) == 1u);
                        GA2T_CHECK(std::memcmp(mem(kSelf), model.data(), 0x400) == 0);
                    }
                }
                // out of range (unsigned, all 64 bits): 0 and no write
                for (uint64_t idx : {kLim, kLim + 1, uint64_t(0x1000), uint64_t(0x100000000ull), uint64_t(0x100000001ull), ~uint64_t(0), uint64_t(0x80000000ull), uint64_t(0xFFFFFFFF00000003ull)})
                {
                    GA2T_CHECK(Game_SetBitInMap8(self, idx, 1) == 0u);
                    GA2T_CHECK(Game_SetBitInMap8(self, idx, 0) == 0u);
                    GA2T_CHECK(std::memcmp(mem(kSelf), model.data(), 0x400) == 0);
                }
            }

            // C03355: 1 when 0 <= idx < the count word (sign extended, unsigned compare)
            GA2T_CHECK(kData_Word_2cd9c4 == kL_Count);
            W32(kL_Count, 5u);
            for (int64_t idx : {int64_t(0), int64_t(1), int64_t(4)})
                GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(idx) == 1u);
            for (int64_t idx : {int64_t(5), int64_t(6), int64_t(-1), INT64_MIN, int64_t(0x100000000LL), int64_t(0x100000001LL), int64_t(0xFFFFFFFFLL)})
                GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(idx) == 0u);
            W32(kL_Count, 0u);
            GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(0) == 0u);
            W32(kL_Count, 0x80000000u); // sign extended: a huge unsigned limit
            GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(0x100000000LL) == 1u && Game_IsIndexBelowCount2CD9C4(0x7FFFFFFFLL) == 1u);
            GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(-1) == 0u && Game_IsIndexBelowCount2CD9C4(INT64_MAX) == 1u);
            W32(kL_Count, 0x7FFFFFFFu);
            GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(0x7FFFFFFELL) == 1u && Game_IsIndexBelowCount2CD9C4(0x7FFFFFFFLL) == 0u);
            GA2T_CHECK(Game_IsIndexBelowCount2CD9C4(0x100000000LL) == 0u);
        }

        // ------------------------------------------------------------------------------------------------ block init / clear
        void testInitFunctions()
        {
            installArena();
            beginCtx();
            const gptr<void> self(kSelf);

            // C03357: identity matrix at +0 .. +0x30, vf0 at +0x40, words +0x50 .. +0x68; vf4 .. vf7 as the listing leaves them
            fillPattern(kSelf, 0x200, 0x61);
            {
                Expect e(kSelf, 0x200);
                e.w32(kSelf + 0x50, 0u);
                e.w32(kSelf + 0x54, 0xFFFFFFFFu);
                for (uint32_t o = 0x58; o <= 0x68; o += 4)
                    e.w32(kSelf + o, 0u);
                const float rows[4][4] = {{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
                for (uint32_t r = 0; r < 4; ++r)
                    for (uint32_t k = 0; k < 4; ++k)
                        e.wf(kSelf + r * 0x10u + k * 4u, rows[r][k]);
                e.wf(kSelf + 0x40, 0.0f);
                e.wf(kSelf + 0x44, 0.0f);
                e.wf(kSelf + 0x48, 0.0f);
                e.wf(kSelf + 0x4C, 1.0f);
                R5900Context &c = installContext();
                c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000u));
                Game_InitIdentityBlock(self);
                GA2T_CHECK(e.same());
                GA2T_CHECK(eqLane(c.vu0_vf[4], 0, 0, 0, 1) && eqLane(c.vu0_vf[5], 0, 0, 1, 0));
                GA2T_CHECK(eqLane(c.vu0_vf[6], 0, 1, 0, 0) && eqLane(c.vu0_vf[7], 1, 0, 0, 0));
            }

            // C01544: groups of cleared words (negative offsets from the listings: object + 0x10000 - n)
            fillPattern(kSelf - 0x1000u, 0x12000, 0x72);
            {
                Expect e(kSelf - 0x1000u, 0x12000);
#if GA2_DISC_IS(ZETTAI)
                for (uint32_t n : {0x74A4u, 0x74B0u, 0x74ACu, 0x74A8u})
                    e.w32(kSelf + 0x10000u - n, 0u);
#elif GA2_DISC_IS(MUGEN_1)
                e.w32(kSelf + 4, 0u);
                for (uint32_t n : {0x6258u, 0x6254u, 0x6250u, 0x624Cu, 0x6248u, 0x6270u, 0x6268u, 0x6260u, 0x625Cu})
                    e.w32(kSelf + 0x10000u - n, 0u);
                e.w32(kSelf, 0u);
#elif GA2_DISC_IS(EIGOU_1)
                e.w32(kSelf + 4, 0u);
                for (uint32_t n : {0x5144u, 0x5140u, 0x513Cu, 0x5138u, 0x5134u, 0x515Cu, 0x5154u, 0x514Cu, 0x5148u})
                    e.w32(kSelf + 0x10000u - n, 0u);
                e.w32(kSelf, 0u);
#elif GA2_DISC_IS(MUGEN_2)
                e.w32(kSelf + 0x10000u - 0x74A8u, 0u);
                e.w32(kSelf + 4, 1u);
                for (uint32_t n : {0x74A4u, 0x74A0u, 0x749Cu})
                    e.w32(kSelf + 0x10000u - n, 0u);
                e.w32(kSelf, 0u);
#else
                e.w32(kSelf + 8, 0u);
                for (uint32_t n : {0x6254u, 0x6250u, 0x624Cu, 0x6248u, 0x6244u, 0x626Cu, 0x6264u, 0x625Cu, 0x6258u})
                    e.w32(kSelf + 0x10000u - n, 0u);
                e.w32(kSelf, 0u);
                e.w32(kSelf + 4, 0u);
#endif
                Game_ClearFields1544(self);
                GA2T_CHECK(e.same());
            }

            // C03949: the object initialiser
            GA2T_CHECK(kData_Vtbl_2d6308 == kL_Vtbl && kData_Word_7eb988 == kL_W988);
            fillPattern(kSelf, 0x200, 0x83);
            W32(kL_W988, 0x12345678u);
            {
                Expect e(kSelf, 0x200);
                e.w32(kSelf + 4, 0u);
                e.w32(kSelf + 0x10, 0u);
                e.w32(kSelf, kL_Vtbl);
                for (uint32_t o : {0x14u, 0x18u, 0x1Cu, 0x20u})
                    e.w32(kSelf + o, 0u);
                e.w32(kSelf + 0x24, 0x12345678u);
                for (uint32_t o = 0x28; o < 0x68; o += 4)
                    e.w32(kSelf + o, 0u);
                e.w32(kSelf + 0x74, 0xFFFFFFFFu);
                for (uint32_t o : {0x68u, 0x78u, 0x7Cu, 0x80u})
                    e.w32(kSelf + o, 0u);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
                e.w32(kSelf + 0x84, 0u);
#endif
                Game_InitObject2D6308(self);
                GA2T_CHECK(e.same());
            }
        }

        // ------------------------------------------------------------------------------------------------ (1, 0xffff) resets
        void testResets()
        {
            installArena();
            GA2T_CHECK(kData_Flag_7eb458 == kL_F1906 && kData_Flag_7eb908 == kL_F3492 && kData_Flag_7eb970 == kL_F3856);
            GA2T_CHECK(kData_Flag_7eb408 == kL_F1685 && kData_Flag_7eb4e8 == kL_F2028);
            GA2T_CHECK(kData_Words_2cca20 == kL_Src && kData_Words_2cca58 == kL_Dst && kData_Floats_2cd010 == kL_Fl);
            using Pair = std::pair<int64_t, int64_t>;
            const std::vector<Pair> bad = {{0, 0xFFFF},
                                          {2, 0xFFFF},
                                          {-1, 0xFFFF},
                                          {1, 0xFFFE},
                                          {1, 0x10000},
                                          {1, 0},
                                          {1, -1},
                                          {1, 0x1000000FFFFLL},
                                          {0x100000001LL, 0xFFFF},
                                          {0x100000001LL, 0x1000000FFFFLL},
                                          {1, static_cast<int64_t>(0xFFFFFFFFFFFF0000ull)}};
            auto simple = [&](uint32_t flag, void (*fn)(int64_t, int64_t)) {
                fillPattern(0x200000, 0x700000, 0x91);
                W32(flag, 0xDEADBEEFu);
                for (const Pair &p : bad)
                {
                    Expect e(0x200000, 0x700000);
                    fn(p.first, p.second);
                    GA2T_CHECK(e.same());
                }
                Expect e(0x200000, 0x700000);
                e.w32(flag, 0u);
                fn(1, 0xFFFF);
                GA2T_CHECK(e.same());
            };
            simple(kL_F1906, &Game_ClearFlag1906);
            simple(kL_F3492, &Game_ClearFlag3492);
            simple(kL_F3856, &Game_ClearFlag3856);

            // C01685: the flag is cleared and the table words copied (eigou-1: six words with the second skipped)
            for (int pass = 0; pass < 2; ++pass)
            {
                fillPattern(0x200000, 0x700000, 0xA3);
                for (uint32_t i = 0; i < 8; ++i)
                {
                    W32(kL_Src + i * 4u, 0x11110000u + i);
                    W32(kL_Dst + i * 4u, 0x22220000u + i);
                }
                W32(kL_F1685, 0xDEADBEEFu);
                Expect e(0x200000, 0x700000);
                if (pass == 0)
                {
                    for (const Pair &p : bad)
                    {
                        Game_ClearFlagAndCopyWords1685(p.first, p.second);
                        GA2T_CHECK(e.same());
                    }
                }
                else
                {
                    e.w32(kL_F1685, 0u);
#if GA2_DISC_IS(EIGOU_1)
                    const uint32_t srcOff[6] = {0x00, 0x08, 0x0C, 0x10, 0x14, 0x18};
                    for (uint32_t i = 0; i < 6; ++i)
                        e.w32(kL_Dst + i * 4u, 0x11110000u + srcOff[i] / 4u);
#else
                    for (uint32_t i = 0; i < 5; ++i)
                        e.w32(kL_Dst + i * 4u, 0x11110000u + i);
#endif
                    Game_ClearFlagAndCopyWords1685(1, 0xFFFF);
                    GA2T_CHECK(e.same());
                }
            }

            // C02028: the flag and the float block
            for (int pass = 0; pass < 2; ++pass)
            {
                fillPattern(0x200000, 0x700000, 0xB5);
                for (uint32_t o = 0; o < 0xC0; o += 4)
                    W32(kL_Fl + o, 0x3F000000u + o * 0x1000u + 0x123u);
                WF(kL_Fl, 3.5f);
                W32(kL_F2028, 0xDEADBEEFu);
                Expect e(0x200000, 0x700000);
                if (pass == 0)
                {
                    for (const Pair &p : bad)
                    {
                        Game_ClearFlagAndSetFloats2028(p.first, p.second);
                        GA2T_CHECK(e.same());
                    }
                }
                else
                {
                    e.w32(kL_F2028, 0u);
                    e.wf(kL_Fl + 0x08, 7.0f);
                    e.wf(kL_Fl + 0x10, 0.4375f);
                    e.wf(kL_Fl + 0x18, 7.0f);
                    e.wf(kL_Fl + 0x30, 7.0f);
                    e.wf(kL_Fl + 0x38, 3.5f);
                    const uint32_t srcs[5] = {0x60, 0x64, 0x68, 0x6C, 0x70}, dsts[5] = {0x80, 0x88, 0x90, 0x98, 0xA0};
                    for (uint32_t i = 0; i < 5; ++i)
                        e.w32(kL_Fl + dsts[i], R32(kL_Fl + srcs[i]));
                    Game_ClearFlagAndSetFloats2028(1, 0xFFFF);
                    GA2T_CHECK(e.same());
                }
            }
        }
    } // namespace

    int runWt19Small()
    {
        installArena();
        const int before = counters().failures;
        testSetters();
        testBitsAndRange();
        testInitFunctions();
        testResets();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt19Small);
} // namespace tests
GA2_END_DISC_NS
