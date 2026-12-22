// t207: the fade, the hexagon morph and the centred texture (C03785, C01270, C04207).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t160.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t207.h"
#include "w_t185_support.h"
#include "w_t197_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t197test;

    namespace
    {
        constexpr uint32_t kObject207 = 0x00a00000u, kSelf207 = 0x00610000u, kFirst207 = 0x00611000u,
                           kSecond207 = 0x00611100u, kRecordA207 = 0x00612000u, kRecordB207 = 0x00612800u,
                           kBuffers207 = 0x00620000u, kRenderer207 = 0x006a0000u, kChunk207 = 0x006b0000u,
                           kQuad207 = 0x00604000u, kTex207 = 0x00605000u, kWords207 = 0x00606000u;

        // ------------------------------------------------------------------------------------------------ C03785
        // the sound object: flags, ready word and the pairs the fade reads
        void seedVolume207()
        {
            std::memset(mem(kObject207), 0, 0x10000u);
            for (const uint32_t flagsAt : {0x7878u, 0x83b8u, 0xabb8u, 0xd8b8u})
                for (uint32_t i = 0; i < 0x80u; i += 4u)
                    put32(kObject207 + flagsAt - 0x64u + i, 0x1000u + i);
            for (const uint32_t flagsAt : {0x7878u, 0x83b8u, 0xabb8u, 0xd8b8u})
                put32(kObject207 + flagsAt, 0u);
            put32(kData_Ptr_BgmOwner_t207, kObject207);
        }

        void fadeCases207(Env &env)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr int32_t kScale = 100;
#else
            constexpr int32_t kScale = 200;
#endif
            struct Case
            {
                uint64_t busy;
                int64_t kind;
                int32_t volume, milliseconds;
                int32_t result;
                bool fades;
                float seconds;
            };
            const Case cases[] = {
                {0u, 1, 100, 777, 0, true, 0.5f},
                {0u, 2, 50, 1500, 0, true, 1.5f},
                {0u, 2, -100, 250, 0, true, 0.25f},
                {0u, 1, 0x00040000, 0, 0, true, 0.5f}, // volume * 16383 leaves 32 bits
                {0u, 0, 100, 777, 4, false, 0.0f},
                {0u, 3, 100, 777, 4, false, 0.0f},
                {0u, -1, 100, 777, 4, false, 0.0f},
                {0u, 0x100000001ll, 100, 777, 0, true, 2.0f}, // low word 1, not below 2 as a whole register
                {1u, 1, 100, 777, 0, false, 0.0f},
                {0x100000000ull, 2, 100, 777, 0, false, 0.0f},
                {1u, 5, 100, 777, 4, false, 0.0f},
            };
            for (const Case &k : cases)
            {
                const auto seed = [&] {
                    seedVolume207();
                    put32(kWords207, static_cast<uint32_t>(k.volume));
                    put32(kWords207 + 4u, static_cast<uint32_t>(k.kind == 0x100000001ll ? 2000 : k.milliseconds));
                };
                same(
                    env, seed,
                    [&] {
                        const int32_t got = Game_FadeBgmByKind_C03785(11u, 22u, k.busy, k.kind, gptr<int32_t>(kWords207));
                        GA2T_CHECK(got == k.result);
                    },
                    [&] {
                        if (!k.fades)
                            return;
                        const int32_t level =
                            static_cast<int32_t>((static_cast<uint32_t>(k.volume) << 14) - static_cast<uint32_t>(k.volume)) /
                            kScale;
#if GA2_DISC_IS(ZETTAI)
                        Common_FadeBgmVolumePair_C06700(gptr<void>(kObject207), level, level, k.seconds);
#else
                        Common_SetTailVolume_C00688(gptr<void>(kObject207), level, level, k.seconds);
#endif
                    },
                    __LINE__);
            }
        }

        // ------------------------------------------------------------------------------------------------ C01270
        void seedHexagon207(float phase)
        {
            openPacket();
            put32(kData_PacketState_t171 + 4u, kPacket);
            const uint32_t state = kData_Obj_Chunks_C04762;
            put32(state + 4u, kChunk207);
            put32(state + 8u, 100u);
            put32(kChunk207 + 8u, kChunk207 + 0x1000u);
            put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
            put32(kData_AxlBss - 0x370u, kRenderer207);
            for (uint32_t o = 0; o < 0x100u; o += 4u)
                put32(kRenderer207 + o, stubAddress(1));
            put32(kRenderer207 + 0x20u, kRoom);
            const float sine[4]{2.7557319e-06f, -1.984127e-04f, 8.3333333e-03f, -1.6666667e-01f};
            for (uint32_t i = 0; i < 4u; ++i)
                putF(kData_AxlSinCoefs + 4u * i, sine[i]);
            put32(kSelf207, 0x1234u);
            put32(kSelf207 + 4u, kSecond207);
            put32(kSelf207 + 8u, kFirst207);
            for (uint32_t i = 0; i < 12u; ++i)
            {
                putF(kSelf207 + 0xcu + 4u * i, 999.0f);
                putF(kSelf207 + 0x3cu + 4u * i, 3.0f + static_cast<float>(i));
                putF(kSelf207 + 0x6cu + 4u * i, -7.5f * static_cast<float>(i + 1u));
            }
            putF(kSelf207 + 0x9cu, phase);
            const uint32_t objects[2]{kFirst207, kSecond207}, records[2]{kRecordA207, kRecordB207};
            for (uint32_t i = 0; i < 2u; ++i)
            {
                put32(objects[i] + 8u, 2u);
                put32(objects[i] + 0x28u, records[i]);
                put32(records[i] + 4u, 5u);
                put32(records[i] + 0xcu, 64u);
                put32(records[i] + 0x10u, kBuffers207 + 0x1000u * i);
                put32(records[i] + 0x14u, kBuffers207 + 0x800u + 0x1000u * i);
            }
        }

        void hexagonCases207(Env &env)
        {
            struct Case
            {
                float phase, delta;
                bool moves;
                float next;
            };
            const Case cases[] = {
                {0.25f, 0.075f, true, 0.25f + 0.075f * floatOf(0x40555556u)},
                {0.0f, 0.0f, true, 0.0f},
                {0.5f, 10.0f, true, 1.0f},
                {0.5f, 0.15f, true, 0.5f + 0.15f * floatOf(0x40555556u)},
                {1.0f, 0.1f, false, 1.0f},
                {2.5f, 0.1f, false, 2.5f},
            };
            for (const Case &k : cases)
                same(
                    env, [&] { seedHexagon207(k.phase); }, [&] { Game_StepHexagonMorph_C01270(gptr<void>(kSelf207), k.delta); },
                    [&] {
                        if (!k.moves)
                            return;
                        const float next = k.next < 1.0f ? k.next : 1.0f;
                        putF(kSelf207 + 0x9cu, next);
                        const float eased = Cg_SampleCurve(next, 6);
                        const float rest = 1.0f - eased;
                        for (uint32_t i = 0; i < 12u; ++i)
                            putF(kSelf207 + 0xcu + 4u * i,
                                 (3.0f + static_cast<float>(i)) * eased + (-7.5f * static_cast<float>(i + 1u)) * rest);
                        Game_DrawHexagonAndRing_C01269(gptr<void>(kSelf207));
                    },
                    __LINE__);
        }

        // ------------------------------------------------------------------------------------------------ C04207
        void quadCases207(Env &env)
        {
            struct Case
            {
                float x, y, scale, alpha;
                uint32_t width, height, opacity;
                float halfWidth, halfHeight;
            };
            const Case cases[] = {
                {320.0f, 224.0f, 1.0f, 1.0f, 64u, 32u, 128u, 32.0f, 16.0f},
                {10.0f, -4.0f, 2.5f, 0.5f, 16u, 8u, 64u, 20.0f, 10.0f},
                {0.0f, 0.0f, 0.25f, 0.999f, 48u, 40u, 127u, 6.0f, 5.0f},
            };
            for (const Case &k : cases)
                same(
                    env,
                    [&] {
                        openPacket();
                        seedTexture(kTex207, k.width, k.height);
                        std::memset(mem(kQuad207), 0, 0x20u);
                        put32(kQuad207, kTex207);
                        putF(kQuad207 + 4u, k.x);
                        putF(kQuad207 + 8u, k.y);
                        putF(kQuad207 + 0xcu, k.scale);
                        *mem(kQuad207 + 0x10u) = 0x11u;
                        *mem(kQuad207 + 0x11u) = 0x82u;
                        *mem(kQuad207 + 0x12u) = 0xf3u;
                    },
                    [&] { Game_DrawCenteredTexture_C04207(0x5555u, gptr<void>(kQuad207), k.alpha); },
                    [&] {
                        (void)Axl_SetRasterTextureState_C04711(kTex207, 0);
                        Axl_SetRecordBytes_2cf4a0(0x11u, 0x82u, 0xf3u, k.opacity);
                        Axl_SetRect(0, 0, static_cast<int32_t>(k.width), static_cast<int32_t>(k.height));
                        Axl_SetRecordCorners4_2cf4a0(0u, k.x - k.halfWidth, k.y - k.halfHeight, k.x + k.halfWidth,
                                                     k.y + k.halfHeight);
                        (void)Axl_CopyRecordTail_C04798();
                    },
                    __LINE__);
        }
    }

    int runW207Draw()
    {
        const int before = counters().failures;
        EnvGuard guard;
        Env env;
        GA2T_CHECK(env.ok);
        if (env.ok)
        {
            GA2T_CHECK(env.scope.runtime.registerFunction(kRoom, &roomHandler));
            fadeCases207(env);
            hexagonCases207(env);
            quadCases207(env);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW207Draw);
}
GA2_END_DISC_NS
