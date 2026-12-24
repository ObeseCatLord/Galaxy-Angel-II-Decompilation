// t232: script commands and a player message that change the background music. zettai has its own copies of the music
// manager's start and switch (C06702, C06701), the other discs use C00697 and C00696. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t232.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    int64_t sx232b(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }

#if GA2_FAMILY_IS(A)
    // (percent * 0x3fff) / 100 with the 32-bit product of the original.
    uint32_t volume232(uint32_t percent)
    {
        return static_cast<uint32_t>(trap::divLo(static_cast<int32_t>(percent * 0x3fffu), 100));
    }
#endif

    void switchEntry232(uint32_t manager, int64_t index, uint32_t left, uint32_t right, uint64_t once, float fadeOut,
                        float fadeIn)
    {
#if GA2_DISC_IS(ZETTAI)
        (void)Game_SwitchBgmEntry_C06701(gptr<void>(manager), index, left, right, once, fadeOut, fadeIn);
#else
        (void)Game_SwitchBgmEntry_C00696(gptr<void>(manager), index, left, right, once, fadeOut, fadeIn);
#endif
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x001bd440, mugen-2 0x001beee0; cluster C07157
// Switches the music (no fades, full volume) to the entry named by script byte 0. The manager pointer is read before that
// byte. Frame 0x10: s0 +0, ra +8.
int32_t Game_SwitchBgmToScriptEntry_C07157(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t manager = at<uint32_t>(kData_Ptr_Bgm_t232);
    const int32_t index = Common_GetIndexedByte2(self, 0u);
    switchEntry232(manager, index, 0x3fffu, 0x3fffu, 1u, 0.0f, 0.0f);
    return 0;
}

// orig zettai 0x001ecfb0, mugen-2 0x001eea68; cluster C07221
// Switch command with `count` argument words at `args` (a3 and t0): count 0 or above 5 is error 4, a non-zero a2 does nothing.
// Word 0 is the entry; words 1 and 2 the fades in milliseconds (0.5 s and 0 when absent); word 3 the volume in percent
// (full when absent); word 4 whether to play once (yes when absent). Frame 0x10: ra +0.
int32_t Game_SwitchBgmFromArgs_C07221(uint64_t unk_a0, uint64_t unk_a1, int64_t busy, int64_t count, gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (count == 0 || !(count < 6))
        return 4;
    if (busy != 0)
        return 0;
    const uint32_t words = args.addr;
    const uint32_t index = at<uint32_t>(words);
    float fadeOut = ::ga2::floatFromBits(0x3f000000u);
    uint32_t volume = 0x3fffu;
    float fadeIn = 0.0f;
    uint64_t once = 1u;
    const float thousand = ::ga2::floatFromBits(0x447a0000u);
    if (!(count < 2))
        fadeOut = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(at<uint32_t>(words + 4u))), thousand);
    if (!(count < 3))
        fadeIn = ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(at<uint32_t>(words + 8u))), thousand);
    if (!(count < 4))
        volume = volume232(at<uint32_t>(words + 0xcu));
    if (!(count < 5))
        once = at<uint32_t>(words + 0x10u) != 0u ? 1u : 0u;
    switchEntry232(at<uint32_t>(kData_Ptr_Bgm_t232), sx232b(index), volume, volume, once, fadeOut, fadeIn);
    return 0;
}

// orig zettai 0x001ef6f8, mugen-2 0x001f11b0; cluster C07227
// Play command with `count` argument words: count - 1 (32-bit) not below 3 is error 4. Word 0 is the entry, word 1 the volume in
// percent, word 2 whether to play once. The arms test the whole count register. Frame 0x10: ra +0.
int32_t Game_PlayBgmFromArgs_C07227(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, int64_t count, gptr<uint32_t> args)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (!(static_cast<uint32_t>(count) - 1u < 3u))
        return 4;
    const uint32_t words = args.addr;
    uint32_t volume = 0x3fffu;
    uint64_t once = 1u;
    const uint32_t index = at<uint32_t>(words);
    if (!(count < 2))
        volume = volume232(at<uint32_t>(words + 4u));
    if (!(count < 3))
        once = at<uint32_t>(words + 8u) != 0u ? 1u : 0u;
    const uint32_t manager = at<uint32_t>(kData_Ptr_Bgm_t232);
#if GA2_DISC_IS(ZETTAI)
    (void)Game_PlayBgmEntryOnce_C06702(gptr<void>(manager), sx232b(index), volume, volume, once);
#else
    (void)Game_PlayBgmEntryOnce_C00697(gptr<void>(manager), sx232b(index), volume, volume, once);
#endif
    return 0;
}
#else
// orig mugen-1 0x001c0718, eigou-1 0x001c7970, eigou-2 0x001c12b0; cluster C02855
// Switches to the entry named by script byte 0 (C00504 on eigou-1) unless the manager's tail word already names it, then sets
// both volumes to script table word 0. Returns 0. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18. The dossier's block goes on
// with another routine behind the return.
int32_t Game_SwitchBgmAndVolume_C02855(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    const int32_t index = static_cast<int32_t>(Common_GetByte2OfTableAtWord8(self, 0));
#else
    const int32_t index = Common_GetIndexedByte2(self, 0u);
#endif
    const uint32_t current = Common_SelectTailWord(gptr<void>(at<uint32_t>(kData_Ptr_Bgm_t232)));
    if (static_cast<int32_t>(current) != index)
        switchEntry232(at<uint32_t>(kData_Ptr_Bgm_t232), index, 0x3fffu, 0x3fffu, 1u, 0.0f, 0.0f);
    const uint32_t manager = at<uint32_t>(kData_Ptr_Bgm_t232);
    const uint32_t volume = Common_GetTableWord(gptr<uint32_t>(self.addr), 0);
    Common_SetTailVolumeBoth_C00701(gptr<void>(manager), static_cast<int32_t>(volume), 0.0f);
    return 0;
}
#endif

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x001437c0, mugen-1 0x00145c58, mugen-2 0x001440d8, eigou-2 0x00146780; cluster C06743
// COmakeBgmPlayer::vfn_4 (RTTI). Message 6 stores (value != 0) in the word +0xc and, when it changed, calls slot +0x38 of the
// vtable +0x10 (a1 is still 6, a2 the flag). Message 7, when a track is playing, fades it out (at once when value is 1, else over
// 0.5 s), marks the player stopped and redraws the four references. Frame 0x10: s0 +0, ra +8.
void COmakeBgmPlayer_vfn_4(gptr<void> self, int64_t message, int64_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kPlaying = 0x98u, kState = 0x84u, kCount = 0x80u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kPlaying = 0x94u, kState = 0x80u, kCount = 0x7cu;
#else
    constexpr uint32_t kPlaying = 0x9cu, kState = 0x84u, kCount = 0x80u;
#endif
    const uint32_t object = self.addr;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    if (message == 6)
    {
        const uint64_t flag = value != 0 ? 1u : 0u;
        if (static_cast<int64_t>(flag) == sx232b(at<uint32_t>(object + 0xcu)))
            return;
        const uint32_t table = at<uint32_t>(object + 0x10u);
        at<uint32_t>(object + 0xcu) = static_cast<uint32_t>(flag);
        const uint32_t slot = table + 0x38u;
        const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
        const uint32_t function = at<uint32_t>(slot + 4u);
        ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(function, object + adjust, 6u, flag);
    }
    else if (message == 7)
    {
        if (at<uint32_t>(object + kPlaying) == 0u)
            return;
        const float fade = value == 1 ? 0.0f : ::ga2::floatFromBits(0x3f000000u);
#if GA2_DISC_IS(ZETTAI)
        Game_FadeOutBgm_C06709(gptr<void>(at<uint32_t>(kData_Ptr_Bgm_t232)), fade);
#else
        Common_BgmMgrStop_C00705(gptr<void>(at<uint32_t>(kData_Ptr_Bgm_t232)), fade);
#endif
        at<uint32_t>(object + kPlaying) = 0u;
        at<uint32_t>(object + kState) = 2u;
        at<uint32_t>(object + kCount) = 0u;
        (void)Game_ReplaceFourReferences_C06754(self);
    }
}
#endif
GA2_END_DISC_NS
