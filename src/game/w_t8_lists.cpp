// Slot index lists of the game proper (wave t8). Four functions that run the same loop over the table of slot records at +0x178
// (the pointers of the game's slots; count word at +0x308 on eigou-1, +0x2b8 on mugen-1 / eigou-2) for three groups: each group
// collects, as bytes, the indices j of the records that are non-empty, have their check word set and are marked in a flag
// table of the object, and ends the list with -1 (a -1 byte is stored first and the terminator goes one byte after the byte that follows the last entry). Plus the
// count of the active slots. Families: A = zettai + mugen-2, B = mugen-1 + eigou-2, C = eigou-1; these exist on B and C only
// (C07292 / C07293 on B, C01650 / C01651 / C01655 on C, C01655 also on B).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t3.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // The loop of the four list builders. base: first byte of the group-0 list (the group's list is stride bytes further),
    // flags: the flag table word of group g, record k is field(self, flags + 4 * (3 * g + k)); the original keeps the three
    // groups in registers (stride, 3 * g).
    inline void buildLists(gptr<void> self, uint32_t base, uint32_t stride, uint32_t countOff, uint32_t checkOff, uint32_t flags)
    {
        for (uint32_t g = 0; g < 3u; ++g)
        {
            const uint32_t list = base + stride * g;
            field<uint8_t>(self, list) = 0xFF;
            int32_t j = 0;
            uint32_t n = 0;
            int32_t count = field<int32_t>(self, countOff);
            if (count >= 0)
            {
                uint32_t out = list;
                const uint32_t tab = self.addr + 0x178u;
                uint32_t p = tab;
                do
                {
                    const uint32_t rec = field<uint32_t>(gptr<void>(p), 0);
                    p += 4u;
                    if (rec != 0u && field<uint32_t>(gptr<void>(rec), checkOff) != 0u)
                    {
                        const uint32_t k = field<uint32_t>(gptr<void>(rec), 0x174);
                        if (field<uint32_t>(self, (3u * g + k) * 4u + flags) != 0u)
                        {
                            field<uint8_t>(self, out) = static_cast<uint8_t>(j);
                            out += 1u;
                            n += 1u;
                            count = field<int32_t>(self, countOff);
                        }
                    }
                    j = j + 1;
                } while (!(count < j));
            }
            field<uint8_t>(self, list + 1u + n) = 0xFF;
        }
    }
}

// orig eigou-1 0x0016ec88; cluster 1650
// Builds the three index lists (byte lists of stride 0x64 at +0x7d8, flags at +0x76c) from the slot table (count +0x308, check +0x3ec).
void Game_BuildSlotIndexLists7D8(gptr<void> self)
{
    buildLists(self, 0x7D8u, 0x64u, 0x308u, 0x3ECu, 0x76Cu);
}

// orig eigou-1 0x0016ed88; cluster 1651
// The same with the lists at +0x904 and the flags at +0x7b4.
void Game_BuildSlotIndexLists904(gptr<void> self)
{
    buildLists(self, 0x904u, 0x64u, 0x308u, 0x3ECu, 0x7B4u);
}

// orig mugen-1 0x0016c168, eigou-2 0x0016cc88; cluster 7292
// The lists of stride 0x50 at +0x714, flags at +0x6a8, count +0x2b8, check +0x3bc.
void Game_BuildSlotIndexLists714(gptr<void> self)
{
    buildLists(self, 0x714u, 0x50u, 0x2B8u, 0x3BCu, 0x6A8u);
}

// orig mugen-1 0x0016c250, eigou-2 0x0016cd70; cluster 7293
// The lists of stride 0x50 at +0x804, flags at +0x6f0 (self + 0x6f0 + 4 * (3 * group + the record's word +0x174)),
// count +0x2b8, check +0x3bc.
void Game_BuildSlotIndexLists804(gptr<void> self)
{
    buildLists(self, 0x804u, 0x50u, 0x2B8u, 0x3BCu, 0x6F0u);
}

// orig mugen-1 0x0016d060, eigou-1 0x0016fe68, eigou-2 0x0016db80; cluster 1655
// Counts the slot records among the first 80 (100 on eigou-1) pointers at +0x178 of the game object (global pointer
// kData_GamePtr_2cca6c) that are non-empty, have their check word (+0x3bc, +0x3ec on eigou-1) set, a positive word at +0x204
// (+0x208 on eigou-1) and a non-zero flag word in the table of self (self + 8 + 0x6a0 + 4 * the record's word +0x174; +0xc and +0x760 on eigou-1).
int32_t Game_CountActiveSlots(gptr<void> self)
{
#if GA2_FAMILY_IS(C)
    constexpr uint32_t kBase = 0xC + 0x760, kCheck = 0x3EC, kPos = 0x208;
    constexpr int32_t kLast = 0x63;
#else
    constexpr uint32_t kBase = 0x8 + 0x6A0, kCheck = 0x3BC, kPos = 0x204;
    constexpr int32_t kLast = 0x4F;
#endif
    const gptr<void> game(at<uint32_t>(kData_GamePtr_2cca6c));
    int32_t result = 0;
    int32_t left = kLast;
    uint32_t p = game.addr + 0x178u;
    do
    {
        const uint32_t rec = field<uint32_t>(gptr<void>(p), 0);
        p += 4u;
        if (rec != 0u && field<uint32_t>(gptr<void>(rec), kCheck) != 0u && field<int32_t>(gptr<void>(rec), kPos) > 0)
        {
            const uint32_t k = field<uint32_t>(gptr<void>(rec), 0x174);
            if (field<uint32_t>(self, k * 4u + kBase) != 0u)
                result = result + 1;
        }
        left = left - 1;
    } while (left >= 0);
    return result;
}
GA2_END_DISC_NS
