// t196: the tail voice volume (C00688). The whole memory image is compared with a model that makes the listing's stores
// in plain words and calls C04228 as the listing does.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "w_t193_support.h"
#include "w_t194_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t194test;

#if !GA2_DISC_IS(ZETTAI)
    namespace
    {
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kF = 0x83b8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kF = 0xd8b8u;
#else
        constexpr uint32_t kF = 0xabb8u;
#endif
        constexpr uint32_t kSound = 0x00a00000u;

        struct Tail
        {
            uint32_t flags, ready, deferred, separate;
            int32_t first, second;
            float time;
        };

        std::vector<uint8_t> runTail(const Tail &c, bool model)
        {
            World world;
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndRpcSent_t185, 0u);
            seedPackets(0u);
            seedClient(kData_Obj_SndRpcClient_t185);
            std::memset(mem(kSound), 0, 0x10000u);
            for (uint32_t i = 0; i < 0x80u; i += 4u)
                put32(kSound + kF - 0x64u + i, 0x70000000u + i);
            put32(kSound, c.separate);
            put32(kSound + kF, c.flags);
            put32(kSound + kF - 0x38u, c.ready);
            put32(kSound + kF - 0x14u, c.deferred);
            put32(kSound + kF - 0x60u, 3u);
            put32(kSound + kF - 0x48u, 0x10005u);
            onThread(world, [&](R5900Context &ctx, PS2Runtime &rt) {
#ifdef runNative
                // origcheck.py supplies the game's read-only data to the original: the model run gets it too
                ::origcheck::readOnlyData();
#endif
                if (!model)
                {
                    ctx.f[12] = c.time;
                    (void)enter<&Common_SetTailVolume_C00688>(
                        kAddr_Common_SetTailVolume_C00688, ctx, rt,
                        {kSound, static_cast<uint64_t>(static_cast<int64_t>(c.first)),
                         static_cast<uint64_t>(static_cast<int64_t>(c.second))});
                    return;
                }
                set(ctx, 29u, kSp);
                ::ga2::g_env.ctx = &ctx;
                const uint32_t f = kSound + kF;
                const float time = c.time < 0.0f ? 0.0f : c.time;
                const uint32_t bits = floatBitsOf(time), a = static_cast<uint32_t>(c.first),
                               b = static_cast<uint32_t>(c.second);
                if ((c.flags & 1u) != 0u)
                {
                    if (static_cast<int32_t>(c.deferred) >= 0)
                    {
                        put32(f - 4u, bits);
                        put32(f - 0x10u, a);
                        put32(f - 0xcu, b);
                    }
                    return;
                }
                if (static_cast<int32_t>(c.ready) < 0)
                    return;
                if (time > 0.0f)
                {
                    put32(f, c.flags | 2u);
                    put32(f - 0x28u, get32(f - 0x30u));
                    put32(f - 0x24u, get32(f - 0x2cu));
                    put32(f - 0x20u, a);
                    put32(f - 0x1cu, b);
                    put32(f + 4u, 0u);
                    put32(f + 8u, bits);
                    return;
                }
                for (const uint32_t at : {f - 0x30u, f - 0x28u, f - 0x20u})
                    put32(at, a);
                for (const uint32_t at : {f - 0x2cu, f - 0x24u, f - 0x1cu})
                    put32(at, b);
                put32(f, 0u);
                put32(f + 4u, 0u);
                put32(f + 8u, 0u);
                if (c.separate != 0u)
                {
                    (void)Game_SoundSetVoicePair_C04228(3u, static_cast<int16_t>(a), 0);
                    (void)Game_SoundSetVoicePair_C04228(0x10005u, 0, static_cast<int16_t>(b));
                }
                else
                {
                    (void)Game_SoundSetVoicePair_C04228(3u, static_cast<int16_t>(c.first / 2), 0);
                    (void)Game_SoundSetVoicePair_C04228(0x10005u, static_cast<int16_t>(c.second / 2), 0);
                }
            });
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        void tailCases()
        {
            const Tail cases[] = {
                {0x11u, 0u, 0u, 0u, 100, -201, 2.0f},
                {0x11u, 0u, 0x7fffffffu, 0u, 100, -201, -3.0f}, // a negative time is kept as 0
                {0x11u, 0u, 0x80000000u, 0u, 100, -201, 2.0f},  // deferred changes off
                {0x10u, 0x80000000u, 0u, 0u, 100, -201, 2.0f},  // no voices
                {0x10u, 1u, 0x80000000u, 0u, 100, -201, 0.5f},
                {0x14u, 0u, 0u, 1u, 0x1234, 0x2345, 0.001f},
                {0x14u, 0u, 0u, 1u, 0x1234, -0x2345, 0.0f},
                {0x14u, 0u, 0u, 0x80000000u, 7, -7, -1.0f},
                {0x14u, 0u, 0u, 0u, 101, -201, 0.0f}, // halves round towards 0
                {0x16u, 0u, 0u, 0u, -101, 0x1234, -0.5f},
            };
            for (const Tail &c : cases)
                GA2T_CHECK(runTail(c, false) == runTail(c, true));
        }
    }
#endif

    int runW196TailVolume()
    {
#if !GA2_DISC_IS(ZETTAI)
        tailCases();
#endif
        return 0;
    }
    GA2T_REGISTER(runW196TailVolume);
}
GA2_END_DISC_NS
