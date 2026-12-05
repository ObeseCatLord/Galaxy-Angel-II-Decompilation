// Art-free tests of the wave t10 natives (compiled once per disc): the small Axl functions, the block initialiser of cluster
// 4737 and the record pair of cluster 4622. Per-disc addresses are written out below from each disc's instruction
// listing (lui << 16 plus the signed immediate) and also checked against the generated data headers. Expected values come
// from models written here (64 bit integer arithmetic, bit-range inserts, a byte image of the touched region), not from
// calling a function twice (the one exception is cluster 4816, whose result is compared with the verified Rng_Init).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t10.h"
#include "ga2/data_addr_wave_t6.h"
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
        // addresses from the listings of each disc
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t L4837 = 0x2cf774u, L4841 = 0x2cf780u, L4816 = 0x7fd890u, L4772 = 0x2cf360u, L4933 = 0x7fe0d0u,
                           L4737 = 0x2cef90u, L4622 = 0x7f8e10u, L4730 = 0x7fb7c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t L4837 = 0x2ebd74u, L4841 = 0x2ebd80u, L4816 = 0x51b3d0u, L4772 = 0x2eb960u, L4933 = 0x51bc10u,
                           L4737 = 0x2eb590u, L4622 = 0x516950u, L4730 = 0x519308u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t L4837 = 0x2d1274u, L4841 = 0x2d1280u, L4816 = 0x7ff510u, L4772 = 0x2d0e60u, L4933 = 0x7ffd50u,
                           L4737 = 0x2d0a90u, L4622 = 0x7faa90u, L4730 = 0x7fd448u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t L4837 = 0x2f9e74u, L4841 = 0x2f9e80u, L4816 = 0x529c50u, L4772 = 0x2f9a60u, L4933 = 0x52a490u,
                           L4737 = 0x2f9690u, L4622 = 0x5251d0u, L4730 = 0x527b88u;
#else
        constexpr uint32_t L4837 = 0x2ece34u, L4841 = 0x2ece40u, L4816 = 0x51c850u, L4772 = 0x2eca20u, L4933 = 0x51d090u,
                           L4737 = 0x2ec650u, L4622 = 0x517dd0u, L4730 = 0x51a788u;
#endif
        static_assert(kData_Word_2cf774 == L4837 && kData_Word_2cf780 == L4841 && kData_RngState_7fd890 == L4816, "data header");
        static_assert(kData_Word_2cf360 == L4772 && kData_Obj_7fe0d0 == L4933 && kData_Block_2cef90 == L4737, "data header");
        static_assert(kData_Obj_7f8e10 == L4622 && kData_Word_7fb7c8 == L4730, "data header");
        static_assert(kData_Obj_7fe0e0 == L4933 + 0x10 && kData_Obj_7fe160 == L4933 + 0x90, "data header");
        static_assert(kData_Half_2cf368 == L4772 + 8 && kData_Half_2cf36c == L4772 + 12 && kData_Word_2cf364 == L4772 + 4, "data header");

        uint8_t R8(uint32_t a) { return *mem(a); }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W64(uint32_t a, uint64_t v) { std::memcpy(mem(a), &v, 8); }
        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }
        bool allBytes(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                if (R8(a + i) != v)
                    return false;
            return true;
        }
        bool bytesEqual(uint32_t a, const std::vector<uint8_t> &exp)
        {
            return std::memcmp(mem(a), exp.data(), exp.size()) == 0;
        }

        // a byte image of a region of guest memory, with word accessors, to build expected states
        struct Image
        {
            uint32_t base;
            std::vector<uint8_t> b;
            Image(uint32_t a, uint32_t n) : base(a), b(mem(a), mem(a) + n) {}
            uint32_t g32(uint32_t a) const { uint32_t v; std::memcpy(&v, &b[a - base], 4); return v; }
            uint64_t g64(uint32_t a) const { uint64_t v; std::memcpy(&v, &b[a - base], 8); return v; }
            void p32(uint32_t a, uint32_t v) { std::memcpy(&b[a - base], &v, 4); }
            void p64(uint32_t a, uint64_t v) { std::memcpy(&b[a - base], &v, 8); }
        };

        // ------------------------------------------------------------------------------------------------ C04698
        void testScaledSum()
        {
            const int32_t as[] = {0, 1, -1, 5, 0x7fffffff, INT32_MIN, 123456, -98765, 0x01000000};
            const int32_t bs[] = {0, 1, -1, 7, 0x7fffffff, INT32_MIN, -4321, 0x00ffffff, 3};
            for (const int32_t a : as)
                for (const int32_t b : bs)
                {
                    const int64_t exp = static_cast<int64_t>(a) * 0xb8 + static_cast<int64_t>(b) * 0x80;
                    const int32_t want = static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(exp) & 0xffffffffull));
                    GA2T_CHECK(Axl_ScaledSum_B8_80(a, 0x11111111u, 0x22222222u, b) == want);
                    GA2T_CHECK(Axl_ScaledSum_B8_80(a, 0u, 0u, b) == want);
                }
            GA2T_CHECK(Axl_ScaledSum_B8_80(1, 0, 0, 0) == 184 && Axl_ScaledSum_B8_80(0, 0, 0, 1) == 128);
        }

        // ------------------------------------------------------------------------------------------------ C04837, C04838
        void testWordAndConst()
        {
            installArena();
            fill(L4837 - 0x10, 0x30, 0xab);
            Axl_SetWord_2cf774(0x12345678u);
            GA2T_CHECK(R32(L4837) == 0x12345678u);
            GA2T_CHECK(allBytes(L4837 - 0x10, 0x10, 0xab) && allBytes(L4837 + 4, 0x1c, 0xab));
            Axl_SetWord_2cf774(0xfffffffeu);
            GA2T_CHECK(R32(L4837) == 0xfffffffeu);
            Axl_SetWord_2cf774(0u);
            GA2T_CHECK(R32(L4837) == 0u);
            GA2T_CHECK(Axl_Const_3030() == 0x3030);
        }

        // ------------------------------------------------------------------------------------------------ C04772
        void testScreenSize()
        {
            installArena();
            const uint32_t ws[] = {640u, 0u, 1u, 0xffffffffu, 0x1001u, 4095u, 4096u, 0x80000000u};
            const uint32_t hs[] = {448u, 0u, 1u, 0xfffffffeu, 4095u, 0x1001u, 3u, 0x7fffffffu};
            for (unsigned k = 0; k < 8; ++k)
            {
                const uint32_t w = ws[k], h = hs[k];
                fill(L4772 - 0x10, 0x30, 0xab);
                Axl_SetScreenSizeWords_2cf360(w, h);
                const uint64_t ox = (static_cast<uint64_t>(0x800) - (w / 2)) * 16u;
                const uint64_t oy = (static_cast<uint64_t>(0x800) - (h / 2)) * 16u;
                GA2T_CHECK(R32(L4772 + 0) == w && R32(L4772 + 4) == h);
                GA2T_CHECK(R32(L4772 + 8) == static_cast<uint32_t>(ox & 0xffffffffull));
                GA2T_CHECK(R32(L4772 + 12) == static_cast<uint32_t>(oy & 0xffffffffull));
                GA2T_CHECK(allBytes(L4772 - 0x10, 0x10, 0xab) && allBytes(L4772 + 0x10, 0x10, 0xab));
            }
            // a plain case with the values spelled out
            Axl_SetScreenSizeWords_2cf360(640u, 448u);
            GA2T_CHECK(R32(L4772 + 8) == (0x800u - 320u) * 16u && R32(L4772 + 12) == (0x800u - 224u) * 16u);
        }

        // ------------------------------------------------------------------------------------------------ C04933
        void testWords7fe0d0()
        {
            installArena();
            const uint32_t a = L4933, b = L4933 + 0x10, c = L4933 + 0x90;
            fill(a - 0x20, 0xe0, 0xab);
            Image img(a - 0x20, 0xe0);
            img.p32(a + 0xc, 0x6c030027u);
            img.p32(b + 0xc, 0x6c060020u);
            img.p32(c + 0xc, 0x6c030020u);
            img.p32(b + 0, 0x10000006u);
            img.p32(c + 0, 0x10000003u);
            img.p32(c + 8, 0x10000000u);
            img.p32(a + 0, 0x10000003u);
            img.p32(a + 4, 0u);
            img.p32(a + 8, 0x10000000u);
            img.p32(b + 4, 0u);
            img.p32(b + 8, 0x10000000u);
            img.p32(c + 4, 0u);
            GA2T_CHECK(Axl_InitWords_7fe0d0() == 1u);
            GA2T_CHECK(bytesEqual(a - 0x20, img.b));
            // the values as the listing has them, spelled out
            GA2T_CHECK(R32(a) == 0x10000003u && R32(a + 4) == 0 && R32(a + 8) == 0x10000000u && R32(a + 12) == 0x6c030027u);
            GA2T_CHECK(R32(b) == 0x10000006u && R32(b + 4) == 0 && R32(b + 8) == 0x10000000u && R32(b + 12) == 0x6c060020u);
            GA2T_CHECK(R32(c) == 0x10000003u && R32(c + 4) == 0 && R32(c + 8) == 0x10000000u && R32(c + 12) == 0x6c030020u);
        }

        // ------------------------------------------------------------------------------------------------ C04816
        void testSeed()
        {
            const uint32_t seeds[] = {0u, 1u, 0x12345678u, 0xffffffffu, 0x80000000u};
            const uint32_t other = 0x00700000u;
            for (const uint32_t seed : seeds)
            {
                installArena();
                fill(L4816 - 0x10, 0x20 + 0x20a * 4, 0xcd);
                fill(other - 0x10, 0x20 + 0x20a * 4, 0xcd);
                Axl_SeedGlobalRandomState(seed);
                Rng_Init(gptr<uint32_t>(other), seed);
                GA2T_CHECK(std::memcmp(mem(L4816), mem(other), 0x20a * 4) == 0);
                GA2T_CHECK(R32(L4816) == 0x208u);
                GA2T_CHECK(R32(L4816 + 4) != 0xcdcdcdcdu || R32(L4816 + 8) != 0xcdcdcdcdu); // the state was written
                GA2T_CHECK(allBytes(L4816 - 0x10, 0x10, 0xcd) && allBytes(L4816 + 0x20a * 4, 0x10, 0xcd));
            }
        }

        // ------------------------------------------------------------------------------------------------ C04841
        void testInitRecord()
        {
            const uint32_t rec = 0x00640000u, obj = 0x00650000u;
            const uint32_t objPtrWord = kData_AxlBss - 0x370u; // the word Axl_GetObjectPtr reads
            {
                installArena();
                W32(objPtrWord, obj);
                W32(obj, 0xdeadbeefu);
                fill(rec - 0x10, 0x50, 0xab);
                W32(L4841, 0u);
                W32(L4730, 0x55555555u);
                const gptr<void> r = Axl_InitRecord_2cf780(gptr<void>(rec));
                GA2T_CHECK(r.addr == rec + 0x20);
                GA2T_CHECK(R32(rec) == 0xdeadbeefu && R32(rec + 4) == obj);
                GA2T_CHECK(allBytes(rec + 8, 0x18, 0));
                GA2T_CHECK(allBytes(rec - 0x10, 0x10, 0xab) && allBytes(rec + 0x20, 0x20, 0xab));
                GA2T_CHECK(R32(L4841) == rec);
                GA2T_CHECK(R32(L4730) == 0u);
                GA2T_CHECK(R32(obj) == 0xdeadbeefu);
                // taken once: the second call does nothing
                W32(L4730, 0x66666666u);
                fill(rec - 0x10, 0x50, 0xcd);
                const gptr<void> r2 = Axl_InitRecord_2cf780(gptr<void>(rec + 0x100));
                GA2T_CHECK(r2.addr == 0u);
                GA2T_CHECK(R32(L4841) == rec && R32(L4730) == 0x66666666u);
                GA2T_CHECK(allBytes(rec - 0x10, 0x50, 0xcd));
            }
            {
                installArena();
                W32(objPtrWord, obj);
                W32(obj, 0x01020304u);
                fill(rec - 0x10, 0x50, 0xab);
                W32(L4841, 0x80000001u); // any non-zero value counts
                W32(L4730, 0x77777777u);
                const gptr<void> r = Axl_InitRecord_2cf780(gptr<void>(rec));
                GA2T_CHECK(r.addr == 0u);
                GA2T_CHECK(R32(L4841) == 0x80000001u && R32(L4730) == 0x77777777u && allBytes(rec - 0x10, 0x50, 0xab));
            }
        }

        // ------------------------------------------------------------------------------------------------ C04737
        void testBlock()
        {
            constexpr uint32_t kStack = 0x01c00000u;
            const uint32_t b = L4737;
            const uint32_t lo = b - 0x40, n = 0x440;
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kStack));
            fill(lo, n, 0xab);
            fill(kStack - 0x40, 0x40, 0xcd); // stale words below the entry sp: the local is cleared by the function
            Axl_InitBlock_2cef90();
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(c.r[29])) == kStack); // sp restored
            Image exp(lo, n);
            exp.b.assign(n, 0xab);
            auto zero = [&](uint32_t a, uint32_t len) { std::memset(&exp.b[a - lo], 0, len); };
            auto unit = [&](uint32_t a) {
                zero(a, 0x40);
                for (uint32_t i = 0; i < 4; ++i)
                    exp.p32(a + 20 * i, 0x3f800000u);
            };
            zero(b, 4);
            unit(b + 0x10); unit(b + 0x50); unit(b + 0x90); unit(b + 0xd0); unit(b + 0x110); unit(b + 0x2a0); unit(b + 0x2e0);
            // 640.0 480.0 1.0 65535.0 | 1280.0 960.0 1.0 65535.0 (IEEE single bit patterns)
            exp.p32(b + 0x210, 0x44200000u); exp.p32(b + 0x214, 0x43f00000u); exp.p32(b + 0x218, 0x3f800000u); exp.p32(b + 0x21c, 0x477fff00u);
            exp.p32(b + 0x220, 0x44a00000u); exp.p32(b + 0x224, 0x44700000u); exp.p32(b + 0x228, 0x3f800000u); exp.p32(b + 0x22c, 0x477fff00u);
            zero(b + 0x230, 0x10);
            zero(b + 0x320, 0x60);
            zero(b + 0x380, 0x50);
            GA2T_CHECK(bytesEqual(lo, exp.b));
            // spot checks of the same data written out
            GA2T_CHECK(R32(b + 0x210) == 0x44200000u && R32(b + 0x21c) == 0x477fff00u && R32(b + 0x228) == 0x3f800000u);
            GA2T_CHECK(R32(b + 0x1fc) == 0xababababu && R32(b + 0x234) == 0u && R32(b + 0x240) == 0xababababu);
            GA2T_CHECK(R32(b + 0x3d0) == 0xababababu && R32(b + 0x1fc) == 0xababababu);
            // the unit matrix at +0x2e0: diagonal ones
            GA2T_CHECK(R32(b + 0x2e0) == 0x3f800000u && R32(b + 0x2f4) == 0x3f800000u && R32(b + 0x308) == 0x3f800000u && R32(b + 0x31c) == 0x3f800000u);
            // a second run over old non-zero data replaces it all the same
            fill(lo, n, 0x5a);
            Axl_InitBlock_2cef90();
            Image exp2(lo, n);
            GA2T_CHECK(exp2.g32(b) == 0u && exp2.g32(b + 0x10) == 0x3f800000u && exp2.g32(b + 0x14) == 0u && exp2.g32(b + 0x3c0) == 0u);
            GA2T_CHECK(exp2.g32(b + 0x3d0) == 0x5a5a5a5au && exp2.g32(b + 0x1fc) == 0x5a5a5a5au);
        }

        // ------------------------------------------------------------------------------------------------ C04622
        uint64_t ins(uint64_t v, unsigned lo, unsigned n, uint64_t val)
        {
            const uint64_t m = (n >= 64 ? ~0ull : ((1ull << n) - 1)) << lo;
            return (v & ~m) | ((val << lo) & m);
        }

        void modelPair(Image &im, uint32_t base, uint32_t a0, uint32_t a1, uint32_t a2, uint64_t a3, uint32_t t0, uint32_t t1)
        {
            for (uint32_t i = 0; i < 2; ++i)
            {
                const uint32_t r = base + 0x50 * i;
                uint64_t w0 = im.g64(r), w10 = im.g64(r + 0x10), w40 = im.g64(r + 0x40);
                w0 = ins(w0, 0, 9, a0);
                w0 = ins(w0, 16, 6, static_cast<uint64_t>((a1 + 63u) >> 6));
                w0 = ins(w0, 24, 6, a3);
                w10 = ins(w10, 0, 9, t0);
                w10 = ins(w10, 24, 4, t1);
                w10 = ins(w10, 32, 1, 0);
                w40 = ins(w40, 0, 16, 0);
                w40 = ins(w40, 16, 3, 5);
                im.p64(r, w0);
                im.p64(r + 0x10, w10);
                im.p64(r + 0x40, w40);
                im.p64(r + 0x08, 0x4c + i);
                im.p64(r + 0x18, 0x4e + i);
                im.p64(r + 0x28, 0x18 + i);
                im.p64(r + 0x38, 0x40 + i);
                im.p64(r + 0x48, 0x47 + i);
                const uint32_t x = static_cast<uint32_t>((0x800ull - (a1 / 2)) * 16u);
                const uint32_t y = static_cast<uint32_t>((0x800ull - (a2 / 2)) * 16u);
                im.p64(r + 0x20, ins(ins(0, 0, 32, x), 32, 32, y));
                uint64_t s30 = ins(0, 16, 32, static_cast<uint32_t>(a1 - 1u));
                s30 = ins(s30, 48, 16, static_cast<uint32_t>(a2 - 1u) & 0xffffu);
                im.p64(r + 0x30, s30);
                im.p32(r + 4, 0);
                im.p32(base - 0x20 + 12 * i, 1);
                im.p32(base - 0x1c + 12 * i, 1);
                im.p32(base - 0x18 + 12 * i, 2);
            }
            im.p64(base + 0xa8, 0x45);
            uint64_t fl = im.g64(base + 0xa0);
            fl = ins(fl, 0, 1, (a3 == 2 || a3 == 10) ? 1 : 0);
            im.p64(base + 0xa0, fl);
            const uint64_t rec0x20 = im.g64(base + 0x20), rec1x20 = im.g64(base + 0x70);
            im.p64(base + 0xb8, 0x44);
            im.p64(base + 0xb0, 0x6071243571603524ull);
            im.p64(base + 0xc0, 0x1000000000008002ull);
            im.p64(base + 0xc8, 0xe);
            im.p64(base + 0xd8, 0x18);
            im.p64(base + 0xe8, 0x19);
            im.p64(base + 0xd0, rec0x20);
            im.p64(base + 0xe0, rec1x20);
            for (uint32_t off = 0xf0; off <= 0x118; off += 4)
                im.p32(base + off, off == 0xfc || off == 0x114 ? 1u : 0u);
            im.p32(base + 0x11c, 0);
        }

        void testRecordPair()
        {
            const uint32_t base = L4622;
            const uint32_t lo = base - 0x40, n = 0x180;
            struct Case { uint32_t a0, a1, a2; uint64_t a3; uint32_t t0, t1; };
            const Case cases[] = {
                {0x1ffu, 640u, 448u, 2u, 0x1ffu, 0xfu},
                {0u, 0u, 0u, 0u, 0u, 0u},
                {0xfffffe00u, 1u, 1u, 10u, 0xfffffe00u, 0xfffffff0u},
                {0x12345678u, 65u, 3u, 3u, 0x87654321u, 5u},
                {0xffffffffu, 0xffffffffu, 0xffffffffu, 0xffffffffffffffffull, 0xffffffffu, 0xffffffffu},
                {7u, 0x1001u, 4095u, 0x100000002ull, 9u, 0xau},
                {0x100u, 0x40u, 0x2000u, 0x42u, 0x1abu, 0x7u},
                {0x55u, 0x3fu, 0x10000u, 1u, 0x2aau, 0x8u},
            };
            const uint8_t fills[] = {0x00, 0xff, 0x5a};
            for (const Case &cs : cases)
                for (const uint8_t f : fills)
                {
                    installArena();
                    fill(lo, n, f);
                    // distinct old words so that a wrong source or destination shows
                    for (uint32_t off = 0; off < n; off += 8)
                        if (f == 0x5a)
                            W64(lo + off, 0x0123456789abcdefull * (off / 8 + 1));
                    Image im(lo, n);
                    modelPair(im, base, cs.a0, cs.a1, cs.a2, cs.a3, cs.t0, cs.t1);
                    Axl_InitRecordPair_7f8e10(cs.a0, cs.a1, cs.a2, cs.a3, cs.t0, cs.t1);
                    GA2T_CHECK(bytesEqual(lo, im.b));
                }
            // spelled-out values for the first case with a zero old state
            installArena();
            Axl_InitRecordPair_7f8e10(0x1ffu, 640u, 448u, 2u, 0x1ffu, 0xfu);
            // r0: bits 0..8 = 0x1ff, (640 + 63) >> 6 = 10 at bit 16, a3 = 2 at bit 24
            GA2T_CHECK(R64(base) == (0x1ffull | (10ull << 16) | (2ull << 24)));
            GA2T_CHECK(R64(base + 0x10) == (0x1ffull | (0xfull << 24)));
            GA2T_CHECK(R64(base + 0x40) == 0x50000ull && R64(base + 0x90) == 0x50000ull);
            GA2T_CHECK(R64(base + 0x20) == ((0x800ull - 320) * 16 | ((0x800ull - 224) * 16) << 32));
            GA2T_CHECK(R64(base + 0x30) == ((639ull << 16) | (447ull << 48)));
            GA2T_CHECK(R64(base + 0xa0) == 1ull && R64(base + 0xa8) == 0x45ull);
            GA2T_CHECK(R64(base + 0xc0) == 0x1000000000008002ull && R64(base + 0xc8) == 0xeull);
            GA2T_CHECK(R32(base - 0x20) == 1u && R32(base - 0x18) == 2u && R32(base - 0x14) == 1u && R32(base - 0xc) == 2u);
            GA2T_CHECK(R8(base + 0x114) == 1 && R8(base + 0xfc) == 1);
        }
    } // namespace

    int runW10Small()
    {
        const int before = counters().failures;
        testScaledSum();
        testWordAndConst();
        testScreenSize();
        testWords7fe0d0();
        testSeed();
        testInitRecord();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW10Small);

    int runW10Block()
    {
        const int before = counters().failures;
        testBlock();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW10Block);

    int runW10Records()
    {
        const int before = counters().failures;
        testRecordPair();
        return counters().failures - before;
    }
    GA2T_REGISTER(runW10Records);
} // namespace tests
GA2_END_DISC_NS
