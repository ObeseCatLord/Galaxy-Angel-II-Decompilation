// t196: the slot panels of an object with rows of N columns of two entries: the slide in / out step, the release of
// every panel and the promotion of the waiting panels.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kColumns196 = 3u, kOuter196 = 3u, kWaiting196 = 0x18u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kColumns196 = 4u, kOuter196 = 4u, kWaiting196 = 0x20u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kColumns196 = 3u, kOuter196 = 3u, kWaiting196 = 0x18u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kColumns196 = 6u, kOuter196 = 5u, kWaiting196 = 0x30u;
#else
    constexpr uint32_t kColumns196 = 4u, kOuter196 = 4u, kWaiting196 = 0x20u;
#endif

    // The panel record: +4 the list it hangs in, +0x10 and +0x14 two panel objects, +0x18 its node.
    void releasePanel196(uint32_t panel)
    {
        const uint32_t first = load<uint32_t>(panel + 0x10u);
        if (first != 0u)
            Game_DestroyPanel_C03311(gptr<void>(first), 3u);
        const uint32_t second = load<uint32_t>(panel + 0x14u);
        if (second != 0u)
            Game_DestroyPanel_C03311(gptr<void>(second), 3u);
        store<uint32_t>(panel + 0x18u, 0u);
        store<uint32_t>(panel + 0x10u, 0u);
        store<uint32_t>(panel + 0x14u, 0u);
        AxlFixedMemPool_Free(gptr<void>(kData_Pool_SlotPanel_t196), gptr<void>(panel));
    }
}

// orig zettai 0x001d6ae0, mugen-1 0x001ef100, mugen-2 0x001d8588, eigou-1 0x001f91b8, eigou-2 0x001efce0; cluster C03416
// Releases every panel of the two blocks at +0x50 (per disc N columns of two pointers each, the second of a pair last):
// its node, its two objects and the record itself; the slot is cleared. Frame 0x50.
void Game_ReleaseSlotPanels_C03416(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x40u, w114::kRa);
    for (uint32_t row = 0u; row < 2u; ++row)
    {
        for (uint32_t column = 0u; column < kColumns196; ++column)
        {
            uint32_t slot = self.addr + row * (kColumns196 * 8u) + column * 8u + 0x50u;
            for (int32_t entry = 1; entry >= 0; --entry, slot += 4u)
            {
                const uint32_t panel = load<uint32_t>(slot);
                if (panel == 0u)
                    continue;
                const uint32_t node = load<uint32_t>(panel + 0x18u);
                if (node != 0u)
                    Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(panel + 4u)), gptr<void>(node));
                releasePanel196(panel);
                store<uint32_t>(slot, 0u);
            }
        }
    }
}

// orig zettai 0x001d7628, mugen-1 0x001efbb8, mugen-2 0x001d90d0, eigou-1 0x001f9cd8, eigou-2 0x001f0798; cluster C03422
// For every slot: releases the panel in the upper table (the slot's offset is per disc), then moves the waiting panel of
// the lower table (+0x50) up: its node is re-sorted 0x258 lower, unless its key is below 0x44c. Frame 0x40.
void Game_PromoteWaitingPanels_C03422(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, 16u + i);
    w114::save(frame, 0x30u, w114::kRa);
    for (uint32_t outer = 0u; outer < kOuter196; ++outer)
    {
        uint32_t slot = self.addr + outer * 8u + 0x50u;
        for (uint32_t entry = 0u; entry < 2u; ++entry, slot += 4u)
        {
            const uint32_t upper = load<uint32_t>(slot + kWaiting196);
            if (upper != 0u)
            {
                const uint32_t node = load<uint32_t>(upper + 0x18u);
                if (node != 0u)
                    Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(upper + 4u)), gptr<void>(node));
                releasePanel196(upper);
                store<uint32_t>(slot + kWaiting196, 0u);
            }
            const uint32_t panel = load<uint32_t>(slot);
            if (panel == 0u)
                continue;
            store<uint32_t>(slot + kWaiting196, panel);
            const uint32_t node = load<uint32_t>(panel + 0x18u);
            const uint32_t key = Cg_GetWord0C(gptr<void>(load<uint32_t>(panel + 4u)), gptr<void>(node));
            const uint64_t wide = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(key)));
            if (wide >= 0x44cu)
                (void)Common_ReinsertSortedNodeIfAny(gptr<void>(load<uint32_t>(panel + 4u)),
                                                     gptr<void>(load<uint32_t>(panel + 0x18u)), key - 0x258u, 0u);
            store<uint32_t>(slot, 0u);
        }
    }
}

// orig zettai 0x001d6560, mugen-1 0x001ee828, mugen-2 0x001d8008, eigou-1 0x001f8968, eigou-2 0x001ef408; cluster C03410
// The panel's step: the closing timer of the old object (+0x14), then by the flag word the fade (in, or out to 0) and
// the slide from (+0x50, +0x54) to (+0x2c, +0x30) over the duration, along curve +0x40; when both are done the flags are
// cleared. Ends with the sub-animation and the steps of the two objects. eigou-1 has one more word at +0x0c whose bit 25
// clamps the fade at 0.7; its fields from +0x38 on lie 4 higher. Frame 0x30.
void Game_StepSlidingPanel_C03410(gptr<void> self, float delta)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShift = 4u;
#else
    constexpr uint32_t kShift = 0u;
#endif
    const uint32_t at = self.addr;
    const uint32_t kClose = at + 0x38u + kShift, kFlags = at + 0x3cu + kShift;
    const auto real = [](uint32_t address) { return load<float>(address); };

    const uint32_t old = load<uint32_t>(at + 0x14u);
    if (old != 0u)
    {
        const float time = real(kClose) + ::ga2::fdivS(delta, real(at + 0x4cu + kShift));
        store<float>(kClose, time);
        if (1.0f <= time)
        {
            store<float>(kClose, 1.0f);
            Game_DestroyPanel_C03311(gptr<void>(old), 3u);
            store<uint32_t>(at + 0x14u, 0u);
        }
    }

    const uint32_t flags = load<uint32_t>(kFlags);
    if ((flags & 3u) != 0u)
    {
        bool faded = false, arrived = false;
        if ((flags & 1u) == 0u)
            faded = true;
        else if ((load<uint32_t>(at) & 2u) != 0u)
        {
            const float step = ::ga2::fdivS(delta, real(at + 0x48u + kShift));
            const float alpha = real(at + 0x34u) + step;
#if GA2_DISC_IS(EIGOU_1)
            const bool limited = (load<uint32_t>(at + 0xcu) & 0x02000000u) != 0u;
            store<float>(at + 0x34u, alpha);
            constexpr float kLimit = 0.7f; // 0x3f333333
            if (limited && kLimit <= alpha)
            {
                store<float>(at + 0x34u, kLimit);
                faded = true;
            }
            else if (1.0f <= real(at + 0x34u))
            {
                store<float>(at + 0x34u, 1.0f);
                faded = true;
            }
#else
            store<float>(at + 0x34u, alpha);
            if (1.0f <= alpha)
            {
                store<float>(at + 0x34u, 1.0f);
                faded = true;
            }
#endif
        }
        else
        {
            const float step = ::ga2::fdivS(delta, real(at + 0x48u + kShift));
            const float alpha = real(at + 0x34u) - step;
            store<float>(at + 0x34u, alpha);
            if (alpha <= 0.0f)
            {
                store<float>(at + 0x34u, 0.0f);
                faded = true;
            }
        }

        if ((flags & 2u) == 0u)
            arrived = true;
        else
        {
            const float elapsed = real(at + 0x58u + kShift) + delta;
            const float duration = real(at + 0x44u + kShift);
            store<float>(at + 0x58u + kShift, elapsed);
            if (duration <= elapsed)
            {
                const float x = real(at + 0x2cu);
                arrived = true;
                const float y = real(at + 0x30u);
                store<float>(at + 0x1cu, x);
                store<float>(at + 0x20u, y);
            }
            else
            {
                const float ratio = Cg_SampleCurve(::ga2::fdivS(elapsed, duration),
                                                   load<int32_t>(at + 0x40u + kShift));
                float x = real(at + 0x2cu);
                const float fromX = real(at + 0x50u + kShift);
                const float fromY = real(at + 0x54u + kShift);
                float y = real(at + 0x30u);
                x = x - fromX;
                y = y - fromY;
                x = x * ratio;
                y = y * ratio;
                store<float>(at + 0x1cu, fromX + x);
                store<float>(at + 0x20u, fromY + y);
            }
        }
        if (load<uint32_t>(at + 0x14u) != 0u && (load<uint32_t>(at) & 2u) == 0u)
            arrived = false;
        if (faded && arrived)
        {
            const uint32_t state = load<uint32_t>(at);
            if ((state & 2u) == 0u)
                store<uint32_t>(at, state & 0xfffffffeu);
            store<uint32_t>(kFlags, 0u);
        }
    }

    {
        // the gap step's callees move the pc; C03414 also takes `self` from a0 (daddu a0, s0)
        const uint32_t pc = ::ga2::g_env.ctx->pc;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_StepSlotGapTimer_C07206(delta, self);
#else
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[4],
                                 static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(at))));
        Game_UpdateSlotGapAnimation_C03414(self, delta);
#endif
        ::ga2::g_env.ctx->pc = pc;
    }
    const uint32_t first = load<uint32_t>(at + 0x10u);
    if (first != 0u)
        Game_StepTwoTimersAndCounter(gptr<void>(first), delta);
    const uint32_t second = load<uint32_t>(at + 0x14u);
    if (second != 0u)
        Game_StepTwoTimersAndCounter(gptr<void>(second), delta);
}
GA2_END_DISC_NS
