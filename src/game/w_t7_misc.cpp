// Functions of the game proper (wave t7) that walk the object table held by the global holder word (kData_Word_2e8fbc):
// the nearest-to-centre entry search (two copies), the entry counter, the table fill, the selection reset, the dialogue-list
// blend step and the angle step of the Cg list. Names are descriptive (no symbols); every number that differs between the
// discs is taken from that disc's instruction listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t7.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::floatFromBits;

    // The entry search shared by C02560 and C02561: the entry nearest to the point (320, 240) among the entries of the table
    // of the holder object that have the words +0x364 (+0x3bc, +0x3ec) and +0x1d0 (+0x204, +0x208) set and lie within a
    // squared distance below 2304.0; the winner is stored at self + out (word 0 when none).
    void findNearestEntry(gptr<void> self, uint32_t out)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kOffA = 0x364, kOffB = 0x1D0, kOffX = 0x1A0, kOffY = 0x1A4;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffA = 0x3EC, kOffB = 0x208, kOffX = 0x1B0, kOffY = 0x1B4, kOffBound = 0x308;
#else // MUGEN_1, EIGOU_2
        constexpr uint32_t kOffA = 0x3BC, kOffB = 0x204, kOffX = 0x1B0, kOffY = 0x1B4, kOffBound = 0x2B8;
#endif
        float f20 = floatFromBits(0x45100000u); // 2304.0
        field<uint32_t>(self, out) = 0;
        int32_t i = 0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        bool more;
#else
        const int32_t bound = field<int32_t>(gptr<void>(at<uint32_t>(kData_Word_2e8fbc)), kOffBound);
        if (bound < 0)
            return;
        bool more;
#endif
        const float f22 = floatFromBits(0x43A00000u); // 320.0
        const float f21 = floatFromBits(0x43700000u); // 240.0
        do
        {
            const gptr<void> holder(at<uint32_t>(kData_Word_2e8fbc));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t entry = Game_GetTableWord178(holder, i);
#else
            const uint32_t entry = Game_GetTableWord174(holder, i);
#endif
            ++i;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            more = i < 0x50;
#else
            more = !(bound < i);
#endif
            if (entry != 0)
            {
                const gptr<void> e(entry);
                if (field<uint32_t>(e, kOffA) != 0)
                {
                    if (field<int32_t>(e, kOffB) > 0)
                    {
                        float f0 = field<float>(e, kOffX) - f22;
                        f0 = f0 * f0;
                        float f1 = field<float>(e, kOffY) - f21;
                        const float f2 = f1 * f1;
                        f0 = f0 + f2;
                        if (f0 < f20)
                        {
                            field<uint32_t>(self, out) = entry;
                            f20 = f0;
                        }
                    }
                }
            }
        } while (more);
    }
}

// orig zettai 0x0017cf30, mugen-1 0x00187898, mugen-2 0x0017e9d0, eigou-2 0x001883b8; cluster C06880
// Returns at once.
void Game_EmptyFn6880() {}

// orig mugen-1 0x0018eeb8, eigou-1 0x00194518, eigou-2 0x0018fa18; cluster C02209
// Fills a table of 0x100 words: slot = the pointer at self + 4 * idx + 0xa1c (+0xb24 on eigou-1) names the table. Its word 0 is
// cleared; for t = 1 .. count - 1 the word at index kData_Table_2fe718[t] is set to 0x80000060; then, with fill = 0x8016ffff
// (the word at +0x464 (+0x504 on eigou-1) of the holder object when bit 12 of flags is set), for t = count .. 0xff (when
// count < 0x100) the word at index kData_Table_2fe718[t] of the table (the slot read again) is set to fill.
void Game_FillIndexTable(gptr<void> self, int32_t idx, int32_t count, uint32_t flags)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffSlots = 0xB24, kOffFill = 0x504;
#else
    constexpr uint32_t kOffSlots = 0xA1C, kOffFill = 0x464;
#endif
    const uint32_t slot = self.addr + (static_cast<uint32_t>(idx) << 2) + kOffSlots;
    const uint32_t table = at<uint32_t>(slot);
    at<uint32_t>(table) = 0;
    int32_t t = 1;
    if (t < count)
    {
        do
        {
            const uint32_t b = at<uint8_t>(kData_Table_2fe718 + static_cast<uint32_t>(t));
            ++t;
            at<uint32_t>(table + b * 4u) = 0x80000060u;
        } while (t < count);
    }
    uint32_t fill = 0x8016FFFFu;
    if ((flags & 0x1000u) != 0)
        fill = field<uint32_t>(gptr<void>(at<uint32_t>(kData_Word_2e8fbc)), kOffFill);
    if (count < 0x100)
    {
        const uint32_t table2 = at<uint32_t>(slot);
        do
        {
            const uint32_t b = at<uint8_t>(kData_Table_2fe718 + static_cast<uint32_t>(count));
            ++count;
            at<uint32_t>(table2 + b * 4u) = fill;
        } while (count < 0x100);
    }
}

// orig mugen-1 0x001be140, eigou-1 0x001c3c68, eigou-2 0x001becd8; cluster C02788
// The index r = Common_GetIndexedByte2(self, 0) (Common_GetIndexedByte2B on eigou-1); the entry is the table word r of the holder
// object when r >= 0, else the word the index n at +0x554 (+0x5fc on eigou-1) names when n > 0 (0 when not); an entry whose
// word +0x3bc (+0x3ec) is 0 or whose word +0x204 (+0x208) is not positive makes the function seek the stream self to
// Common_GetTableWord(self, 0). Returns 0.
int32_t Game_SeekStreamForEntry(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kOffIndex = 0x5FC, kOffA = 0x3EC, kOffB = 0x208;
    const int32_t r = Common_GetIndexedByte2B(self, 0u);
#else // MUGEN_1, EIGOU_2
    constexpr uint32_t kOffIndex = 0x554, kOffA = 0x3BC, kOffB = 0x204;
    const int32_t r = Common_GetIndexedByte2(self, 0u);
#endif
    const gptr<void> holder(at<uint32_t>(kData_Word_2e8fbc));
    uint32_t entry = 0;
    if (r < 0)
    {
        const int32_t n = field<int32_t>(holder, kOffIndex);
        if (n > 0)
        {
#if GA2_DISC_IS(EIGOU_1)
            entry = Game_GetTableWord174(holder, n);
#else
            entry = Game_GetTableWord178(holder, n);
#endif
        }
    }
    else
    {
#if GA2_DISC_IS(EIGOU_1)
        entry = Game_GetTableWord174(holder, r);
#else
        entry = Game_GetTableWord178(holder, r);
#endif
    }
    if (entry != 0)
    {
        const gptr<void> e(entry);
        if (field<uint32_t>(e, kOffA) == 0 || !(field<int32_t>(e, kOffB) > 0))
        {
            const uint32_t w = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
            Common_SeekStream(gptr<uint32_t>(self.addr), static_cast<int32_t>(w));
        }
    }
    return 0;
}

// orig zettai 0x00162fe8, mugen-2 0x00164a88; cluster C06809
// Counts the entries of the holder object's table (the word at holder + 0x174 + 4 * i, i = 0 .. 79; the holder word is read
// again for every entry) that have the word +0x364 and, by Game_RangeBaseOfWord168: when the word at self + 0x54c is 0 those
// whose value is 10, else those whose value is 0x32 or 0x33 (the second call is made only when the first is not 0x32).
int32_t Game_CountEntriesOfRange(gptr<void> self)
{
    int32_t count = 0;
    int32_t left = 0x4F;
    uint32_t off = 0x170;
    do
    {
        const gptr<void> holder(at<uint32_t>(kData_Word_2e8fbc));
        const uint32_t mode = field<uint32_t>(self, 0x54C);
        const uint32_t entry = field<uint32_t>(holder, off + 4u);
        off += 4u;
        if (mode == 0)
        {
            if (entry != 0 && field<uint32_t>(gptr<void>(entry), 0x364) != 0)
            {
                if (Game_RangeBaseOfWord168(gptr<void>(entry)) == 0xA)
                    count = count + 1;
            }
        }
        else if (entry != 0 && field<uint32_t>(gptr<void>(entry), 0x364) != 0)
        {
            if (Game_RangeBaseOfWord168(gptr<void>(entry)) == 0x32)
                count = count + 1;
            else if (Game_RangeBaseOfWord168(gptr<void>(entry)) == 0x33)
                count = count + 1;
        }
        left = left - 1;
    } while (left >= 0);
    return count;
}

// orig zettai 0x001abf70, mugen-2 0x001ada10; cluster C07028
// The state word of the holder object (Game_GetWord448) selects: 1 or 2: the Cg list at self + 0x60 is hidden; 0: the time at
// +0x84 is cleared and the list hidden; 3: the time += dt, limited to 0.25 (when it reaches it), and the list shown; other
// values: nothing.
void Game_StepCgListByState(gptr<void> self, float dt)
{
    const gptr<void> list(self.addr + 0x60);
    const int32_t state = static_cast<int32_t>(Game_GetWord448(gptr<void>(at<uint32_t>(kData_Word_2e8fbc))));
    if (state == 1)
    {
        Game_SetCgListVisibleW458(list, 0);
        return;
    }
    if (state < 2)
    {
        if (state == 0)
        {
            field<uint32_t>(self, 0x84) = 0;
            Game_SetCgListVisibleW458(list, 0);
        }
        return;
    }
    if (state == 2)
    {
        Game_SetCgListVisibleW458(list, 0);
        return;
    }
    if (state == 3)
    {
        const float quarter = floatFromBits(0x3E800000u);
        float f0 = field<float>(self, 0x84);
        f0 = f0 + dt;
        field<float>(self, 0x84) = f0;
        if (quarter <= f0)
            field<float>(self, 0x84) = quarter;
        Game_SetCgListVisibleW458(list, 1);
    }
}

// orig zettai 0x001a1da8, mugen-1 0x001af678, mugen-2 0x001a3848, eigou-1 0x001b5140, eigou-2 0x001b0210; cluster C02560
// Stores at +0x28 the entry of the holder object's table nearest to the screen centre (320, 240) (see findNearestEntry above);
// 0 when none lies within a squared distance of 2304.0. zettai and mugen-2 walk 0x50 entries (table word +0x174); the others
// the entries 0 .. n (n the holder word +0x2b8, +0x308 on eigou-1; none when negative; table word +0x178, +0x174 on eigou-1).
void Game_FindNearestEntryToCenter(gptr<void> self)
{
    findNearestEntry(self, 0x28);
}

// orig zettai 0x001a1e90, mugen-1 0x001af770, mugen-2 0x001a3930, eigou-1 0x001b5238, eigou-2 0x001b0308; cluster C02561
// The same search as Game_FindNearestEntryToCenter with the result stored at +0x2c.
void Game_FindNearestEntryToCenterB(gptr<void> self)
{
    findNearestEntry(self, 0x2C);
}

// orig zettai 0x001a3498, mugen-1 0x001b0f18, mugen-2 0x001a4f38, eigou-1 0x001b69e0, eigou-2 0x001b1ab0; cluster C02595
// Per-frame update of the Cg list at self + 0x60. While the holder object's state word (Game_GetWord448 on zettai and mugen-2;
// the word at +0x450 on mugen-1 and eigou-2, +0x4f0 on eigou-1) is not 0 the list is hidden. Otherwise: the visibility is set
// from the word +0x84, the entry selected from +0x94, the positions from the floats +0x88 and +0x8c, and the angle +0x90 is
// advanced by dt * pi/2 and wrapped into (-pi, pi] by a fractional part of angle / 2pi (Libc_modff) and the list floats set from
// it. The list functions are the W458 forms on zettai and mugen-2 and the plain ones on the others.
void Game_StepCgListAngle(gptr<void> self, float dt)
{
    const gptr<void> list(self.addr + 0x60);
    const gptr<void> holder(at<uint32_t>(kData_Word_2e8fbc));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t hidden = Game_GetWord448(holder);
#elif GA2_DISC_IS(EIGOU_1)
    const uint32_t hidden = field<uint32_t>(holder, 0x4F0);
#else
    const uint32_t hidden = field<uint32_t>(holder, 0x450);
#endif
    if (hidden != 0)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_SetCgListVisibleW458(list, 0);
#else
        Game_SetCgListVisible(list, 0);
#endif
        return;
    }
    const float twoPi = floatFromBits(0x40C90FDAu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_SetCgListVisibleW458(list, field<int32_t>(self, 0x84));
#else
    Game_SetCgListVisible(list, field<int32_t>(self, 0x84));
#endif
    Game_SelectCgListEntry(list, field<int32_t>(self, 0x94));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_SetCgListPositionsW458(list, field<float>(self, 0x88), field<float>(self, 0x8C));
#else
    Game_SetCgListPositions(list, field<float>(self, 0x88), field<float>(self, 0x8C));
#endif
    const float f0a = dt * floatFromBits(0x3FC90FDAu);
    float f12 = field<float>(self, 0x90) + f0a;
    f12 = ::ga2::fdivS(f12, twoPi);
    ::ga2::GuestFrame frame(0x30); // the original's frame size; the integral part goes to sp + 0
    f12 = Libc_modff(f12, frame.ptr<float>(0)) * twoPi;
    if (floatFromBits(0x40490FDAu) < f12)
    {
        f12 = f12 - twoPi;
    }
    else if (f12 <= floatFromBits(0xC0490FDAu))
    {
        f12 = f12 + twoPi;
    }
    field<float>(self, 0x90) = f12;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    Game_SetCgListFloats54W458(list, f12);
#else
    Game_SetCgListFloats54(list, f12);
#endif
}
GA2_END_DISC_NS
