// Wave t211, game: the event background manager (AdvMode::CBgMgr) step and the drawing of its picture change effects.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t211.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // Releases the CG node of the picture that the change leaves behind: the other slot, and with +0xA0 negative the
    // current one too.
    void releaseSlots211(uint32_t me, uint32_t next)
    {
        const uint32_t slot = me + 0x50u + static_cast<uint32_t>(static_cast<int32_t>(next) % 2) * 4u;
        Common_ReleaseCgNode_C00549(gptr<void>(::ga2::load<uint32_t>(me + 0x4cu)),
                                    gptr<void>(::ga2::load<uint32_t>(slot)));
        ::ga2::store<uint32_t>(slot, 0u);
    }
    void releaseCurrent211(uint32_t me)
    {
        const uint32_t index = ::ga2::load<uint32_t>(me + 0x9cu);
        const uint32_t owner = ::ga2::load<uint32_t>(me + 0x4cu);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(::ga2::load<uint32_t>(me + (index << 2) + 0x50u)));
        ::ga2::store<uint32_t>(me + (::ga2::load<uint32_t>(me + 0x9cu) << 2) + 0x50u, 0u);
    }
    bool advance211(uint32_t me, float dt)
    {
        const float time = ::ga2::load<float>(me + 0xc4u) + dt;
        const float length = ::ga2::load<float>(me + 0xc0u);
        ::ga2::store<float>(me + 0xc4u, time);
        return length <= time;
    }
}

// orig zettai 0x001d44b8, mugen-1 0x001ec6e8, mugen-2 0x001d5f58, eigou-1 0x001f66d8, eigou-2 0x001ed2c8; cluster C03372
// AdvMode::CBgMgr, slot 2: steps the two model objects (+0x94) and the CG pair, then the change in progress (state
// +0xA4; timer +0xC4 of +0xC0). When the change ends here (state 6; 7 on eigou-1) the event mode's CG slots are
// released, making the handle table and the event mode first when they do not exist yet.
void AdvMode_CBgMgr_vfn_2(gptr<void> self, float dt)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x28u, w114::kRa);
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x20u, w114::kS2);
    ::ga2::store<float>(frame.addr() + 0x30u, ::ga2::g_env.ctx->f[20]);
    for (uint32_t i = 0u; i < 2u; ++i)
    {
        const uint32_t model = ::ga2::load<uint32_t>(me + 0x94u + i * 4u);
        if (model != 0u)
            (void)Game_UpdateModelObject_C03353(gptr<void>(model), dt);
    }
    Game_StepCgPairAnim(self, dt);
    const int32_t state = ::ga2::load<int32_t>(me + 0xa4u);
    ::ga2::store<int32_t>(frame.addr(), state);
#if GA2_DISC_IS(EIGOU_1)
    constexpr int32_t kDone = 7;
    constexpr uint64_t kEventModeSize = 0x138u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int32_t kDone = 6;
    constexpr uint64_t kEventModeSize = 0x100u;
#else
    constexpr int32_t kDone = 6;
    constexpr uint64_t kEventModeSize = 0xf8u;
#endif
    if (state == 4)
    {
        if (advance211(me, dt))
        {
            ::ga2::store<float>(me + 0xc4u, ::ga2::load<float>(me + 0xc0u));
            Game_SetBit0OfWord48(self, 0);
            releaseSlots211(me, ::ga2::load<uint32_t>(me + 0x9cu) + 1u);
            if (::ga2::load<int32_t>(me + 0xa0u) < 0)
                releaseCurrent211(me);
            ::ga2::store<int32_t>(me + 0xa4u, kDone);
        }
    }
    else if (state == 1 || state == 5)
    {
        if (advance211(me, dt))
        {
            releaseSlots211(me, ::ga2::load<uint32_t>(me + 0x9cu) + 1u);
            if (::ga2::load<int32_t>(me + 0xa0u) < 0)
                releaseCurrent211(me);
            Game_SetBit0OfWord48(self, 0);
            ::ga2::store<int32_t>(me + 0xa4u, kDone);
        }
    }
#if GA2_DISC_IS(EIGOU_1)
    else if (state == 6)
    {
        const float time = ::ga2::load<float>(me + 0x84u);
        const float length = ::ga2::load<float>(me + 0x80u);
        if (length <= time)
        {
            releaseSlots211(me, ::ga2::load<uint32_t>(me + 0x9cu) + 1u);
            if (::ga2::load<int32_t>(me + 0xa0u) < 0)
                releaseCurrent211(me);
            ::ga2::store<int32_t>(me + 0xa4u, kDone);
        }
    }
#endif
    if (::ga2::load<int32_t>(frame.addr()) == kDone || ::ga2::load<int32_t>(me + 0xa4u) != kDone)
        return;
    uint32_t table = ::ga2::load<uint32_t>(kData_Ptr_HandleTable_t211);
    if (table == 0u)
    {
        table = C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        ::ga2::store<uint32_t>(kData_Ptr_HandleTable_t211, table);
    }
    uint32_t mode = ::ga2::load<uint32_t>(kData_Ptr_EventMode_t211);
    if (mode == 0u)
    {
        mode = C00059(kEventModeSize).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(mode));
        ::ga2::store<uint32_t>(kData_Ptr_EventMode_t211, mode);
    }
    const uint32_t handle = Game_GetTableWord14(gptr<void>(mode), 1u);
    const uint32_t object = HandleTable_GetValue(gptr<void>(table), handle);
    Common_ReleaseCgSlots_C03423(gptr<void>(object));
}

// orig zettai 0x001d5600, mugen-1 0x001ed838, mugen-2 0x001d70a8, eigou-1 0x001f78e8, eigou-2 0x001ee418; cluster C03380
// While bit 0 of word +0x48 is set, draws the screen copy texture (+0xC8) over the new picture. State 5: a quad of the
// picture stretched wider and flattened along curve 6 about the other slot's position. State 1: fading out with the timer. State 4: after
// the bar animation, at full alpha. Then releases the copy texture.
void Game_DrawPictureChange_C03380(gptr<void> self)
{
    const uint32_t me = self.addr;
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x30u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS0);
    w114::save(frame, 0x28u, w114::kS1);
    w114::save(frame, 0x38u, w114::kS3);
    w114::save(frame, 0x40u, w114::kRa);
    R5900Context *const ctx = ::ga2::g_env.ctx;
    for (unsigned n = 0; n < 6u; ++n) // f25..f20 at +0x70 down to +0x48
        ::ga2::store<float>(frame.addr() + 0x48u + 8u * n, ctx->f[20u + n]);
    if ((::ga2::load<uint32_t>(me + 0x48u) & 1u) == 0u)
        return;
    const auto texture = [me] { return ::ga2::load<uint32_t>(me + 0xc8u); };
    const auto handle = [me] { return static_cast<uint64_t>(static_cast<int64_t>(::ga2::load<int32_t>(me + 0xc8u))); };
    const int32_t state = ::ga2::load<int32_t>(me + 0xa4u);
    if (state == 5)
    {
        (void)Axl_SetRasterTextureState_C04711(handle(), 0);
        const uint32_t next = ::ga2::load<uint32_t>(me + 0x9cu) + 1u;
        const float time = ::ga2::load<float>(me + 0xc4u);
        const float length = ::ga2::load<float>(me + 0xc0u);
        const uint32_t index = static_cast<uint32_t>(static_cast<int32_t>(next) % 2);
        const float curve = Cg_SampleCurve(::ga2::fdivS(time, length), 6);
        const uint32_t x = frame.addr() + 0x10u, y = frame.addr() + 0x14u;
        (void)Axl_GetScaledPair(0u, gptr<float>(x), gptr<float>(y));
        float wide = curve * 0.5f;
        float high = 1.0f - curve;
        const uint32_t slot = index * 8u + me + 0x8u;
        float cx = ::ga2::load<float>(me + 0x88u);
        wide = wide + 1.0f;
        high = high * 480.0f;
        const float slotX = ::ga2::load<float>(slot + 0x50u);
        const float slotY = ::ga2::load<float>(slot + 0x54u);
        float cy = ::ga2::load<float>(me + 0x8cu);
        cx = cx + slotX;
        wide = wide * 640.0f;
        float shiftX = ::ga2::load<float>(x);
        high = high - 480.0f;
        float shiftY = ::ga2::load<float>(y);
        cy = cy + slotY;
        shiftX = shiftX + cx;
        wide = wide - 640.0f;
        ::ga2::store<float>(frame.addr(), 1.0f);
        float bottom = high * 0.5f;
        high = -high;
        shiftY = shiftY + cy;
        ::ga2::store<float>(x, shiftX);
        float right = wide * 0.5f;
        wide = -wide;
        high = high * 0.5f;
        bottom = bottom + 480.0f;
        ::ga2::store<float>(y, shiftY);
        right = right + 640.0f;
        wide = wide * 0.5f;
        const float top = high + shiftY;
        bottom = bottom + shiftY;
        right = right + shiftX;
        const float left = wide + shiftX;
        Common_DrawSprite(1, left, top, right, bottom, 0.0f, 0.0f, 640.0f, 480.0f, 1.0f);
    }
    else
    {
        int32_t alpha = 0x80;
        if (state == 1)
        {
            const float length = ::ga2::load<float>(me + 0xc0u);
            const float time = ::ga2::load<float>(me + 0xc4u);
            alpha = ::ga2::cvtWS(::ga2::fdivS(length - time, length) * 128.0f);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            (void)Gs_SetAlphaPreset(0u, 0u);
#endif
        }
        else if (state == 4)
        {
            Game_DrawAnimatedBar_C03379(self);
            (void)Gs_SetAlphaBlend(0u, 0u, 1u, 1u, 1u, 0u);
        }
        else
            return;
        const uint32_t width = Axl_GetU16_54(gptr<void>(texture()));
        const uint32_t height = Axl_GetU16_56(gptr<void>(texture()));
        (void)Axl_SetRasterTextureState_C04711(handle(), 0);
        Axl_SetRecordBytes_2cf4a0(0x80u, 0x80u, 0x80u, static_cast<uint32_t>(alpha));
        Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
        Axl_SetRecordCorners4_2cf4a0(0x00ffffffu, 0.0f, 0.0f, 640.0f, 480.0f);
        (void)Axl_CopyRecordTail_C04798();
        if (::ga2::load<int32_t>(me + 0xa4u) == 4)
            (void)Gs_SetAlphaPreset(0u, 0u);
    }
    (void)Axl_ReleaseTexture_C04692(gptr<void>(texture()));
    ::ga2::store<uint32_t>(me + 0xc8u, 0u);
}

GA2_END_DISC_NS
