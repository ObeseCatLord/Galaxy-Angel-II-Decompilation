// t216: the step that shows the direction line and the cursor of the battle map. Descriptive name.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/fpu.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig mugen-1 0x001b1df0, eigou-1 0x001b78b8, eigou-2 0x001b2988; cluster C02615
// Keeps the line marker (+0x60) hidden unless the game tables' mode word allows it, the unit of +0x80 is there with its
// +0x3bc word and at least one point, and (eigou-1) the mode's own test passes. Then colours it by whether the cursor
// cell is hit and draws the line to the unit's point, clamped to (-1727, -1807). Frame 0x30: s0..s4 at +0..+0x20,
// ra at +0x28.
void Game_UpdateMapDirectionLine_C02615(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kBusy = 0x4f0u, kMarkerMgr = 0x500u, kStateOwner = 0x5c4u, kReady = 0x3ecu, kPoints = 0x208u;
#else
    constexpr uint32_t kBusy = 0x450u, kMarkerMgr = 0x460u, kStateOwner = 0x524u, kReady = 0x3bcu, kPoints = 0x204u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 5u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t words = object + 0x60u;
    const auto tables = [] { return load<uint32_t>(kData_Ptr_GameTables_t216); };
    const auto hide = [&] {
        const uint32_t game = tables();
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(game + kMarkerMgr)), gptr<void>(load<uint32_t>(words)), 0);
    };
    uint32_t game = tables();
    if (load<uint32_t>(game + kBusy) != 0u)
    {
        hide();
        return;
    }
    const uint32_t mode = load<uint32_t>(load<uint32_t>(game + kStateOwner) + 8u);
    if (mode >= 11u)
        return;
    // the jump table: state 2 (eigou-1: 1 and 2) goes on, the others hide
#if GA2_DISC_IS(EIGOU_1)
    if (mode != 1u && mode != 2u)
#else
    if (mode != 2u)
#endif
    {
        hide();
        return;
    }
#if GA2_FAMILY_IS(B)
    const uint32_t unit = Game_GetTableWord178(gptr<void>(tables()), load<int32_t>(words + 0x20u));
#else
    // eigou-1 calls its own Game_GetTableWord174 (the same word, at +0x178 there)
    const uint32_t unit = Game_GetTableWord174(gptr<void>(tables()), load<int32_t>(words + 0x20u));
#endif
    if (unit == 0u || load<uint32_t>(unit + kReady) == 0u || load<int32_t>(unit + kPoints) <= 0)
    {
        hide();
        return;
    }
#if GA2_DISC_IS(EIGOU_1)
    uint32_t show = 0u;
    const auto state = [&] { return load<uint32_t>(load<uint32_t>(tables() + 0x5c4u) + 8u); };
    const uint32_t other = load<uint32_t>(unit + 0x368u);
    if (state() == 1u && other != 0u && load<uint32_t>(other + 0x3ecu) != 0u && load<int32_t>(other + 0x208u) > 0)
    {
        const uint32_t config = load<uint32_t>(load<uint32_t>(tables() + 0x5c4u) + 0x28u);
        if (load<uint32_t>(other + 0x168u) == load<uint32_t>(config + 0x168u))
            show = load<uint32_t>(unit + 0x354u) != 7u ? 1u : 0u;
    }
    if (state() == 2u)
    {
        if (load<uint32_t>(unit + 0x16cu) == 1u)
            show = 1u;
        else if (other != 0u && load<uint32_t>(other + 0x3ecu) != 0u && load<int32_t>(other + 0x208u) > 0 &&
                 load<uint32_t>(other + 0x16cu) == 1u)
            show = 1u;
    }
    if (show == 0u)
    {
        hide();
        return;
    }
#endif
    game = tables();
    const uint32_t scene = load<uint32_t>(kData_Ptr_SceneRoot_t216);
    const uint32_t index = load<uint32_t>(game + kBusy);
    const uint32_t cell = load<uint32_t>((index << 2) + load<uint32_t>(scene + 0xcu));
    const float px = load<float>(cell);
    const float py = load<float>(cell + 8u);
    if (Game_HitTestGridCellOfWord510(gptr<void>(game), px, py) != 0u)
        Game_SetMapCgColor_C02613(self, load<uint32_t>(words + 0x18u));
    else
        Game_SetMapCgColor_C02613(self, load<uint32_t>(words + 0x1cu));
    float toX = load<float>(unit + 0x1b0u);
    const float leftLimit = -1727.0f;
    if (toX < leftLimit)
        toX = leftLimit;
    float toY = load<float>(unit + 0x1b4u);
    const float topLimit = -1807.0f;
    if (toY < topLimit)
        toY = topLimit;
    Game_UpdateDirectionLineB_C02614(self, 320.0f, 240.0f, toX, toY, -32.0f);
}
#endif
GA2_END_DISC_NS
