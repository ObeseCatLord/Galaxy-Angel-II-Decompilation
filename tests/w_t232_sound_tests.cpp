// t232: the music commands (C07157, C07221, C07227, C02855), the music player's messages (C06743) and the voice channels
// (C03543, C03544). Each native runs on a fiber thread from a seeded sound state; then the listing's calls and stores,
// written out here, run from the same state: guest memory below the stacks must come out the same.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t232.h"
#include "w_d1_support.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include "w_t194_support.h"

#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w232s
    {
        using ::ga2::gptr;
        using namespace t194test;
        using t115test::floatOf;
        using t115test::put16;

        constexpr uint32_t kMgr = 0x00a00000u, kEntry = 0x00a21000u, kSend = 0x00a22000u, kSendB = 0x00a24000u,
                           kRecords = 0x00a26000u, kRecordsB = 0x00a27000u, kHeader = 0x00a28000u, kScript = 0x00a30000u,
                           kRecord = 0x00a30100u, kBytes = 0x00a30200u, kArgs = 0x00a30300u, kPlayer = 0x00a31000u,
                           kObjects = 0x00a32000u, kValues = 0x00a34000u;
        constexpr uint32_t perDisc(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
        {
            const uint32_t values[5]{a, b, c, d, e}; // zettai, mugen-1, mugen-2, eigou-1, eigou-2
            return values[GA2_DISC];
        }
        constexpr uint32_t kMusic = perDisc(0x7810u, 0xab50u, 0x8350u, 0xd850u, 0xab50u);
        constexpr uint32_t kObject = kMgr + kMusic;

        void seedSound(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_SoundLockOwner_t165, 0xffffffffu);
            put32(kData_Byte_SoundLockCount_t165, 0u);
            put32(kData_Word_SndCmd_t185, 0xffffffffu);
            put32(kData_Word_SndCmdOffset_t185, 4u);
            put32(kData_Word_SndCmdCount_t185, 0u);
            put32(kData_Word_SndCmdSerial_t185, 9u);
            putHalf(kData_Half_SndCmdFull_t185, 0u);
            std::memset(mem(kData_Buf_SndCmd_t185), 0xee, 0x200u);
        }
        // the music manager: entry 1 is a stereo entry; entry 0 is the one playing
        void seedMusic(World &world)
        {
            seedSound(world);
            t157test::seedStdio();
            std::memset(mem(kMgr), 0, 0xe000u);
            put32(kMgr + 8u, 3u);
            put32(kMgr + 0xa0u + 0xcu + 0x9cu, 2u);
            put32(kMgr + 0xa0u + 0xcu + 0x94u, kHeader);
            std::memset(mem(kHeader), 0, 0x20u);
            put32(kHeader + 8u, 1u);
            put32(kObject, 3u);
            put32(kObject + 8u, 0x40u);
            put32(kObject + 0x20u, 0x41u);
            put32(kObject + 0x30u, 0u);
            put32(kObject + 0x38u, 11u);
            put32(kObject + 0x3cu, 12u);
            put32(kObject + 0x68u, 2u);
            put32(kData_Word_SndLimit_t193, 8u);
            put32(kData_Ptr_Bgm_t232, kMgr);
        }
        void seedScream(World &world)
        {
            seedPrinter(world.runtime);
            put32(kData_Word_ScreamIndex_t200, 0u);
            put32(kData_Ptr_ScreamSend_t200, kSend);
            put32(kData_Ptr_ScreamSend_t200 + 4u, kSendB);
            std::memset(mem(kSend), 0xcc, 0x1200u);
            std::memset(mem(kRecords), 0xcc, 0x100u);
            put32(kSend, 0u);
            put32(kData_Word_ScreamFree_t200, 0xff0u);
            put32(kData_Word_ScreamFree_t200 + 4u, 0xff0u);
            put32(kData_Ptr_ScreamRecords_t200, kRecords);
            put32(kData_Ptr_ScreamRecords_t200 + 4u, kRecordsB);
            put32(kData_Word_ScreamHold_t200, 1u);
            put32(kData_Word_ScreamPending_t200, 0u);
            put32(kData_Word_ScreamQuiet_t200, 1u);
            put32(kData_Word_ScreamLoadPending_t190, 0u);
        }

        // memory below 0x01f00000 (under the thread stacks' dead frames) after `body` ran on a fiber thread
        template <class Seed, class Body>
        std::vector<uint8_t> image(Seed seed, Body body)
        {
            World world;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seed(world);
            onThread(world, [&](R5900Context &c, PS2Runtime &) {
                c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                set(c, 29u, kSp);
                ::ga2::g_env.ctx = &c;
                body();
            });
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x01f00000u);
            const uint32_t low = kSp - 0x4000u;
            if (low < out.size())
                std::memset(out.data() + low, 0, std::min<size_t>(0x4100u, out.size() - low));
            return out;
        }

        template <class Seed, class Native, class Model>
        std::vector<uint8_t> compare(Seed seed, Native native, Model model, int line)
        {
            const std::vector<uint8_t> got = image(seed, native), want = image(seed, model);
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i != got.size())
                std::fprintf(stderr, "t232 sound line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
            return got;
        }
        uint32_t word(const std::vector<uint8_t> &out, uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, out.data() + at, 4u);
            return v;
        }

        void seedScript(uint8_t index, uint32_t tableWord)
        {
            put32(kScript, kRecord);
            put32(kRecord + 8u, kBytes);
            put32(kBytes, 0u);
            *mem(kBytes + 2u) = index;
            put32(kBytes + 4u, tableWord);
        }

        void switchEntry(int64_t index, uint32_t volume, uint64_t once, float fadeOut, float fadeIn)
        {
#if GA2_DISC_IS(ZETTAI)
            (void)Game_SwitchBgmEntry_C06701(gptr<void>(kMgr), index, volume, volume, once, fadeOut, fadeIn);
#else
            (void)Game_SwitchBgmEntry_C00696(gptr<void>(kMgr), index, volume, volume, once, fadeOut, fadeIn);
#endif
        }

#if GA2_FAMILY_IS(A)
        void scriptSwitch()
        {
            const auto seed = [](World &w) {
                seedMusic(w);
                seedScript(1u, 0u);
            };
            const auto out = compare(seed, [] { GA2T_CHECK(Game_SwitchBgmToScriptEntry_C07157(gptr<void>(kScript)) == 0); },
                                     [] { switchEntry(1, 0x3fffu, 1u, 0.0f, 0.0f); }, __LINE__);
            GA2T_CHECK(word(out, kObject + 0x30u) == 1u && word(out, kObject + 0x38u) == 0x3fffu &&
                       word(out, kObject + 0x3cu) == 0x3fffu);
        }

        void argumentSwitch()
        {
            struct Case
            {
                int64_t busy, count;
                int32_t result;
                bool call;
                uint32_t volume;
                uint64_t once;
                float fadeOut, fadeIn;
            };
            const Case cases[] = {
                {0, 0, 4, false, 0u, 0u, 0.0f, 0.0f},
                {0, 6, 4, false, 0u, 0u, 0.0f, 0.0f},
                {0, 0x100000001ll, 4, false, 0u, 0u, 0.0f, 0.0f},
                {1, 1, 0, false, 0u, 0u, 0.0f, 0.0f},
                {0x100000000ll, 1, 0, false, 0u, 0u, 0.0f, 0.0f},
                {0, -1, 0, true, 0x3fffu, 1u, 0.5f, 0.0f},
                {0, 1, 0, true, 0x3fffu, 1u, 0.5f, 0.0f},
                {0, 2, 0, true, 0x3fffu, 1u, 2.5f, 0.0f},
                {0, 3, 0, true, 0x3fffu, 1u, 2.5f, 1.5f},
                {0, 4, 0, true, 8191u, 1u, 2.5f, 1.5f},
                {0, 5, 0, true, 8191u, 0u, 2.5f, 1.5f},
            };
            for (const Case &k : cases)
                for (const bool guest : {false, true})
                {
                    const auto seed = [](World &w) {
                        seedMusic(w);
                        const uint32_t words[]{1u, 2500u, 1500u, 50u, 0u};
                        for (uint32_t i = 0; i < 5u; ++i)
                            put32(kArgs + 4u * i, words[i]);
                    };
                    compare(
                        seed,
                        [&] {
                            R5900Context &c = *::ga2::g_env.ctx;
                            int32_t result;
                            if (guest)
                            {
                                set(c, 6u, static_cast<uint64_t>(k.busy));
                                set(c, 7u, static_cast<uint64_t>(k.count));
                                set(c, 8u, kArgs);
                                const uint32_t pc = c.pc;
                                c.pc = kAddr_Game_SwitchBgmFromArgs_C07221;
                                ::ga2::abi::callin<&Game_SwitchBgmFromArgs_C07221, 0u>(::ga2::g_arena, &c,
                                                                                      ::ga2::g_env.runtime);
                                result = static_cast<int32_t>(get(c, 2u));
                                c.pc = pc;
                            }
                            else
                                result = Game_SwitchBgmFromArgs_C07221(0u, 0u, k.busy, k.count, gptr<uint32_t>(kArgs));
                            GA2T_CHECK(result == k.result);
                        },
                        [&] {
                            if (k.call)
                                switchEntry(1, k.volume, k.once, k.fadeOut, k.fadeIn);
                        },
                        __LINE__);
                }
        }

        void argumentPlay()
        {
            struct Case
            {
                int64_t count;
                int32_t result;
                bool call;
                uint32_t volume;
                uint64_t once;
            };
            const Case cases[] = {
                {0, 4, false, 0u, 0u},          {4, 4, false, 0u, 0u},          {-1, 4, false, 0u, 0u},
                {1, 0, true, 0x3fffu, 1u},      {2, 0, true, 8191u, 1u},        {3, 0, true, 8191u, 0u},
                {0x100000001ll, 0, true, 8191u, 0u}, // count - 1 is 32-bit, the arms compare the whole register
            };
            for (const Case &k : cases)
            {
                const auto seed = [](World &w) {
                    seedMusic(w);
                    put32(kObject + 0x68u, 0x40u);
                    put32(kArgs, 1u);
                    put32(kArgs + 4u, 50u);
                    put32(kArgs + 8u, 0u);
                };
                compare(
                    seed,
                    [&] {
                        GA2T_CHECK(Game_PlayBgmFromArgs_C07227(0u, 0u, 0u, k.count, gptr<uint32_t>(kArgs)) == k.result);
                    },
                    [&] {
                        if (!k.call)
                            return;
#if GA2_DISC_IS(ZETTAI)
                        (void)Game_PlayBgmEntryOnce_C06702(gptr<void>(kMgr), 1, k.volume, k.volume, k.once);
#else
                        (void)Game_PlayBgmEntryOnce_C00697(gptr<void>(kMgr), 1, k.volume, k.volume, k.once);
#endif
                    },
                    __LINE__);
            }
        }
#else
        void scriptSwitchAndVolume()
        {
            // the manager's tail word is the playing entry (object +0x30): 1 is already it, 0 is not
            for (const uint32_t playing : {0u, 1u})
            {
                const auto seed = [&](World &w) {
                    seedMusic(w);
                    put32(kObject + 0x30u, playing);
                    put32(kObject + 0x68u, 0u);
                    seedScript(1u, 80u);
                };
                const auto out = compare(
                    seed, [] { GA2T_CHECK(Game_SwitchBgmAndVolume_C02855(gptr<void>(kScript)) == 0); },
                    [&] {
                        if (playing != 1u)
                            switchEntry(1, 0x3fffu, 1u, 0.0f, 0.0f);
                        Common_SetTailVolumeBoth_C00701(gptr<void>(kMgr), 80, 0.0f);
                    },
                    __LINE__);
                GA2T_CHECK(word(out, kObject + 0x30u) == 1u);
            }
        }
#endif

#if !GA2_DISC_IS(EIGOU_1)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kPlaying = 0x98u, kState = 0x84u, kCount = 0x80u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kPlaying = 0x94u, kState = 0x80u, kCount = 0x7cu;
#else
        constexpr uint32_t kPlaying = 0x9cu, kState = 0x84u, kCount = 0x80u;
#endif
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kValuesAt = 0x3cu, kTableAt = 0x38u, kPickAt = 0x88u;
#else
        constexpr uint32_t kValuesAt = 0x40u, kTableAt = 0x3cu, kPickAt = 0x8cu;
#endif

        void playerStop()
        {
            for (const int64_t value : {int64_t{0}, int64_t{1}, int64_t{2}, int64_t{0x100000001ll}})
                for (const uint32_t playing : {0u, 5u})
                {
                    const auto seed = [&](World &w) {
                        seedMusic(w);
                        std::memset(mem(kPlayer), 0, 0x200u);
                        std::memset(mem(kObjects), 0, 0x400u);
                        std::memset(mem(kValues), 0, 0x400u);
                        put32(kPlayer + 4u, 0x4321u);
                        for (uint32_t i = 0; i < 4u; ++i)
                        {
                            put32(kPlayer + 0x20u + 4u * i, kObjects + 0x100u * i);
                            put32(kPlayer + kValuesAt + 0x10u * i, kValues + 0x40u * i);
                            put32(kPlayer + kTableAt + 0x10u * i, kValues + 0x40u * i);
                        }
                        put32(kPlayer + kPlaying, playing);
                        put32(kPlayer + kState, 7u);
                        put32(kPlayer + kCount, 9u);
                        put32(kPlayer + kPickAt, 2u);
                    };
                    compare(
                        seed, [&] { COmakeBgmPlayer_vfn_4(gptr<void>(kPlayer), 7, value); },
                        [&] {
                            if (playing == 0u)
                                return;
#if GA2_DISC_IS(ZETTAI)
                            Game_FadeOutBgm_C06709(gptr<void>(kMgr), value == 1 ? 0.0f : 0.5f);
#else
                            Common_BgmMgrStop_C00705(gptr<void>(kMgr), value == 1 ? 0.0f : 0.5f);
#endif
                            put32(kPlayer + kPlaying, 0u);
                            put32(kPlayer + kState, 2u);
                            put32(kPlayer + kCount, 0u);
                            (void)Game_ReplaceFourReferences_C06754(gptr<void>(kPlayer));
                        },
                        __LINE__);
                }
        }

        void playerSwitch()
        {
            struct Case
            {
                int64_t message, value;
                uint32_t held, stored;
                bool call;
            };
            const Case cases[] = {
                {6, 0, 0u, 0u, false},  {6, 3, 1u, 1u, false}, {6, 3, 0u, 1u, true}, {6, 0x100000000ll, 0u, 1u, true},
                {6, 0, 1u, 0u, true},   {6, 1, 2u, 1u, true},  {5, 1, 0u, 0u, false}, {0x100000006ll, 1, 0u, 0u, false},
            };
            for (const Case &k : cases)
                for (const bool guest : {false, true})
                {
                    t115test::Env env;
                    GA2T_CHECK(env.ok);
                    ::t115test::stubs().reset();
                    env.prepare();
                    ::ga2::g_env.ctx = &env.ctx;
                    constexpr uint32_t kTable = kValues + 0x800u;
                    std::memset(mem(kPlayer), 0, 0x200u);
                    put32(kPlayer + 0xcu, k.held);
                    put32(kPlayer + 0x10u, kTable);
                    put16(kTable + 0x38u, 0xfff8u);
                    put32(kTable + 0x3cu, t115test::stubAddress(0));
                    (void)t115test::invoke<&COmakeBgmPlayer_vfn_4>(env, guest, kAddr_COmakeBgmPlayer_vfn_4,
                                                                   gptr<void>(kPlayer), k.message, k.value);
                    GA2T_CHECK(!guest || env.preserved());
                    GA2T_CHECK(get32(kPlayer + 0xcu) == k.stored);
                    GA2T_CHECK(::t115test::stubs().seen.size() == (k.call ? 1u : 0u));
                    if (k.call && ::t115test::stubs().seen.size() == 1u)
                    {
                        const auto &seen = ::t115test::stubs().seen[0];
                        GA2T_CHECK(static_cast<uint32_t>(seen.a0) == kPlayer - 8u && seen.a1 == 6u && seen.a2 == k.stored);
                    }
                }
        }
#endif

        // ------------------------------------------------------------------------------------------- voice channels
        constexpr uint32_t kChannels = kMgr;

        void seedChannel(World &world, uint32_t index, uint32_t flags)
        {
            seedScream(world);
            std::memset(mem(kChannels), 0, 0x400u);
            const uint32_t at = kChannels + 0xa8u + 0x18u * index;
            put32(at, flags);
            for (uint32_t i = 1u; i < 6u; ++i)
                put32(at + 4u * i, 0x71000000u + i);
            put32(kChannels + 0x68u + 4u * index, kEntry);
            std::memset(mem(kEntry), 0, 0x40u);
            put32(kEntry, 0x100u);
            put32(kEntry + 4u, 0x1111u);
            put32(kEntry + 8u, 3u);
            put32(kEntry + 0x14u, 7u);
            put32(kData_Word_VoiceManager_t227, kChannels + 0x300u);
        }

        void channels()
        {
            const float nan = floatOf(0x7fc00000u);
            for (const uint64_t index : {uint64_t{2}, uint64_t{15}, uint64_t{16}, uint64_t{0x100000002ull}})
                for (const uint32_t flags : {0u, 1u, 3u, 5u, 9u})
                    for (const float time : {0.0f, -1.0f, 2.5f, nan})
                    {
                        const uint32_t channel = static_cast<uint32_t>(index) & 15u;
                        const uint32_t at = kChannels + 0xa8u + 0x18u * channel;
                        const uint32_t slot = kChannels + 0x68u + 4u * channel;
                        const auto seed = [&](World &w) { seedChannel(w, channel, flags); };
                        const bool active = index < 16u && (flags & 1u) != 0u;
                        const bool atOnce = time <= 0.0f;

                        // C03544: change the clip (the whole register reaches the slot)
                        constexpr int64_t kClip = 0x100000009ll;
                        compare(
                            seed, [&] { Game_StartVoiceChannel_C03544(gptr<void>(kChannels), index, kClip, time); },
                            [&] {
                                if (!active || (flags & 4u) != 0u)
                                    return;
                                if (atOnce)
                                {
                                    put32(at, flags & ~2u);
                                    put32(at + 8u, 9u);
                                    put32(at + 0x14u, 0u);
                                    put32(at + 0xcu, 9u);
                                    put32(at + 0x10u, 0u);
                                    put32(at + 4u, 9u);
                                    Game_SetVoiceClip_C00837(gptr<void>(slot), kClip, 1u);
                                }
                                else
                                {
                                    put32(at, flags | 2u);
                                    put32(at + 8u, 9u);
                                    put32(at + 0x10u, floatBitsOf(time));
                                    put32(at + 0xcu, 0x71000001u);
                                    put32(at + 0x14u, 0u);
                                }
                            },
                            __LINE__);

                        // C03543: fade out
                        compare(
                            seed, [&] { Game_FadeOutVoiceChannel_C03543(gptr<void>(kChannels), index, time); },
                            [&] {
                                if (!active)
                                    return;
#if GA2_DISC_IS(EIGOU_1)
                                put32(at, (flags | 4u) & ~2u);
                                put32(at + 8u, 0u);
#endif
                                if (atOnce)
                                {
#if GA2_DISC_IS(EIGOU_1)
                                    Game_SetVoiceClip_C00837(gptr<void>(slot), 0, 1u);
#endif
                                    (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(slot));
                                    for (uint32_t i = 0; i < 6u; ++i)
                                        put32(at + 4u * i, 0u);
                                }
                                else
                                {
                                    put32(at, (flags | 4u) & ~2u);
                                    put32(at + 8u, 0u);
                                    put32(at + 0x10u, floatBitsOf(time));
                                    put32(at + 0xcu, 0x71000001u);
                                    put32(at + 0x14u, 0u);
                                }
                            },
                            __LINE__);
                    }
        }
    }

    int runW232Sound()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
#if GA2_FAMILY_IS(A)
        w232s::scriptSwitch();
        w232s::argumentSwitch();
        w232s::argumentPlay();
#else
        w232s::scriptSwitchAndVolume();
#endif
#if !GA2_DISC_IS(EIGOU_1)
        w232s::playerStop();
        w232s::playerSwitch();
#endif
        w232s::channels();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW232Sound);
}
GA2_END_DISC_NS
