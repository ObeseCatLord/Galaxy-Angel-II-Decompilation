// Art-free tests of the wave t6 natives (compiled once per disc): the small accessors and owner words, the packet record
// setters, the record initialiser and the texture size function. Per-disc data addresses come from data_addr_wave_t6.h
// (checked against every disc's listing when the header was made); the two cluster 4639 / 4730 addresses are also written
// out below from the listings. Expected values are computed here with 64 bit / double arithmetic and tables read from the
// listings and the decompiler's assignments, not by calling a function twice.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t6.h"
#include "test_support.h"

#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kObj = 0x00800000u;

        uint8_t R8(uint32_t a) { return *mem(a); }
        uint16_t R16(uint32_t a) { uint16_t v; std::memcpy(&v, mem(a), 2); return v; }
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        uint64_t R64(uint32_t a) { uint64_t v; std::memcpy(&v, mem(a), 8); return v; }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WF(uint32_t a, float f) { std::memcpy(mem(a), &f, 4); }
        float RF(uint32_t a) { float f; std::memcpy(&f, mem(a), 4); return f; }

        // the address cluster 4639 returns and cluster 4730 clears, from the instruction listings (lui / addiu or sw)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kListed4639 = 0x7f8e10u, kListed4730 = 0x7fb7c8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kListed4639 = 0x516950u, kListed4730 = 0x519308u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kListed4639 = 0x7faa90u, kListed4730 = 0x7fd448u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kListed4639 = 0x5251d0u, kListed4730 = 0x527b88u;
#else
        constexpr uint32_t kListed4639 = 0x517dd0u, kListed4730 = 0x51a788u;
#endif

        // the model of cvt.w.s: truncation toward zero, saturating
        int32_t modelCvt(float f)
        {
            const double d = static_cast<double>(f);
            if (d >= 2147483648.0)
                return INT32_MAX;
            if (d <= -2147483648.0)
                return INT32_MIN;
            return static_cast<int32_t>(std::trunc(d));
        }
        // halfword model: base halfword + cvt(v * 16), low 16 bits
        uint16_t modelCorner(uint16_t half, float v)
        {
            const int64_t sum = static_cast<int64_t>(half) + static_cast<int64_t>(modelCvt(v * 16.0f));
            return static_cast<uint16_t>(static_cast<uint64_t>(sum) & 0xffffu);
        }

        void fill(uint32_t a, uint32_t n, uint8_t v) { std::memset(mem(a), v, n); }
        bool allEqual(uint32_t a, uint32_t n, uint8_t v)
        {
            for (uint32_t i = 0; i < n; ++i)
                if (R8(a + i) != v)
                    return false;
            return true;
        }

        // ----------------------------------------------------------------------------------------------- small functions
        void testSmall()
        {
            installArena();
            // C04639: the address
            GA2T_CHECK(Axl_AddrOf_7f8e10().addr == kListed4639);
            GA2T_CHECK(kData_Obj_7f8e10 == kListed4639);
            // C04730: clears the word, nothing around it
            fill(kListed4730 - 8, 0x18, 0xEE);
            Axl_ClearWord_7fb7c8();
            GA2T_CHECK(R32(kListed4730) == 0);
            GA2T_CHECK(allEqual(kListed4730 - 8, 8, 0xEE));
            GA2T_CHECK(allEqual(kListed4730 + 4, 12, 0xEE));
            // C04827, C04828, C04895: words of an object
            W32(kObj + 0, 0xFFFFFFFEu);
            W32(kObj + 8, 0x80000001u);
            W32(kObj + 0xC, 0xCAFEF00Du);
            GA2T_CHECK(Axl_GetWord_0C(gptr<void>(kObj)) == 0xCAFEF00Du);
            GA2T_CHECK(Axl_GetWord_08(gptr<void>(kObj)) == 0x80000001u);
            GA2T_CHECK(Axl_GetBit0OfWord0(gptr<void>(kObj)) == 0u);
            W32(kObj + 0, 0x80000001u);
            GA2T_CHECK(Axl_GetBit0OfWord0(gptr<void>(kObj)) == 1u);
            W32(kObj + 0, 3u);
            GA2T_CHECK(Axl_GetBit0OfWord0(gptr<void>(kObj)) == 1u);
            W32(kObj + 0, 2u);
            GA2T_CHECK(Axl_GetBit0OfWord0(gptr<void>(kObj)) == 0u);
            // C04836: the float
            WF(kData_Float_2ceef0, 3.5f);
            GA2T_CHECK(Axl_GetFloat_2ceef0() == 3.5f);
            WF(kData_Float_2ceef0, -0.25f);
            GA2T_CHECK(Axl_GetFloat_2ceef0() == -0.25f);
            // C04851, C04852: words
            W32(kData_Word_2cf78c, 0x80000005u);
            W32(kData_Word_2cf7a4, 0x12345678u);
            GA2T_CHECK(Axl_GetWord_2cf78c() == 0x80000005u);
            GA2T_CHECK(Axl_GetWord_2cf7a4() == 0x12345678u);
            // C04843 / C04844: free (0) -> taken; same owner -> taken, unchanged; other owner -> refused, unchanged
            const uint32_t owners[] = {1u, 0x00123450u, 0x80000000u, 0xFFFFFFFFu};
            for (const uint32_t o : owners)
            {
                W32(kData_Word_2cf784, 0);
                W32(kData_Word_2cf788, 0);
                GA2T_CHECK(Axl_AcquireOwner_2cf784(o) == 1u);
                GA2T_CHECK(R32(kData_Word_2cf784) == o);
                GA2T_CHECK(R32(kData_Word_2cf788) == 0u);
                GA2T_CHECK(Axl_AcquireOwner_2cf784(o) == 1u);
                GA2T_CHECK(R32(kData_Word_2cf784) == o);
                GA2T_CHECK(Axl_AcquireOwner_2cf784(o ^ 0x10u) == 0u);
                GA2T_CHECK(R32(kData_Word_2cf784) == o);
                GA2T_CHECK(Axl_AcquireOwner_2cf784(0) == 0u); // owned by o != 0: the argument 0 is a different owner
                GA2T_CHECK(R32(kData_Word_2cf784) == o);
                GA2T_CHECK(Axl_AcquireOwner_2cf788(o) == 1u);
                GA2T_CHECK(R32(kData_Word_2cf788) == o);
                GA2T_CHECK(Axl_AcquireOwner_2cf788(o) == 1u);
                GA2T_CHECK(Axl_AcquireOwner_2cf788(o + 1u) == 0u);
                GA2T_CHECK(R32(kData_Word_2cf788) == o);
                GA2T_CHECK(R32(kData_Word_2cf784) == o);
            }
            // a free word taken with the argument 0 stays 0 and still answers 1
            W32(kData_Word_2cf784, 0);
            GA2T_CHECK(Axl_AcquireOwner_2cf784(0) == 1u);
            GA2T_CHECK(R32(kData_Word_2cf784) == 0u);
        }

        // ----------------------------------------------------------------------------------------------- record setters
        struct ByteCase { uint32_t base, off; void (*fn)(uint32_t, uint32_t, uint32_t, uint32_t); };

        void testBytes()
        {
            installArena();
            const ByteCase cases[] = {
                {kData_Pkt_2cf5f0, 0x18, &Axl_SetRecordBytes_2cf5f0},
                {kData_Pkt_2cf690, 0x20, &Axl_SetRecordBytes_2cf690},
                {kData_Pkt_2cf4a0, 0x18, &Axl_SetRecordBytes_2cf4a0},
                {kData_Pkt_2cf4e0, 0x18, &Axl_SetRecordBytes_2cf4e0},
            };
            for (const ByteCase &c : cases)
            {
                fill(c.base, 0x80, 0xEE);
                c.fn(0x11u, 0x22u, 0x1F3u, 0xFFFFFF84u);
                GA2T_CHECK(R8(c.base + c.off + 0) == 0x11);
                GA2T_CHECK(R8(c.base + c.off + 1) == 0x22);
                GA2T_CHECK(R8(c.base + c.off + 2) == 0xF3);
                GA2T_CHECK(R8(c.base + c.off + 3) == 0x84);
                GA2T_CHECK(allEqual(c.base, c.off, 0xEE));
                GA2T_CHECK(allEqual(c.base + c.off + 4, 0x80 - c.off - 4, 0xEE));
            }
        }

        // the eight-corner setters: words at wordOff[0..3] from a0..a3; halfword k from float k (even k use the x halfword)
        struct Corner8Case
        {
            uint32_t base;
            uint32_t wordOff[4];
            uint32_t halfOff[8];
            void (*fn)(uint32_t, uint32_t, uint32_t, uint32_t, float, float, float, float, float, float, float, float);
        };

        void testCorners8()
        {
            installArena();
            const Corner8Case cases[] = {
                {kData_Pkt_2cf5f0, {0x24, 0x2c, 0x34, 0x3c}, {0x20, 0x22, 0x28, 0x2a, 0x30, 0x32, 0x38, 0x3a}, &Axl_SetRecordCorners8_2cf5f0},
                {kData_Pkt_2cf630, {0x24, 0x34, 0x44, 0x54}, {0x20, 0x22, 0x30, 0x32, 0x40, 0x42, 0x50, 0x52}, &Axl_SetRecordCorners8_2cf630},
                {kData_Pkt_2cf690, {0x2c, 0x3c, 0x4c, 0x5c}, {0x28, 0x2a, 0x38, 0x3a, 0x48, 0x4a, 0x58, 0x5a}, &Axl_SetRecordCorners8_2cf690},
            };
            const float sets[3][8] = {
                {1.0f, 2.0f, 3.5f, 4.25f, 100.0f, 200.5f, 0.0625f, -0.0625f},
                {-1.0f, -100.0f, 1000.0f, 2047.9f, -2048.0f, 3.99f, -3.99f, 0.0f},
                {1.0e10f, -1.0e10f, 134217728.0f, -134217728.0f, 5000.0f, 4096.5f, 3.0e4f, -3.0e4f},
            };
            const uint16_t halves[][2] = {{0x0800, 0x0700}, {0xFFF0, 0x0010}, {0x0000, 0xFFFF}};
            for (const Corner8Case &c : cases)
                for (const auto &h : halves)
                    for (const auto &fs : sets)
                    {
                        fill(c.base, 0x100, 0xEE);
                        W16(kData_Half_2cf368, h[0]);
                        W16(kData_Half_2cf36c, h[1]);
                        c.fn(0xA0A1A2A3u, 0xB0B1B2B3u, 0xC0C1C2C3u, 0xD0D1D2D3u, fs[0], fs[1], fs[2], fs[3], fs[4], fs[5], fs[6], fs[7]);
                        const uint32_t words[4] = {0xA0A1A2A3u, 0xB0B1B2B3u, 0xC0C1C2C3u, 0xD0D1D2D3u};
                        uint8_t expect[0x100];
                        std::memset(expect, 0xEE, sizeof expect);
                        for (int i = 0; i < 4; ++i)
                            std::memcpy(expect + c.wordOff[i], &words[i], 4);
                        for (int k = 0; k < 8; ++k)
                        {
                            const uint16_t v = modelCorner(h[k & 1], fs[k]);
                            std::memcpy(expect + c.halfOff[k], &v, 2);
                        }
                        GA2T_CHECK(std::memcmp(mem(c.base), expect, sizeof expect) == 0);
                        GA2T_CHECK(R16(kData_Half_2cf368) == h[0] && R16(kData_Half_2cf36c) == h[1]);
                    }
        }

        void testCorners4()
        {
            installArena();
            const float sets[3][4] = {{1.0f, 2.0f, 3.5f, 4.25f}, {-100.0f, 0.0625f, 2.0e9f, -2.0e9f}, {1000.9f, -1000.9f, 0.0f, 65535.0f}};
            const uint16_t halves[][2] = {{0x0800, 0x0700}, {0xFFF0, 0x0010}};
            for (const auto &h : halves)
                for (const auto &fs : sets)
                {
                    const uint32_t base = kData_Pkt_2cf4a0;
                    fill(base, 0x80, 0xEE);
                    W16(kData_Half_2cf368, h[0]);
                    W16(kData_Half_2cf36c, h[1]);
                    Axl_SetRecordCorners4_2cf4a0(0x89ABCDEFu, fs[0], fs[1], fs[2], fs[3]);
                    uint8_t expect[0x80];
                    std::memset(expect, 0xEE, sizeof expect);
                    const uint32_t w = 0x89ABCDEFu;
                    std::memcpy(expect + 0x3c, &w, 4);
                    const uint32_t offs[4] = {0x28, 0x2a, 0x38, 0x3a};
                    for (int k = 0; k < 4; ++k)
                    {
                        const uint16_t v = modelCorner(h[k & 1], fs[k]);
                        std::memcpy(expect + offs[k], &v, 2);
                    }
                    GA2T_CHECK(std::memcmp(mem(base), expect, sizeof expect) == 0);
                }
        }

        void testCentered()
        {
            installArena();
            const uint32_t sizes[][2] = {{640u, 448u}, {641u, 449u}, {0u, 1u}, {0x80000001u, 0xFFFFFFFFu}, {2u, 3u}};
            const uint32_t args[][4] = {{0u, 0u, 100u, 200u}, {320u, 224u, 321u, 225u}, {0xFFFFFFF0u, 5u, 0x7FFFFFFFu, 0x80000000u}, {10u, 20u, 30u, 40u}};
            for (const auto &sz : sizes)
                for (const auto &a : args)
                {
                    const uint32_t base = kData_Pkt_2cf4e0;
                    fill(base, 0x80, 0xEE);
                    W32(kData_Word_2cf360, sz[0]);
                    W32(kData_Word_2cf364, sz[1]);
                    Axl_SetRecordCentered4_2cf4e0(a[0], a[1], a[2], a[3], 0xFEDCBA98u);
                    const uint64_t hw = sz[0] >> 1, hh = sz[1] >> 1;
                    auto conv = [](uint64_t v, uint64_t half) { return static_cast<uint16_t>((((v - half) + 0x800u) << 4) & 0xffffu); };
                    uint8_t expect[0x80];
                    std::memset(expect, 0xEE, sizeof expect);
                    const uint32_t t0 = 0xFEDCBA98u;
                    std::memcpy(expect + 0x2c, &t0, 4);
                    const uint16_t h20 = conv(a[0], hw), h22 = conv(a[1], hh), h28 = conv(a[2], hw), h2a = conv(a[3], hh);
                    std::memcpy(expect + 0x20, &h20, 2);
                    std::memcpy(expect + 0x22, &h22, 2);
                    std::memcpy(expect + 0x28, &h28, 2);
                    std::memcpy(expect + 0x2a, &h2a, 2);
                    GA2T_CHECK(std::memcmp(mem(base), expect, sizeof expect) == 0);
                    GA2T_CHECK(R32(kData_Word_2cf360) == sz[0] && R32(kData_Word_2cf364) == sz[1]);
                }
        }

        // ----------------------------------------------------------------------------------------------- C04771
        struct InitStore { uint32_t off; int width; uint64_t value; };
        const InitStore kInit[] = {
        {0x0, 8, 0x4400000000008001ull},
        {0x8, 8, 0x4410ull},
        {0x10, 8, 0x41ull},
        {0x18, 8, 0x0ull},
        {0x20, 8, 0x0ull},
        {0x28, 8, 0x0ull},
        {0x30, 8, 0x5400000000008001ull},
        {0x38, 8, 0x44410ull},
        {0x40, 8, 0x43ull},
        {0x48, 8, 0x0ull},
        {0x50, 8, 0x0ull},
        {0x58, 8, 0x0ull},
        {0x60, 8, 0x0ull},
        {0x70, 8, 0x7400000000008001ull},
        {0x78, 8, 0x4141410ull},
        {0x80, 8, 0x4bull},
        {0x88, 8, 0x0ull},
        {0x90, 8, 0x0ull},
        {0x98, 8, 0x0ull},
        {0xa0, 8, 0x0ull},
        {0xa8, 8, 0x0ull},
        {0xb0, 8, 0x0ull},
        {0xc0, 8, 0xa400000000008001ull},
        {0xc8, 8, 0x4124124120ull},
        {0xd0, 8, 0x5bull},
        {0xd8, 4, 0x0u},
        {0xdc, 4, 0x0u},
        {0xe0, 4, 0x0u},
        {0xe4, 4, 0x3f800000u},
        {0xe8, 8, 0x0ull},
        {0xf0, 4, 0x0u},
        {0xf4, 4, 0x0u},
        {0xf8, 4, 0x0u},
        {0xfc, 4, 0x3f800000u},
        {0x100, 8, 0x0ull},
        {0x108, 4, 0x0u},
        {0x10c, 4, 0x0u},
        {0x110, 4, 0x0u},
        {0x114, 4, 0x3f800000u},
        {0x118, 8, 0x0ull},
        {0x120, 8, 0x6400000000008001ull},
        {0x128, 8, 0x434310ull},
        {0x130, 8, 0x156ull},
        {0x138, 8, 0x0ull},
        {0x140, 8, 0x0ull},
        {0x148, 8, 0x0ull},
        {0x150, 8, 0x0ull},
        {0x158, 8, 0x0ull},
        {0x160, 8, 0x4400000000008001ull},
        {0x168, 8, 0x4410ull},
        {0x170, 8, 0x46ull},
        {0x178, 8, 0x0ull},
        {0x180, 8, 0x0ull},
        {0x188, 8, 0x0ull},
        {0x190, 8, 0x5400000000008001ull},
        {0x198, 8, 0x41410ull},
        {0x1a0, 8, 0x49ull},
        {0x1a8, 8, 0x0ull},
        {0x1b0, 8, 0x0ull},
        {0x1b8, 8, 0x0ull},
        {0x1c0, 8, 0x0ull},
        {0x1d0, 8, 0x7400000000008001ull},
        {0x1d8, 8, 0x4124120ull},
        {0x1e0, 8, 0x59ull},
        {0x1e8, 4, 0x0u},
        {0x1ec, 4, 0x0u},
        {0x1f0, 4, 0x0u},
        {0x1f4, 4, 0x0u},
        {0x1f8, 8, 0x0ull},
        {0x200, 4, 0x0u},
        {0x204, 4, 0x0u},
        {0x208, 4, 0x0u},
        {0x20c, 4, 0x0u},
        {0x210, 8, 0x0ull},
        {0x220, 8, 0x8400000000008001ull},
        {0x228, 8, 0x42424120ull},
        {0x230, 8, 0x53ull},
        {0x238, 4, 0x0u},
        {0x23c, 4, 0x0u},
        {0x240, 4, 0x0u},
        {0x244, 4, 0x3f800000u},
        {0x248, 8, 0x0ull},
        {0x250, 4, 0x0u},
        {0x254, 4, 0x0u},
        {0x258, 8, 0x0ull},
        {0x260, 4, 0x0u},
        {0x264, 4, 0x0u},
        {0x268, 8, 0x0ull},
        {0x270, 8, 0x6400000000008001ull},
        {0x278, 8, 0x444410ull},
        {0x280, 8, 0x44ull},
        {0x288, 4, 0x0u},
        {0x28c, 4, 0x3f800000u},
        {0x290, 8, 0x0ull},
        {0x298, 8, 0x0ull},
        {0x2a0, 8, 0x0ull},
        {0x2a8, 8, 0x0ull},
        {0x2b0, 8, 0x9400000000008001ull},
        {0x2b8, 8, 0x414141410ull},
        {0x2c0, 8, 0x4cull},
        {0x2c8, 4, 0x0u},
        {0x2cc, 4, 0x3f800000u},
        {0x2d0, 8, 0x0ull},
        {0x2d8, 4, 0x0u},
        {0x2dc, 4, 0x3f800000u},
        {0x2e0, 8, 0x0ull},
        {0x2e8, 4, 0x0u},
        {0x2ec, 4, 0x3f800000u},
        {0x2f0, 8, 0x0ull},
        {0x2f8, 4, 0x0u},
        {0x2fc, 4, 0x3f800000u},
        {0x300, 8, 0x0ull},
        {0x310, 8, 0xa400000000008001ull},
        {0x318, 8, 0x4242424120ull},
        {0x320, 8, 0x54ull},
        {0x328, 4, 0x0u},
        {0x32c, 4, 0x0u},
        {0x330, 4, 0x0u},
        {0x334, 4, 0x3f800000u},
        {0x338, 8, 0x0ull},
        {0x340, 4, 0x0u},
        {0x344, 4, 0x0u},
        {0x348, 8, 0x0ull},
        {0x350, 4, 0x0u},
        {0x354, 4, 0x0u},
        {0x358, 8, 0x0ull},
        {0x360, 4, 0x0u},
        {0x364, 4, 0x0u},
        {0x368, 8, 0x0ull},
        {0x370, 8, 0xd400000000008001ull},
        {0x378, 8, 0x4124124124120ull},
        {0x380, 8, 0x5cull},
        {0x388, 4, 0x0u},
        {0x38c, 4, 0x0u},
        {0x390, 4, 0x0u},
        {0x394, 4, 0x3f800000u},
        {0x398, 8, 0x0ull},
        {0x3a0, 4, 0x0u},
        {0x3a4, 4, 0x0u},
        {0x3a8, 4, 0x0u},
        {0x3ac, 4, 0x3f800000u},
        {0x3b0, 8, 0x0ull},
        {0x3b8, 4, 0x0u},
        {0x3bc, 4, 0x0u},
        {0x3c0, 4, 0x0u},
        {0x3c4, 4, 0x3f800000u},
        {0x3c8, 8, 0x0ull},
        {0x3d0, 4, 0x0u},
        {0x3d4, 4, 0x0u},
        {0x3d8, 4, 0x0u},
        {0x3dc, 4, 0x3f800000u},
        {0x3e0, 8, 0x0ull},
        };
        constexpr uint32_t kInitSpan = 0x3E8u;

        void testInit()
        {
            installArena();
            const uint32_t base = kData_Block_2cf380;
            fill(base - 0x20, kInitSpan + 0x40, 0xA5);
            Axl_InitPacketRecords();
            uint8_t expect[kInitSpan + 0x40];
            std::memset(expect, 0xA5, sizeof expect);
            for (const InitStore &s : kInit)
                std::memcpy(expect + 0x20 + s.off, &s.value, static_cast<size_t>(s.width));
            GA2T_CHECK(std::memcmp(mem(base - 0x20), expect, sizeof expect) == 0);
            // spot values from the listing
            GA2T_CHECK(R64(base + 0x0) == 0x4400000000008001ull);
            GA2T_CHECK(R32(base + 0x244) == 0x3f800000u);
            GA2T_CHECK(R8(base - 1) == 0xA5 && R8(base + kInitSpan) == 0xA5);
            GA2T_CHECK(sizeof(kInit) / sizeof(kInit[0]) == 152);
        }

        // ----------------------------------------------------------------------------------------------- C04681
        struct TexRule { uint32_t wLim, hLim, table, shiftW, shiftH, rowShift, rowSub; int generic; };
        const TexRule *ruleOf(uint32_t fmt)
        {
            static const TexRule A = {0x41, 0x21, 0x00, 3, 3, 3, 1, 0};
            static const TexRule B = {0x41, 0x41, 0x40, 4, 3, 2, 1, 1};
            static const TexRule C = {0x41, 0x41, 0x60, 4, 3, 2, 1, 1};
            static const TexRule D = {0x81, 0x41, 0x00, 4, 4, 3, 1, 2};
            static const TexRule E = {0x81, 0x81, 0x40, 5, 4, 2, 1, 3};
            static const TexRule F = {0x41, 0x21, 0x20, 3, 3, 3, 1, 0};
            static const TexRule G = {0x41, 0x41, 0x80, 4, 3, 2, 0, 1};
            static const TexRule H = {0x41, 0x41, 0xA0, 4, 3, 2, 1, 1};
            switch (fmt)
            {
            case 0: case 1: case 27: case 36: case 44: return &A;
            case 2: return &B;
            case 10: return &C;
            case 19: return &D;
            case 20: return &E;
            case 48: case 49: return &F;
            case 50: return &G;
            case 58: return &H;
            default: return nullptr;
            }
        }
        uint32_t modelTex(uint32_t fmt, uint32_t w, uint32_t h, const uint8_t *tab)
        {
            if (w == 0 || h == 0 || fmt >= 0x3b)
                return 0;
            const TexRule *r = ruleOf(fmt);
            if (!r)
                return 0;
            if (w < r->wLim && h < r->hLim)
            {
                const uint64_t idx = ((static_cast<uint64_t>(w) - 1) >> r->shiftW) + (((static_cast<uint64_t>(h) - r->rowSub) >> r->shiftH) << r->rowShift);
                return static_cast<uint32_t>(tab[r->table + idx]) + 1u;
            }
            // addiu wraps at 32 bits before the srl; mult keeps the low 32 bits of the product
            auto sh = [](uint32_t x, uint32_t add, int n) { return static_cast<uint64_t>(static_cast<uint32_t>(x + add) >> n); };
            uint64_t v = 0;
            switch (r->generic)
            {
            case 0: v = (sh(w, 0x3F, 6) * sh(h, 0x1F, 5)) << 5; break;
            case 1: v = sh(w, 0x3F, 6) * sh(h, 0x3F, 6); break;
            case 2: v = sh(w, 0x7F, 7) * sh(h, 0x3F, 6); break;
            default: v = sh(w, 0x7F, 7) * sh(h, 0x7F, 7); break;
            }
            return static_cast<uint32_t>(v);
        }

        void testTexSize()
        {
            installArena();
            uint8_t tab[0xC0 + 0x40];
            for (uint32_t i = 0; i < sizeof tab; ++i)
                tab[i] = static_cast<uint8_t>((i * 37u + 11u) ^ (i >> 3));
            tab[0x00] = 0xFF; // +1 must give 0x100, not wrap in a byte
            tab[0x21] = 0xFF;
            std::memcpy(mem(kData_Table_2ea480), tab, sizeof tab);
            const uint32_t sizes[] = {0, 1, 2, 7, 8, 9, 15, 16, 17, 31, 32, 33, 40, 63, 64, 65, 66, 100, 127, 128, 129, 130, 255, 256, 1000, 0xFFFFFFF0u, 0xFFFFFFFFu};
            int nonzero = 0, small = 0;
            for (uint32_t fmt = 0; fmt <= 0x40; ++fmt)
                for (const uint32_t w : sizes)
                    for (const uint32_t h : sizes)
                    {
                        const uint32_t expect = modelTex(fmt, w, h, tab);
                        const uint32_t got = Axl_TexSizeCount(fmt, w, h);
                        if (got != expect)
                        {
                            GA2T_CHECK(got == expect);
                            continue;
                        }
                        GA2T_CHECK(true);
                        nonzero += expect != 0;
                        small += (w < 0x81 && h < 0x81 && ruleOf(fmt) && expect != 0);
                    }
            GA2T_CHECK(nonzero > 1000 && small > 100);
            GA2T_CHECK(Axl_TexSizeCount(0xFFFFFFFFu, 8, 8) == 0u);
            GA2T_CHECK(Axl_TexSizeCount(0x3b, 8, 8) == 0u);
            GA2T_CHECK(Axl_TexSizeCount(0, 0, 8) == 0u);
            GA2T_CHECK(Axl_TexSizeCount(0, 8, 0) == 0u);
            // case G reads the next table when h = 0x40 (row 8): the byte after the 0x20 byte table
            GA2T_CHECK(Axl_TexSizeCount(50, 0x40, 0x40) == static_cast<uint32_t>(tab[0x80 + 3 + 32]) + 1u);
            // a 0xFF table byte gives 0x100
            GA2T_CHECK(Axl_TexSizeCount(0, 1, 1) == 0x100u);
        }
    } // namespace

    int runWt6Small()
    {
        const int before = counters().failures;
        testSmall();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt6Small);

    int runWt6Records()
    {
        const int before = counters().failures;
        testBytes();
        testCorners8();
        testCorners4();
        testCentered();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt6Records);

    int runWt6Init()
    {
        const int before = counters().failures;
        testInit();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt6Init);

    int runWt6TexSize()
    {
        const int before = counters().failures;
        testTexSize();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWt6TexSize);
} // namespace tests
GA2_END_DISC_NS
