// Wave t35, game: slot list selection with colour marks (cluster C03192).
#include "ga2gen.h"

#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001e0de0, eigou-1 0x001ead08, eigou-2 0x001e19c0; cluster C03192
// descriptive name: rebuilds the lists of usable entries of four groups (entry words from self + 0x78 + 0x20 * k, 0x27 per
// group, counts at +0x13f8: an entry counts when its object has the word at +0x180 (+0x184 eigou-1), the word at +0x3bc (+0x3ec)
// and a positive word at +0x204 (+0x208); the entry index goes to the list at +0x1408 + 4 * (0x27 * group + n), the number of
// them to +0x1678 + 4 * group), then moves the current group (+0x1688) on to the next with entries, clamps the word at +0x74
// to that group's count - 1 and finds the next (+0x168c) and previous (+0x1690) group with entries (both -1 when there is
// only one). Finally both marks (the Cg objects at +0x60 and +0x64 of the manager at +0x48) are shown (Cg_SetVisible) and coloured
// (Cg_SetColor) by the previous (first mark) and next (second mark) group number: 0 and 3 blue (0, 0, 0xff, 0xff; green
// on eigou-1 for 3), 1 red, 2 yellow, anything else (0, 0, 0, 0).
void Game_UpdateGroupMarks_C03192(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffA = 0x184u, kOffB = 0x3ecu, kOffC = 0x208u;
#else
    constexpr uint32_t kOffA = 0x180u, kOffB = 0x3bcu, kOffC = 0x204u;
#endif
    const uint32_t base = self.addr + 8u;
    for (int32_t group = 0; group < 4; ++group)
    {
        const uint32_t count = base + 0x13f0u + static_cast<uint32_t>(group) * 4u;
        const uint32_t counter = base + 0x1670u + static_cast<uint32_t>(group) * 4u;
        at<uint32_t>(counter) = 0u;
        if (!(at<int32_t>(count) > 0))
            continue;
        const uint32_t firstSlot = static_cast<uint32_t>(group) * 0x27u;
        for (int32_t j = 0; j < at<int32_t>(count); ++j)
        {
            const gptr<void> object(at<uint32_t>(base + firstSlot * 0x20u + 0x70u + static_cast<uint32_t>(j) * 0x20u));
            if (field<uint32_t>(object, kOffA) != 0u && object.addr != 0u && field<uint32_t>(object, kOffB) != 0u &&
                field<int32_t>(object, kOffC) > 0)
            {
                at<uint32_t>(base + 0x1400u + (firstSlot + at<uint32_t>(counter)) * 4u) = static_cast<uint32_t>(j);
                at<uint32_t>(counter) = at<uint32_t>(counter) + 1u;
            }
        }
    }
    auto counterOf = [&](int32_t group) { return at<int32_t>(base + 0x1670u + static_cast<uint32_t>(group) * 4u); };
    // the signed remainder by four as the compiler emits it (x < 0 uses x + 3)
    auto mod4 = [](int32_t x) { return x - ((((x < 0) ? x + 3 : x) >> 2) << 2); };
    int32_t current = field<int32_t>(self, 0x1688);
    while (counterOf(current) == 0)
    {
        current = mod4(current + 1);
        field<int32_t>(self, 0x1688) = current;
    }
    const int32_t cur = current;
    if (!(field<int32_t>(self, 0x74) < counterOf(cur)))
        field<int32_t>(self, 0x74) = counterOf(cur) - 1;
    field<int32_t>(self, 0x1690) = cur;
    field<int32_t>(self, 0x168c) = cur;
    int32_t next;
    do
    {
        next = mod4(field<int32_t>(self, 0x168c) + 1);
        field<int32_t>(self, 0x168c) = next;
    } while (counterOf(next) == 0);
    if (cur == next)
    {
        field<int32_t>(self, 0x168c) = -1;
        field<int32_t>(self, 0x1690) = -1;
    }
    else
    {
        int32_t prev;
        do
        {
            prev = mod4(field<int32_t>(self, 0x1690) + 3);
            field<int32_t>(self, 0x1690) = prev;
        } while (counterOf(prev) == 0);
    }
    for (int32_t k = 0; k < 2; ++k)
    {
        const gptr<void> manager(field<uint32_t>(self, 0x48));
        const gptr<void> mark(field<uint32_t>(self, 0x60u + static_cast<uint32_t>(k) * 4u));
        Cg_SetVisible(manager, mark, 1);
        const int32_t sel = k == 0 ? field<int32_t>(self, 0x1690) : field<int32_t>(self, 0x168c);
        uint32_t a = 0u, b = 0u, c = 0u, d = 0u;
        switch (sel)
        {
        case 0:
#if GA2_DISC_IS(EIGOU_1)
            c = 0xffu;
            d = 0xffu;
            break;
        case 3:
            b = 0xffu;
            d = 0xffu;
            break;
#else
        case 3:
            c = 0xffu;
            d = 0xffu;
            break;
#endif
        case 1:
            a = 0xffu;
            d = 0xffu;
            break;
        case 2:
            a = 0xffu;
            b = 0xffu;
            d = 0xffu;
            break;
        default:
            break;
        }
        Cg_SetColor(manager, mark, a, b, c, d);
    }
}
#endif
GA2_END_DISC_NS
