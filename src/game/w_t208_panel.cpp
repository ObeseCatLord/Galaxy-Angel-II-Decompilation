// orig zettai 0x174c18, mugen-1 0x17f7c8, mugen-2 0x1766b8, eigou-1 0x1836a8, eigou-2 0x1802e8; cluster C01976
// The per frame update of a panel with two CG lists: builds its model on the first call, pulses the colour of the second
// list with the game's phase, and every three seconds moves a row of the table's counters a tenth of their limit up.
#include "ga2gen.h"

#include "common/w_t208_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    using w208::pick;
    constexpr uint32_t kBuild = pick(0xaecu, 0xcbcu, 0xaecu, 0xdbcu, 0xcbcu);
    constexpr uint32_t kListA = pick(0xaf0u, 0xcc0u, 0xaf0u, 0xdc0u, 0xcc0u);
    constexpr uint32_t kListB = pick(0xb14u, 0xce4u, 0xb14u, 0xde4u, 0xce4u);
    constexpr uint32_t kMode = pick(0x16cu, 0x170u, 0x16cu, 0x170u, 0x170u);
    constexpr uint32_t kTimer = pick(0xae8u, 0xcb8u, 0xae8u, 0xdb8u, 0xcb8u);
    constexpr uint32_t kStep = pick(0xb38u, 0xd08u, 0xb38u, 0xe08u, 0xd08u);
    constexpr uint32_t kPhase = pick(0x170u, 0x174u, 0x170u, 0x174u, 0x174u);
    constexpr uint32_t kRunning = pick(0x5f8u, 0xa84u, 0x5f8u, 0xb90u, 0xa84u);

    uint32_t entryC01976(uint32_t index)
    {
        const gptr<void> game(w208::lw(kData_GamePtr_t208));
#if GA2_FAMILY_IS(A) || GA2_DISC_IS(EIGOU_1)
        return Game_GetTableWord174(game, static_cast<int32_t>(index));
#else
        return Game_GetTableWord178(game, static_cast<int32_t>(index));
#endif
    }

    // entries 1 .. end - 1: the word at +dest moves up by a tenth of the word at +limit and stops at it
    void stepEntriesC01976(uint32_t dest, uint32_t limit, uint32_t end)
    {
        for (uint32_t i = 1u; i < end; ++i)
        {
            uint32_t word = entryC01976(i) + dest;
            const uint32_t from = entryC01976(i);
            const int32_t tenth = static_cast<int32_t>(w208::lw(from + limit)) / 10;
            w208::sw(word, w208::lw(word) + static_cast<uint32_t>(tenth));
            word = entryC01976(i) + dest;
            const uint32_t check = entryC01976(i);
            const int32_t value = static_cast<int32_t>(w208::lw(word));
            if (static_cast<int32_t>(w208::lw(check + limit)) < value)
            {
                const uint32_t to = entryC01976(i) + dest;
                const uint32_t top = entryC01976(i);
                w208::sw(to, w208::lw(top + limit));
            }
        }
    }
}

// Frame 0x80: the colour +0, the integer part of the phase +0x10, its copy +0x30, s0..s3 +0x40, ra +0x60, f20 +0x68,
// f21 +0x70.
void Game_UpdatePulsingPanel_C01976(gptr<void> self, float elapsed)
{
    ::ga2::GuestFrame frame(0x80u);
    w208::saveRegisters(frame, 4u, 0x60u, 0x40u);
    w208::saveFloats(frame, 2u, 0x68u);
    const uint32_t sp = frame.addr();
    const uint32_t panel = self.addr;
    if (w208::lw(panel + kBuild) != 0u)
    {
        (void)Common_CreateModelObject_C02432(panel);
        w208::sw(panel + kBuild, 0u);
#if GA2_FAMILY_IS(A)
        Game_SetCgListVisibleW458(w208::ptr(panel + kListA), 1);
        Game_SetCgListVisibleW458(w208::ptr(panel + kListB), 1);
#else
        Game_SetCgListVisible(w208::ptr(panel + kListA), 1);
        Game_SetCgListVisible(w208::ptr(panel + kListB), 1);
#endif
        if (w208::lw(panel + kMode) == 4u)
            Game_UpdateSlotObjectsAndQueueTrees_C01669(w208::sx(w208::lw(kData_GamePtr_t208)), 0u);
        if (w208::lw(panel + kBuild) != 0u)
            return;
    }
    const gptr<void> list(panel + kListB);
#if GA2_FAMILY_IS(A)
    (void)Game_GetCgListColorW458(list, gptr<uint8_t>(sp));
#else
    (void)Game_GetCgListColor(list, gptr<uint8_t>(sp));
#endif
    const float twoPi = w208::floatOf(0x40c90fdau);
    const float phase = w208::lf(w208::lw(kData_GamePtr_t208) + kPhase);
    const float turns = ::ga2::fdivS(phase * twoPi, twoPi);
    const float fraction = Libc_modff(turns, gptr<float>(sp + 0x10u));
    float angle = fraction * twoPi;
    if (w208::floatOf(0x40490fdau) < angle)
        angle = angle - twoPi;
    else if (angle <= w208::floatOf(0xc0490fdau))
        angle = angle + twoPi;
    const float wave = Common_LookupTable1024(angle);
    const float level = (wave * 0.5f + 0.5f) * 128.0f + 0.0f;
    ::ga2::store<uint8_t>(sp + 3u, static_cast<uint8_t>(::ga2::cvtWS(level)));
    const uint32_t color = w208::lw(sp);
    w208::sw(sp + 0x30u, color);
#if GA2_FAMILY_IS(A)
    Game_SetCgListColorW458(list, color);
#else
    Game_SetCgListColor(list, color);
#endif
    if (w208::lw(w208::lw(kData_GamePtr_t208) + kRunning) != 0u)
        w208::sf(panel + kTimer, w208::lf(panel + kTimer) + elapsed);
    const uint32_t mode = w208::lw(panel + kMode);
    if (mode != 2u && mode != 3u)
        return;
    if (w208::lw(w208::lw(kData_GamePtr_t208) + kRunning) != 0u)
        w208::sf(panel + kStep, w208::lf(panel + kStep) + elapsed);
    if (!(3.0f <= w208::lf(panel + kStep)))
        return;
    w208::sw(panel + kStep, 0u);
    if (mode == 2u)
        stepEntriesC01976(pick(0x1dcu, 0x210u, 0x1dcu, 0x21cu, 0x210u), pick(0x1d8u, 0x20cu, 0x1d8u, 0x218u, 0x20cu),
                          pick(5u, 7u, 5u, 0xdu, 7u));
    else
        stepEntriesC01976(pick(0x1d0u, 0x204u, 0x1d0u, 0x208u, 0x204u), pick(0x1ccu, 0x200u, 0x1ccu, 0x200u, 0x200u),
                          pick(6u, 8u, 6u, 0xeu, 8u));
}
GA2_END_DISC_NS
