// orig zettai 0x1e39e0, mugen-1 0x1fbfa8, mugen-2 0x1e5488, eigou-1 0x2067e0, eigou-2 0x1fcb88; cluster C03650
// The message history view: walks the history list from an entry and draws one speaker window behind every run of lines
// of the same speaker.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // the window from 7 above the run's start to 19 above its end, clipped to 17 .. 467
    void drawRunC03650(uint32_t view, float start, float end)
    {
        const float bottomRaw = (end - 22.0f) + 3.0f;
        float top = start - 7.0f;
        if (!(17.0f < bottomRaw) || !(top < 467.0f))
            return;
        if (top < 17.0f)
            top = 17.0f;
        const float height = 467.0f < bottomRaw ? 467.0f - top : bottomRaw - top;
        Common_DrawFourPieceWindow_C03648(w208::ptr(view + 0x74u), 116.0f, top, 408.0f, height, w208::lf(view + 0xc4u));
    }
}

// Entries are drawn from `list` (or the entry C04026 finds for it, one line further up) while the position is above
// `limit` + 22 and the entry number has not passed `last` (both compared as whole registers). An entry's height is
// 22 * (lines + 1). The speaker is the second word of the entry's kind 4 record. Frame 0x80: s0..s7 +0, fp +0x40,
// ra +0x48, f20..f24 +0x50.
void Game_DrawHistoryWindows_C03650(gptr<void> self, gptr<void> list, int64_t index, int64_t last, float y, float limit)
{
    ::ga2::GuestFrame frame(0x80u);
    w208::saveRegisters(frame, 9u, 0x48u);
    w208::saveFloats(frame, 5u, 0x50u);
    const uint32_t view = self.addr;
    uint32_t manager = w208::lw(kData_HistoryMgr_t208);
    if (manager == 0u)
    {
        manager = C00059(0x14u).addr;
        AdvMode_CAdvHistoryMgr_CAdvHistoryMgr(w208::ptr(manager));
        w208::sw(kData_HistoryMgr_t208, manager);
    }
    const auto next = [](int64_t value, int32_t step) {
        return static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(value) + static_cast<uint32_t>(step)));
    };
    const auto heightOf = [](int32_t lines) { return static_cast<float>(lines * 22 + 22); };
    const int32_t found = Unknown_CallXorWordOffset_C04026(w208::ptr(manager), list);
    uint32_t node = list.addr;
    float start = y;
    if (found != 0)
    {
        const int32_t lines = C04015(w208::ptr(static_cast<uint32_t>(found)));
        node = static_cast<uint32_t>(found);
        index = next(index, -1);
        y = y - heightOf(lines);
    }
    limit = limit + 22.0f;
    int64_t speaker = -1;
    bool open = false;
    while (y < limit && node != 0u && !(last < index))
    {
        const gptr<void> entry(node);
        const int32_t lines = C04015(entry);
        int64_t current = -1;
        const int32_t kind = static_cast<int32_t>(ShortB3_C04011(entry));
        if (kind < 2 && kind >= 0)
        {
            const uint32_t record = Game_FindListEntryOfKind4_C04014(entry).addr;
            if (record != 0u && static_cast<int32_t>(w208::lw(record)) >= 0 && w208::lw(record + 8u) == 0u)
                current = static_cast<int32_t>(w208::lw(record + 4u));
        }
        if (current != speaker)
        {
            if (open)
                drawRunC03650(view, start, y);
            open = current > 0;
            if (open)
                start = y;
            speaker = current;
        }
        y = y + heightOf(lines);
        index = next(index, 1);
        node = Common_CallListNextOrNull_C04025(w208::ptr(manager), gptr<gptr<void>>(node)).addr;
    }
    if (open)
        drawRunC03650(view, start, y);
}
GA2_END_DISC_NS
