// t238: the sound effect channels, the scene music switches and the two event mode sound commands. Each native runs on a fiber
// thread from a seeded sound state; then the listing's callees and stores, written out here, run from the same state: guest
// memory below the stacks must come out the same.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_wave_t193.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/data_addr_wave_t238.h"
#include "w_t181_support.h"
#include "w_t237_support.h"

#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace w238s
    {
        using ::ga2::gptr;
        using namespace t237test;

        constexpr uint32_t perDisc238(uint32_t a, uint32_t b, uint32_t c, uint32_t d, uint32_t e)
        {
            return perDisc237(a, b, c, d, e);
        }
        constexpr uint32_t kChannels = kSelf, kScene = 0x00a50000u, kSceneVt = 0x00a50800u, kArgs = 0x00a51000u,
                           kTable = 0x00a52000u, kSlots = 0x00a53000u, kGens = 0x00a54000u, kEvent = 0x00a55000u;
        constexpr uint32_t kBgmObject = kSelf + perDisc238(0x7810u, 0xab50u, 0x8350u, 0xd850u, 0xab50u);

        // Postconditions run after run() has destroyed its World and restored the previous arena.
        // Read the native image captured while that World was still alive.
        std::vector<uint8_t> &nativeImage()
        {
            static std::vector<uint8_t> image;
            return image;
        }
        uint32_t word(uint32_t at)
        {
            uint32_t v;
            std::memcpy(&v, nativeImage().data() + at, 4);
            return v;
        }
        float wordF(uint32_t at)
        {
            float v;
            std::memcpy(&v, nativeImage().data() + at, 4);
            return v;
        }
        uint64_t &sceneResult()
        {
            static uint64_t value = 0u;
            return value;
        }
        void sceneStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            calls().push_back({get(*ctx, 4u), 0u, 0u, 0u});
            set(*ctx, 2u, sceneResult());
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        using Seed = std::function<void(World &)>;

        std::vector<uint8_t> run(const Seed &seed, const std::function<void()> &body, size_t &stubCalls)
        {
            World world;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seed(world);
            calls().clear();
            go(world, [&](R5900Context &, PS2Runtime &) { body(); });
            stubCalls = calls().size();
            std::vector<uint8_t> out(mem(0u), mem(0u) + 0x01f00000u);
            const uint32_t low = kSp - 0x4000u;
            if (low < out.size())
                std::memset(out.data() + low, 0, std::min<size_t>(0x4100u, out.size() - low));
            return out;
        }

        // `body` runs the native; `model` the listing's sequence. The memory left by the native stays for the caller's checks.
        void compare(const Seed &seed, const std::function<void()> &body, const std::function<void()> &model, int line)
        {
            size_t modelCalls = 0, nativeCalls = 0;
            const std::vector<uint8_t> want = run(seed, model, modelCalls);
            nativeImage() = run(seed, body, nativeCalls);
            const std::vector<uint8_t> &got = nativeImage();
            size_t i = 0;
            while (i < got.size() && got[i] == want[i])
                ++i;
            if (i != got.size())
                std::fprintf(stderr, "t238 sound line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i],
                             want[i]);
            GA2T_CHECK(i == got.size());
            GA2T_CHECK(nativeCalls == modelCalls);
        }

        // the voice manager (its slot +0x20 is stub237) and the group volumes
        void seedVoices(World &world)
        {
            seedScream(world);
            world.runtime.registerFunction(kStubA, &stub237);
            stubResult() = 0x52u;
            put32(kData_Word_VoiceManager_t227, kMgr);
            std::memset(mem(kMgr), 0, 0x100u);
            put32(kMgr, kVtable);
            put32(kMgr + 4u, 1u);
            std::memset(mem(kVtable), 0, 0x80u);
            putHalf(kVtable + 0x20u, 0x10u);
            put32(kVtable + 0x24u, kStubA);
            for (uint32_t i = 0; i < 360u; ++i)
                put32(kData_Table_ScreamGroupVolume_t227 + 4u * i, 0x7000u + i);
            std::memset(mem(kChannels), 0, 0x400u);
        }
        // entry n: a playing sound (state 3) whose level is 7
        uint32_t entryAt(uint32_t n) { return kEntry + 0x40u * n; }
        void seedPlaying(uint32_t n)
        {
            seedEntry(entryAt(n), 0x100u, 0x1111u + n, 3u);
            put32(entryAt(n) + 0x14u, 7u);
        }
        uint32_t channelAt(uint32_t i) { return kChannels + 0xa8u + 0x18u * i; }
        uint32_t voiceSlot(uint32_t i) { return kChannels + 0x68u + 4u * i; }
        uint32_t idleSlot(uint32_t i) { return kChannels + 0x48u + 4u * i; }
        // state, level, target, start, total, elapsed
        void channel(uint32_t i, uint32_t state, uint32_t level, uint32_t target, uint32_t start, float total, float elapsed)
        {
            const uint32_t at = channelAt(i);
            put32(at, state);
            put32(at + 4u, level);
            put32(at + 8u, target);
            put32(at + 0xcu, start);
            put32(at + 0x10u, floatBitsOf(total));
            put32(at + 0x14u, floatBitsOf(elapsed));
        }
        void elapsed(uint32_t i, float v) { put32(channelAt(i) + 0x14u, floatBitsOf(v)); }
        void level(uint32_t i, int32_t v)
        {
            put32(channelAt(i) + 4u, static_cast<uint32_t>(v));
            Game_SetVoiceClip_C00837(gptr<void>(voiceSlot(i)), v, 1u);
        }

        // ------------------------------------------------------------------------------------------------ vfn_2
        void updateCases()
        {
            const auto seed = [](World &w) {
                seedVoices(w);
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    seedPlaying(i);
                    put32(voiceSlot(i), entryAt(i));
                }
                channel(0u, 0u, 5u, 9u, 1u, 4.0f, 1.0f);            // inactive
                channel(1u, 1u, 5u, 9u, 1u, 4.0f, 1.0f);            // active, no fade
                channel(2u, 5u, 5u, 9u, 1u, 4.0f, 1.0f);            // its slot is empty: stopped
                put32(voiceSlot(2u), 0u);
                channel(3u, 5u, 5u, 0u, 0x100u, 4.0f, 0.5f);        // fading out
                channel(4u, 5u, 5u, 0u, 0x100u, 0.5f, 0.375f);      // faded out
                channel(5u, 3u, 5u, 110u, 10u, 4.0f, 1.0f);         // fading in
                channel(6u, 3u, 5u, 110u, 10u, 1.25f, 1.0f);        // arrives exactly now
                channel(7u, 7u, 5u, 110u, 10u, 4.0f, 1.0f);         // both bits: the fade out wins
                channel(8u, 3u, 5u, 0xfffffff6u, 0u, 3.0f, 0.0f);   // -0.833 truncates to 0
                channel(9u, 2u, 5u, 110u, 10u, 4.0f, 1.0f);         // bit 0 clear: skipped
                channel(10u, 3u, 5u, 0xffffff00u, 0u, 1.0f, 0.5f);  // a negative level
                channel(11u, 9u, 5u, 110u, 10u, 4.0f, 1.0f);        // other bits only
                channel(12u, 5u, 5u, 0u, 100u, 4.0f, 1.0f);         // the entry's state is 0: not ready, stopped
                put32(entryAt(12u) + 8u, 0u);
                channel(15u, 3u, 5u, 7u, 7u, 2.0f, 0.0f);           // the entry already has this level
            };
            compare(
                seed, [] { AdvMode_CAdvSeMgr_vfn_2(gptr<void>(kChannels), 0.25f); },
                [] {
                    Game_FadeOutVoiceChannel_C03543(gptr<void>(kChannels), 2u, 0.0f);
                    elapsed(3u, 0.75f);
                    level(3u, 208); // 256 - 256 * 0.75 / 4
                    elapsed(4u, 0.625f);
                    Game_FadeOutVoiceChannel_C03543(gptr<void>(kChannels), 4u, 0.0f);
                    elapsed(5u, 1.25f);
                    level(5u, 41); // 10 + 100 * 1.25 / 4 = 41.25
                    elapsed(6u, 1.25f);
                    put32(channelAt(6u), 1u);
                    level(6u, 110);
                    elapsed(7u, 1.25f);
                    level(7u, 41);
                    elapsed(8u, 0.25f);
                    level(8u, 0);
                    elapsed(10u, 0.75f);
                    level(10u, -192);
                    Game_FadeOutVoiceChannel_C03543(gptr<void>(kChannels), 12u, 0.0f);
                    elapsed(15u, 0.25f);
                    level(15u, 7);
                },
                __LINE__);
            GA2T_CHECK(word(channelAt(5u) + 4u) == 41u && word(channelAt(10u) + 4u) == static_cast<uint32_t>(-192));
            GA2T_CHECK(word(channelAt(6u)) == 1u && word(channelAt(4u) + 4u) == 0u && word(channelAt(9u) + 4u) == 5u);
        }

        // ------------------------------------------------------------------------------------------------ C03542
        void startCases()
        {
            const float nan = ::ga2::floatFromBits(0x7fc00000u);
            for (const uint64_t index : {uint64_t{0}, uint64_t{15}, uint64_t{16}, uint64_t{0x100000002ull},
                                         uint64_t{0xffffffffffffffffull}})
                for (const float time : {2.5f, 0.0f, -1.0f, nan})
                {
                    const uint32_t i = static_cast<uint32_t>(index) & 15u;
                    const auto seed = [&](World &w) {
                        seedVoices(w);
                        seedPlaying(i);
                        channel(i, 0x40u, 5u, 6u, 7u, 8.0f, 9.0f);
                        put32(voiceSlot(i), entryAt(i));
                    };
                    const bool fades = 0.0f < time;
                    compare(
                        seed,
                        [&] {
                            Game_StartSoundChannel_C03542(gptr<void>(kChannels), index, 0x22, 0x100000045ull, 725, time);
                        },
                        [&] {
                            if (index >= 16u)
                                return;
                            channel(i, fades ? 3u : 1u, fades ? 0u : 0x45u, 0x45u, fades ? 0u : 0x45u,
                                    fades ? time : 0.0f, 0.0f);
                            (void)Game_StartVoiceSlot_C00814(gptr<void>(voiceSlot(i)), 0x22, fades ? 0u : 0x45u, 725, 0u,
                                                             0u);
                        },
                        __LINE__);
                    if (index < 16u)
                    {
                        GA2T_CHECK(word(entryAt(i) + 0x10u) == 0x22u && word(entryAt(i) + 0x14u) == (fades ? 0u : 0x45u));
                        GA2T_CHECK(word(entryAt(i) + 0x18u) == 5u && word(entryAt(i) + 0x1cu) == 0u);
                    }
                }
        }

        // ------------------------------------------------------------------------------------------------ C03550
        void idleCases()
        {
            for (const uint32_t free : {0u, 3u, 7u, 8u})
            {
                const auto seed = [&](World &w) {
                    seedVoices(w);
                    for (uint32_t i = 0; i < 8u; ++i)
                    {
                        seedPlaying(i);
                        put32(idleSlot(i), entryAt(i));
                    }
                    // the slots from `free` on have entries whose state is 0
                    for (uint32_t i = free; i < 8u; ++i)
                        put32(entryAt(i) + 8u, 0u);
                };
                compare(
                    seed, [] { Game_PlaySoundOnIdleSlot_C03550(gptr<void>(kChannels), 0x33, 0x300u, -1); },
                    [&] {
                        if (free < 8u)
                            (void)Game_StartVoiceSlot_C00814(gptr<void>(idleSlot(free)), 0x33, 0x300u, -1, 0u, 0u);
                    },
                    __LINE__);
                for (uint32_t i = 0; i < 8u; ++i)
                    GA2T_CHECK(word(entryAt(i) + 0x10u) == (i == free ? 0x33u : 0u));
                if (free < 8u)
                    GA2T_CHECK(word(entryAt(free) + 0x14u) == 0x300u && word(entryAt(free) + 0x18u) == 359u);
            }
        }

        // ------------------------------------------------------------------------------------------------ C03552
        void stopAllCases()
        {
            const auto seed = [](World &w) {
                seedVoices(w);
                for (uint32_t i = 0; i < 24u; ++i)
                    seedPlaying(i);
                for (uint32_t i = 0; i < 16u; ++i)
                {
                    put32(voiceSlot(i), entryAt(i));
                    channel(i, i % 3u == 0u ? 0u : 1u, 5u, 6u, 7u, 8.0f, 9.0f);
                }
                for (uint32_t i = 0; i < 8u; ++i)
                    put32(idleSlot(i), i == 2u ? 0u : entryAt(16u + i));
            };
            compare(
                seed, [] { Game_StopAllSounds_C03552(gptr<void>(kChannels)); },
                [] {
                    for (uint32_t i = 0; i < 16u; ++i)
                        Game_FadeOutVoiceChannel_C03543(gptr<void>(kChannels), i, 0.0f);
                    for (uint32_t i = 0; i < 8u; ++i)
                        (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(idleSlot(i)));
                },
                __LINE__);
            GA2T_CHECK(word(channelAt(1u)) == 0u && word(channelAt(3u) + 4u) == 5u && word(channelAt(14u)) == 0u);
        }

        // ------------------------------------------------------------------------------------ C01080, C01090, C06729
        // the music manager: entry 1 is a stereo entry; entry 0 is the one playing
        void seedMusic(World &world)
        {
            constexpr uint32_t kHeader = kBlock;
            seedSound(world);
            t157test::seedStdio();
            std::memset(mem(kSelf), 0, 0xe000u);
            put32(kSelf + 8u, 3u);
            put32(kSelf + 0xa0u + 0xcu + 0x9cu, 2u);
            put32(kSelf + 0xa0u + 0xcu + 0x94u, kHeader);
            std::memset(mem(kHeader), 0, 0x20u);
            put32(kHeader + 8u, 1u);
            put32(kBgmObject, 3u);
            put32(kBgmObject + 8u, 0x40u);
            put32(kBgmObject + 0x20u, 0x41u);
            put32(kBgmObject + 0x38u, 11u);
            put32(kBgmObject + 0x3cu, 12u);
            put32(kBgmObject + 0x68u, 2u);
            put32(kData_Word_SndLimit_t193, 8u);
            put32(kData_Ptr_Bgm_t238, kSelf);
        }
        void stopMusic()
        {
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(gptr<void>(kSelf), 0.5f);
#else
            Common_BgmMgrStop_C00705(gptr<void>(kSelf), 0.5f);
#endif
        }

        template <class Native>
        void sceneCases(Native native, uint32_t activeAt, uint32_t stateAt, uint32_t state, uint32_t trackAt)
        {
            struct Case
            {
                uint32_t active, state;
                uint64_t query;
                bool queried, switched, stopped;
            };
            const Case cases[] = {{0u, state, 1u, false, false, false},
                                  {1u, state, 1u, true, true, false},
                                  {0x80000000u, state, 0x100000000ull, true, true, false},
                                  {1u, state, 0u, true, false, true},
                                  {1u, state + 1u, 1u, false, false, true},
                                  {1u, state - 1u, 1u, false, false, true}};
            for (const Case &k : cases)
            {
                const auto seed = [&](World &w) {
                    seedMusic(w);
                    w.runtime.registerFunction(kStubB, &sceneStub);
                    sceneResult() = k.query;
                    std::memset(mem(kScene), 0, 0x200u);
                    put32(kScene + activeAt, k.active);
                    put32(kScene + stateAt, k.state);
                    put32(kScene + trackAt, 1u);
                    put32(kScene + 0x18u, kSceneVt);
                    putHalf(kSceneVt + 0x20u, 0xfff8u);
                    put32(kSceneVt + 0x24u, kStubB);
                };
                compare(
                    seed, [&] { native(); },
                    [&] {
                        if (k.queried)
                            ::ga2::call<uint64_t(uint32_t)>(kStubB, kScene - 8u);
                        if (k.switched)
                            (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(kSelf), 1, 1u, 0.0f, 0.0f);
                        if (k.stopped)
                            stopMusic();
                    },
                    __LINE__);
                GA2T_CHECK(calls().size() == (k.queried ? 1u : 0u));
                if (k.queried && calls().size() == 1u)
                    GA2T_CHECK(static_cast<uint32_t>(calls()[0][0]) == kScene - 8u);
                if (k.switched)
                    GA2T_CHECK(word(kBgmObject + 0x30u) == 1u && word(kBgmObject + 0x38u) == 0x3fffu);
            }
        }

        // -------------------------------------------------------------------------------------------- C03787, C03788
        uint32_t handleOf(uint32_t index) { return ((0x10u + index) << 16) | index; }
        // the handle table (slot 1 is the channel manager) and the event mode object whose table word 4 names it
        void seedSingletons()
        {
            std::memset(mem(kTable), 0, 0x100u);
            put32(kTable + 4u, kSlots);
            put32(kTable + 8u, kSlots + 16u);
            put32(kTable + 0x14u, kGens);
            for (uint32_t k = 0; k < 4u; ++k)
            {
                put32(kSlots + 4u * k, k == 1u ? kChannels : 0u);
                put32(kGens + 4u * k, 0x10u + k);
            }
            std::memset(mem(kEvent), 0, 0x140u);
            put32(kEvent + 0x24u, handleOf(1u));
            put32(kData_Word_RaHandleTable_t238, kTable);
            put32(kData_Ptr_EventMode_t238, kEvent);
        }
        void seedCommand(World &w, uint32_t index, uint32_t w1, uint32_t w2)
        {
            seedVoices(w);
            seedSingletons();
            seedPlaying(index & 15u);
            channel(index & 15u, 1u, 0x71u, 6u, 7u, 8.0f, 9.0f);
            put32(voiceSlot(index & 15u), entryAt(index & 15u));
            put32(kArgs, index);
            put32(kArgs + 4u, w1);
            put32(kArgs + 8u, w2);
        }

        void changeCases()
        {
            struct Case
            {
                int64_t flags, count;
                uint32_t index, percent, ms;
                int32_t level;
                float time;
                int32_t result;
                bool acts;
            };
            const Case cases[] = {{0, 2, 2u, 50u, 1500u, 512, 0.5f, 0, true},
                                  {0, 3, 2u, 50u, 1500u, 512, 1.5f, 0, true},
                                  {0, 3, 15u, 100u, 0u, 1024, 0.0f, 0, true},
                                  {0, 3, 3u, 0xffffffffu, 0xfffffe0cu, -10, -0.5f, 0, true},
                                  {0, 0x100000000ll, 3u, 0x00400000u, 250u, 0, 0.25f, 0, true},
                                  {0, 2, 16u, 3u, 0u, 30, 0.5f, 0, true},
                                  {0, 2, 0xffffffffu, 3u, 0u, 30, 0.5f, 0, true},
                                  {0, 1, 2u, 50u, 0u, 0, 0.0f, 4, false},
                                  {0, -1, 2u, 50u, 0u, 0, 0.0f, 4, false},
                                  {1, 1, 2u, 50u, 0u, 0, 0.0f, 4, false},
                                  {1, 3, 2u, 50u, 0u, 0, 0.0f, 0, false},
                                  {0x100000000ll, 3, 2u, 50u, 0u, 0, 0.0f, 0, false}};
            for (const Case &k : cases)
            {
                const auto seed = [&](World &w) { seedCommand(w, k.index, k.percent, k.ms); };
                int32_t got = -7;
                compare(
                    seed,
                    [&] {
                        got = Game_ChangeSoundChannelCommand_C03787(1u, 2u, k.flags, k.count, gptr<uint32_t>(kArgs));
                    },
                    [&] {
                        if (k.acts)
                            Game_StartVoiceChannel_C03544(gptr<void>(kChannels),
                                                          static_cast<uint64_t>(
                                                              static_cast<int64_t>(static_cast<int32_t>(k.index))),
                                                          k.level, k.time);
                    },
                    __LINE__);
                GA2T_CHECK(got == k.result);
                if (k.acts && k.index < 16u)
                    GA2T_CHECK(word(channelAt(k.index) + 8u) == static_cast<uint32_t>(k.level));
                if (k.acts && k.index < 16u && 0.0f < k.time)
                    GA2T_CHECK(wordF(channelAt(k.index) + 0x10u) == k.time);
            }
        }

        void stopCommandCases()
        {
            struct Case
            {
                int64_t flags, count;
                uint32_t index, ms;
                float time;
                int32_t result;
                bool acts;
            };
            const Case cases[] = {{0, 1, 2u, 1500u, 0.0f, 0, true},  {0, 2, 2u, 1500u, 1.5f, 0, true},
                                  {0, 2, 15u, 0xfffffe0cu, -0.5f, 0, true},
                                  {0, 0x100000000ll, 3u, 250u, 0.25f, 0, true},
                                  {0, 2, 16u, 250u, 0.25f, 0, true}, {0, 2, 0xffffffffu, 250u, 0.25f, 0, true},
                                  {0, 0, 2u, 0u, 0.0f, 4, false},    {0, -1, 2u, 0u, 0.0f, 4, false},
                                  {1, 0, 2u, 0u, 0.0f, 4, false},    {1, 2, 2u, 0u, 0.0f, 0, false},
                                  {0x100000000ll, 2, 2u, 0u, 0.0f, 0, false}};
            for (const Case &k : cases)
            {
                const auto seed = [&](World &w) { seedCommand(w, k.index, k.ms, 0x55u); };
                int32_t got = -7;
                compare(
                    seed,
                    [&] { got = Game_StopSoundChannelCommand_C03788(1u, 2u, k.flags, k.count, gptr<uint32_t>(kArgs)); },
                    [&] {
                        if (k.acts)
                            Game_FadeOutVoiceChannel_C03543(gptr<void>(kChannels),
                                                            static_cast<uint64_t>(
                                                                static_cast<int64_t>(static_cast<int32_t>(k.index))),
                                                            k.time);
                    },
                    __LINE__);
                GA2T_CHECK(got == k.result);
                if (k.acts && k.index < 16u && 0.0f < k.time)
                    GA2T_CHECK(wordF(channelAt(k.index) + 0x10u) == k.time);
            }
        }

        // neither singleton exists yet: the table block, then the event mode object, are made; a new object's handle is 0
        void singletonCases()
        {
            constexpr uint32_t kEventBytes = perDisc238(0xf8u, 0x100u, 0xf8u, 0x138u, 0x100u);
            const auto seed = [](World &w) {
                seedVoices(w);
                t181test::seedDefaultHeap();
                put32(kData_Word_RaHandleTable_t238, 0u);
                put32(kData_Ptr_EventMode_t238, 0u);
                put32(kArgs, 16u); // no such channel
                put32(kArgs + 4u, 50u);
            };
            const auto make = [] {
                const gptr<void> table = C00059(0x144Cu);
                Common_InitRaHandleTables_C00077(table);
                put32(kData_Word_RaHandleTable_t238, table.addr);
                const gptr<void> event = C00059(kEventBytes);
                AdvMode_CEventMode_CEventMode(event);
                put32(kData_Ptr_EventMode_t238, event.addr);
                (void)HandleTable_GetValue(table, Game_GetTableWord14(event, 4u));
            };
            compare(
                seed, [] { (void)Game_ChangeSoundChannelCommand_C03787(0u, 0u, 0, 2, gptr<uint32_t>(kArgs)); }, make,
                __LINE__);
            GA2T_CHECK(word(kData_Word_RaHandleTable_t238) != 0u && word(kData_Ptr_EventMode_t238) != 0u);
            compare(
                seed, [] { (void)Game_StopSoundChannelCommand_C03788(0u, 0u, 0, 1, gptr<uint32_t>(kArgs)); }, make,
                __LINE__);
        }
    }

    int runW238Sound()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
        w238s::updateCases();
        w238s::startCases();
        w238s::idleCases();
        w238s::stopAllCases();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW238Sound);

    int runW238Commands()
    {
        const int before = ::ga2test::counters().failures;
        const ::ga2::Env saved = ::ga2::g_env;
#if GA2_FAMILY_IS(A)
        w238s::sceneCases(
            [] { Game_SwitchSceneBgm_C06729(::ga2::gptr<void>(w238s::kScene)); }, 0x158u, 0x12cu, 5u, 0x154u);
#else
        w238s::sceneCases(
            [] { Game_SwitchSceneBgm_C01080(::ga2::gptr<void>(w238s::kScene)); }, 0x11cu, 0xf8u, 3u, 0x118u);
        w238s::sceneCases(
            [] { Game_SwitchSceneBgm_C01090(::ga2::gptr<void>(w238s::kScene)); }, 0xf4u, 0xd4u, 3u, 0xf0u);
#endif
        w238s::changeCases();
        w238s::stopCommandCases();
        w238s::singletonCases();
        ::ga2::g_env = saved;
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW238Commands);
}
GA2_END_DISC_NS
