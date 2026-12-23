// t217: the per-frame step of the map's direction line (C02606), compared over guest memory with the calls of its listing.
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t190.h"
#include "w_t217_support.h"
#include "ga2/bits.h"

#include <cmath>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace t217test;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    namespace
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kScreen = 0x4f0u, kCgAt = 0x500u, kUnitsAt = 0x5c4u, kShown = 0x3ecu, kLife = 0x208u,
                           kLow = 0x360u, kHigh = 0x364u, kGoal = 0x370u, kKind = 0x354u, kMatrixAt = 0x570u,
                           kGridAt = 0x5c0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kScreen = 0x450u, kCgAt = 0x460u, kUnitsAt = 0x524u, kShown = 0x3bcu, kLife = 0x204u,
                           kLow = 0x340u, kHigh = 0x344u, kGoal = 0x350u, kKind = 0x334u, kMatrixAt = 0x4d0u,
                           kGridAt = 0x520u;
#else
        constexpr uint32_t kScreen = 0x450u, kCgAt = 0x460u, kUnitsAt = 0x524u, kShown = 0x3bcu, kLife = 0x204u,
                           kLow = 0x340u, kHigh = 0x344u, kGoal = 0x350u, kKind = 0x334u, kMatrixAt = 0x4d0u,
                           kGridAt = 0x520u;
#endif
        constexpr uint32_t kGame = 0x00600000u, kUnits = 0x00602000u, kUnit = 0x00603000u, kLowUnit = 0x00604000u,
                           kHighUnit = 0x00605000u, kViews = 0x00606000u, kCameraTable = 0x00606100u,
                           kView = 0x00606200u, kSelf = 0x00607000u, kCg = 0x00608000u, kDesc = 0x00609000u,
                           kColors = 0x0060a000u, kGrid = 0x0060b000u, kColumns = 0x0060c000u, kCells = 0x0060d000u,
                           kNode = 0x0060e000u, kTri = 0x0060f000u, kManager = 0x00610000u;

        struct Map217
        {
            uint32_t screen = 0u, state = 0u, shown = 1u, life = 5u, blocked = 0u, kind = 2u;
            bool unit = true, target = true, hit = false;
            uint32_t targetShown = 1u, targetLife = 3u;
            float ux = 100.0f, uy = 200.0f, tx = 400.0f, ty = -100.0f, goalX = 640.0f, goalZ = -320.0f, w = 2.0f;
        };

        void unit217(uint32_t at, uint32_t shown, uint32_t life, float x, float y)
        {
            put32(at + kShown, shown);
            put32(at + kLife, life);
            putF(at + 0x1b0u, x);
            putF(at + 0x1b4u, y);
        }

        void seedMap(const Map217 &m)
        {
            put32(kData_Word_QuadGame_t217, kGame);
            put32(kGame + kScreen, m.screen);
            put32(kGame + kCgAt, kManager);
            put32(kGame + kUnitsAt, kUnits);
            put32(kUnits + 8u, m.state);
            put32(kUnits + 0x28u, m.unit ? kUnit : 0u);
            unit217(kUnit, m.shown, m.life, m.ux, m.uy);
            put32(kUnit + 0x174u, m.blocked);
            put32(kUnit + kKind, m.kind);
            put32(kUnit + kLow, m.target ? kLowUnit : 0u);
            put32(kUnit + kHigh, m.target ? kHighUnit : 0u);
            unit217(kLowUnit, m.targetShown, m.targetLife, m.tx, m.ty);
            unit217(kHighUnit, m.targetShown, m.targetLife, m.ty, m.tx);
            putF(kUnit + kGoal, m.goalX);
            putF(kUnit + kGoal + 4u, 12345.0f);
            putF(kUnit + kGoal + 8u, m.goalZ);
            // rows: x * 1000, z * 1000 into y, then the translation with w
            const float matrix[16] = {1000.0f, 0.0f, 0.0f, 0.0f, 0.0f,    0.0f,    0.0f, 0.0f,
                                      0.0f,    1000.0f, 0.0f, 0.0f, 4096.0f, 4096.0f, 0.0f, m.w};
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kGame + kMatrixAt + 4u * i, matrix[i]);
            for (uint32_t i = 0; i < 12u; ++i)
                put32(kData_Arr_MapLineColors_t217 + 4u * i, 0x00100000u + i);
            put32(kData_Arr_MapLineColors_t217 - 4u, 0x00abcdefu);
            // the line: its CG object, on, and the two colours of the view hit test
            put32(kSelf + 0x60u, kCg);
            put32(kSelf + 0x64u, 1u);
            put32(kSelf + 0x78u, 0x00123456u);
            put32(kSelf + 0x7cu, 0x00654321u);
            put32(kCg + 8u, 2u);
            put32(kCg + 0x10u, 0x20000001u);
            put32(kCg + 0x28u, kDesc);
            put32(kDesc + 0xcu, 4u);
            put32(kDesc + 0x10u, kColors);
            put32(kDesc + 0x14u, kColors + 0x80u);
            put32(kData_Obj_PointTables_t190 + 0x30u, 0x7fffu); // the point drawer sends nothing
            // the view point (16, 32) and the grid: one cell list with a triangle around it when `hit`
            put32(kData_Word_QuadViews_t217, kViews);
            put32(kViews + 0xcu, kCameraTable);
            put32(kCameraTable, kView);
            putF(kView, 16.0f);
            putF(kView + 4u, 5000.0f);
            putF(kView + 8u, 32.0f);
            put32(kGame + kGridAt, kGrid);
            put32(kGrid + 4u, 800u);
            put32(kGrid + 8u, 800u);
#if GA2_FAMILY_IS(A)
            put32(kGrid + 0x14u, kColumns);
#else
            put32(kGrid + 0x1cu, kColumns);
#endif
            const uint32_t cx = (16u + 400u) >> 3u, cy = (32u + 400u) >> 3u;
            put32(kColumns + 4u * cx, kCells);
            const uint32_t cell = kCells + 8u * cy, sentinel = cell + 0x800u;
            put32(cell + 4u, sentinel);
            put32(sentinel, m.hit ? kNode : sentinel);
            put32(kNode, sentinel);
            put32(kNode + 8u, kTri);
            const float triangle[3][2] = {{0.0f, 0.0f}, {100.0f, 0.0f}, {0.0f, 100.0f}};
            for (uint32_t i = 0; i < 3u; ++i)
            {
                putF(kTri + 0x10u * i, triangle[i][0]);
                putF(kTri + 0x10u * i + 8u, triangle[i][1]);
            }
            put32(kTri + 0xcu, 0x1234u);
        }

        void hide217()
        {
            (void)Cg_SetVisible(gptr<void>(kManager), gptr<void>(kCg), 0);
        }
        float low217(float v, float limit) { return v < limit ? limit : v; }

        void model217(const Map217 &m)
        {
            if (m.screen != 0u)
            {
                hide217();
                return;
            }
            if (m.state >= 11u)
                return;
            if (m.state == 2u)
            {
                hide217();
                return;
            }
            const bool live = m.unit && m.shown != 0u && static_cast<int32_t>(m.life) > 0;
            if (m.state == 1u)
            {
                if (!live)
                {
                    hide217();
                    return;
                }
                Game_SetMapCgColor_C02604(gptr<void>(kSelf), m.hit ? 0x00123456u : 0x00654321u);
                Game_UpdateDirectionLineA_C02605(gptr<void>(kSelf), 320.0f, 240.0f, low217(m.ux, -1727.0f),
                                                 low217(m.uy, -1807.0f), -32.0f);
                return;
            }
            if (!live || m.blocked != 0u)
            {
                hide217();
                return;
            }
            const int32_t kind = static_cast<int32_t>(m.kind);
            const bool high = !(kind < 4) && kind < 8;
            const bool shown = m.target && m.targetShown != 0u && static_cast<int32_t>(m.targetLife) > 0;
            const uint32_t color = kind < 0 ? 0x00abcdefu : 0x00100000u + m.kind;
            if (shown)
            {
                Game_SetMapCgColor_C02604(gptr<void>(kSelf), color);
                Game_UpdateDirectionLineA_C02605(gptr<void>(kSelf), low217(high ? m.ty : m.tx, -1727.0f),
                                                 low217(high ? m.tx : m.ty, -1807.0f), low217(m.ux, -1727.0f),
                                                 low217(m.uy, -1807.0f), -24.0f);
                return;
            }
            if (m.kind != 1u)
            {
                hide217();
                return;
            }
            // the colour is set before the transformed w is looked at
            Game_SetMapCgColor_C02604(gptr<void>(kSelf), color);
            if (m.w == 0.0f)
            {
                hide217();
                return;
            }
            const float gx = m.goalX * ::ga2::floatFromBits(0x3a83126eu), gz = m.goalZ * ::ga2::floatFromBits(0x3a83126eu);
            const float x = (gx * 1000.0f + 4096.0f) / m.w - 2048.0f + 320.0f;
            const float y = (gz * 1000.0f + 4096.0f) / m.w - 2048.0f + 240.0f;
            Game_UpdateDirectionLineA_C02605(gptr<void>(kSelf), low217(x, -1727.0f), low217(y, -1807.0f),
                                             low217(m.ux, -1727.0f), low217(m.uy, -1807.0f), 0.0f);
        }

        void mapCases217(Env &env)
        {
            std::vector<Map217> cases;
            const auto add = [&](auto change) {
                Map217 m;
                change(m);
                cases.push_back(m);
            };
            for (const uint32_t state : {0u, 1u, 2u, 3u, 7u, 10u, 11u, 0xffffffffu})
                add([&](Map217 &m) { m.state = state; });
            add([](Map217 &m) { m.screen = 1u; });
            add([](Map217 &m) { m.screen = 0x80000000u; m.state = 11u; });
            for (const uint32_t state : {0u, 1u})
            {
                add([&](Map217 &m) { m.state = state; m.unit = false; });
                add([&](Map217 &m) { m.state = state; m.shown = 0u; });
                add([&](Map217 &m) { m.state = state; m.life = 0u; });
                add([&](Map217 &m) { m.state = state; m.life = 0xffffffffu; });
                add([&](Map217 &m) { m.state = state; m.life = 1u; });
            }
            add([](Map217 &m) { m.blocked = 1u; });
            add([](Map217 &m) { m.state = 1u; m.blocked = 1u; });
            add([](Map217 &m) { m.state = 1u; m.hit = true; });
            for (const float v : {-1727.5f, -1727.0f, -1726.5f, -1808.0f, -1807.0f, -1806.0f, -5000.0f})
            {
                add([&](Map217 &m) { m.state = 1u; m.ux = v; m.uy = v; });
                add([&](Map217 &m) { m.ux = v; m.uy = v; });
                add([&](Map217 &m) { m.tx = v; m.ty = v; });
            }
            for (const uint32_t kind : {0u, 1u, 3u, 4u, 7u, 8u, 9u, 0xffffffffu})
                add([&](Map217 &m) { m.kind = kind; });
            add([](Map217 &m) { m.target = false; m.kind = 1u; });
            add([](Map217 &m) { m.target = false; m.kind = 2u; });
            add([](Map217 &m) { m.targetShown = 0u; m.kind = 1u; });
            add([](Map217 &m) { m.targetLife = 0u; m.kind = 1u; });
            add([](Map217 &m) { m.targetLife = 0xffffffffu; m.kind = 5u; });
            add([](Map217 &m) { m.target = false; m.kind = 1u; m.w = 0.0f; });
            add([](Map217 &m) { m.target = false; m.kind = 1u; m.w = -0.0f; });
            add([](Map217 &m) { m.target = false; m.kind = 1u; m.goalX = -20000.0f; m.goalZ = -20000.0f; m.ux = -3000.0f; });
            for (const Map217 &m : cases)
                same(env, [&] { seedMap(m); },
                     [&] {
                         invoke<&Game_StepMapLine_C02606>(env, true, kAddr_Game_StepMapLine_C02606, gptr<void>(kSelf));
                         GA2T_CHECK(env.preserved());
                     },
                     [&] { model217(m); }, __LINE__ + static_cast<int>(&m - cases.data()) * 1000);
        }
    }
#endif

    int runW217Map()
    {
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (!env.ok)
            return 1;
        mapCases217(env);
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW217Map);
}
GA2_END_DISC_NS
