#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t233_vcall.h"
#include "ga2/data_addr_wave_t238.h"
#include "ga2/field.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace
{
void drop246(uint32_t p)
{
    Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(at<uint32_t>(kData_Ptr_ModelSystem_t238) + 4u)),
                                       at<uint32_t>(p));
    uint32_t obj = at<uint32_t>(p);
    if (obj)
        t233::destroy3(obj, 0x1cu);
}
uint32_t scale246(uint32_t x)
{
    return static_cast<uint32_t>(static_cast<int32_t>(x << 10) / 100);
}
uint32_t manager246()
{
    uint32_t table = at<uint32_t>(kData_Word_RaHandleTable_t238);
    if (!table)
    {
        auto p = C00059(0x144cu);
        Common_InitRaHandleTables_C00077(p);
        table = p.addr;
        at<uint32_t>(kData_Word_RaHandleTable_t238) = table;
    }
    uint32_t event = at<uint32_t>(kData_Ptr_EventMode_t238);
    if (!event)
    {
#if GA2_DISC_IS(EIGOU_1)
        auto p = C00059(0x138u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        auto p = C00059(0x100u);
#else
        auto p = C00059(0xf8u);
#endif
        AdvMode_CEventMode_CEventMode(p);
        event = p.addr;
        at<uint32_t>(kData_Ptr_EventMode_t238) = event;
    }
    return HandleTable_GetValue(gptr<void>(table), Game_GetTableWord14(gptr<void>(event), 4u));
}
} // namespace
// orig zettai 0x188540, mugen-1 0x195a30, mugen-2 0x189fe0, eigou-1 0x19b0e0, eigou-2 0x196590; cluster C02260
void Game_ClearModelWords_C02260(gptr<void> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kRa);
    for (uint32_t i = 0; i < 9u; ++i)
    {
        uint32_t p = self.addr + 0x60u + 4u * i, v = at<uint32_t>(p);
        if (v)
            Common_RemoveWordAndRelease_C00426(gptr<void>(at<uint32_t>(at<uint32_t>(kData_Ptr_ModelSystem_t238) + 4u)),
                                               v);
        at<uint32_t>(p) = 0;
    }
}
// orig zettai 0x1c39f0, mugen-1 0x1c8058, mugen-2 0x1c5490, eigou-1 0x1cf680, eigou-2 0x1c8bf0; cluster C03017
int32_t Game_ReleaseModelFlag_C03017(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    drop246(self.addr + 0x60u);
    return Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(self.addr + 0xe4u)));
}
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1d16a0, eigou-1 0x1d8e00, eigou-2 0x1d2238; cluster C03090
uint64_t Game_ReleaseModelBlock_C03090(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    drop246(self.addr + 0x60u);
    const int32_t prior = Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(self.addr + 0xb0u)));
    const uint32_t payload = at<uint32_t>(self.addr + 0xb4u);
    const uint64_t sample = C00060(gptr<void>(payload));
    // A null release preserves v0 from C01910.
    return payload ? sample : static_cast<uint64_t>(prior);
}
#endif
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1ddb20, eigou-1 0x1e5508, eigou-2 0x1de6b8; cluster C03160
uint64_t Game_ReleaseModelBlock_C03160(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    drop246(self.addr + 0x60u);
    const int32_t prior = Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(self.addr + 0xb0u)));
    const uint32_t payload = at<uint32_t>(self.addr + 0xbcu);
    const uint64_t sample = C00060(gptr<void>(payload));
    // A null release preserves v0 from C01910.
    return payload ? sample : static_cast<uint64_t>(prior);
}
#endif
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1e00d0, eigou-1 0x1e7be8, eigou-2 0x1e0c68; cluster C03178
uint64_t Game_ReleaseModelBlock_C03178(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    drop246(self.addr + 0x60u);
    const int32_t prior = Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(self.addr + 0xb0u)));
    const uint32_t payload = at<uint32_t>(self.addr + 0xb8u);
    const uint64_t sample = C00060(gptr<void>(payload));
    // A null release preserves v0 from C01910.
    return payload ? sample : static_cast<uint64_t>(prior);
}
#endif
#if GA2_FAMILY_IS(A)
// orig zettai 0x1add18, mugen-2 0x1af7b8; cluster C07035
int32_t Game_ReleaseModelFlag_C07035(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    drop246(self.addr + 0x60u);
    return Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(self.addr + 0xe4u)));
}
#endif
// orig zettai 0x1ecf50, mugen-1 0x206110, mugen-2 0x1eea08, eigou-1 0x212300, eigou-2 0x206d78; cluster C03783
int32_t Game_NextRandom_C03783(gptr<uint64_t> self)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    uint64_t v = Libc_muldi3(at<uint64_t>(self.addr), 0x5851f42d4c957f2dull) + 1u;
    at<uint64_t>(self.addr) = v;
    return static_cast<int32_t>((v >> 32) & 0x7fffffffu);
}
#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x1c17e0, eigou-1 0x1c8a58, eigou-2 0x1c2378; cluster C02915
uint32_t Game_SeekStreamIfCurrent_C02915(gptr<uint32_t> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kRa);
#if GA2_DISC_IS(EIGOU_1)
    int32_t index = Common_GetIndexedByte2B(gptr<void>(self.addr), 0);
    constexpr uint32_t off = 0x4f8u;
#else
    int32_t index = Common_GetIndexedByte2(gptr<void>(self.addr), 0);
    constexpr uint32_t off = 0x458u;
#endif
    if (static_cast<int32_t>(at<uint32_t>(at<uint32_t>(kData_Ptr_Game_t238) + off)) == index)
        Common_SeekStream(self, static_cast<int32_t>(Common_GetTableWord(self, 0)));
    return 0;
}
#endif
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x1c92c8; cluster C02936
uint32_t Game_SeekStreamIfBit_C02936(gptr<uint32_t> stream, gptr<void> other)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kRa);
    const uint32_t mask = Common_GetTableWord(stream, 0);
    if (at<uint32_t>(other.addr + 0xe0u) & mask)
        Common_SeekStream(stream, static_cast<int32_t>(Common_GetTableWord(stream, 1)));
    return 0;
}
#endif
#if GA2_FAMILY_IS(A)
// orig zettai 0x1bd8f8, mugen-2 0x1bf398; cluster C07161
uint32_t Game_SeekStreamIfTime_C07161(gptr<uint32_t> self)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, w114::kS0);
    w114::save(f, 8u, w114::kRa);
    ::ga2::store<uint32_t>(f.addr() + 0x10u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    float limit = at<float>(at<uint32_t>(kData_Ptr_Game_t238) + 0x604u);
    float t = Common_GetTableFloat(self, 0);
    if (t <= limit)
        Common_SeekStream(self, static_cast<int32_t>(Common_GetTableWord(self, 1)));
    return 0;
}
#endif
#if GA2_FAMILY_IS(A)
// orig zettai 0x1ac238, mugen-2 0x1adcd8; cluster C07029
void Game_DrawTimedCg_C07029(uint64_t a0, uint64_t a1, uint64_t a2, gptr<void> sprite, gptr<void> self)
{
    (void)a0;
    (void)a1;
    (void)a2;
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kRa);
    uint32_t p = self.addr + 0x60u;
    uint32_t mgr = Game_GetWord458(gptr<void>(at<uint32_t>(kData_Ptr_Game_t238)));
    uint32_t obj = at<uint32_t>(at<uint32_t>(p + 4u) + 4u * at<uint32_t>(p + 0x10u));
    (void)Cg_SetTime(at<float>(p + 0x24u), gptr<void>(mgr), gptr<void>(obj));
    Common_DrawSpriteObject_C00527(sprite);
}
#endif
// orig zettai 0x1ed638, mugen-1 0x206708, mugen-2 0x1ef0f0, eigou-1 0x2127f0, eigou-2 0x207370; cluster C03789
uint32_t Game_StopSoundsCommand_C03789(uint64_t a0, uint64_t a1, int64_t flags)
{
    (void)a0;
    (void)a1;
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kRa);
    if (!flags)
        Game_StopAllSounds_C03552(gptr<void>(manager246()));
    return 0;
}
#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x1ed180, mugen-1 0x206250, mugen-2 0x1eec38, eigou-2 0x206eb8; cluster C07222
uint32_t Game_PlaySoundCommand_C07222(uint64_t, uint64_t a1, int64_t flags, int64_t count, gptr<uint32_t> args)
{
    (void)a1;
    ::ga2::GuestFrame f(0x40u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kS0 + 3u);
    w114::save(f, 0x20u, w114::kS0 + 4u);
    w114::save(f, 0x28u, w114::kS0 + 5u);
    w114::save(f, 0x30u, w114::kRa);
    if (count <= 0)
        return 4;
    if (flags)
        return 0;
    int64_t clip = static_cast<int32_t>(at<uint32_t>(args.addr));
    uint32_t level = count < 2 ? 0x400u : scale246(at<uint32_t>(args.addr + 4u));
    int64_t angle = count < 3 ? 0 : static_cast<int32_t>(at<uint32_t>(args.addr + 8u));
    Game_PlaySoundOnIdleSlot_C03550(gptr<void>(manager246()), clip, level, angle);
    return 0;
}
#endif
#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x1ed2a0, mugen-1 0x206370, mugen-2 0x1eed58, eigou-2 0x206fd8; cluster C07223
int32_t Game_StartSoundCommand_C07223(uint64_t, uint64_t a1, int64_t flags, int64_t count, gptr<uint32_t> args)
{
    (void)a1;
    ::ga2::GuestFrame f(0x50u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kS0 + 3u);
    w114::save(f, 0x20u, w114::kS0 + 4u);
    w114::save(f, 0x28u, w114::kS0 + 5u);
    w114::save(f, 0x30u, w114::kS0 + 6u);
    w114::save(f, 0x38u, w114::kRa);
    ::ga2::store<uint32_t>(f.addr() + 0x40u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (count < 2)
        return 4;
    if (flags)
        return 0;
    uint32_t index = at<uint32_t>(args.addr);
    int64_t clip = static_cast<int32_t>(at<uint32_t>(args.addr + 4u));
    uint32_t level = count < 3 ? 0x400u : scale246(at<uint32_t>(args.addr + 8u));
    int64_t angle = count < 4 ? 0 : static_cast<int32_t>(at<uint32_t>(args.addr + 12u));
    float time = count < 5
                     ? 0.0f
                     : ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(at<uint32_t>(args.addr + 16u))), 1000.0f);
    Game_StartSoundChannel_C03542(gptr<void>(manager246()),
                                  static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(index))), clip, level,
                                  angle, time);
    return 0;
}
#endif
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x212440; cluster C03786
uint32_t Game_PlaySoundOrSetEvent_C03786(gptr<void> self, uint64_t a1, int64_t flags, int64_t count,
                                         gptr<uint32_t> args)
{
    (void)a1;
    ::ga2::GuestFrame f(0x40u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kS0 + 3u);
    w114::save(f, 0x20u, w114::kS0 + 4u);
    w114::save(f, 0x28u, w114::kS0 + 5u);
    w114::save(f, 0x30u, w114::kRa);
    if (count <= 0)
        return 4;
    if (flags)
        return 0;
    uint32_t event = self.addr;
    if (at<uint32_t>(event + 0x130u) == 1u)
    {
        at<uint32_t>(event + 0x130u) = 2;
        at<uint8_t>(event + 0xd4u) = 0x38;
        at<uint32_t>(event + 0xd8u) = at<uint32_t>(args.addr);
        at<uint32_t>(event + 0xdcu) = count < 2 ? 100u : at<uint32_t>(args.addr + 4u);
        at<uint32_t>(event + 0xe0u) = 0;
    }
    else
    {
        int64_t clip = static_cast<int32_t>(at<uint32_t>(args.addr));
        uint32_t level = count < 2 ? 0x400u : scale246(at<uint32_t>(args.addr + 4u));
        int64_t angle = count < 3 ? 0 : static_cast<int32_t>(at<uint32_t>(args.addr + 8u));
        Game_PlaySoundOnIdleSlot_C03550(gptr<void>(manager246()), clip, level, angle);
    }
    return 0;
}
#endif
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x20f9f0; cluster C03762
int32_t Game_StartSoundOrSetEvent_C03762(gptr<void> self, uint64_t a1, int64_t flags, int64_t count,
                                         gptr<uint32_t> args)
{
    (void)a1;
    ::ga2::GuestFrame f(0x50u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kS0 + 3u);
    w114::save(f, 0x20u, w114::kS0 + 4u);
    w114::save(f, 0x28u, w114::kS0 + 5u);
    w114::save(f, 0x30u, w114::kS0 + 6u);
    w114::save(f, 0x38u, w114::kRa);
    ::ga2::store<uint32_t>(f.addr() + 0x40u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    if (count < 2)
        return 4;
    if (flags)
        return 0;
    uint32_t event = self.addr;
    if (at<uint32_t>(event + 0x130u) == 1u)
    {
        at<uint32_t>(event + 0x130u) = 2;
        at<uint8_t>(event + 0xd4u) = 0x39;
        at<uint32_t>(event + 0xd8u) = at<uint32_t>(args.addr);
        at<uint32_t>(event + 0xdcu) = at<uint32_t>(args.addr + 4u);
        at<uint32_t>(event + 0xe0u) = count < 3 ? 100u : at<uint32_t>(args.addr + 8u);
        at<uint32_t>(event + 0xe4u) = count < 4 ? 0u : at<uint32_t>(args.addr + 12u);
        at<uint32_t>(event + 0xe8u) = count < 5 ? 0u : at<uint32_t>(args.addr + 16u);
        return 0;
    }
    uint32_t index = at<uint32_t>(args.addr);
    int64_t clip = static_cast<int32_t>(at<uint32_t>(args.addr + 4u));
    uint32_t level = count < 3 ? 0x400u : scale246(at<uint32_t>(args.addr + 8u));
    int64_t angle = count < 4 ? 0 : static_cast<int32_t>(at<uint32_t>(args.addr + 12u));
    float time = count < 5
                     ? 0.0f
                     : ::ga2::fdivS(static_cast<float>(static_cast<int32_t>(at<uint32_t>(args.addr + 16u))), 1000.0f);
    Game_StartSoundChannel_C03542(gptr<void>(manager246()),
                                  static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(index))), clip, level,
                                  angle, time);
    return 0;
}
#endif
// orig zettai 0x1dca90, mugen-1 0x1f5130, mugen-2 0x1de538, eigou-1 0x1ff4a8, eigou-2 0x1f5d10; cluster C03547
void Game_SetSoundChannels_C03547(gptr<void> self, gptr<void> records)
{
    ::ga2::GuestFrame f(0x30u);
    w114::save(f, 0x0u, w114::kS0 + 0u);
    w114::save(f, 0x8u, w114::kS0 + 1u);
    w114::save(f, 0x10u, w114::kS0 + 2u);
    w114::save(f, 0x18u, w114::kS0 + 3u);
    w114::save(f, 0x20u, w114::kS0 + 4u);
    w114::save(f, 0x28u, w114::kRa);
    for (uint32_t i = 0; i < 16; ++i)
        Game_FadeOutVoiceChannel_C03543(self, i, 0.0f);
    for (uint32_t i = 0; i < 8; ++i)
        (void)Game_ReleaseVoiceSlot_C00829(gptr<void>(self.addr + 0x48u + 4u * i));
    for (int32_t i = 0; i < static_cast<int32_t>(at<uint32_t>(records.addr)); ++i)
    {
        uint32_t p = records.addr + 4u + 12u * static_cast<uint32_t>(i);
        Game_StartSoundChannel_C03542(
            self, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(at<uint32_t>(p)))),
            static_cast<int32_t>(at<uint32_t>(p + 4u)),
            static_cast<uint64_t>(static_cast<int64_t>(at<int16_t>(p + 8u))), at<int16_t>(p + 10u), 0.0f);
    }
}
// orig zettai 0x1dcb80, mugen-1 0x1f5220, mugen-2 0x1de628, eigou-1 0x1ff598, eigou-2 0x1f5e00; cluster C03549
uint64_t Game_DestroySoundManager_C03549(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame f(0x30u);
        w114::save(f, 0x0u, w114::kS0 + 0u);
        w114::save(f, 0x8u, w114::kS0 + 1u);
        w114::save(f, 0x10u, w114::kS0 + 2u);
        w114::save(f, 0x18u, w114::kS0 + 3u);
        w114::save(f, 0x20u, w114::kRa);
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t vt = 0x2d5ee8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t vt = 0x2f2700u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t vt = 0x2d7a30u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t vt = 0x300940u;
#else
        constexpr uint32_t vt = 0x2f37c0u;
#endif
        at<uint32_t>(self.addr + 8u) = vt;
        at<uint32_t>(self.addr + 0x24u) = vt + 0x40u;
        at<uint32_t>(self.addr + 0x2cu) = vt + 0x28u;
        Game_StopAllSounds_C03552(self);
        // The two arrays contain 16 and 8 slots respectively, destroyed in reverse order.
        if (self.addr + 0x68u != 0u)
            for (uint32_t end = 0xa8u; end != 0x68u; end -= 4u)
                (void)Game_DestroyVoiceSlot_C00830(gptr<void>(self.addr + end - 4u), 2u);
        if (self.addr + 0x48u != 0u)
            for (uint32_t end = 0x68u; end != 0x48u; end -= 4u)
                (void)Game_DestroyVoiceSlot_C00830(gptr<void>(self.addr + end - 4u), 2u);
        (void)CTaskBase_vfn_1(self, 0u);
    }
    return (flags & 1u) ? C00060(self) : 0u;
}
GA2_END_DISC_NS
