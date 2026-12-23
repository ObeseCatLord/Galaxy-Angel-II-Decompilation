// t217: the draw of a settings list: a panel, then one formatted line per entry.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t217.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx217(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void sprint217(uint32_t buffer, uint32_t format, uint64_t a2, uint64_t a3, uint64_t a4, uint64_t a5)
    {
        (void)Libc_sprintf_C05663(gptr<char>{buffer}, gptr<const char>{format}, a2, a3, a4, a5, 0u, 0u, 0.0f, 0.0f, 0.0f,
                                  0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x00115580, mugen-1 0x00115648, mugen-2 0x00115600, eigou-1 0x00115648, eigou-2 0x00115648; cluster C00375
// Draws a list at (x, y). +0x14 zero: nothing. +0x38 nonzero: the sub list is drawn instead. Otherwise the panel
// callback (+0x44), then each entry of the vector [+4, +8): the line "<mark> <name> : <value>" made by sprintf, passed to
// the line callback (+0x40); the selected entry (+0x10) is marked, lines are +0x2c apart. Entry types: 0 ON/OFF,
// 1 number or string from the table at +0x28, 2 float, 3 and 4 name only; others draw nothing. +8 is read again after
// each drawn line only. (The two small initialisers that follow in the cluster have no caller and are not translated.)
// Frame 0x160: line +0, index +0x100, s0..s7 +0x110..+0x148, fp +0x150, ra +0x158.
void Common_DrawSettingsList_C00375(gptr<void> self, uint64_t x, uint64_t y)
{
    ::ga2::GuestFrame frame(0x160u);
    w114::save(frame, 0x128u, w114::kS3);
    w114::save(frame, 0x138u, w114::kS5);
    w114::save(frame, 0x140u, 22u);
    w114::save(frame, 0x110u, w114::kS0);
    w114::save(frame, 0x118u, w114::kS1);
    w114::save(frame, 0x120u, w114::kS2);
    w114::save(frame, 0x130u, w114::kS4);
    w114::save(frame, 0x148u, 23u);
    w114::save(frame, 0x150u, 30u);
    w114::save(frame, 0x158u, w114::kRa);

    const uint32_t list = self.addr;
    if (load<uint32_t>(list + 0x14u) == 0u)
        return;
    const uint32_t child = load<uint32_t>(list + 0x38u);
    if (child != 0u)
    {
        Common_DrawSettingsList_C00375(gptr<void>{child}, x, y);
        return;
    }
    const uint32_t panel = load<uint32_t>(list + 0x44u);
    const uint32_t indexWord = frame.addr() + 0x100u;
    store<uint32_t>(indexWord, 0u);
    const uint32_t pitch = load<uint32_t>(list + 0x2cu);
    if (panel != 0u)
    {
        const uint32_t end = load<uint32_t>(list + 8u);
        const uint32_t begin = load<uint32_t>(list + 4u);
        const uint32_t nameWidth = load<uint32_t>(list + 0x20u);
        const uint32_t cell = load<uint32_t>(list + 0x28u);
        const uint32_t count = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2);
        ::ga2::call<void(int32_t, int32_t, int32_t, int32_t, uint32_t)>(
            panel, static_cast<int32_t>(static_cast<uint32_t>(x) - 8u),
            static_cast<int32_t>(static_cast<uint32_t>(y) - 2u),
            static_cast<int32_t>((nameWidth + 0x12u) * cell + 0x10u), static_cast<int32_t>(pitch * count + 4u),
            0x60000000u);
    }

    uint32_t entry = load<uint32_t>(list + 4u);
    uint32_t end = load<uint32_t>(list + 8u);
    uint64_t line = y;
    while (entry != end)
    {
        const uint32_t selected = load<uint32_t>(list + 0x10u);
        const uint32_t index = load<uint32_t>(indexWord);
        const uint32_t item = load<uint32_t>(entry);
        const uint32_t mark = index == selected ? kData_Str_ListMarkSelected_t217 : kData_Str_ListMarkOther_t217;
        const uint32_t type = load<uint32_t>(item);
        if (type < 5u)
        {
            const uint32_t buffer = frame.addr();
            switch (type)
            {
            case 0:
            {
                const uint32_t on = load<uint32_t>(item + 8u);
                const uint32_t width = load<uint32_t>(list + 0x20u);
                const uint32_t name = load<uint32_t>(item + 4u);
                sprint217(buffer, kData_Str_ListFmtText_t217, sx217(mark), sx217(width), sx217(name),
                          sx217(on != 0u ? kData_Str_ListOn_t217 : kData_Str_ListOff_t217));
                break;
            }
            case 1:
            {
                const uint32_t table = load<uint32_t>(item + 0x28u);
                if (table != 0u)
                {
                    const uint32_t value = load<uint32_t>(item + 8u);
                    const uint32_t name = load<uint32_t>(item + 4u);
                    const uint32_t width = load<uint32_t>(list + 0x20u);
                    const uint32_t text = load<uint32_t>((value << 2) + table);
                    sprint217(buffer, kData_Str_ListFmtText_t217, sx217(mark), sx217(width), sx217(name), sx217(text));
                }
                else
                {
                    const uint32_t value = load<uint32_t>(item + 8u);
                    const uint32_t width = load<uint32_t>(list + 0x20u);
                    const uint32_t name = load<uint32_t>(item + 4u);
                    sprint217(buffer, kData_Str_ListFmtInt_t217, sx217(mark), sx217(width), sx217(name), sx217(value));
                }
                break;
            }
            case 2:
            {
                const float value = load<float>(item + 8u);
                const uint32_t name = load<uint32_t>(item + 4u);
                const uint32_t width = load<uint32_t>(list + 0x20u);
                const uint64_t wide = Libgcc_extendsfdf2(value);
                sprint217(buffer, kData_Str_ListFmtFloat_t217, sx217(mark), sx217(width), sx217(name), wide);
                break;
            }
            default:
            {
                const uint32_t name = load<uint32_t>(item + 4u);
                const uint32_t width = load<uint32_t>(list + 0x20u);
                sprint217(buffer, kData_Str_ListFmtName_t217, sx217(mark), sx217(width), sx217(name), 0u);
                break;
            }
            }
            const uint32_t draw = load<uint32_t>(list + 0x40u);
            ::ga2::call<void(uint64_t, uint64_t, gptr<const char>)>(draw, x, line, gptr<const char>{buffer});
            end = load<uint32_t>(list + 8u);
        }
        entry += 4u;
        line = sx217(static_cast<uint32_t>(line) + pitch);
        store<uint32_t>(indexWord, load<uint32_t>(indexWord) + 1u);
    }
}
GA2_END_DISC_NS
