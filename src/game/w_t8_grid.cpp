// Hit test of a point against a grid of triangle lists (wave t8). The object keeps the grid's width and height (in cells) at
// +4 and +8 and a table of columns at +0x14 (+0x1c on mugen-1, eigou-1 and eigou-2): word x of the table points at an array of
// 8 byte cells, whose word +4 points at the head of a circular list (the head's word +0 is the first node, a node's word +0
// the next one, its word +8 the payload: a triangle for Game_PointInTriangle).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;

    // Cell coordinate: (v + the grid size / 2 (truncated)) / 8 truncated toward zero, as the original computes it
    // (add 7 when negative, then an arithmetic shift).
    inline int32_t cellOf(int32_t v, int32_t size)
    {
        const uint32_t half = (static_cast<uint32_t>(size) + (static_cast<uint32_t>(size) >> 31));
        const int32_t c = static_cast<int32_t>(static_cast<uint32_t>(v) + static_cast<uint32_t>(static_cast<int32_t>(half) >> 1));
        const int32_t t = c < 0 ? static_cast<int32_t>(static_cast<uint32_t>(c) + 7u) : c;
        return t >> 3;
    }
}

// orig zettai 0x00166a30, mugen-1 0x00171390, mugen-2 0x001684d0, eigou-1 0x00175060, eigou-2 0x00171eb0; cluster 1766
// Finds the cell of the point (px, py) (the truncated coordinates plus half the grid size, divided by 8); 0 when it is
// outside the grid. Walks the cell's triangle list and returns, for the first triangle that contains the point
// (Game_PointInTriangle), the word at +0xc of its payload; when that is 0x8000 it is 0x808080 if the payload's word +0x1c or
// +0x2c is 0x808080, else 0x8000. 0 when no triangle contains the point.
uint32_t Game_HitTestGridCell(gptr<void> self, float px, float py)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kColumns = 0x14;
#else
    constexpr uint32_t kColumns = 0x1C;
#endif
    const int32_t xi = ::ga2::cvtWS(px);
    const int32_t yi = ::ga2::cvtWS(py);
    const int32_t width = field<int32_t>(self, 4);
    const int32_t height = field<int32_t>(self, 8);
    const int32_t cx = cellOf(xi, width);
    const int32_t cy = cellOf(yi, height);
    if (cx < 0)
        return 0u;
    if (!(cx < width))
        return 0u;
    if (cy < 0)
        return 0u;
    if (!(cy < height))
        return 0u;
    const uint32_t colOff = static_cast<uint32_t>(cx) << 2;
    const uint32_t cellOff = static_cast<uint32_t>(cy) << 3;
    const uint32_t cell0 = field<uint32_t>(gptr<void>(field<uint32_t>(self, kColumns) + colOff), 0) + cellOff;
    uint32_t cur = field<uint32_t>(gptr<void>(field<uint32_t>(gptr<void>(cell0), 4)), 0);
    uint32_t end = field<uint32_t>(gptr<void>(cell0), 4);
    if (cur == end)
        return 0u;
    for (;;)
    {
        const uint32_t payload = field<uint32_t>(gptr<void>(cur), 8);
        if (Game_PointInTriangle(self.addr, gptr<float>(payload), px, py) != 0u)
        {
            const uint32_t pl = field<uint32_t>(gptr<void>(cur), 8);
            const uint32_t s4 = field<uint32_t>(gptr<void>(pl), 0xC);
            if (s4 != 0x8000u)
                return s4;
            if (field<uint32_t>(gptr<void>(pl), 0x1C) == 0x808080u)
                return 0x808080u;
            if (field<uint32_t>(gptr<void>(pl), 0x2C) != 0x808080u)
                return s4;
            return 0x808080u;
        }
        const uint32_t next = field<uint32_t>(gptr<void>(cur), 0);
        const uint32_t cell = field<uint32_t>(gptr<void>(field<uint32_t>(self, kColumns) + colOff), 0) + cellOff;
        end = field<uint32_t>(gptr<void>(cell), 4);
        cur = next;
        if (cur == end)
            return 0u;
    }
}
GA2_END_DISC_NS
