// t214: the atomic with its owner's state, the gauge sprite, the lock frame and the aiming state.
#include "ga2gen.h"

#include "w_t214_support.h"

#include <cmath>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w214s
    {
        using namespace t214test;

        void start(Env &env)
        {
            clearState();
            stubs().reset();
            fresh(env);
            GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
        }

        // ------------------------------------------------------------------------------------------ C00436
        // self: +0x10 scaled, +0x20 atomic, +0x24 block, +0x2c view, +0x30 mode
        void stateAtomic()
        {
            Env env;
            GA2T_CHECK(env.ok);
            constexpr uint32_t kBlock = kExtra, kOwner = kExtra + 0x800u;
            for (const bool guest : {false, true})
                for (const uint32_t scaled : {0u, 1u})
                    for (const uint32_t blended : {0u, 1u})
                        for (const uint32_t mode : {0u, 1u, 2u, 3u})
                            for (const float level : {0.5f, 6.0e7f}) // the second reaches 2^31 in the blend factor
                            {
                                start(env);
                                seedWorld(2u);
                                put32(kLights + 0x90u, 1u);
                                put32(kViews + 0x18u, 0u);
                                put32(kSystem + 0xcu, kViews);
                                put32(kSelf + 0x10u, scaled);
                                put32(kSelf + 0x20u, kAtomic);
                                put32(kSelf + 0x24u, kBlock);
                                put32(kSelf + 0x2cu, mode & 1u);
                                put32(kSelf + 0x30u, mode);
                                put32(kBlock + 0x64u, 1u);
                                putF(kBlock + 0xd4u, level);
                                put32(kBlock + 0xecu, mode == 1u ? 1u : 0u);
                                putF(kBlock + 0xf4u, 0.25f);
                                put32(kBlock + 0xf0u, 0x00102030u);
                                put32(kBlock + 0xfcu, blended);
                                put32(kAtomic + 0x14u, kColour);
                                putF(kColour + 0x1cu, 0.75f);
                                if (mode != 3u)
                                    put32(kAtomic + 0x1cu, kOwner);
                                put32(kOwner + 8u, mode & 1u);
                                const uint64_t r = invoke<&Game_DrawStateAtomic_C00436>(
                                    env, guest, kAddr_Game_DrawStateAtomic_C00436, gptr<void>(kSelf));
                                GA2T_CHECK(r == 1u && env.preserved() && getF(kColour + 0x1cu) == 0.75f);
                                GA2T_CHECK(packetUsed());
                            }
        }

        // ------------------------------------------------------------------------------------------ C02676
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kUnit = 0x13cu, kImagesA = 0x150u, kImagesB = 0x158u, kValueA = 0x1d0u, kFullA = 0x1ccu,
                           kValueB = 0x1dcu, kFullB = 0x1d8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kUnit = 0x10cu, kImagesA = 0x118u, kImagesB = 0x120u, kValueA = 0x208u, kFullA = 0x200u,
                           kValueB = 0x21cu, kFullB = 0x218u;
#else
        constexpr uint32_t kUnit = 0x10cu, kImagesA = 0x118u, kImagesB = 0x120u, kValueA = 0x204u, kFullA = 0x200u,
                           kValueB = 0x210u, kFullB = 0x20cu;
#endif
        void gauge()
        {
            Env env;
            GA2T_CHECK(env.ok);
            constexpr uint32_t kSprite = kExtra, kRecord = kExtra + 0x400u, kPaletteA = kExtra + 0x1000u,
                               kPaletteB = kExtra + 0x2000u, kImage = kExtra + 0x800u;
            struct Case
            {
                int32_t value, full, level;
            };
            const Case cases[] = {{50, 100, 50}, {31, 99, 32}, {20, 100, 20}, {10, 99, 11}, {5, 100, 5},
                                  {0, 100, 0},   {-3, 100, 0}, {1, 1000, 1},  {99, 99, 100}, {300, 100, 298}};
            for (const bool guest : {false, true})
                for (const uint32_t kind : {7u, 8u, 9u})
                    for (const Case &c : cases)
                    {
                        start(env);
                        seedWorld(2u);
                        const bool other = kind == 9u;
                        put32(kSelf + kUnit, kRecord);
                        put32(kRecord + (other ? kValueB : kValueA), static_cast<uint32_t>(c.value));
                        put32(kRecord + (other ? kFullB : kFullA), static_cast<uint32_t>(c.full));
                        for (uint32_t i = 0; i < 2u; ++i)
                        {
                            put32(kSelf + kImagesA + 4u * i, kPaletteA);
                            put32(kSelf + kImagesB + 4u * i, kPaletteB);
                        }
                        for (uint32_t i = 0; i < 0x200u; ++i)
                            *mem(kData_Table_GaugeIndex_C02676_t214 + i) = static_cast<uint8_t>(i < 256u ? i : 255u);
                        std::memset(mem(kPaletteA), 0x11, 0x400u);
                        std::memset(mem(kPaletteB), 0x11, 0x400u);
                        put32(kData_Word_GaugeColour_C02676_t214, 0xffff00ffu);
                        put32(kData_Word_GaugeColour_C02676_t214 + 4u, 0xffffff00u);
                        put32(kGame + (kIndexAt == 0x4f0u ? 0x504u : 0x464u), 0xff123456u);
                        put32(kSprite + 0xcu, kTex);
                        invoke<&Game_DrawGaugeSprite_C02676>(env, guest, kAddr_Game_DrawGaugeSprite_C02676, 1u, 2u, kind,
                                                             gptr<void>(kSprite), gptr<void>(kSelf));
                        GA2T_CHECK(env.preserved());
                        const uint32_t palette = other ? kPaletteB : kPaletteA;
                        if (kind == 7u)
                        {
                            GA2T_CHECK(get32(kPaletteA) == 0x11111111u && get32(kPaletteB) == 0x11111111u);
                            continue;
                        }
                        // the warning colour: cycled here, or copied from the game
                        uint32_t warning = other ? 0xffffffffu : 0xffffff00u;
                        if (!kFamilyA)
                            warning = 0xff123456u;
                        const uint32_t colour = !(c.level < 31) ? (other ? 0x55f08c20u : 0x5520d0f0u)
                                                : !(c.level < 11) ? 0x550000f0u
                                                                  : warning;
                        const uint32_t filled = static_cast<uint32_t>(c.level < 256 ? c.level : 256);
                        bool good = true;
                        for (uint32_t i = 0; i < 256u; ++i)
                        {
                            const uint32_t expect = i < filled ? colour : 0u;
                            good = good && get32(palette + 4u * i) == expect;
                        }
                        GA2T_CHECK(good);
                        GA2T_CHECK(get32(other ? kPaletteA : kPaletteB) == 0x11111111u);
                        (void)kImage;
                    }
        }

        // ------------------------------------------------------------------------------------------ C02674
        void lockFrame()
        {
            Env env;
            GA2T_CHECK(env.ok);
            constexpr uint32_t kSprite = kExtra;
            const uint32_t kX = kFamilyA ? 0x140u : 0x110u;
            struct Case
            {
                uint32_t kind;
                float fade, slide;
                uint32_t rising, alpha, hold;
                float slideAfter;
                uint32_t risingAfter, alphaAfter;
            };
            const Case cases[] = {
                {1u, 0.0f, 30.0f, 0u, 7u, 1u, 0.0f, 1u, 0u},      // no fade: reset, nothing drawn
                {1u, 0.5f, 30.0f, 1u, 7u, 1u, 32.0f, 1u, 7u},     // one copy
                {2u, 0.5f, 48.0f, 1u, 7u, 1u, 48.0f, 1u, 7u},
                {3u, 0.5f, 4.0f, 1u, 7u, 1u, 6.0f, 1u, 7u},
                {4u, 0.5f, 4.0f, 1u, 7u, 1u, 6.0f, 1u, 7u},
                {5u, 0.5f, 4.0f, 1u, 7u, 1u, 6.0f, 1u, 7u},
                {7u, 0.5f, 4.0f, 1u, 7u, 1u, 6.0f, 1u, 7u},       // waits for the slide
                {7u, 0.5f, 46.0f, 1u, 0u, 1u, 48.0f, 1u, 4u},     // rising by 8 x fade
                {7u, 2.0f, 48.0f, 1u, 0u, 1u, 48.0f, 1u, 8u},     // at most 8
                {7u, 2.0f, 48.0f, 1u, 0x100u, 1u, 48.0f, 0u, 247u}, // turns at 255
                {7u, 2.0f, 48.0f, 0u, 16u, 1u, 48.0f, 0u, 8u},    // falling
                {7u, 2.0f, 48.0f, 0u, 0u, 1u, 48.0f, 1u, 8u},     // turns at 0
                {7u, 2.0f, 48.0f, 1u, 16u, 0u, 48.0f, 1u, 0u},    // not held: cleared
            };
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    start(env);
                    seedWorld(2u);
                    put32(kSprite + 0xcu, kTex);
                    put32(kSprite + 0x10u, 0x80c0a040u);
                    vec(kSprite + 0x14u, 0.0f, 0.0f, 32.0f);
                    putF(kSprite + 0x20u, 32.0f);
                    putF(kSprite + 0x38u, 1.0f);
                    putF(kSprite + 0x3cu, 1.0f);
                    putF(kSprite + 0x34u, 0.25f);
                    putF(kSelf + kX, 100.0f);
                    putF(kSelf + kX + 4u, 50.0f);
                    putF(kData_Float_LockFade_C02674_t214, c.fade);
                    putF(kData_Float_LockSlide_C02674_t214, c.slide);
                    put32(kData_Word_LockRising_C02674_t214, c.rising);
                    put32(kData_Word_LockAlpha_C02674_t214, c.alpha);
                    put32(kData_Word_LockHold_C02674_t214, c.hold);
                    const uint32_t sp = kStackTop - 0x70u;
                    put32(sp, 0x5a5a5a5au);
                    invoke<&Game_DrawLockFrame_C02674>(env, guest, kAddr_Game_DrawLockFrame_C02674, 1u, 2u, c.kind,
                                                       gptr<void>(kSprite), gptr<void>(kSelf));
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(getF(kData_Float_LockSlide_C02674_t214) == c.slideAfter);
                    GA2T_CHECK(get32(kData_Word_LockRising_C02674_t214) == c.risingAfter);
                    GA2T_CHECK(get32(kData_Word_LockAlpha_C02674_t214) == c.alphaAfter);
                    // the angle goes through the stack: the sprite's own, or (kind 7) the last copy's half turn more
                    const bool drawn = c.fade != 0.0f && (c.kind != 7u || c.slideAfter == 48.0f);
                    if (!drawn)
                        GA2T_CHECK(get32(sp) == 0x5a5a5a5au);
                    else
                        GA2T_CHECK(getF(sp) == (c.kind == 7u ? 0.25f + floatOf(0x40490fdau) : 0.25f));
                }
        }

        // ------------------------------------------------------------------------------------------ C02085
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTimer = 0x9b4u, kState = 0x9b0u, kEntry = 0x9b8u, kTask = 0x9f0u, kCleared = 0x9ecu,
                           kTarget = 0x9c4u, kDirection = 0x190u, kMatrix = 0x710u, kSpeed = 0x1a8u, kOwnerPosition = 0x180u,
                           kListIndex = 0x9dcu, kListCount = 0x9e0u, kList = 0x9c0u, kAlive = 0x364u, kHealth = 0x1d0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTimer = 0xba4u, kState = 0xba0u, kEntry = 0xba8u, kTask = 0xbe0u, kCleared = 0xbdcu,
                           kTarget = 0xbb4u, kDirection = 0x1a0u, kMatrix = 0x870u, kSpeed = 0x1b8u, kOwnerPosition = 0x190u,
                           kListIndex = 0xbccu, kListCount = 0xbd0u, kList = 0xbb0u, kAlive = 0x3ecu, kHealth = 0x208u;
#else
        constexpr uint32_t kTimer = 0xaa4u, kState = 0xaa0u, kEntry = 0xaa8u, kTask = 0xae0u, kCleared = 0xadcu,
                           kTarget = 0xab4u, kDirection = 0x1a0u, kMatrix = 0x780u, kSpeed = 0x1b8u, kOwnerPosition = 0x190u,
                           kListIndex = 0xaccu, kListCount = 0xad0u, kList = 0xab0u, kAlive = 0x3bcu, kHealth = 0x204u;
#endif
        void aimAhead()
        {
            Env env;
            GA2T_CHECK(env.ok);
            constexpr uint32_t kRecord = kExtra, kAimed = kExtra + 0x1000u, kObjectAt = kExtra + 0x2000u;
            enum Kind { NoEntry, OtherKind, Turning, Aligned, Slow, Early };
            for (const bool guest : {false, true})
                for (const Kind k : {NoEntry, OtherKind, Turning, Aligned, Slow, Early})
                {
                    start(env);
                    seedWorld(2u);
                    put32(kSelf + kListIndex, 0u);
                    put32(kSelf + kListCount, k == NoEntry ? 0u : 1u);
                    put32(kSelf + 8u + kList, kAimed);
                    put32(kAimed + kAlive, 1u);
                    put32(kAimed + kHealth, 1u);
                    vec(kAimed + kOwnerPosition, 0.0f, 0.0f, 100.0f);
                    put32(kSelf + kTask, 0x1234u);
                    put32(kSelf + kEntry, kRecord);
                    put32(kRecord + 4u, k == OtherKind ? 3u : 4u);
                    putF(kRecord + 8u + 0x14u, 100.0f); // the shot's speed
                    putF(kRecord + 8u + 0x20u, 4.0f);   // its longest time
                    put32(kSelf + kTarget, kObjectAt);
                    vec(kObjectAt + 0x90u, k == Turning ? 1.0f : 0.0f, 0.0f, k == Turning ? 0.0f : 1.0f);
                    vec(kSelf + kDirection, 1.0f, 0.0f, 0.0f);
                    unit(kSelf + kMatrix);
                    putF(kSelf + kSpeed, k == Slow ? 1.0f : 0.0f);
                    putF(kSelf + kTimer, k == Early ? 0.0f : 0.48f);
                    put32(kSelf + kState, 2u);
                    put32(kSelf + kCleared, 77u);
                    const float dt = 0.04f;
                    invoke<&Game_UnitAimAhead_C02085>(env, guest, kAddr_Game_UnitAimAhead_C02085, gptr<void>(kSelf), dt);
                    GA2T_CHECK(env.preserved());
                    const float timer = (k == Early ? 0.0f : 0.48f) + dt;
                    if (k == NoEntry)
                        GA2T_CHECK(get32(kSelf + kState) == 5u && get32(kSelf + kTimer) == 0u);
                    else if (k == Aligned)
                        GA2T_CHECK(get32(kSelf + kState) == 4u && get32(kSelf + kTimer) == 0u &&
                                   get32(kSelf + kCleared) == 0u);
                    else
                        GA2T_CHECK(get32(kSelf + kState) == 2u && getF(kSelf + kTimer) == timer &&
                                   get32(kSelf + kCleared) == 77u);
                }
        }
    }

    int runW214State()
    {
        const int before = ::ga2test::counters().failures;
        w214s::stateAtomic();
        w214s::gauge();
        w214s::lockFrame();
        w214s::aimAhead();
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW214State);
}
GA2_END_DISC_NS
