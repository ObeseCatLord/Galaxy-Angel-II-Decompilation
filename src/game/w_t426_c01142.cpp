// orig zettai 0x144698, mugen-1 0x147148, mugen-2 0x144fb8, eigou-1 0x147f58, eigou-2 0x147c68; cluster C01142
// COmakeScoreAttackPage vtable slot 2. Handle selection and advance the row windows.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void COmakeScoreAttackPage_vfn_2(float step, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 8u, w114::kS1);
    float &f20 = ::ga2::g_env.ctx->f[20];
    const float saved = f20;
    store<float>(frame.addr() + 0x20u, saved);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    struct RestoreFloat
    {
        float &reg;
        float value;
        ~RestoreFloat() { reg = value; }
    } restore{f20, saved};
    const uint32_t page = self.addr;
    const bool enabled = load<uint32_t>(page + 8u) != 0u;
    f20 = step;

    constexpr uint32_t banks[]{0x2d3be4, 0x2f01e4, 0x2d56e4, 0x2fe2e4, 0x2f12a4};
    constexpr uint32_t scenes[]{0x2d3be8, 0x2f01e8, 0x2d56e8, 0x2fe2e8, 0x2f12a8};
#if GA2_FAMILY_IS(A)
    constexpr uint32_t object = 0x18, selection = 0x3c, count = 0x40;
    constexpr uint32_t position = 0x48, timer = 0x54, rows = 0x58, records = 0x64;
    constexpr uint32_t stride = 0x9c, rowSize = 0x7c, window = 0x60;
    constexpr int32_t copies = 5, clear = 0x14;
    constexpr uint32_t mode = 4;
#else
    constexpr uint32_t object = 0x1c, rowSize = 0x8c, window = 0x70;
    constexpr int32_t copies = 6, clear = 0x18;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selection = 0xdc, count = 0xe0, position = 0xe8, timer = 0xf4;
    constexpr uint32_t rows = 0xf8, records = 0x108, stride = 0xbc, mode = 6;
#else
    constexpr uint32_t selection = 0xbc, count = 0xc0, position = 0xc8, timer = 0xd4;
    constexpr uint32_t rows = 0xd8, records = 0xe8;
    constexpr uint32_t stride = GA2_DISC_IS(MUGEN_1) ? 0xa0 : 0xb8;
    constexpr uint32_t mode = GA2_DISC_IS(MUGEN_1) ? 4 : 3;
#endif
#endif
    const auto active = [&]() {
        return Cg_TestFlag4(gptr<void>(load<uint32_t>(page + 4u)), gptr<void>(load<uint32_t>(page + object)));
    };
    if (enabled)
    {
        const uint32_t slot = banks[GA2_DISC];
        uint32_t bank = load<uint32_t>(slot);
        if (!bank)
        {
            bank = C00059(0xc8u).addr;
            CFramework_Init_C00296(gptr<void>(bank));
            store<uint32_t>(slot, bank);
        }
        const auto children = Common_ElementAddr50(gptr<void>(bank), 0);
        if (active())
        {
            const auto move = [&](uint32_t delta) {
                (void)Common_C00842(0);
                store<uint32_t>(page + selection, load<uint32_t>(page + selection) + delta);
                Game_StepGaugeTarget_C01215(self, 0);
#if GA2_FAMILY_IS(A)
                C06757(self);
#else
                Game_RefreshSceneSelection_C01144(self);
#endif
            };
            if (Common_AnyChildVfn20ByIndex_C00363(children, 1))
            {
                if (load<int32_t>(page + selection) > 0)
                    move(0xffffffffu);
            }
            else if (Common_AnyChildVfn20ByIndex_C00363(children, 2))
            {
                const int32_t next = static_cast<int32_t>(load<uint32_t>(page + selection) + 1u);
                if (next < load<int32_t>(page + count))
                    move(1u);
            }

            const auto record = [&]() {
                return load<uint32_t>(page + records) + load<uint32_t>(page + selection) * stride;
            };
            if (Common_DispatchKeyToObjects_C00361(children, 5))
            {
#if !GA2_FAMILY_IS(A)
                constexpr uint32_t available = GA2_DISC_IS(EIGOU_1) ? 0x14u : 0x10u;
                if (!load<uint32_t>(record() + available))
                    (void)Common_C00842(2);
                else
#endif
                {
                    (void)Common_C00842(1);
                    const uint32_t sceneSlot = scenes[GA2_DISC];
                    uint32_t scene = load<uint32_t>(sceneSlot);
                    if (!scene)
                    {
                        scene = C00059(0x20u).addr;
                        Game_InitGalaxyScene_C00986(gptr<void>(scene));
                        store<uint32_t>(sceneSlot, scene);
                    }
                    const auto words = Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene + 0x1cu)));
                    for (int32_t i = 0; i < copies; ++i)
                        Game_SetWordAt(words, i, load<uint32_t>(record() + 8u));
                    Game_SetWordAt(words, clear, 0u);
#if GA2_DISC_IS(EIGOU_1)
                    Game_SetWordAt(words, 0x31, load<uint32_t>(record() + 0x10u));
#endif
                    const uint32_t entry = record();
                    const uint32_t first = load<uint32_t>(entry);
                    const uint32_t second = load<uint32_t>(entry + 4u);
                    Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(page)),
                        GA2_DISC_IS(EIGOU_1) ? 9u : 0xau, mode, (first << 16) | second);
                }
            }
            else if (Common_DispatchKeyToObjects_C00361(children, 6))
            {
                (void)Common_C00842(5);
                Game_StoreThreeWords_C01224(gptr<void>(load<uint32_t>(page)), 2u, mode, 0u);
            }

            const float time = load<float>(page + timer);
            if (time < 0.25f)
            {
                const float next = time + step;
                store<float>(page + timer, next);
                if (next < 0.25f)
                {
                    const float weight = Cg_SampleCurve(next * 4.0f, 6);
                    const float first = load<float>(page + position + 4u);
                    const float second = load<float>(page + position + 8u);
                    const float a = first * weight;
                    const float b = second * (1.0f - weight);
                    store<float>(page + position, a + b);
                }
                else
                {
                    const float first = load<float>(page + position + 4u);
                    store<float>(page + timer, 0.25f);
                    store<float>(page + position, first);
                }
                Game_LayoutRowSlots_C01220(self);
            }
        }
    }

    if (active())
        return;
    for (int32_t index = 0; index < load<int32_t>(page + count); ++index)
    {
        const uint32_t row = load<uint32_t>(page + rows) + static_cast<uint32_t>(index) * rowSize;
        const float end = load<float>(row + window + 0x18u);
        const float width = load<float>(row + window + 0x10u);
        const float value = load<float>(row + window);
        if (value <= end + width)
        {
            store<float>(row + window, value + step);
            C01138(gptr<void>(row));
        }
    }
}
GA2_END_DISC_NS
