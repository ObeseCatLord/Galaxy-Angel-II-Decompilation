// Wave t34: the map data grid of the game (RA_MapDataSet). Names are descriptive (no symbols); RA_MapDataSet is the allocation
// name the original passes to the allocator.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t34.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    inline uint64_t sx(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The number of 8 unit cells covering v units, plus one: ((v + 7) / 8 rounded toward zero) + 1 (the compiler's signed divide).
    inline int32_t cellsFor(int32_t v)
    {
        int32_t t = static_cast<int32_t>(static_cast<uint32_t>(v) + 7u);
        if (t < 0)
            t = static_cast<int32_t>(static_cast<uint32_t>(v) + 0xEu);
        return (t >> 3) + 1;
    }

    // One ring node (0xC bytes of the default heap, allocation name RA_MapDataSet) as the original allocates it: both links point to itself.
    inline uint32_t newRingNode(uint32_t slot)
    {
        const gptr<void> node = C00022(gptr<void>(kData_RepallocHeap_C03880), 0xCu, 0x10u,
                                       gptr<const char>(::ga2::at<uint32_t>(kData_RepallocName_C01763)),
                                       gptr<const char>(kData_RepallocFile_C01763), 0x7Bu);
        field<uint32_t>(gptr<void>(slot), 4) = node.addr;
        field<uint32_t>(node, 4) = node.addr;
        field<uint32_t>(node, 0) = node.addr;
        return node.addr;
    }
}

// orig zettai 0x1662a8, mugen-1 0x170bb8, mugen-2 0x167d48, eigou-1 0x174888, eigou-2 0x1716d8; cluster C01763
// Constructor of the map data grid of width x height units: wc = (width + 7) / 8 + 1 columns and hc = (height + 7) / 8 + 1 rows of cells.
// +0 = 0, +4 = width, +8 = height. An array of wc block pointers (C00061, wc * 4 bytes) is stored at +0x1C (+0x14 on Zettai and Mugen-2):
// each block (C00061, hc * 8 + 8 bytes) has hc at +0 and, from +8, hc entries of 8 bytes whose word +4 points to a new ring node
// (C00022, 0xC bytes, both links to itself). A second array of wc pointers (+0x2C, +0x24 on Zettai and Mugen-2) points to wc arrays
// of hc words (C00061, hc * 4 bytes), each set to 1 when Common_RandomNext31 & 3 is 0, else 0. Mugen-1 and the Eigou discs also keep
// wc at +0xC and hc at +0x10 (and clear +0x14, +0x18, +0x20 .. +0x28); Zettai and Mugen-2 clear +0x10 and keep the counts in registers.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_InitMapDataGrid_C01763(gptr<void> self, int32_t width, int32_t height)
{
    const int32_t wc = cellsFor(width);
    const int32_t hc = cellsFor(height);
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<int32_t>(self, 4) = width;
    field<int32_t>(self, 8) = height;
    field<uint32_t>(self, 0x14) = C00061(sx(static_cast<uint32_t>(wc) << 2)).addr;
    if (wc > 0)
    {
        for (int32_t x = 0; x < wc;)
        {
            const uint32_t slot = (static_cast<uint32_t>(x) << 2) + field<uint32_t>(self, 0x14);
            const gptr<void> block = C00061(sx((static_cast<uint32_t>(hc) << 3) + 8u));
            const uint32_t entries = block.addr + 8u;
            field<int32_t>(block, 0) = hc;
            uint32_t cursor = entries;
            int32_t remaining = hc - 1;
            if (remaining != -1)
            {
                do
                {
                    --remaining;
                    const uint32_t current = cursor;
                    cursor += 8u;
                    newRingNode(current);
                } while (remaining != -1);
            }
            ++x;
            field<uint32_t>(gptr<void>(slot), 0) = entries;
        }
    }
    field<uint32_t>(self, 0x24) = C00061(sx(static_cast<uint32_t>(wc) << 2)).addr;
    if (wc > 0)
    {
        for (int32_t x = 0; x < wc;)
        {
            const gptr<void> row = C00061(sx(static_cast<uint32_t>(hc) << 2));
            field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x24) + (static_cast<uint32_t>(x) << 2)), 0) = row.addr;
            ++x;
        }
        for (int32_t x = 0; x < wc; ++x)
        {
            if (hc > 0)
            {
                int32_t y = 0;
                do
                {
                    const uint32_t row = field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x24) + (static_cast<uint32_t>(x) << 2)), 0);
                    const uint32_t target = (static_cast<uint32_t>(y) << 2) + row;
                    ++y;
                    const uint32_t value = Common_RandomNext31();
                    field<uint32_t>(gptr<void>(target), 0) = (value & 3u) < 1u ? 1u : 0u;
                } while (y < hc);
            }
        }
    }
}
#else
void Game_InitMapDataGrid_C01763(gptr<void> self, int32_t width, int32_t height)
{
    const int32_t wc = cellsFor(width);
    const int32_t hc = cellsFor(height);
    field<uint32_t>(self, 0x14) = 0u;
    field<int32_t>(self, 0x10) = hc;
    field<uint32_t>(self, 0x1C) = 0u;
    field<int32_t>(self, 8) = height;
    field<uint32_t>(self, 0x20) = 0u;
    field<uint32_t>(self, 0x24) = 0u;
    field<uint32_t>(self, 0x28) = 0u;
    field<uint32_t>(self, 0x2C) = 0u;
    field<uint32_t>(self, 0) = 0u;
    field<uint32_t>(self, 0x18) = 0u;
    field<int32_t>(self, 4) = width;
    field<int32_t>(self, 0xC) = wc;
    field<uint32_t>(self, 0x1C) = C00061(sx(static_cast<uint32_t>(wc) << 2)).addr;
    int32_t count = field<int32_t>(self, 0xC);
    if (count > 0)
    {
        int32_t x = 0;
        do
        {
            const int32_t rows = field<int32_t>(self, 0x10);
            int32_t remaining = rows - 1;
            const uint32_t slot = (static_cast<uint32_t>(x) << 2) + field<uint32_t>(self, 0x1C);
            const gptr<void> block = C00061(sx((static_cast<uint32_t>(rows) << 3) + 8u));
            const uint32_t entries = block.addr + 8u;
            field<int32_t>(block, 0) = rows;
            uint32_t cursor = entries;
            if (remaining != -1)
            {
                do
                {
                    const uint32_t current = cursor;
                    cursor += 8u;
                    newRingNode(current);
                    --remaining;
                } while (remaining != -1);
            }
            ++x;
            count = field<int32_t>(self, 0xC);
            field<uint32_t>(gptr<void>(slot), 0) = entries;
        } while (x < count);
    }
    const gptr<void> cells = C00061(sx(static_cast<uint32_t>(count) << 2));
    count = field<int32_t>(self, 0xC);
    field<uint32_t>(self, 0x2C) = cells.addr;
    if (count > 0)
    {
        int32_t column = 0;
        do
        {
            const gptr<void> row = C00061(sx(static_cast<uint32_t>(field<int32_t>(self, 0x10)) << 2));
            const uint32_t table = field<uint32_t>(self, 0x2C);
            count = field<int32_t>(self, 0xC);
            const uint32_t entry = (static_cast<uint32_t>(column) << 2) + table;
            ++column;
            field<uint32_t>(gptr<void>(entry), 0) = row.addr;
        } while (column < count);
    }
    if (count > 0)
    {
        int32_t x = 0;
        do
        {
            int32_t rows = field<int32_t>(self, 0x10);
            if (rows > 0)
            {
                int32_t y = 0;
                do
                {
                    const uint32_t row = field<uint32_t>(gptr<void>(field<uint32_t>(self, 0x2C) + (static_cast<uint32_t>(x) << 2)), 0);
                    const uint32_t target = (static_cast<uint32_t>(y) << 2) + row;
                    ++y;
                    const uint32_t value = Common_RandomNext31();
                    field<uint32_t>(gptr<void>(target), 0) = (value & 3u) < 1u ? 1u : 0u;
                    rows = field<int32_t>(self, 0x10);
                } while (y < rows);
            }
            count = field<int32_t>(self, 0xC);
            ++x;
        } while (x < count);
    }
}
#endif

GA2_END_DISC_NS
