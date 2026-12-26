// C02656: dispatch cockpit state changes and advance the pending transition timer.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
namespace
{
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
constexpr uint32_t gameRoots[]{0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
constexpr uint32_t managerSlots[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
struct F20Restore
{
    uint32_t address;
    ~F20Restore()
    {
        ::ga2::g_env.ctx->f[20] = load<float>(address);
    }
};
} // namespace
// orig zettai 0x1a6db8, mugen-1 0x1b4710, mugen-2 0x1a8858, eigou-1 0x1ba1c8, eigou-2 0x1b52a8; cluster C02656
// Dispatch cockpit state transitions and maintain the five-second pending timer.
void C02656(gptr<void> self, float dt)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0, w114::kS0);
    w114::save(frame, 8, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, w114::kRa);
    constexpr uint32_t f20 = 0x38u;
#else
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0, w114::kS0);
    w114::save(frame, 8, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, w114::kRa);
    constexpr uint32_t f20 = 0x40u;
#endif
    store<float>(frame.addr() + f20, ::ga2::g_env.ctx->f[20]);
    F20Restore restore{frame.addr() + f20};
    ::ga2::g_env.ctx->f[20] = dt;
    const uint32_t s = self.addr;
    if (load<uint32_t>(s + 4u) != 0u)
        return;
    auto root = [] { return load<uint32_t>(gameRoots[GA2_DISC]); };
#if GA2_FAMILY_IS(A)
    constexpr uint32_t index = 0x544, active = 0x7c8, enabled = 0x5f8, state = 0x5ec;
    constexpr uint32_t type = 0x168, first = 0x1cc, second = 0x1d0, toggle = 0x9b4, reset = 0x994,
                       liveWord = 0x364;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t index = 0x5fc, active = 0xe6c, enabled = 0xb90, state = 0x720, mode = 0xd78;
    constexpr uint32_t type = 0x170, first = 0x200, second = 0x208, toggle = 0xba4, reset = 0xb74,
                       liveWord = 0x3ec;
#else
    constexpr uint32_t index = 0x554, active = 0xc80, enabled = 0xa84, state = 0x648, mode = 0xc78;
    constexpr uint32_t type = 0x170, first = 0x200, second = 0x204, toggle = 0xaa4, reset = 0xa74,
                       liveWord = 0x3bc;
#endif
    auto table = [](uint32_t game, int32_t idx) {
#if GA2_FAMILY_IS(B)
        return Game_GetTableWord178(gptr<void>(game), idx);
#else
        return Game_GetTableWord174(gptr<void>(game), idx);
#endif
    };
    const uint32_t game = root();
    const uint32_t record = table(game, load<int32_t>(game + index));
    const gptr<void> current(record);
    uint32_t bank = load<uint32_t>(managerSlots[GA2_DISC]);
    if (!bank)
    {
        bank = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(bank));
        store<uint32_t>(managerSlots[GA2_DISC], bank);
    }
    const auto children = Common_ElementAddr50(gptr<void>(bank), 0);
    auto keyIndex = [&](int32_t key) { return Game_GetIndexIfWord71C(gptr<void>(root()), key); };
    auto dispatch = [&](int32_t key) { return Common_DispatchKeyToObjects_C00361(children, keyIndex(key)); };
    if (dispatch(0x16) && load<uint32_t>(root() + active))
    {
#if GA2_FAMILY_IS(A)
        Game_UpdateModelVoice_C06833(gptr<void>(0x39u), 0u);
#else
        Game_UpdateVoiceReference_C01873(gptr<void>(0x39u), 0u);
#endif
        Game_SetWordMember_C01697(gptr<void>(root()), 0u);
    }
    // The disabled branch skips both the state handlers and the toggle.
    if (load<uint32_t>(root() + enabled))
    {
#if GA2_FAMILY_IS(A)
        if (load<uint32_t>(record + state) == 9u)
        {
            const bool reversed = load<uint32_t>(record + 0xab0u) != 0;
            if (dispatch(0x1f))
            {
                if (reversed)
                    Game_IncrementCounterUnlessFive_C06869(current);
                else
                    C02000(current);
            }
            if (dispatch(0x20))
            {
                if (reversed)
                    C02000(current);
                else
                    Game_IncrementCounterUnlessFive_C06869(current);
            }
        }
        else
            (void)Game_SetWordAB4ToOne_C06868(current);
        const uint32_t owner = root();
        const uint8_t selector = load<uint8_t>(owner + 0x166);
        const uint32_t word = load<uint32_t>(owner + 0x164);
        const bool blocked = selector == 1 || (selector == 4 && (word & 0xff00u) == 0x100u);
#else
        if (load<uint32_t>(record + state) == 9u)
        {
            auto ask = [&](int32_t key) { return Common_AnyChildVfn08ByIndex_C00360(children, keyIndex(key)); };
            const bool alternate = load<uint32_t>(record + mode) != 0;
            if (ask(0x20))
            {
                if (alternate)
                    Game_CopyFloatPair_C01999(current);
                else
                    C02000(current);
            }
            else if (ask(0x21))
            {
                if (alternate)
                    C02000(current);
                else
                    Game_CopyFloatPair_C01999(current);
            }
            else
                Game_CopyFloatPair_C01998(current);
        }
        else
            Game_CopyFloatPair_C01998(current);
        const bool blocked = false;
#endif
        if (!blocked && load<uint32_t>(record + type) != 3u &&
            load<uint32_t>(record + second) != load<uint32_t>(record + first) && dispatch(0x18))
        {
            const uint32_t flag = record + toggle;
            const bool turnOn = load<uint32_t>(flag) == 0;
            store<uint32_t>(flag, turnOn);
            if (!turnOn)
                store<uint32_t>(record + reset, 0u);
            else
            {
                const bool live = table(root(), 3) != 0 && load<uint32_t>(table(root(), 3) + liveWord) != 0 &&
                                  load<int32_t>(table(root(), 3) + second) > 0;
                if (!live)
                {
                    store<uint32_t>(flag, 0u);
                    store<uint32_t>(record + reset, 0u);
                }
                if (load<uint32_t>(s + 0xc))
                {
                    if (live)
                        C01943(current);
#if GA2_FAMILY_IS(A)
                    else
                        Game_ClaimCurrentSceneRecord_C06848(current, 0x21u);
#else
                    else
                        C01941(current, 0x21u);
#endif
                    store<uint32_t>(s + 0xc, 0u);
                }
            }
        }
    }
    if (!load<uint32_t>(s + 0xc))
    {
        const float elapsed = load<float>(s + 8u) + dt;
        store<float>(s + 8u, elapsed);
        if (elapsed >= 5.f)
        {
            store<float>(s + 8u, 0.f);
            store<uint32_t>(s + 0xc, 1u);
        }
    }
    if (dispatch(7))
    {
        const auto owner = gptr<void>(root());
        if (load<uint32_t>(owner.addr + enabled))
            (void)Game_SetFlag4AndRunHandlers_C01711(owner);
        else
            (void)Game_ClearFlag4AndRunHandlers_C01712(owner);
    }
}
GA2_END_DISC_NS
