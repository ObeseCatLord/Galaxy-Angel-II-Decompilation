// Art-free tests of the first batch of leaf utilities (N1), compiled once per disc like disc_tests.cpp. Every function is
// run on synthetic guest memory and compared with an independent definition (the C library, a differently written model of
// the generator, hand-computed effects); the real check against the original code is the lockstep harness (L1).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    constexpr uint32_t kA = 0x00800000u;
    constexpr uint32_t kB = 0x00900000u;
    constexpr uint32_t kC = 0x00a00000u;

    uint32_t put(uint32_t at, const std::string &s)
    {
        std::memcpy(mem(at), s.c_str(), s.size() + 1);
        return at;
    }
    uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
    void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
    uint32_t bss(int32_t off) { return kData_AxlBss + static_cast<uint32_t>(off); }
    uint32_t tab(uint32_t off) { return kData_AxlTab + off; }

    // ------------------------------------------------------------------------------------------------ libc

    void testMemory()
    {
        Rng rng(7);
        for (int iter = 0; iter < 4000; ++iter)
        {
            const uint32_t n = rng.below(iter % 5 == 0 ? 300 : 70);
            const uint32_t so = (rng.below(3) == 0) ? 0u : rng.below(32);
            const uint32_t dofs = (rng.below(3) == 0) ? 0u : rng.below(32);
            const uint32_t s = kA + 0x1000 + (so & ~0xfu ? so : so);
            const uint32_t d = kB + 0x1000 + dofs;
            std::vector<uint8_t> src(n + 16);
            for (auto &b : src)
                b = static_cast<uint8_t>(rng.next());
            std::memcpy(mem(s), src.data(), n);
            std::memset(mem(d - 8), 0xAA, n + 24);
            const gptr<void> r = Libc_memcpy(gptr<void>(d), gptr<const void>(s), n);
            GA2T_CHECK(r.addr == d);
            GA2T_CHECK(n == 0 || std::memcmp(mem(d), src.data(), n) == 0);
            GA2T_CHECK(mem(d - 1)[0] == 0xAA && mem(d + n)[0] == 0xAA);
            // memset
            const uint8_t c = static_cast<uint8_t>(rng.next());
            std::memset(mem(d - 8), 0x55, n + 24);
            const gptr<void> r2 = Libc_memset(gptr<void>(d), static_cast<int32_t>(0x1234500u | c), n);
            GA2T_CHECK(r2.addr == d);
            bool ok = mem(d - 1)[0] == 0x55 && mem(d + n)[0] == 0x55;
            for (uint32_t i = 0; i < n; ++i)
                ok = ok && mem(d)[i] == c;
            GA2T_CHECK(ok);
        }
        // memmove: every overlap pattern against the C library
        for (int iter = 0; iter < 4000; ++iter)
        {
            const uint32_t n = rng.below(150);
            const uint32_t base = kC + 0x2000;
            const uint32_t s = base + rng.below(64);
            const uint32_t d = base + rng.below(64);
            std::vector<uint8_t> image(512);
            for (auto &b : image)
                b = static_cast<uint8_t>(rng.next());
            std::memcpy(mem(base - 16), image.data(), 400);
            std::vector<uint8_t> want = image;
            std::memmove(want.data() + 16 + (d - base), want.data() + 16 + (s - base), n);
            const gptr<void> r = Libc_memmove(gptr<void>(d), gptr<const void>(s), n);
            GA2T_CHECK(r.addr == d);
            GA2T_CHECK(std::memcmp(mem(base - 16), want.data(), 400) == 0);
        }
        // memcpy with overlapping blocks copies forwards in steps: in the unaligned case byte by byte (a pattern repeats)
        for (uint32_t i = 0; i < 64; ++i)
            mem(kC)[i] = static_cast<uint8_t>(i < 4 ? i + 1 : 0);
        Libc_memcpy(gptr<void>(kC + 1 + 4), gptr<const void>(kC + 1), 40);
        bool rep = true;
        for (uint32_t i = 0; i < 40; ++i)
            rep = rep && mem(kC + 5)[i] == mem(kC + 1)[i % 4];
        GA2T_CHECK(rep);
        // aligned: quadword by quadword, each read after the previous write: a block copied 16 bytes on repeats its first quadword
        for (uint32_t i = 0; i < 128; ++i)
            mem(kC + 0x100)[i] = static_cast<uint8_t>(i);
        Libc_memcpy(gptr<void>(kC + 0x110), gptr<const void>(kC + 0x100), 64);
        bool st = true;
        for (uint32_t q = 0; q < 4; ++q)
            for (uint32_t i = 0; i < 16; ++i)
                st = st && mem(kC + 0x110)[q * 16 + i] == i;
        GA2T_CHECK(st);
    }

    void testStrings()
    {
        Rng rng(11);
        const char *words[] = {"", "a", "ab", "abc", "hello world", "hello", "Hello", "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaa",
                               "aaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaaab", "\xe3\x81\x82\xe3\x81\x84", "xyzxyzxyz"};
        for (const char *a : words)
        {
            GA2T_CHECK(Libc_strlen(gptr<const char>(put(kA + 0x40, a))) == std::strlen(a));
            for (const char *b : words)
            {
                put(kA + 0x40, a);
                put(kB + 0x40, b);
                const int want = std::strcmp(a, b);
                const int32_t got = Libc_strcmp(gptr<const char>(kA + 0x40), gptr<const char>(kB + 0x40));
                GA2T_CHECK((want == 0) == (got == 0) && (want < 0) == (got < 0));
                for (uint32_t n = 0; n < 6; ++n)
                {
                    const int w2 = std::strncmp(a, b, n);
                    const int32_t g2 = Libc_strncmp(gptr<const uint8_t>(kA + 0x40), gptr<const uint8_t>(kB + 0x40), n);
                    GA2T_CHECK((w2 == 0) == (g2 == 0) && (w2 < 0) == (g2 < 0));
                }
                const char *f = std::strstr(a, b);
                const gptr<char> g = Libc_strstr(gptr<const char>(kA + 0x40), gptr<const char>(kB + 0x40));
                GA2T_CHECK(f ? g.addr == kA + 0x40 + static_cast<uint32_t>(f - a) : g.addr == 0u);
            }
            // strcpy / strncpy
            std::memset(mem(kC + 0x40 - 8), 0x77, 128);
            GA2T_CHECK(Libc_strcpy(gptr<char>(kC + 0x40), gptr<const char>(kA + 0x40)).addr == kC + 0x40);
            GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(kC + 0x40)), a) == 0 && mem(kC + 0x40 + std::strlen(a) + 1)[0] == 0x77);
            for (uint32_t n = 0; n < 12; ++n)
            {
                char want[64];
                std::memset(want, 0x77, sizeof(want));
                std::strncpy(want, a, n);
                std::memset(mem(kC + 0x80), 0x77, 64);
                Libc_strncpy(gptr<char>(kC + 0x80), gptr<const char>(kA + 0x40), n);
                GA2T_CHECK(std::memcmp(mem(kC + 0x80), want, 64) == 0);
            }
            for (int c : {0, static_cast<int>('a'), static_cast<int>('l'), static_cast<int>('z'), static_cast<int>('x')})
            {
                const char *f = std::strrchr(a, c);
                const gptr<char> g = Libc_strrchr(gptr<const char>(kA + 0x40), c);
                GA2T_CHECK(f ? g.addr == kA + 0x40 + static_cast<uint32_t>(f - a) : g.addr == 0u);
            }
        }
        // long, aligned and unaligned strings through the word paths
        for (int iter = 0; iter < 500; ++iter)
        {
            const uint32_t len = rng.below(100);
            std::string s;
            for (uint32_t i = 0; i < len; ++i)
                s.push_back(static_cast<char>(1 + rng.below(250)));
            const uint32_t so = rng.below(32), dofs = rng.below(32);
            put(kA + 0x100 + so, s);
            std::memset(mem(kB + 0x100), 0, 160);
            Libc_strcpy(gptr<char>(kB + 0x100 + dofs), gptr<const char>(kA + 0x100 + so));
            GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(kB + 0x100 + dofs)), s.c_str()) == 0);
            GA2T_CHECK(Libc_strlen(gptr<const char>(kB + 0x100 + dofs)) == len);
            GA2T_CHECK(Libc_strcmp(gptr<const char>(kA + 0x100 + so), gptr<const char>(kB + 0x100 + dofs)) == 0);
        }
    }

    void testMath()
    {
        Rng rng(5);
        for (int i = 0; i < 4000; ++i)
        {
            const uint32_t b = rng.next() * 2654435761u;
            float x = ::ga2::floatFromBits(b);
            if (std::isnan(x) || std::isinf(x))
                continue;
            GA2T_CHECK(::ga2::bitsOfFloat(Libc_fabsf(x)) == (b & 0x7fffffffu));
            float ip = 0;
            const float frac = Libc_modff(x, gptr<float>(kA + 0x20));
            const float gotIp = ::ga2::load<float>(kA + 0x20);
            float wantIp;
            const float wantFrac = std::modf(x, &wantIp);
            if (std::fabs(x) >= 1e-30f || x == 0.0f)
            {
                GA2T_CHECK(gotIp == wantIp && frac == wantFrac);
                GA2T_CHECK(std::signbit(gotIp) == std::signbit(wantIp));
            }
            (void)ip;
        }
        for (int i = 0; i < 2000; ++i)
        {
            const uint64_t a = (static_cast<uint64_t>(rng.next()) << 32) ^ rng.next(), b = (static_cast<uint64_t>(rng.next()) << 20) ^ rng.next();
            GA2T_CHECK(Libc_muldi3(a, b) == a * b);
        }
    }

    // ------------------------------------------------------------------------------------------------ Axl

    void testAxlState()
    {
        wr32(bss(0x1d90), 0u);
        for (int n = -2; n <= 11; ++n)
        {
            wr32(bss(0x1d90), 0xa5a5a5a5u);
            Axl_SetFlag(n);
            const uint32_t want = (n >= 1 && n <= 8) ? (0xa5a5a5a5u | (8u << (n - 1))) : 0xa5a5a5a5u;
            GA2T_CHECK(Axl_GetFlags() == want);
            wr32(bss(0x1d90), 0xffffffffu);
            Axl_ClearFlag(n);
            GA2T_CHECK(Axl_GetFlags() == ((n >= 1 && n <= 8) ? ~(8u << (n - 1)) : 0xffffffffu));
        }
        wr32(bss(0x1d90), 0u);
        Axl_SetFlag2();
        GA2T_CHECK(Axl_GetFlags() == 0x10u);
        Axl_SetVec4(1.0f, 2.0f, 3.0f, 4.0f);
        GA2T_CHECK(::ga2::load<float>(bss(0x1d30)) == 1.0f && ::ga2::load<float>(bss(0x1d34)) == 2.0f &&
                   ::ga2::load<float>(bss(0x1d38)) == 3.0f && ::ga2::load<float>(bss(0x1d3c)) == 4.0f);
        std::memset(mem(bss(0x1d50)), 0, 64);
        Axl_SetVec2Slot(5.0f, 6.0f, 1);
        Axl_SetVec2Slot(7.0f, 8.0f, 2);
        GA2T_CHECK(::ga2::load<float>(bss(0x1d60)) == 5.0f && ::ga2::load<float>(bss(0x1d64)) == 6.0f);
        GA2T_CHECK(::ga2::load<float>(bss(0x1d70)) == 0.0f && ::ga2::load<float>(bss(0x1d50)) == 0.0f);
        Axl_SetSlotHeader(0x11223344u, 0x55667788u);
        GA2T_CHECK(rd32(bss(-0x2410)) == 0x11223344u && rd32(bss(-0x240c)) == 0x55667788u);
        wr32(bss(-0x2dd0), 0x10u);
        GA2T_CHECK(Axl_TestStateBit0() == 0u);
        wr32(bss(-0x2dd0), 0x11u);
        GA2T_CHECK(Axl_TestStateBit0() == 1u);
        wr32(bss(-0x370), kA + 0x400);
        GA2T_CHECK(Axl_GetObjectPtr().addr == kA + 0x400);
        GA2T_CHECK(Axl_SetObjectWord10(0xabcdu) == 1u && rd32(kA + 0x410) == 0xabcdu);
        Axl_ResetPair();
        uint32_t a, b;
        Axl_GetPair(gptr<uint32_t>(kA + 0x500), gptr<uint32_t>(kA + 0x504));
        a = rd32(kA + 0x500);
        b = rd32(kA + 0x504);
        GA2T_CHECK(a == 0u && b == 0xffffffffu);
        ::ga2::store<uint64_t>(bss(0x25c8), 0x1122334455667788ull);
        GA2T_CHECK(Axl_GetState64() == 0x1122334455667788ull);
        // 12-byte entries and the scaled pair
        for (uint32_t i = 0; i < 6; ++i)
            wr32(bss(-0x2d00) + i * 4, 100 + i);
        GA2T_CHECK(Axl_GetEntry12(1, gptr<uint32_t>(kA + 0x600), gptr<uint32_t>(kA + 0x604), gptr<uint32_t>(kA + 0x608)) == 1u);
        GA2T_CHECK(rd32(kA + 0x600) == 104 && rd32(kA + 0x604) == 105 && rd32(kA + 0x608) == 103);
        wr32(kA + 0x600, 7);
        GA2T_CHECK(Axl_GetEntry12(2, gptr<uint32_t>(kA + 0x600), gptr<uint32_t>(kA + 0x604), gptr<uint32_t>(kA + 0x608)) == 0u && rd32(kA + 0x600) == 7);
        ::ga2::store<uint16_t>(bss(-0x2cc0) + 0x50, 0x1234);
        ::ga2::store<uint16_t>(bss(-0x2cc0) + 0x50 + 4, 0xffff);
        GA2T_CHECK(Axl_GetScaledPair(1, gptr<float>(kA + 0x610), gptr<float>(kA + 0x614)) == 1u);
        GA2T_CHECK(::ga2::load<float>(kA + 0x610) == 0x1234 / 16.0f && ::ga2::load<float>(kA + 0x614) == 65535 / 16.0f);
        GA2T_CHECK(Axl_GetScaledPair(2, gptr<float>(kA + 0x610), gptr<float>(kA + 0x614)) == 0u);
        // initialiser
        Axl_InitState();
        GA2T_CHECK(rd32(bss(0x1d90)) == 0x48u && rd32(bss(0x1d00)) == kData_AxlBss && rd32(bss(0x1d04)) == kData_AxlBss + 0x1ce0 &&
                   rd32(bss(0x1d08)) == 0x42u && rd32(bss(0x1d0c)) == 1u && rd32(bss(0x1d18)) == 0x42u);
        GA2T_CHECK(rd32(bss(0x1d58)) == 0x3f800000u && rd32(bss(0x1d68)) == 0x3f800000u && rd32(bss(0x1d50)) == 0u);
        // static tables
        for (uint32_t i = 0; i < 0x100; ++i)
            mem(kA + 0x800)[i] = static_cast<uint8_t>(i * 3);
        Axl_SetTableBlock(gptr<const void>(kA + 0x800));
        GA2T_CHECK(std::memcmp(mem(tab(0x90)), mem(kA + 0x800), 0xc0) == 0 && std::memcmp(mem(tab(0x220)), mem(kA + 0x8c0), 16) == 0);
        Axl_SetTablePair(1.5f, -2.5f);
        GA2T_CHECK(::ga2::load<float>(tab(0x210)) == 1.5f && ::ga2::load<float>(tab(0x214)) == -2.5f);
        wr32(tab(0), 0xffffffffu);
        Axl_SetTableMatrix(gptr<const void>(kA + 0x800), 0);
        GA2T_CHECK(std::memcmp(mem(tab(0x2a0)), mem(kA + 0x800), 64) == 0 && rd32(tab(0)) == 0xfffffffbu);
        Axl_SetTableMatrix(gptr<const void>(kA + 0x840), 1);
        GA2T_CHECK(std::memcmp(mem(tab(0x2e0)), mem(kA + 0x840), 64) == 0 && rd32(tab(0)) == 0xfffffff3u);
        wr32(tab(0), 0xffffffffu);
        Axl_SetTableMatrix(gptr<const void>(kA + 0x800), 2);
        GA2T_CHECK(rd32(tab(0)) == 0xffffffffu);
        Axl_SetRect(10, 20, 30, 40);
        GA2T_CHECK(::ga2::load<uint16_t>(tab(0x530)) == 168 && ::ga2::load<uint16_t>(tab(0x532)) == 328 &&
                   ::ga2::load<uint16_t>(tab(0x540)) == 648 && ::ga2::load<uint16_t>(tab(0x542)) == 968);
        Axl_SetRectF(10.0f, 20.5f, 30.0f, 40.25f);
        GA2T_CHECK(::ga2::load<uint16_t>(tab(0x530)) == 160 && ::ga2::load<uint16_t>(tab(0x532)) == 328 &&
                   ::ga2::load<uint16_t>(tab(0x540)) == 640 && ::ga2::load<uint16_t>(tab(0x542)) == 972);
        Axl_SetRectF(1e30f, -1e30f, 0.0f, 0.0f); // saturates like cvt.w.s: the low half of INT_MAX / INT_MIN
        GA2T_CHECK(::ga2::load<uint16_t>(tab(0x530)) == 0xffff && ::ga2::load<uint16_t>(tab(0x532)) == 0);
    }

    void testAxlMisc()
    {
        ::ga2::store<uint16_t>(kA + 0x54, 0xfedc);
        ::ga2::store<uint16_t>(kA + 0x56, 0x8001);
        GA2T_CHECK(Axl_GetU16_54(gptr<void>(kA)) == 0xfedcu && Axl_GetU16_56(gptr<void>(kA)) == 0x8001u);
        wr32(kA + 0x58, 0xf1f2f3f4u);
        GA2T_CHECK(Axl_GetWord_58(gptr<void>(kA)) == 0xf1f2f3f4u && Axl_GetByte_58(gptr<void>(kA)) == 0xf4u);
        GA2T_CHECK(Axl_AddrOf_34(gptr<void>(kA)).addr == kA + 0x34);
        Axl_SetWord_0(gptr<void>(kA + 0x100), 0x99u);
        Axl_SetFloat_4(gptr<void>(kA + 0x100), 2.5f);
        GA2T_CHECK(rd32(kA + 0x100) == 0x99u && ::ga2::load<float>(kA + 0x104) == 2.5f);
        wr32(kA + 0x118, 41);
        Axl_AddRef(gptr<void>(kA + 0x100));
        GA2T_CHECK(rd32(kA + 0x118) == 42u);
        GA2T_CHECK(Axl_GetStateMember().addr == kData_AxlBss - 0x2460u);
        ::ga2::store<uint64_t>(kA + 0x200, (5ull << 26) | (3ull << 30));
        Axl_GetSizesFromWord(gptr<uint64_t>(kA + 0x200), gptr<int32_t>(kA + 0x210), gptr<int32_t>(kA + 0x214));
        GA2T_CHECK(rd32(kA + 0x210) == 32u && rd32(kA + 0x214) == 8u);
        Axl_SetU64_10(gptr<void>(kA + 0x300), 0x0123456789abcdefull);
        GA2T_CHECK(::ga2::load<uint64_t>(kA + 0x310) == 0x0123456789abcdefull && Axl_GetLow14(gptr<uint64_t>(kA + 0x310)) == 0x0def);
        GA2T_CHECK(Axl_ImageBytes(0, 7, 5) == 140 && Axl_ImageBytes(1, 7, 5) == 105 && Axl_ImageBytes(2, 7, 5) == 70 &&
                   Axl_ImageBytes(3, 7, 5) == 35 && Axl_ImageBytes(4, 7, 5) == 20 && Axl_ImageBytes(5, 7, 5) == 0 &&
                   Axl_ImageBytes(8, 7, 5) == 140);
        // list append: the list head's links are at +0x50 (self), +0x54 last, +0x58 count
        const uint32_t list = kA + 0x400;
        wr32(list + 0x50, list + 0x50);
        wr32(list + 0x54, list + 0x50);
        wr32(list + 0x58, 0);
        Axl_ListAppend(gptr<void>(list), gptr<void>(kA + 0x500));
        Axl_ListAppend(gptr<void>(list), gptr<void>(kA + 0x600));
        GA2T_CHECK(rd32(list + 0x50) == kA + 0x510 && rd32(kA + 0x510) == kA + 0x610 && rd32(list + 0x54) == kA + 0x610 && rd32(list + 0x58) == 2u);
        GA2T_CHECK(rd32(kA + 0x610 + 4) == kA + 0x510 && rd32(kA + 0x514) == list + 0x50);
        // chunk chain
        const uint32_t c0 = kA + 0x700;
        wr32(c0, 0x11111111u);
        wr32(c0 + 4, 0x20);
        wr32(c0 + 0x30, 0x22222222u);
        wr32(c0 + 0x34, 0x10);
        wr32(c0 + 0x50, 0x20444e45u);
        GA2T_CHECK(Axl_FindChunk(gptr<void>(c0), 0x22222222u).addr == c0 + 0x30);
        GA2T_CHECK(Axl_FindChunk(gptr<void>(c0), 0x11111111u).addr == c0);
        GA2T_CHECK(Axl_FindChunk(gptr<void>(c0), 0x33333333u).addr == 0u);
        // pool
        const uint32_t pool = kA + 0x800, b0 = kA + 0x900, b1 = kA + 0x940;
        wr32(pool + 0xc, 2);
        wr32(pool + 0x10, b0);
        wr32(b0, b1);
        wr32(b1, 0);
        GA2T_CHECK(AxlFixedMemPool_Alloc(gptr<void>(pool)).addr == b0 && rd32(pool + 0xc) == 1u && rd32(pool + 0x10) == b1);
        GA2T_CHECK(AxlFixedMemPool_Alloc(gptr<void>(pool)).addr == b1 && rd32(pool + 0xc) == 0u);
        GA2T_CHECK(AxlFixedMemPool_Alloc(gptr<void>(pool)).addr == 0u && rd32(pool + 0xc) == 0u);
    }

    // The generator, written again with explicit indexing (the native version walks pointers like the original).
    struct RefRng
    {
        uint32_t w[0x210] = {};
        void init(uint32_t seed)
        {
            uint32_t acc = 0;
            for (int i = 1; i <= 17; ++i)
            {
                for (int b = 0; b < 32; ++b)
                {
                    seed = seed * 0x5d588b65u + 1u;
                    acc = (acc >> 1) | (seed & 0x80000000u);
                }
                w[i] = acc;
            }
            w[17] = (w[17] << 23) ^ (w[1] >> 9) ^ w[16];
            for (int i = 18; i < 18 + 504; ++i)
                w[i] = (w[i - 17] << 23) ^ (w[i - 16] >> 9) ^ w[i - 1];
            for (int round = 0; round < 3; ++round)
                mix();
            w[0] = 0x208;
        }
        void mix()
        {
            for (int i = 1; i <= 32; ++i)
                w[i] ^= w[i + 0x1e9];
            for (int i = 33; i < 33 + 489; ++i)
                w[i] ^= w[i - 32];
        }
        uint32_t next()
        {
            ++w[0];
            if (static_cast<int32_t>(w[0]) > 0x208)
            {
                mix();
                w[0] = 0;
            }
            return w[w[0] + 1] >> 1;
        }
    };

    void testRandom()
    {
        for (uint32_t seed : {0u, 1u, 12345u, 0xdeadbeefu, 0xffffffffu})
        {
            RefRng ref;
            Rng_Init(gptr<uint32_t>(kA + 0x2000), seed);
            ref.init(seed);
            bool same = std::memcmp(mem(kA + 0x2000), ref.w, 0x20a * 4) == 0;
            GA2T_CHECK(same);
            for (int i = 0; i < 1500; ++i)
                same = same && Rng_Next(gptr<uint32_t>(kA + 0x2000)) == ref.next();
            GA2T_CHECK(same);
            // the global generator is the same recurrence, returning the whole word
            Rng_Init(gptr<uint32_t>(bss(0x1da0)), seed);
            RefRng g;
            g.init(seed);
            bool gs = true;
            for (int i = 0; i < 1500; ++i)
            {
                ++g.w[0];
                if (static_cast<int32_t>(g.w[0]) > 0x208)
                {
                    g.mix();
                    g.w[0] = 0;
                }
                gs = gs && Rng_NextGlobal() == g.w[g.w[0] + 1];
            }
            GA2T_CHECK(gs);
        }
    }

    void testMatrix()
    {
        auto setq = [](uint32_t at, float x, float y, float z, float w) {
            ::ga2::store<float>(at, x);
            ::ga2::store<float>(at + 4, y);
            ::ga2::store<float>(at + 8, z);
            ::ga2::store<float>(at + 12, w);
        };
        setq(kB, 0, 0, 0, 1);
        std::memset(mem(kC), 0xCC, 64);
        Axl_QuatToMatrix(gptr<float>(kC), gptr<float>(kB));
        bool ok = true;
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                ok = ok && ::ga2::load<float>(kC + (r * 4 + c) * 4) == (r == c ? 1.0f : 0.0f);
        for (int r = 0; r < 3; ++r)
            ok = ok && rd32(kC + (r * 4 + 3) * 4) == 0xCCCCCCCCu; // the fourth column is not written
        GA2T_CHECK(ok);
        // 90 degrees about z: (0, 0, sin 45, cos 45)
        const float h = std::sqrt(0.5f);
        setq(kB, 0, 0, h, h);
        Axl_QuatToMatrix(gptr<float>(kC), gptr<float>(kB));
        auto m = [&](int r, int c) { return ::ga2::load<float>(kC + (r * 4 + c) * 4); };
        GA2T_CHECK(std::fabs(m(0, 0)) < 1e-6f && std::fabs(m(1, 1)) < 1e-6f && std::fabs(m(2, 2) - 1.0f) < 1e-6f);
        GA2T_CHECK(std::fabs(m(0, 1) - 1.0f) < 1e-6f && std::fabs(m(1, 0) + 1.0f) < 1e-6f);
        // identity quaternion
        std::memset(mem(kC), 0xCC, 32);
        Axl_QuatIdentity(gptr<float>(kC));
        GA2T_CHECK(::ga2::load<float>(kC) == 0 && ::ga2::load<float>(kC + 4) == 0 && ::ga2::load<float>(kC + 8) == 0 &&
                   ::ga2::load<float>(kC + 12) == 1.0f && rd32(kC + 16) == 0xCCCCCCCCu);
        // wrap angle: in range unchanged, out of range brought back (one or two reductions)
        const float pi = 3.14159274f;
        GA2T_CHECK(Axl_WrapAngle(0.5f) == 0.5f && Axl_WrapAngle(-3.0f) == -3.0f && Axl_WrapAngle(3.14f) == 3.14f);
        for (float a : {4.0f, 7.0f, -4.0f, -7.0f, 12.0f, 20.0f, -20.0f, 100.0f})
        {
            const float w = Axl_WrapAngle(a);
            const float ref = std::remainder(a, 2.0f * pi);
            if (std::fabs(a) < 40.0f)
                GA2T_CHECK(std::fabs(w - ref) < 1e-4f && w >= -3.1416f && w <= 3.1416f);
        }
    }

    // ------------------------------------------------------------------------------------------------ common, game

    void testCommon()
    {
        wr32(kA + 0x24, kB);
        GA2T_CHECK(Common_ElementAddr50(gptr<void>(kA), 3).addr == kB + 0xf0 && Common_ElementAddr50(gptr<void>(kA), -1).addr == kB - 0x50);
        wr32(kA + 0x1c, 5);
        GA2T_CHECK(Common_ExchangeWord1C(gptr<void>(kA), 9) == 5u && rd32(kA + 0x1c) == 9u);
        std::memset(mem(kA + 0x100), 0xEE, 32);
        CIdxRead_CIdxRead(gptr<void>(kA + 0x100));
        GA2T_CHECK(rd32(kA + 0x100) == 0 && rd32(kA + 0x104) == 0 && rd32(kA + 0x108) == 0 && rd32(kA + 0x10c) == 0 &&
                   rd32(kA + 0x110) == kVtbl_CIdxRead && rd32(kA + 0x114) == 0xEEEEEEEEu);
        // table word lookups
        wr32(kA + 0x200, kA + 0x240);
        wr32(kA + 0x248, kA + 0x280);
        wr32(kA + 0x284, 77);
        wr32(kA + 0x288, 78);
        GA2T_CHECK(Common_GetTableWord(gptr<uint32_t>(kA + 0x200), 0) == 77u && Common_GetTableFloat(gptr<uint32_t>(kA + 0x200), 1) == ::ga2::floatFromBits(78u));
        wr32(kA + 0x240 + 4, 0x1000);
        Common_SeekStream(gptr<uint32_t>(kA + 0x200), 0x30);
        GA2T_CHECK(rd32(kA + 0x240 + 8) == 0x1030u && rd32(kA + 0x240 + 0x10) == 0u);
        Common_SetStreamWord10(gptr<uint32_t>(kA + 0x200), 0x77);
        GA2T_CHECK(rd32(kA + 0x240 + 0x10) == 0x77u);
        Common_ListInit(gptr<void>(kA + 0x300));
        GA2T_CHECK(rd32(kA + 0x300) == kA + 0x300 && rd32(kA + 0x304) == kA + 0x300);
        Common_InitFade(gptr<void>(kA + 0x340));
        GA2T_CHECK(rd32(kA + 0x340 + 8) == 0x80000000u && rd32(kA + 0x340 + 0xc) == 0x3f000000u && rd32(kA + 0x340 + 0x10) == 0u);
        wr32(kA + 0x384, 0);
        GA2T_CHECK(Common_HasWord4(gptr<void>(kA + 0x380)) == 0u);
        wr32(kA + 0x384, 2);
        GA2T_CHECK(Common_HasWord4(gptr<void>(kA + 0x380)) == 1u);
        for (uint32_t c = 0; c < 256; ++c)
            GA2T_CHECK(Sjis_IsLeadByte(c | 0x100u) == (((c >= 0x81 && c <= 0x9f) || (c >= 0xe0 && c <= 0xfc)) ? 1u : 0u));
        wr32(kA + 0x400 + 0x30 + 12, kA + 0x500);
        GA2T_CHECK(Common_ObjectOfLink(gptr<void>(kA + 0x400), 1).addr == kA + 0x500 - 0x1c);
        GA2T_CHECK(Common_ObjectOfLink(gptr<void>(kA + 0x400), 2).addr == 0u);
        // current record
        wr32(kA + 0x600 + 0x44, kA + 0x700);
        wr32(kA + 0x600 + 0x50, 1);
        wr32(kA + 0x600 + 0x24, kA + 0x740);
        wr32(kA + 0x704, kA + 0x780); // entry 1 -> a struct whose first word is 2
        wr32(kA + 0x780, 2);
        wr32(kA + 0x740 + 8, kA + 0x7c0);
        wr32(kA + 0x7c4, 0xfeed);
        GA2T_CHECK(Common_CurrentRecordWord4(gptr<void>(kA + 0x600)) == 0xfeedu);
        wr32(kA + 0x740 + 8, 0);
        GA2T_CHECK(Common_CurrentRecordWord4(gptr<void>(kA + 0x600)) == 0u);
        // readiness
        wr32(kA + 0x800, 0);
        GA2T_CHECK(Common_IsReady(gptr<uint32_t>(kA + 0x800)) == 0u);
        wr32(kA + 0x800, kA + 0x840);
        wr32(kA + 0x848, 0);
        GA2T_CHECK(Common_IsReady(gptr<uint32_t>(kA + 0x800)) == 0u);
        wr32(kA + 0x848, 3);
        GA2T_CHECK(Common_IsReady(gptr<uint32_t>(kA + 0x800)) == 1u);
        wr32(kA + 0x848, 5);
        wr32(kA + 0x840, 0x100);
        GA2T_CHECK(Common_IsReady(gptr<uint32_t>(kA + 0x800)) == 1u);
        wr32(kA + 0x840, 0xff);
        GA2T_CHECK(Common_IsReady(gptr<uint32_t>(kA + 0x800)) == 0u);
        CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(gptr<void>(kA + 0x900), 0x2222, 7, 1.25f);
        GA2T_CHECK(rd32(kA + 0x900) == kVtbl_CSpaceSoundSourceControlImp && rd32(kA + 0x910) == 0x2222u && rd32(kA + 0x914) == 1u &&
                   ::ga2::load<float>(kA + 0x918) == 1.25f && rd32(kA + 0x91c) == 0x3f800000u && rd32(kA + 0x920) == 0u);
        CSpaceSoundSourceControlImp_CSpaceSoundSourceControlImp(gptr<void>(kA + 0x900), 0x2222, 0, 1.25f);
        GA2T_CHECK(rd32(kA + 0x914) == 0u);
    }

    // The image-manager objects (kind at +8, flags at +0x10).
    void testCg()
    {
        const uint32_t mgr = kA;
        const uint32_t o = kB;
        auto reset = [&](int32_t kind) {
            std::memset(mem(o), 0, 0x100);
            wr32(o + 8, static_cast<uint32_t>(kind));
        };
        reset(1);
        GA2T_CHECK(Cg_TestVisible(gptr<void>(mgr), gptr<void>(0)) == 0u && Cg_SetBit30(gptr<void>(mgr), gptr<void>(0), 1) == 0u);
        GA2T_CHECK(Cg_SetBit30(gptr<void>(mgr), gptr<void>(o), 1) == 1u && rd32(o + 0x10) == 0x40000000u);
        GA2T_CHECK(Cg_SetBit30(gptr<void>(mgr), gptr<void>(o), 0) == 1u && rd32(o + 0x10) == 0u);
        GA2T_CHECK(Cg_SetVisible(gptr<void>(mgr), gptr<void>(o), 1) == 1u && rd32(o + 0x10) == 0x20000000u && Cg_TestVisible(gptr<void>(mgr), gptr<void>(o)) == 1u);
        GA2T_CHECK(Cg_SetVisible(gptr<void>(mgr), gptr<void>(o), 0) == 1u && rd32(o + 0x10) == 0u);
        GA2T_CHECK(Cg_GetWord0C(gptr<void>(mgr), gptr<void>(0)) == 0u);
        wr32(o + 0xc, 0x1234);
        GA2T_CHECK(Cg_GetWord0C(gptr<void>(mgr), gptr<void>(o)) == 0x1234u);
        wr32(o + 0x10, 1);
        GA2T_CHECK(Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(o), 1) == 1u && Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(o), 2) == 0u &&
                   Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(o), 3) == 0u);
        wr32(o + 0x10, 2);
        GA2T_CHECK(Cg_TestFlagBySelector(gptr<void>(mgr), gptr<void>(o), 2) == 1u);
        // kind 4 object with two parts
        const uint32_t desc = kC, parts = kC + 0x400, p0 = kC + 0x500, p1 = kC + 0x600;
        std::memset(mem(kC), 0, 0x800);
        reset(4);
        wr32(o + 0x28, desc);
        wr32(o + 0x2c, parts);
        wr32(desc + 0x14, 2);
        ::ga2::store<uint16_t>(desc + 0xc, 120);
        ::ga2::store<uint16_t>(desc + 0xe, 60);
        wr32(parts, p0);
        wr32(parts + 4, p1);
        wr32(p0 + 8, 1);
        wr32(p1 + 8, 1);
        wr32(desc + 0x44, 11);
        wr32(desc + 0x40 + 0x44, 22);
        GA2T_CHECK(Cg_SetVisible(gptr<void>(mgr), gptr<void>(o), 1) == 1u);
        GA2T_CHECK(rd32(o + 0x10) == (0x20000000u | 0x800u) && rd32(p0 + 0x10) == 0x20000000u && rd32(p1 + 0x10) == 0x20000000u);
        GA2T_CHECK(Cg_SetVisible(gptr<void>(mgr), gptr<void>(o), 0) == 1u && rd32(o + 0x10) == 0x800u && rd32(p0 + 0x10) == 0u);
        GA2T_CHECK(Cg_FindPart(gptr<void>(mgr), gptr<void>(o), 22).addr == p1 && Cg_FindPart(gptr<void>(mgr), gptr<void>(o), 11).addr == p0 &&
                   Cg_FindPart(gptr<void>(mgr), gptr<void>(o), 33).addr == 0u);
        wr32(o + 0x10, 0);
        GA2T_CHECK(Cg_TestFlag4(gptr<void>(mgr), gptr<void>(o)) == 0u);
        wr32(o + 0x10, 4);
        GA2T_CHECK(Cg_TestFlag4(gptr<void>(mgr), gptr<void>(o)) == 1u);
        GA2T_CHECK(Cg_SetFloatPair(1.5f, 2.5f, gptr<void>(mgr), gptr<void>(o)) == 1u && ::ga2::load<float>(o + 0x38) == 1.5f &&
                   ::ga2::load<float>(o + 0x3c) == 2.5f && rd32(o + 0x10) == 0x804u);
        wr32(o + 0x10, 0);
        GA2T_CHECK(Cg_SetBits(gptr<void>(mgr), gptr<void>(o), 3) == 1u && rd32(o + 0x10) == 0x700u);
        GA2T_CHECK(Cg_SetBits(gptr<void>(mgr), gptr<void>(o), 0) == 1u && rd32(o + 0x10) == 0x100u);
        GA2T_CHECK(Cg_SetBits(gptr<void>(mgr), gptr<void>(o), 2) == 1u && rd32(o + 0x10) == 0x500u);
        // time: duration 120/60 = 2 s... (the halfword at +0xc is in 1/60 s)
        GA2T_CHECK(std::fabs(Cg_GetDuration(gptr<void>(mgr), gptr<void>(o)) - 2.0f) < 1e-5f);
        wr32(o + 0x10, 0);
        GA2T_CHECK(Cg_SetTime(0.5f, gptr<void>(mgr), gptr<void>(o)) == 1u && ::ga2::load<float>(o + 0x30) == 0.5f && rd32(o + 0x10) == 0x800u);
        GA2T_CHECK(Cg_SetTime(-1.0f, gptr<void>(mgr), gptr<void>(o)) == 1u && rd32(o + 0x30) == 0u);
        GA2T_CHECK(Cg_SetTime(50.0f, gptr<void>(mgr), gptr<void>(o)) == 1u && std::fabs(::ga2::load<float>(o + 0x30) - 1.0f) < 1e-5f);
        GA2T_CHECK(Cg_GetTime(gptr<void>(mgr), gptr<void>(o)) == ::ga2::load<float>(o + 0x30));
        reset(1);
        GA2T_CHECK(Cg_SetTime(0.5f, gptr<void>(mgr), gptr<void>(o)) == 0u && Cg_GetTime(gptr<void>(mgr), gptr<void>(o)) == 0.0f &&
                   Cg_GetDuration(gptr<void>(mgr), gptr<void>(o)) == 0.0f && Cg_TestFlag4(gptr<void>(mgr), gptr<void>(o)) == 0u);
        // colour and rectangle
        GA2T_CHECK(Cg_SetColor(gptr<void>(mgr), gptr<void>(o), 0x11, 0x22, 0x33, 0x44) == 1u && rd32(o + 0x38) == 0x44112233u);
        reset(3);
        wr32(o + 0x38, 0xdead);
        GA2T_CHECK(Cg_SetColor(gptr<void>(mgr), gptr<void>(o), 1, 2, 3, 4) == 0u && rd32(o + 0x38) == 0xdeadu);
        reset(0);
        ::ga2::store<float>(o + 0x3c, 10.0f);
        ::ga2::store<float>(o + 0x40, 20.0f);
        ::ga2::store<float>(o + 0x4c, 5.0f);
        ::ga2::store<float>(o + 0x50, 7.0f);
        GA2T_CHECK(Cg_GetRect(gptr<void>(mgr), gptr<void>(o), gptr<float>(kA + 0x100)) == 1u && ::ga2::load<float>(kA + 0x100) == 10.0f &&
                   ::ga2::load<float>(kA + 0x104) == 20.0f && ::ga2::load<float>(kA + 0x108) == 15.0f && ::ga2::load<float>(kA + 0x10c) == 27.0f);
        // pair and data
        GA2T_CHECK((Cg_SetPair(gptr<void>(mgr), gptr<void>(o), 5, 6), rd32(o + 0x78) == 5u && rd32(o + 0x7c) == 6u));
        reset(1);
        Cg_SetPair(gptr<void>(mgr), gptr<void>(o), 5, 6);
        GA2T_CHECK(rd32(o + 0x78) == 0u);
        reset(2);
        wr32(o + 0x28, desc);
        wr32(desc + 0xc, 0xcafe);
        wr32(kA + 0x180, 0);
        GA2T_CHECK(Cg_GetData(gptr<void>(mgr), gptr<void>(o), gptr<uint32_t>(kA + 0x180)).addr == desc + 0x1c && rd32(kA + 0x180) == 0xcafeu &&
                   rd32(o + 0x10) == 0x10000u);
        GA2T_CHECK(Cg_GetData(gptr<void>(mgr), gptr<void>(o), gptr<uint32_t>(0)).addr == desc + 0x1c);
        // Cg_Start
        reset(0);
        wr32(o + 0x38, 0x12345678);
        GA2T_CHECK(Cg_Start(1.0f, gptr<void>(mgr), gptr<void>(o), 1) == 0 && rd32(o + 0x10) == 0x20000001u && ::ga2::load<float>(o + 0x74) == 1.0f &&
                   rd32(o + 0x38) == 0x345678u);
        GA2T_CHECK(Cg_Start(-1.0f, gptr<void>(mgr), gptr<void>(o), 1) == -1 && Cg_Start(1.0f, gptr<void>(mgr), gptr<void>(0), 1) == -1);
        GA2T_CHECK(Cg_Start(2.0f, gptr<void>(mgr), gptr<void>(o), 2) == 0 && rd32(o + 0x10) == 0x20000002u && rd32(o + 0x38) == 0xff345678u &&
                   ::ga2::load<float>(o + 0x74) == 2.0f);
        GA2T_CHECK(Cg_Start(3.0f, gptr<void>(mgr), gptr<void>(o), 2) == 0 && ::ga2::load<float>(o + 0x74) == 2.0f); // bit 1 set: refused
        GA2T_CHECK(Cg_Start(3.0f, gptr<void>(mgr), gptr<void>(o), 7) == 0);
        // Cg_SampleCurve: curve 1 is a ramp of 100 samples
        for (uint32_t i = 0; i < 100; ++i)
            ::ga2::store<int16_t>(kData_CurveTable + (100 + i) * 2, static_cast<int16_t>(i * 40));
        GA2T_CHECK(std::fabs(Cg_SampleCurve(0.0f, 1)) < 1e-6f);
        GA2T_CHECK(std::fabs(Cg_SampleCurve(0.105f, 1) - (10.5f * 40) / 4096.0f) < 1e-4f);
        GA2T_CHECK(Cg_SampleCurve(5.0f, 1) == 99 * 40 / 4096.0f);
    }

    void testGame()
    {
        wr32(kData_EventModeDefault, 0x5151);
        std::memset(mem(kA + 0x100), 0xEE, 0x60);
        AdvMode_CEventMode_CEventMode(gptr<void>(kA + 0x100));
        GA2T_CHECK(rd32(kA + 0x100) == kVtbl_CEventMode && rd32(kA + 0x104) == 0 && rd32(kA + 0x108) == 0 && rd32(kA + 0x10c) == 0 &&
                   rd32(kA + 0x110) == 0xEEEEEEEEu && rd32(kA + 0x114) == 0 && rd32(kA + 0x12c) == 0 && rd32(kA + 0x130) == 0xEEEEEEEEu);
        wr32(kA + 0x114 + 12, 99);
        GA2T_CHECK(Game_GetTableWord14(gptr<void>(kA + 0x100), 3) == 99u && Game_GetTableWord14(gptr<void>(kA + 0x100), 7) == 0x5151u &&
                   Game_GetTableWord14(gptr<void>(kA + 0x100), 0xffffffffu) == 0x5151u);
        wr32(kA + 0x250, 0x777);
        GA2T_CHECK(Game_GetWord150(gptr<void>(kA + 0x100)) == 0x777u);
        ::ga2::store<uint16_t>(kA + 0x306, 0xffff);
        GA2T_CHECK(Game_GetBit0Of16_6(gptr<void>(kA + 0x300)) == 1u);
        ::ga2::store<uint16_t>(kA + 0x306, 0xfffe);
        GA2T_CHECK(Game_GetBit0Of16_6(gptr<void>(kA + 0x300)) == 0u);
        Game_SetWordAt(gptr<void>(kA + 0x400), 5, 0x66);
        Game_SetWordAt(gptr<void>(kA + 0x400), -1, 0x67);
        GA2T_CHECK(rd32(kA + 0x414) == 0x66u && rd32(kA + 0x3fc) == 0x67u);
        // elements of 0x28 bytes: 3 of them between the two pointers
        wr32(kA + 0x500 + 0x2c, kB);
        wr32(kA + 0x500 + 0x30, kB + 3 * 0x28);
        GA2T_CHECK(Game_ElementAddr28(gptr<void>(kA + 0x500), 0).addr == kB && Game_ElementAddr28(gptr<void>(kA + 0x500), 2).addr == kB + 0x50 &&
                   Game_ElementAddr28(gptr<void>(kA + 0x500), 3).addr == 0u && Game_ElementAddr28(gptr<void>(kA + 0x500), -1).addr == 0u);
    }

    int runN1()
    {
        installArena();
        const int before = counters().failures;
        testMemory();
        testStrings();
        testMath();
        testAxlState();
        testAxlMisc();
        testRandom();
        testMatrix();
        testCommon();
        testCg();
        testGame();
        return counters().failures - before;
    }
}
GA2_END_DISC_NS
