// Art-free tests of the two palette quantisers of wave t73 (C00981 nearest colour, C00980 error diffusion), compiled once per
// disc. The models below are written from the listings in a different shape: whole images in vectors, the distance as a plain
// sum of squares, the error rows as arrays of four-channel records.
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
        constexpr uint32_t kSrc = 0x00c30000u, kDst = 0x00c30100u, kSrcData = 0x00c31000u, kDstData = 0x00c34000u, kPalette = 0x00c35000u,
                           kWork = 0x00c36000u, kSpan = 0x6000u;
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        struct Xs
        {
            uint64_t s = 0x2545f4914f6cdd1dull;
            uint32_t next()
            {
                s ^= s << 13;
                s ^= s >> 7;
                s ^= s << 17;
                return static_cast<uint32_t>(s >> 13);
            }
        };

        struct Scene
        {
            uint32_t srcFormat, dstFormat, srcW, srcH, dstW, dstH, entries;
            std::vector<uint32_t> srcPixels; // format 0: words; format 1: 24 bit values
            std::vector<uint32_t> palette;
        };

        // the pixel getter of a format 0 / 1 source: out of range gives 0x80000000
        uint32_t modelPixel(const Scene &s, int64_t x, int64_t y)
        {
            if (x < 0 || y < 0 || x >= s.srcW || y >= s.srcH)
                return 0x80000000u;
            const uint32_t v = s.srcPixels[static_cast<size_t>(y) * s.srcW + static_cast<size_t>(x)];
            return s.srcFormat == 1u ? ((v & 0xFFFFFFu) | 0x80000000u) : v;
        }

        void install(const Scene &s)
        {
            installArena();
            std::memset(mem(kSrc), 0, kSpan);
            std::memset(mem(kDstData), 0x77, 0x1000);
            std::memset(mem(kWork), 0x5a, 0x2000);
            W32(kSrc + 0, kSrcData);
            W32(kSrc + 4, s.srcFormat);
            W32(kSrc + 8, s.srcW);
            W32(kSrc + 0xC, s.srcH);
            W32(kDst + 0, kDstData);
            W32(kDst + 4, s.dstFormat);
            W32(kDst + 8, s.dstW);
            W32(kDst + 0xC, s.dstH);
            for (size_t i = 0; i < s.srcPixels.size(); ++i)
            {
                if (s.srcFormat == 1u)
                {
                    const uint32_t v = s.srcPixels[i];
                    mem(kSrcData)[i * 3 + 0] = static_cast<uint8_t>(v);
                    mem(kSrcData)[i * 3 + 1] = static_cast<uint8_t>(v >> 8);
                    mem(kSrcData)[i * 3 + 2] = static_cast<uint8_t>(v >> 16);
                }
                else
                    W32(kSrcData + 4 * static_cast<uint32_t>(i), s.srcPixels[i]);
            }
            for (size_t i = 0; i < s.palette.size(); ++i)
                W32(kPalette + 4 * static_cast<uint32_t>(i), s.palette[i]);
        }

        Scene randomScene(Xs &rng, uint32_t srcFormat, uint32_t dstFormat)
        {
            Scene s;
            s.srcFormat = srcFormat;
            s.dstFormat = dstFormat;
            s.srcW = 3 + rng.next() % 6;
            s.srcH = 2 + rng.next() % 5;
            s.dstW = 3 + rng.next() % 6;
            s.dstH = 2 + rng.next() % 5;
            s.entries = dstFormat == 0x13u ? 0x100u : 0x10u;
            for (uint32_t i = 0; i < s.srcW * s.srcH; ++i)
                s.srcPixels.push_back(rng.next() * 2654435761u);
            for (uint32_t i = 0; i < s.entries; ++i)
                s.palette.push_back(rng.next() * 40503u + rng.next());
            return s;
        }

        // the nearest entry: the first minimum of the sum of squared byte differences
        uint32_t nearest(const Scene &s, uint32_t pixel)
        {
            int64_t best = -1;
            uint32_t index = 0;
            for (uint32_t i = 0; i < s.entries; ++i)
            {
                int64_t d = 0;
                for (int b = 0; b < 4; ++b)
                {
                    const int64_t diff = static_cast<int64_t>((s.palette[i] >> (8 * b)) & 0xFF) - static_cast<int64_t>((pixel >> (8 * b)) & 0xFF);
                    d += diff * diff;
                }
                if (best < 0 || d < best)
                {
                    best = d;
                    index = i;
                }
            }
            return index;
        }

        // the destination byte of an index (format 0xff keeps the low nibble)
        uint8_t stored(const Scene &s, uint32_t index) { return static_cast<uint8_t>(s.dstFormat == 0xFFu ? (index & 0xFu) : index); }
    }

    // ---------------------------------------------------------------------------------------------------- C00981
    int runW73Quantize()
    {
        const int before = counters().failures;
        Xs rng;
        for (int round = 0; round < 60; ++round)
        {
            const uint32_t srcFormat = round % 3 == 2 ? 1u : 0u;
            const uint32_t dstFormat = round % 2 ? 0x13u : 0xFFu;
            Scene s = randomScene(rng, srcFormat, dstFormat);
            if (round % 5 == 0)
                s.palette[3] = s.palette[2]; // equal distances: the first entry wins
            install(s);
            const int32_t dstX = static_cast<int32_t>(rng.next() % 3) - 1, dstY = static_cast<int32_t>(rng.next() % 3) - 1;
            const int32_t srcX = static_cast<int32_t>(rng.next() % 4) - 1, srcY = static_cast<int32_t>(rng.next() % 4) - 1;
            const int32_t width = 1 + static_cast<int32_t>(rng.next() % 6), height = 1 + static_cast<int32_t>(rng.next() % 5);
            std::vector<uint8_t> expected = snap(kDstData, 0x1000);
            for (int32_t y = 0; y < height; ++y)
                for (int32_t x = 0; x < width; ++x)
                {
                    const uint32_t index = nearest(s, modelPixel(s, srcX + x, srcY + y));
                    const int32_t px = dstX + x, py = dstY + y;
                    if (px >= 0 && py >= 0 && px < static_cast<int32_t>(s.dstW) && py < static_cast<int32_t>(s.dstH))
                        expected[static_cast<size_t>(py) * s.dstW + static_cast<size_t>(px)] = stored(s, index);
                }
            const auto srcBefore = snap(kSrc, 0x3000);
            const auto paletteBefore = snap(kPalette, 0x400);
            Common_QuantizeImageToPalette_C00981(gptr<void>(kDst), gptr<void>(kSrc), gptr<const void>(kPalette), dstX, dstY, srcX, srcY, width, height);
            GA2T_CHECK(snap(kDstData, 0x1000) == expected);
            GA2T_CHECK(snap(kSrc, 0x3000) == srcBefore && snap(kPalette, 0x400) == paletteBefore);
        }
        // nothing happens: source format 2, destination format other than 0xff / 0x13, width or height not positive
        {
            Scene s = randomScene(rng, 0u, 0xFFu);
            struct Case { uint32_t srcFormat, dstFormat; int64_t width; int32_t height; };
            const Case cases[] = {{2u, 0xFFu, 3, 3}, {0xFFFFFFFFu, 0xFFu, 3, 3}, {0u, 0u, 3, 3}, {0u, 0x14u, 3, 3}, {0u, 0xFEu, 3, 3}, {0u, 0xFFu, 0, 3},
                                  {0u, 0xFFu, -1, 3}, {0u, 0xFFu, static_cast<int64_t>(0xFFFFFFFF00000003ull), 3}, {0u, 0xFFu, 3, 0}, {0u, 0xFFu, 3, -2}};
            for (const Case &c : cases)
            {
                s.srcFormat = c.srcFormat;
                s.dstFormat = c.dstFormat;
                install(s);
                const auto dstBefore = snap(kDstData, 0x1000);
                Common_QuantizeImageToPalette_C00981(gptr<void>(kDst), gptr<void>(kSrc), gptr<const void>(kPalette), 0, 0, 0, 0, c.width, c.height);
                GA2T_CHECK(snap(kDstData, 0x1000) == dstBefore);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73Quantize);

    // ---------------------------------------------------------------------------------------------------- C00980
    namespace
    {
        struct Rows
        {
            std::vector<int32_t> row0, row1; // (width + 2) records of four words
        };
        int32_t wrap(int64_t v) { return static_cast<int32_t>(static_cast<uint32_t>(static_cast<uint64_t>(v))); }

        // The error diffusion in vectors. The carried error of pixel x is record x + 1 of row 0; the original also moves row 1 to row
        // 0 (and clears it) after every pixel, which the model repeats.
        void modelDither(const Scene &s, std::vector<uint8_t> &dstBytes, Rows &rows, int32_t dstX, int32_t dstY, int32_t srcX, int32_t srcY,
                         int32_t width, int32_t height, int32_t intensity)
        {
            const int32_t records = width + 2;
            rows.row0.assign(static_cast<size_t>(records > 0 ? records : 0) * 4, 0);
            rows.row1 = rows.row0;
            for (int32_t y = 0; y < height; ++y)
            {
                if (width <= 0)
                    continue;
                for (int32_t x = 0; x < width; ++x)
                {
                    const uint32_t pixel = modelPixel(s, srcX + x, srcY + y);
                    int32_t adj[4];
                    for (int c = 0; c < 4; ++c)
                    {
                        const int32_t product = wrap(static_cast<int64_t>(rows.row0[static_cast<size_t>(x + 1 + 0) * 4 + c]) * intensity);
                        const int32_t carried = product / 16; // C division truncates towards zero, as the listing does
                        adj[c] = wrap(static_cast<int64_t>((pixel >> (8 * c)) & 0xFF) + carried);
                    }
                    // nearest by the 32 bit sum, compared as an unsigned 64 bit value of its sign extension
                    uint64_t best = ~0ull;
                    int64_t index = -1;
                    for (uint32_t i = 0; i < s.entries; ++i)
                    {
                        int32_t d = 0;
                        for (int c = 0; c < 4; ++c)
                        {
                            const int32_t diff = wrap(static_cast<int64_t>(adj[c]) - static_cast<int64_t>((s.palette[i] >> (8 * c)) & 0xFF));
                            d = wrap(static_cast<int64_t>(d) + wrap(static_cast<int64_t>(diff) * diff));
                        }
                        const uint64_t u = static_cast<uint64_t>(static_cast<int64_t>(d));
                        if (u < best)
                        {
                            best = u;
                            index = i;
                        }
                    }
                    const int32_t px = dstX + x, py = dstY + y;
                    if (px >= 0 && py >= 0 && px < static_cast<int32_t>(s.dstW) && py < static_cast<int32_t>(s.dstH))
                        dstBytes[static_cast<size_t>(py) * s.dstW + static_cast<size_t>(px)] = stored(s, static_cast<uint32_t>(index));
                    int32_t err[4];
                    for (int c = 0; c < 4; ++c)
                        err[c] = wrap(static_cast<int64_t>(adj[c]) - ((s.palette[static_cast<uint32_t>(index)] >> (8 * c)) & 0xFF));
                    // the diffusion: 7/16 right, then 3, 5, 1 below left, below, below right
                    for (int c = 0; c < 4; ++c)
                    {
                        auto add = [&](std::vector<int32_t> &row, int32_t record, int32_t weight) {
                            int32_t &w = row[static_cast<size_t>(record) * 4 + c];
                            w = wrap(static_cast<int64_t>(w) + static_cast<int64_t>(err[c]) * weight);
                        };
                        add(rows.row0, x + 2, 7);
                        add(rows.row1, x, 3);
                        add(rows.row1, x + 1, 5);
                        add(rows.row1, x + 2, 1);
                    }
                    rows.row0 = rows.row1;
                    std::fill(rows.row1.begin(), rows.row1.end(), 0);
                }
            }
        }
    }

    int runW73Dither()
    {
        const int before = counters().failures;
        Xs rng;
        const int32_t intensities[] = {16, 8, 0, -16, 20, 1};
        for (int round = 0; round < 60; ++round)
        {
            const uint32_t dstFormat = round % 2 ? 0x13u : 0xFFu;
            Scene s = randomScene(rng, 0u, dstFormat);
            install(s);
            const int32_t dstX = static_cast<int32_t>(rng.next() % 3) - 1, dstY = static_cast<int32_t>(rng.next() % 3) - 1;
            const int32_t srcX = static_cast<int32_t>(rng.next() % 4) - 1, srcY = static_cast<int32_t>(rng.next() % 4) - 1;
            const int32_t width = 1 + static_cast<int32_t>(rng.next() % 6), height = 1 + static_cast<int32_t>(rng.next() % 5);
            const int32_t intensity = intensities[round % 6];
            std::vector<uint8_t> expectedDst = snap(kDstData, 0x1000);
            Rows rows;
            modelDither(s, expectedDst, rows, dstX, dstY, srcX, srcY, width, height, intensity);
            // the work buffer: 2 * (width + 2) records cleared, the model's rows left in it (row 0 first), the rest untouched
            std::vector<uint8_t> expectedWork = snap(kWork, 0x2000);
            const size_t rowWords = static_cast<size_t>(width + 2) * 4;
            for (size_t i = 0; i < rowWords; ++i)
            {
                std::memcpy(&expectedWork[i * 4], &rows.row0[i], 4);
                std::memcpy(&expectedWork[(rowWords + i) * 4], &rows.row1[i], 4);
            }
            const auto srcBefore = snap(kSrc, 0x3000);
            Common_DitherImageToPalette_C00980(gptr<void>(kDst), gptr<void>(kSrc), gptr<const void>(kPalette), dstX, dstY, srcX, srcY, width, height,
                                               intensity, gptr<void>(kWork));
            GA2T_CHECK(snap(kDstData, 0x1000) == expectedDst);
            GA2T_CHECK(snap(kWork, 0x2000) == expectedWork);
            GA2T_CHECK(snap(kSrc, 0x3000) == srcBefore);
        }
        // early outs leave everything alone (the work buffer is not cleared): source format other than 0, destination format
        // other than 0xff / 0x13
        {
            Scene s = randomScene(rng, 0u, 0xFFu);
            struct Case { uint32_t srcFormat, dstFormat; };
            const Case cases[] = {{1u, 0xFFu}, {2u, 0xFFu}, {0xFFFFFFFFu, 0x13u}, {0u, 0u}, {0u, 0x14u}, {0u, 0xFEu}, {0u, 1u}};
            for (const Case &c : cases)
            {
                s.srcFormat = c.srcFormat;
                s.dstFormat = c.dstFormat;
                install(s);
                const auto dstBefore = snap(kDstData, 0x1000), workBefore = snap(kWork, 0x2000);
                Common_DitherImageToPalette_C00980(gptr<void>(kDst), gptr<void>(kSrc), gptr<const void>(kPalette), 0, 0, 0, 0, 3, 3, 16, gptr<void>(kWork));
                GA2T_CHECK(snap(kDstData, 0x1000) == dstBefore && snap(kWork, 0x2000) == workBefore);
            }
        }
        // a height or width that is not positive: the work buffer (width + 2) * 32 bytes is cleared (nothing when width + 2 <= 0), the
        // image stays
        {
            Scene s = randomScene(rng, 0u, 0x13u);
            struct Case { int32_t width, height; };
            const Case cases[] = {{3, 0}, {3, -1}, {0, 2}, {-1, 2}, {-2, 2}};
            for (const Case &c : cases)
            {
                install(s);
                const auto dstBefore = snap(kDstData, 0x1000);
                auto expectedWork = snap(kWork, 0x2000);
                const int32_t records = c.width + 2;
                if (records > 0)
                    std::memset(&expectedWork[0], 0, static_cast<size_t>(records) * 32);
                Common_DitherImageToPalette_C00980(gptr<void>(kDst), gptr<void>(kSrc), gptr<const void>(kPalette), 0, 0, 0, 0, c.width, c.height, 16, gptr<void>(kWork));
                GA2T_CHECK(snap(kDstData, 0x1000) == dstBefore);
                GA2T_CHECK(snap(kWork, 0x2000) == expectedWork);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW73Dither);
} // namespace tests
GA2_END_DISC_NS
