// t209: the voice request of C03764 (eigou-1). It ends in the sound command of C00664, so it runs on an EE thread; the
// model writes the bytes of the listing and calls C00664 with its arguments.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t209.h"
#include "w_t194_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
#if GA2_DISC_IS(EIGOU_1)
    using namespace t194test;

    namespace
    {
        constexpr uint32_t kVoice = 0x00630000u, kSelf = 0x00631000u, kParams = 0x00632000u;

        std::vector<uint8_t> voiceImage()
        {
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x2000000u);
            std::memset(out.data() + kSp - 0x1000u, 0, 0x1100u); // the dead stack
            return out;
        }

        struct Voice
        {
            uint64_t mode;
            int32_t entry, volume, pan, third;
            // expected
            int32_t result;
            uint32_t active, requested, scaled, usedPan, usedThird;
        };

        void seedVoiceWorld(PS2Runtime &runtime, const Voice &v)
        {
            seedPrinter(runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdOffset_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 7u);
            seedPackets(0u);
            seedClient(kData_Obj_SndRpcClient_t185);
            put32(kData_Ptr_VoiceSelf_t209, kVoice);
            put32(kVoice + 0xa8u, 9u);
            for (const uint32_t o : {0xc0u, 0xc4u, 0xc8u, 0xccu})
                put32(kVoice + o, 0x55u);
            put32(kSelf + 0xccu, 0x99999999u);
            put32(kParams, static_cast<uint32_t>(v.entry));
            put32(kParams + 4u, static_cast<uint32_t>(v.volume));
            put32(kParams + 8u, static_cast<uint32_t>(v.pan));
            put32(kParams + 0xcu, static_cast<uint32_t>(v.third));
        }

        void voiceRequestCases()
        {
            constexpr uint64_t kHigh = 0x100000000ull; // positive, the low word is 0
            const uint32_t half = 37u * 0x7fffu / 100u;
            const Voice cases[] = {
                // negative modes: nothing happens
                {~0ull, 3, 37, 1, 2, 4, 9u, 0x55u, 0x55u, 0x55u, 0x55u},
                {0x8000000000000000ull, 7, 37, 1, 2, 4, 9u, 0x55u, 0x55u, 0x55u, 0x55u},
                // the clearing request
                {0u, 7, 37, 1, 2, 0, 0u, 4u, 0xf5cu, 0u, 0u},
                {1u, 7, 37, 1, 2, 0, 0u, 4u, 0xf5cu, 0u, 0u},
                {4u, 0, 37, 1, 2, 0, 0u, 4u, 0xf5cu, 0u, 0u},
                {4u, -1, 37, 1, 2, 0, 0u, 4u, 0xf5cu, 0u, 0u},
                {4u, INT32_MIN, 37, 1, 2, 0, 0u, 4u, 0xf5cu, 0u, 0u},
                // a voice: what each mode and entry let through
                {2u, 7, 37, 1, 2, 0, 1u, 7u, half, 0u, 0u},
                {3u, 7, 37, 5, 6, 0, 1u, 7u, half, 5u, 0u},
                {4u, 8, 37, 5, 6, 0, 1u, 8u, half, 5u, 6u},
                {4u, 6, 37, 5, 6, 0, 1u, 6u, half, 0u, 0u},
                {4u, 9, 37, 5, 6, 0, 1u, 9u, half, 0u, 0u},
                {4u, 1, 37, 5, 6, 0, 1u, 1u, half, 0u, 0u},
                {4u, 0x107, 37, 5, 6, 0, 1u, 0x107u, half, 0u, 0u},
                {kHigh, 7, 37, 5, 6, 0, 1u, 7u, half, 5u, 6u},
                {0xffffffffull, 7, 37, 5, 6, 0, 1u, 7u, half, 5u, 6u},
                // clamps
                {4u, 7, -5, -1, -100, 0, 1u, 7u, 0u, 0u, 0u},
                {4u, 7, 0, 0, 0, 0, 1u, 7u, 0u, 0u, 0u},
                {4u, 7, 100, 127, 127, 0, 1u, 7u, 0x7fffu, 127u, 127u},
                {4u, 7, 101, 128, 128, 0, 1u, 7u, 0x7fffu, 127u, 127u},
                {4u, 7, INT32_MAX, INT32_MAX, INT32_MAX, 0, 1u, 7u, 0x7fffu, 127u, 127u},
                {4u, 7, INT32_MIN, INT32_MIN, INT32_MIN, 0, 1u, 7u, 0u, 0u, 0u},
            };
            for (const Voice &v : cases)
            {
                std::vector<uint8_t> got, want;
                int32_t result = 1234;
                {
                    World world;
                    seedVoiceWorld(world.runtime, v);
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &rt) {
                            result = static_cast<int32_t>(enter<&Game_RequestVoiceParams_C03764>(
                                kAddr_Game_RequestVoiceParams_C03764, ctx, rt,
                                {kSelf, 0x1111111122222222ull, 0x3333333344444444ull, v.mode, kParams}));
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    got = voiceImage();
                }
                {
                    World world;
                    seedVoiceWorld(world.runtime, v);
#ifdef runNative
                    ::origcheck::readOnlyData();
#endif
                    world.run(
                        [&](R5900Context &ctx, PS2Runtime &) {
                            set(ctx, 29u, kSp);
                            ::ga2::g_env.ctx = &ctx;
                            if (v.result != 0)
                                return;
                            const uint32_t volume = v.active == 0u
                                                        ? 0u
                                                        : static_cast<uint32_t>(v.volume < 0 ? 0
                                                                                : v.volume > 100 ? 100
                                                                                                 : v.volume);
                            *mem(kSelf + 0xccu) = static_cast<uint8_t>(v.active == 0u ? 0u : v.requested);
                            *mem(kSelf + 0xcdu) = static_cast<uint8_t>(volume);
                            *mem(kSelf + 0xceu) = static_cast<uint8_t>(v.usedPan);
                            *mem(kSelf + 0xcfu) = static_cast<uint8_t>(v.usedThird);
                            Common_RequestVoice_C00664(gptr<void>(kVoice), v.active, v.requested, v.scaled, v.usedPan,
                                                       v.usedThird, 1u);
                        },
                        [](R5900Context &, PS2Runtime &) {}, 2);
                    want = voiceImage();
                }
                GA2T_CHECK(got == want);
                GA2T_CHECK(result == v.result);
                const auto word = [&](uint32_t at) {
                    uint32_t x;
                    std::memcpy(&x, got.data() + at, 4u);
                    return x;
                };
                GA2T_CHECK(word(kVoice + 0xa8u) == v.active);
                if (v.active == 1u)
                    GA2T_CHECK(word(kVoice + 0xc0u) == v.requested && word(kVoice + 0xc4u) == v.scaled &&
                               word(kVoice + 0xc8u) == v.usedPan && word(kVoice + 0xccu) == v.usedThird);
                if (v.result != 0)
                    GA2T_CHECK(word(kSelf + 0xccu) == 0x99999999u);
            }
        }
    }
#endif

    int runW209Voice()
    {
        const int before = ::ga2test::counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        voiceRequestCases();
#endif
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW209Voice);
}
GA2_END_DISC_NS
