// Tests of the wave t35 natives, part l: thumbnail block builder (art-free, synthetic guest memory).
#include "ga2gen.h"

#include "ga2/field.h"
#include "test_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    namespace
    {
        using ::ga2::at;
        using ::ga2::gptr;

        constexpr uint32_t kSp = 0x00300000u, kOut = 0x00250000u, kSrc1 = 0x00230000u, kSrc2 = 0x00240000u;
        constexpr uint8_t k17 = 0xa7, k19 = 0xa9, k39 = 0xb9, k3a = 0xba, k3b = 0xbb;

        uint8_t b(uint32_t a) { return at<uint8_t>(a); }
        uint16_t h(uint32_t a) { return at<uint16_t>(a); }
        uint32_t w(uint32_t a) { return at<uint32_t>(a); }

        void begin()
        {
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
            installArena();
            const uint32_t frame = kSp - 0xb0u;
            at<uint8_t>(frame + 0x17) = k17;
            at<uint8_t>(frame + 0x19) = k19;
            at<uint8_t>(frame + 0x39) = k39;
            at<uint8_t>(frame + 0x3a) = k3a;
            at<uint8_t>(frame + 0x3b) = k3b;
            for (uint32_t i = 0; i < 0x2000; ++i)
            {
                at<uint8_t>(kSrc1 + i) = static_cast<uint8_t>(i * 7u + 1u);
                at<uint8_t>(kSrc2 + i) = static_cast<uint8_t>(i * 5u + 3u);
            }
            for (uint32_t i = 0; i < 0x3000; ++i)
                at<uint8_t>(kOut + i) = 0xee;
        }
    } // namespace

    int runW35ThumbnailBlock()
    {
        const int before = counters().failures;
        struct Case { int64_t format; int32_t width, height; bool second; uint32_t secondBytes; uint32_t half2c, half2e; };
        const Case cases[] = {
            {5, 64, 32, false, 0, 0, 0},          // image bytes 0 (format & 7 = 5)
            {0x13, 64, 32, false, 0, 0, 0},       // 1 byte a pixel
            {0, 8, 4, false, 0, 0, 0},            // 4 bytes a pixel
            {0x13, 64, 32, true, 0x400, 0x10, 0x10},
            {0x1b, 40, 8, true, 0x400, 0x10, 0x10},
            {0x14, 100, 6, true, 0x40, 8, 2},
            {0x2c, 33, 5, true, 0x40, 8, 2},
            {0x24, 128, 3, true, 0x40, 8, 2},
            {0x15, 64, 32, true, 0, 0, 0},        // another format: no second data
            {0x13 + (1ll << 32), 64, 32, true, 0, 0, 0}, // the whole 64-bit format is compared
            {0x14 + (1ll << 33), 16, 4, false, 0, 0, 0},
        };
        for (const Case &c : cases)
        {
            begin();
            const uint32_t imageBytes = static_cast<uint32_t>(Axl_ImageBytes(static_cast<uint32_t>(c.format), c.width, c.height));
            const uint32_t headerSize = c.second ? 0x30u : 0x20u;
            const uint64_t src2 = c.second ? (kSrc2 | (0x55ull << 32)) : 0ull;
            const uint64_t result = Game_BuildThumbnailBlock_C04164(kOut | (0x3ull << 32), gptr<const void>(kSrc1), src2, c.format,
                                                                    c.width, c.height);
            GA2T_CHECK(result == (kOut | (0x3ull << 32)));
            GA2T_CHECK(w(kOut + 0) == 0x20u && h(kOut + 4) == 1u && h(kOut + 6) == (c.second ? 1u : 0u));
            GA2T_CHECK(w(kOut + 8) == headerSize && h(kOut + 0xc) == 0u && b(kOut + 0xe) == static_cast<uint8_t>(c.format));
            GA2T_CHECK(b(kOut + 0xf) == k17);
            GA2T_CHECK(b(kOut + 0x10) == static_cast<uint8_t>(static_cast<uint32_t>(c.width) >> 6) && b(kOut + 0x11) == k19);
            GA2T_CHECK(h(kOut + 0x12) == static_cast<uint16_t>(c.height) && w(kOut + 0x14) == 0u);
            GA2T_CHECK(h(kOut + 0x16) == 0u);
            GA2T_CHECK(h(kOut + 0x18) == static_cast<uint16_t>(c.width) && h(kOut + 0x1a) == static_cast<uint16_t>(c.height));
            if (c.second)
            {
                const uint32_t offset = headerSize + imageBytes;
                GA2T_CHECK(w(kOut + 0x1c) == offset && h(kOut + 0x20) == 0u && b(kOut + 0x22) == 0u && b(kOut + 0x23) == 0u);
                GA2T_CHECK(b(kOut + 0x24) == 1u && b(kOut + 0x25) == k39 && b(kOut + 0x26) == k3a && b(kOut + 0x27) == k3b);
                GA2T_CHECK(w(kOut + 0x28) == 0u);
                GA2T_CHECK(h(kOut + 0x2c) == c.half2c && h(kOut + 0x2e) == c.half2e);
                for (uint32_t i = 0; i < c.secondBytes; ++i)
                    GA2T_CHECK(b(kOut + offset + i) == b(kSrc2 + i));
                // bytes behind the second data stay as they were
                GA2T_CHECK(b(kOut + offset + c.secondBytes) == 0xee);
            }
            else
            {
                // the second block header is not written: the sentinel bytes stay
                GA2T_CHECK(b(kOut + 0x1c) == 0xee && b(kOut + 0x1f) == 0xee);
            }
            for (uint32_t i = 0; i < imageBytes; ++i)
                GA2T_CHECK(b(kOut + headerSize + i) == b(kSrc1 + i));
            GA2T_CHECK(imageBytes == 0u || b(kOut + headerSize + imageBytes) == 0xee || c.second);
            // the stale bytes are only read, the guest stack pointer is as it was
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kSp);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW35ThumbnailBlock);
} // namespace tests
GA2_END_DISC_NS
