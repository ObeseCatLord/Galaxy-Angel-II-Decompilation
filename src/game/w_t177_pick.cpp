// Wave t177, game: after an action, picks which other unit slot the object should switch to. C06859 (zettai, mugen-2) and
// C01962 (mugen-1, eigou-1, eigou-2) share the choice; the gathering of the candidates differs. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t177.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    uint32_t load177(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    int32_t loadS177(uint32_t address) { return ::ga2::load<int32_t>(address); }
    void store177(uint32_t address, uint32_t value) { ::ga2::store<uint32_t>(address, value); }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kActive = 0x364u, kRank = 0x1d0u, kKind = 0x994u, kTarget = 0x2fcu, kPrevious = 0x300u,
                       kSpecial = 0x37u, kLimit = 0x39u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kActive = 0x3ecu, kRank = 0x208u, kKind = 0xb74u, kTarget = 0x360u, kPrevious = 0x364u,
                       kSpecial = 0x41u, kLimit = 0x43u;
#else
    constexpr uint32_t kActive = 0x3bcu, kRank = 0x204u, kKind = 0xa74u, kTarget = 0x340u, kPrevious = 0x344u,
                       kSpecial = 0x37u, kLimit = 0x39u;
#endif

    uint32_t game177() { return load177(kData_GameObjPtr_t177); }
    uint32_t entry177(int32_t index)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1)
        return Game_GetTableWord174(gptr<void>(game177()), index);
#else
        return Game_GetTableWord178(gptr<void>(game177()), index);
#endif
    }
    void redirect177(uint32_t self, int32_t index) { Game_StoreTableWordIfRecordActive(gptr<void>(self), index); }

    bool windowIdle177() { return load177(kData_TextWindowWordA_t177) == load177(kData_TextWindowWordB_t177); }
    void announce177()
    {
        if (windowIdle177())
            Common_AppendFormattedText_C00291(gptr<void>(kData_TextWindow_t177),
                                              gptr<const char>(kData_StrRepairRequest_t177), 0u, 0u, 0u, 0u, 0u, 0u, 0.0f,
                                              0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
    void remember177(uint32_t self) { store177(self + kPrevious, load177(self + kTarget)); }

    // Is the special object's slot 3 usable as a reference (present, active, rank above zero)?
    bool thirdUsable177() { return entry177(3) != 0u && load177(entry177(3) + kActive) != 0u && loadS177(entry177(3) + kRank) > 0; }

    // The choice among the `count` gathered slot numbers at `list`; returns the value left in v0.
    int32_t choose177(uint32_t self, uint32_t list, int32_t count)
    {
        if (count == 0)
            return 0;
        int32_t first = loadS177(list);
        if (count == 1)
        {
            if (load177(self + 0x168u) == kSpecial && thirdUsable177())
            {
                const uint32_t target = load177(entry177(3) + kTarget);
                if (target == entry177(loadS177(list)))
                    return 0;
            }
            redirect177(self, loadS177(list + static_cast<uint32_t>(count - 1) * 4u));
            remember177(self);
            return 1;
        }
        int32_t lowest = first, second = first;
        uint32_t at = list;
        for (int32_t left = count; left > 0; --left, at += 4u)
        {
            const uint32_t current = entry177(lowest);
            const uint32_t other = entry177(loadS177(at));
            const int32_t currentRank = loadS177(current + kRank);
            int32_t pick = lowest;
            if (loadS177(other + kRank) < currentRank)
                pick = loadS177(at);
            const int32_t rank = loadS177(entry177(pick) + kRank);
            if (rank < loadS177(entry177(lowest) + kRank))
            {
                second = lowest;
                lowest = loadS177(at);
            }
            else if (rank == loadS177(entry177(lowest) + kRank))
                second = loadS177(at);
        }
        if (load177(self + 0x168u) == kSpecial && thirdUsable177())
        {
            const uint32_t target = load177(entry177(3) + kTarget);
            redirect177(self, target != entry177(lowest) ? lowest : second);
        }
        else
            redirect177(self, lowest);
        remember177(self);
        return 1;
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00173b18, mugen-2 0x001755b8; cluster C06859
// descriptive name: with the object's number +0x168 equal to 3 and the player's slot (game +0x544) marked +0x9b4 == 1, logs
// "RepairRequestByPlayer" and redirects to that slot. Otherwise gathers the slots 1 .. 0x38 that are active (+0x364) with a
// positive rank (+0x1d0) and kind +0x994 == 1 (skipping those whose entry has range base 10 or 0x32, and slot 0x37 for
// itself; while game +0x54c is set, 0x37 skips the slots up to 0x32 and 3 stops after slot 6), then redirects to the one of
// lowest rank (see the shared choice). Returns 1 when redirected (+0x300 = +0x2fc), else 0. Frame 0x70, list at sp + 0.
int32_t Game_PickRepairSlot_C06859(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x70u);
    const uint32_t list = frame.addr(), object = self.addr;
    w114::save(frame, 0x40, w114::kS4);
    w114::save(frame, 0x50, 22u);
    w114::save(frame, 0x20, w114::kS0);
    w114::save(frame, 0x28, w114::kS1);
    w114::save(frame, 0x30, w114::kS2);
    w114::save(frame, 0x38, w114::kS3);
    w114::save(frame, 0x48, w114::kS5);
    w114::save(frame, 0x58, 23u);
    w114::save(frame, 0x60, 30u);
    w114::save(frame, 0x68, w114::kRa);
    if (load177(object + 0x168u) == 3u)
    {
        const uint32_t player = entry177(loadS177(game177() + 0x544u));
        if (load177(player + 0x9b4u) == 1u)
        {
            announce177();
            redirect177(object, loadS177(game177() + 0x544u));
            remember177(object);
            return 1;
        }
    }
    int32_t count = 0;
    uint32_t slot = list;
    for (int32_t i = 1; i < static_cast<int32_t>(kLimit); ++i)
    {
        if (entry177(i) != 0u && load177(entry177(i) + kActive) != 0u)
        {
            if (Game_RangeBaseOfWord168(gptr<void>(entry177(i))) == 10)
                continue;
            if (Game_RangeBaseOfWord168(gptr<void>(entry177(i))) == 0x32)
                continue;
        }
        const uint32_t number = load177(object + 0x168u);
        const uint32_t game = game177();
        if (number == kSpecial && i == static_cast<int32_t>(kSpecial))
            continue;
        if (load177(game + 0x54cu) != 0u && number == kSpecial && i < 0x33)
            continue;
        if (entry177(i) != 0u && load177(entry177(i) + kActive) != 0u && loadS177(entry177(i) + kRank) > 0 &&
            load177(entry177(i) + kKind) == 1u)
        {
            store177(slot, static_cast<uint32_t>(i));
            slot += 4u;
            ++count;
        }
        if (load177(game177() + 0x54cu) != 0u && load177(object + 0x168u) == 3u && !(i < 6))
            break;
    }
    return choose177(object, list, count);
}
#else
// orig mugen-1 0x0017e6d8, eigou-1 0x00182558, eigou-2 0x0017f1f8; cluster C01962
// descriptive name: when the object's mode +0x170 is 3 and the player's record (C07294 / game +0x554, +0x5fc on eigou-1) is
// active with a positive rank and the flag word (+0xaa4 / +0xba4) equal to 1, logs "RepairRequestByPlayer" and redirects to
// the player's slot. Otherwise gathers the slots 1 .. 0x38 (0x42 on eigou-1) passing C01931 (the object) and C02182 that are
// active, with a positive rank and kind 1 (the special slot 0x37 / 0x41 is skipped for itself), then redirects to the one of
// lowest rank (see the shared choice). Returns 1 when redirected, else 0. Frame 0x80 (0x90 on eigou-1), list at sp + 0.
int32_t Game_PickRepairSlot_C01962(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrame = 0x90u, kSaves = 0x40u, kPlayer = 0x5fcu, kFlag = 0xba4u;
#else
    constexpr uint32_t kFrame = 0x80u, kSaves = 0x30u, kPlayer = 0x554u, kFlag = 0xaa4u;
#endif
    ::ga2::GuestFrame frame(kFrame);
    const uint32_t list = frame.addr(), object = self.addr;
    w114::save(frame, kSaves + 0x18u, w114::kS3);
    w114::save(frame, kSaves + 0x20u, w114::kS4);
    w114::save(frame, kSaves + 0x40u, 30u);
    w114::save(frame, kSaves + 0x00u, w114::kS0);
    w114::save(frame, kSaves + 0x08u, w114::kS1);
    w114::save(frame, kSaves + 0x10u, w114::kS2);
    w114::save(frame, kSaves + 0x28u, w114::kS5);
    w114::save(frame, kSaves + 0x30u, 22u);
    w114::save(frame, kSaves + 0x38u, 23u);
    w114::save(frame, kSaves + 0x48u, w114::kRa);
    uint32_t record = 0u;
    const int32_t player = loadS177(game177() + kPlayer);
    if (player > 0)
        record = entry177(player);
    uint32_t flag = 0u;
    if (record != 0u && load177(record + kActive) != 0u && loadS177(record + kRank) > 0)
        flag = load177(record + kFlag);
    if (load177(object + 0x170u) == 3u && flag == 1u)
    {
        announce177();
        redirect177(object, loadS177(game177() + kPlayer));
        remember177(object);
        return 1;
    }
    int32_t count = 0;
    uint32_t slot = list;
    for (int32_t i = 1; i < static_cast<int32_t>(kLimit); ++i)
    {
        if (Game_IsWord16COneOrConst(gptr<void>(object)) == 0u)
            continue;
        const uint32_t number = load177(object + 0x168u);
        if (number == kSpecial && i == static_cast<int32_t>(kSpecial))
            continue;
        if (Game_IsSlotFlagB(gptr<void>(object), i) == 0)
            continue;
        if (entry177(i) != 0u && load177(entry177(i) + kActive) != 0u && loadS177(entry177(i) + kRank) > 0 &&
            load177(entry177(i) + kKind) == 1u)
        {
            store177(slot, static_cast<uint32_t>(i));
            slot += 4u;
            ++count;
        }
    }
    return choose177(object, list, count);
}
#endif
GA2_END_DISC_NS
