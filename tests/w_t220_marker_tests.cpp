// t220 tests: C02643, the range marker over a ship's target. Every case compares the native's memory with a model that
// calls the same callees with values worked out here; the frame and the sprite are checked directly.
#include "ga2gen.h"

#include "w_t220_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;

    namespace marker220
    {
        using namespace t220test;

        constexpr uint32_t kGame = 0x00710000u, kManager = 0x00712000u, kSelf = 0x00712100u, kShip = 0x00713000u,
                           kTargetShip = 0x00714000u, kSystem = 0x00715000u, kTable = 0x00715100u,
                           kCamera = 0x00715200u, kSprite = 0x00716000u, kArrayA = 0x00716100u, kArrayB = 0x00716200u,
                           kEntryA = 0x00716400u, kEntryB = 0x00716500u, kDesc = 0x00716600u,
                           kOtherEntry = 0x00716800u;

        // offsets from each disc's listing: zettai 0x1a5c98, 0x1a5d30, 0x1a5d40, 0x1a5e48; mugen-1 0x1b3670, 0x1b3700,
        // 0x1b3710, 0x1b3818; eigou-1 0x1b9128, 0x1b91b8, 0x1b91c8, 0x1b92d0, 0x1b9058; eigou-2 0x1b4208, 0x1b4298
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kManagerAt = 0x458u, kBlinkAt = 0x5f8u, kMatrixAt = 0x4c0u, kTargetAt = 0x2fcu,
                           kPositionAt = 0x180u, kFacingAt = 0x190u;
        constexpr bool kHasGauge = false;
        constexpr uint32_t kRaAt = 0x80u, kFloatsAt = 0x88u, kSaved = 8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kManagerAt = 0x500u, kBlinkAt = 0xb90u, kMatrixAt = 0x570u, kTargetAt = 0x360u,
                           kPositionAt = 0x190u, kFacingAt = 0x1a0u, kGaugeOnAt = 0x214u, kGaugePartAt = 0x208u;
        constexpr bool kHasGauge = true;
        constexpr uint32_t kRaAt = 0x78u, kFloatsAt = 0x80u, kSaved = 7u;
#else
        constexpr uint32_t kManagerAt = 0x460u, kBlinkAt = 0xa84u, kMatrixAt = 0x4d0u, kTargetAt = 0x340u,
                           kPositionAt = 0x190u, kFacingAt = 0x1a0u, kGaugeOnAt = 0x208u, kGaugePartAt = 0x204u;
        constexpr bool kHasGauge = true;
        constexpr uint32_t kRaAt = 0x78u, kFloatsAt = 0x80u, kSaved = 7u;
#endif

        struct Case
        {
            int64_t kind = 0;
            float x = 300.0f, y = 200.0f; // where the quad lands on screen
            float facing[3] = {0.0f, 0.0f, 1.0f};
            bool visible = true;
            int target = 1; // 0 none, 1 another ship, 2 the ship itself
            uint32_t blink = 0u, entryFlags = 0u;
            uint32_t gaugeOn = 0u; // the target's gauge word
            uint32_t alpha = 0x90u;
            float depthOffset = 1234.75f; // ship z minus target z
            bool guest = false;
            // expected
            bool quad = false, text = false, shrunk = false;
        };

        // The sprite: texture, colour bytes, the rectangle (100, 60)-(180, 100), pivot (10, 4), angles, scale (2, 0.5):
        // the quad is at (110, 64) of size 160 x 20 around (20, 2) before it moves to the target.
        void seed(const Case &c)
        {
            put32(kData_Ptr_Game_t220, kGame);
            put32(kGame + kManagerAt, kManager);
            put32(kGame + kBlinkAt, c.blink);
            // the projection: identity with 2 in the last place, so the depth is 2
            for (uint32_t i = 0; i < 16u; ++i)
                putF(kGame + kMatrixAt + 4u * i, i % 5u == 0u ? (i == 15u ? 2.0f : 1.0f) : 0.0f);

            put32(kSelf + 0x88u, kArrayA);
            put32(kSelf + 0x94u, 1u);
            put32(kArrayA, kOtherEntry);
            put32(kArrayA + 4u, kEntryA);
            put32(kSelf + 0xacu, kArrayB);
            put32(kSelf + 0xb8u, 2u);
            put32(kArrayB + 8u, kEntryB);
            putF(kSelf + 0x11cu, 0.75f);
            put32(kSelf + 0x120u, kShip);

            put32(kDesc + 0xcu, 0x00780078u); // duration 120/60
            put32(kEntryA + 8u, 4u);
            put32(kEntryA + 0x28u, kDesc);
            put32(kEntryB + 8u, 4u);
            put32(kEntryB + 0x10u, c.entryFlags | (c.visible ? 0x20000000u : 0u));
            put32(kOtherEntry + 8u, 4u);

            put32(kShip + kTargetAt, c.target == 0 ? 0u : c.target == 2 ? kShip : kTargetShip);
            // target position: screen = position / 2 - 2048 + (110, 64)
            const float px = 2.0f * (c.x + 1938.0f), py = 2.0f * (c.y + 1984.0f), pz = 50.0f;
            putF(kTargetShip + kPositionAt, px);
            putF(kTargetShip + kPositionAt + 4u, py);
            putF(kTargetShip + kPositionAt + 8u, pz);
            putF(kShip + kPositionAt, px);
            putF(kShip + kPositionAt + 4u, py);
            putF(kShip + kPositionAt + 8u, pz + c.depthOffset);
            for (uint32_t i = 0; i < 3u; ++i)
                putF(kShip + kFacingAt + 4u * i, c.facing[i]);
            put32(kData_Ptr_ModelSystem_t220, kSystem);
            put32(kSystem + 0xcu, kTable);
            put32(kTable + 4u, kCamera);
            putF(kCamera, px);
            putF(kCamera + 4u, py);
            putF(kCamera + 8u, pz - 10.0f);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            // the gauge belongs to the target (mugen-1 0x1b35b8, eigou-1 0x1b9070, eigou-2 0x1b4150)
            put32(kTargetShip + kGaugeOnAt, c.gaugeOn);
            put32(kTargetShip + 0x200u, 200u);
            put32(kTargetShip + kGaugePartAt, 50u);
#endif

            put32(kSprite + 0xcu, kTexA);
            mem(kSprite + 0x10u)[0] = 0x11u;
            mem(kSprite + 0x11u)[0] = 0x22u;
            mem(kSprite + 0x12u)[0] = 0x33u;
            mem(kSprite + 0x13u)[0] = static_cast<uint8_t>(c.alpha);
            const float fields[] = {100.0f, 60.0f, 180.0f, 100.0f, 10.0f, 4.0f};
            for (uint32_t i = 0; i < 6u; ++i)
                putF(kSprite + 0x14u + 4u * i, fields[i]);
            putF(kSprite + 0x2cu, 0.25f);
            putF(kSprite + 0x30u, 0.5f);
            putF(kSprite + 0x34u, 0.75f);
            putF(kSprite + 0x38u, 2.0f);
            putF(kSprite + 0x3cu, 0.5f);
            std::memcpy(mem(kData_Str_RangeFormat_t220), "%d\0", 3u);
        }

        void model(const Case &c)
        {
            const gptr<void> manager(kManager);
            (void)Cg_SetTime(0.75f, gptr<void>(kManager), gptr<void>(kEntryA));
            if (c.shrunk)
                putF(kSprite + 0x1cu, 120.0f); // 180 - (180 - 100) * (1 - 50/200)
            if (c.blink == 0u)
                (void)Unknown_C00592(wide(manager.addr), kEntryB, 1u);
            else if (Unknown_C00593(wide(manager.addr), kEntryB) != 0u)
                (void)Unknown_C00592(wide(manager.addr), kEntryB, 0u);
            const float width = c.shrunk ? 40.0f : 160.0f;
            if (c.quad)
            {
                (void)Common_DrawRotatedQuad_C02640(kTexA, (c.alpha << 24) | 0x112233u, 0u, c.x, c.y, width, 20.0f, 20.0f,
                                                    2.0f, 0.25f, 0.5f, 0.75f);
            }
            if (c.text)
            {
                // "1234": the truncated distance; corner (x - 20, y - 5 - 2), both truncated
                // the string lies where the native has it, in a frame of the same size (+0x30, listing 0x1b3824)
                ::ga2::GuestFrame frame(0xc0u);
                std::memcpy(mem(frame.addr() + 0x30u), "1234\0", 5u);
                (void)Common_DrawSjisTextNoOutline_C00288(
                    0u, 16, 0xc8f0f000u, gptr<const uint8_t>(frame.addr() + 0x30u),
                    static_cast<float>(static_cast<int32_t>(c.x - 20.0f)),
                    static_cast<float>(static_cast<int32_t>(c.y - 5.0f - 2.0f)));
            }
        }

        void checkFrame(World &w, const Case &c)
        {
            const uint32_t sp = kStack - 0xc0u;
            for (uint32_t i = 0; i < kSaved; ++i)
                GA2T_CHECK(get64(sp + 0x40u + 8u * i) == pattern(16u + i));
            GA2T_CHECK(get64(sp + kRaAt) == kReturn);
            for (uint32_t i = 0; i < 7u; ++i)
                GA2T_CHECK(get32(sp + kFloatsAt + 8u * i) == 0x3f000000u + 20u + i);
            GA2T_CHECK(w.env.preserved());
            if (c.target != 1)
                return;
            GA2T_CHECK(getF(sp + 0x10u) == 2.0f * (c.x + 1938.0f));
            GA2T_CHECK(getF(sp + 0x14u) == 2.0f * (c.y + 1984.0f));
            GA2T_CHECK(getF(sp + 0x18u) == 50.0f);
            GA2T_CHECK(getF(sp + 0x1cu) == 2.0f);
            // the unit vector from the camera to the target
            GA2T_CHECK(getF(sp + 0x20u) == 0.0f && getF(sp + 0x24u) == 0.0f && getF(sp + 0x28u) == 1.0f &&
                       getF(sp + 0x2cu) == 0.0f);
            if (c.quad)
                GA2T_CHECK(getF(sp) == 0.75f);
            if (c.text)
                GA2T_CHECK(std::memcmp(mem(sp + 0x30u), "1234\0", 5u) == 0);
        }

        void one(const Case &c, int which)
        {
            const Ran got = run([&](World &) { seed(c); }, [&](World &w) {
                (void)invoke<&Game_DrawTargetRangeMarker_C02643>(
                    w.env, c.guest, kAddr_Game_DrawTargetRangeMarker_C02643, gptr<void>(kManager), 0x1234u, c.kind,
                    gptr<void>(kSprite), gptr<void>(kSelf));
                if (c.guest)
                    checkFrame(w, c);
            });
            const Ran want = run([&](World &) { seed(c); }, [&](World &) { model(c); });
            expectSame(got, want, __LINE__, which);
            GA2T_CHECK(wordOf(got, kEntryA + 0x30u) == floatBitsOf(0.75f));
            GA2T_CHECK(wordOf(got, kSprite + 0x1cu) == floatBitsOf(c.shrunk ? 120.0f : 180.0f));
            GA2T_CHECK(wordOf(got, kOtherEntry + 0x10u) == 0u);
            // what is drawn can be seen in the compared memory
            if (c.quad || c.text)
            {
                Case nothing = c;
                nothing.quad = nothing.text = false;
                const Ran base = run([&](World &) { seed(c); }, [&](World &) { model(nothing); });
                GA2T_CHECK(got.bytes != base.bytes);
            }
        }

        void cases()
        {
            std::vector<Case> list;
            const auto add = [&](bool quad, bool text, const std::function<void(Case &)> &change) {
                Case c;
                change(c);
                c.quad = quad;
                c.text = text;
                list.push_back(c);
            };
            add(true, false, [](Case &) {});
            add(true, false, [](Case &c) { c.guest = true; });
            add(true, false, [](Case &c) { c.visible = false; c.alpha = 0x7fu; });
            add(false, true, [](Case &c) { c.kind = 0x13; });
            add(false, true, [](Case &c) { c.kind = 0x13; c.guest = true; });
            add(false, false, [](Case &c) { c.kind = 0x13; c.visible = false; });
            // the whole register is compared with 0x13
            add(true, false, [](Case &c) { c.kind = 0x100000013ll; });
            // the limits, on and just off the screen, for both kinds
            for (const int64_t kind : {0ll, 0x13ll})
            {
                const float inside[][2] = {{-60.0f, 200.0f}, {700.0f, 200.0f}, {300.0f, -60.0f}, {300.0f, 500.0f}};
                const float outside[][2] = {{-60.5f, 200.0f}, {700.5f, 200.0f}, {300.0f, -60.5f}, {300.0f, 500.5f}};
                for (const auto &p : inside)
                    add(kind == 0, kind == 0x13, [&](Case &c) { c.kind = kind; c.x = p[0]; c.y = p[1]; });
                for (const auto &p : outside)
                    add(false, false, [&](Case &c) { c.kind = kind; c.x = p[0]; c.y = p[1]; });
                add(false, false, [&](Case &c) { c.kind = kind; c.facing[2] = -1.0f; });
                add(kind == 0, kind == 0x13, [&](Case &c) { c.kind = kind; c.facing[2] = 0.0f; c.facing[0] = 1.0f; });
                add(false, false, [&](Case &c) { c.kind = kind; c.target = 0; });
                add(false, false, [&](Case &c) { c.kind = kind; c.target = 2; });
            }
            add(false, false, [](Case &c) { c.target = 0; c.guest = true; });
            // the blink word: clears a set bit, leaves a clear one
            add(true, false, [](Case &c) { c.blink = 7u; c.entryFlags = 0x1001u; });
            add(true, false, [](Case &c) { c.blink = 7u; c.entryFlags = 0x1u; });
            add(true, false, [](Case &c) { c.entryFlags = 0x2u; });
            // the gauge (kind 0x15): not on zettai and mugen-2
            add(true, false, [](Case &c) { c.kind = 0x15; c.gaugeOn = 5u; c.shrunk = kHasGauge; });
            add(true, false, [](Case &c) { c.kind = 0x15; c.gaugeOn = 0u; });
            add(true, false, [](Case &c) { c.kind = 0x14; c.gaugeOn = 5u; });
            add(false, true, [](Case &c) { c.kind = 0x13; c.gaugeOn = 5u; });
            add(true, false, [](Case &c) { c.kind = 0x100000015ll; c.gaugeOn = 5u; });
            add(false, false, [](Case &c) { c.kind = 0x15; c.gaugeOn = 5u; c.target = 0; });
            int which = 0;
            for (const Case &c : list)
                one(c, which++);
        }
    } // namespace marker220

    int runW220Marker()
    {
        ::ga2test::installArena();
        const int before = ::ga2test::counters().failures;
        marker220::cases();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW220Marker);
} // namespace tests
GA2_END_DISC_NS
