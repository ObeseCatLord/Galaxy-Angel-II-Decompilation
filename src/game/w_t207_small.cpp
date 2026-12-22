// t207, game: a fade of the background sound, a morph step, a textured quad, a shot object made once and three copies of a
// routine that hides the lists of an object and releases its bank slots. No symbols: the names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ps2_runtime_macros.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx207(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveF207(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // the body shared by C02681, C02682 and C02683 (identical code on the three discs that have them)
    int32_t releaseLists207(uint32_t self)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t base = self + 0x60u;
        Game_SetCgListVisible(gptr<void>(base), 0);
        Game_SetCgListVisible(gptr<void>(self + 0x84u), 0);
        Game_SetCgListVisible(gptr<void>(self + 0xacu), 0);
        Game_SetCgListVisible(gptr<void>(self + 0xd8u), 0);
        for (const uint32_t offset : {0xa4u, 0xa8u, 0x70u, 0x74u, 0x9cu, 0xa0u})
            Game_SetCgListVisible(gptr<void>(load<uint32_t>(base + offset)), 0);
        for (const uint32_t offset : {0xd0u, 0xd4u})
        {
            const uint32_t slot = load<uint32_t>(base + offset);
            if (slot != load<uint32_t>(kData_Word_BankNone_t207))
            {
                (void)Common_ReleaseBankSlot_C01875(sx207(slot));
                store<uint32_t>(base + offset, load<uint32_t>(kData_Word_BankNone_t207));
            }
        }
        return load<int32_t>(kData_Word_BankNone_t207);
    }
}

// orig zettai 0x1ed0f0, mugen-1 0x2061c0, mugen-2 0x1eeba8, eigou-1 0x2123b0, eigou-2 0x206e28; cluster C03785
// Fades the sound volume pair of the global object to volume * 16383 / 100 (200 on mugen-1 and the eigou discs): in 0.5
// seconds for kind 1, in values[1] milliseconds for kind 2. 4 for another kind, 0 when `busy` is non-zero or when the fade
// was asked for. zettai calls C06700, the other discs C00688.
int32_t Game_FadeBgmByKind_C03785(uint32_t unused0, uint32_t unused1, uint64_t busy, int64_t kind, gptr<int32_t> values)
{
    (void)unused0;
    (void)unused1;
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kRa);
    if (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(kind) - 1u))) >= 2u)
        return 4;
    if (busy != 0u)
        return 0;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr int32_t kScale = 100;
#else
    constexpr int32_t kScale = 200;
#endif
    const uint32_t volume = load<uint32_t>(values.addr);
    const int32_t level = static_cast<int32_t>((volume << 14) - volume) / kScale;
    float seconds = 0.5f;
    if (!(kind < 2))
        seconds = ::ga2::fdivS(static_cast<float>(load<int32_t>(values.addr + 4u)), ::ga2::floatFromBits(0x447a0000u));
    const gptr<void> owner(load<uint32_t>(kData_Ptr_BgmOwner_t207));
#if GA2_DISC_IS(ZETTAI)
    Common_FadeBgmVolumePair_C06700(owner, level, level, seconds);
#else
    Common_SetTailVolume_C00688(owner, level, level, seconds);
#endif
    return 0;
}

// orig zettai 0x149ba8, mugen-1 0x14ce10, mugen-2 0x14a410, eigou-1 0x14e2b0, eigou-2 0x14da28; cluster C01270
// While the phase at +0x9C is below 1, adds delta * 3.3333 to it (limited to 1), eases it with curve 6, sets the twelve
// floats at +0xC to the mix of the two shapes at +0x3C and +0x6C, and redraws.
void Game_StepHexagonMorph_C01270(gptr<void> self, float delta)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    saveF207(frame, 0x10u, 20u);
    w114::save(frame, 0x8u, w114::kRa);
    const float one = 1.0f;
    const float phase = load<float>(self.addr + 0x9cu);
    if (!(phase < one))
        return;
    const float next = phase + delta * ::ga2::floatFromBits(0x40555556u);
    store<float>(self.addr + 0x9cu, next);
    if (one <= next)
        store<float>(self.addr + 0x9cu, one);
    const float eased = Cg_SampleCurve(load<float>(self.addr + 0x9cu), 6);
    const float rest = one - eased;
    for (uint32_t point = 0; point < 6u; ++point)
        for (uint32_t axis = 0; axis < 2u; ++axis)
        {
            const uint32_t to = self.addr + 0xcu + 8u * point + 4u * axis;
            const float a = load<float>(to + 0x30u);
            const float b = load<float>(to + 0x60u);
            store<float>(to, a * eased + b * rest);
        }
    Game_DrawHexagonAndRing_C01269(self);
}

// orig zettai 0x2070f8, mugen-1 0x2208a0, mugen-2 0x208ba8, eigou-1 0x22d5a0, eigou-2 0x221910; cluster C04207
// Draws the texture of record +0 centred at (+4, +8), scaled by +0xC, with the colour bytes +0x10..+0x12 and the alpha
// alpha * 128. a0 is not read.
void Game_DrawCenteredTexture_C04207(uint32_t unused, gptr<void> record, float alpha)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    saveF207(frame, 0x30u, 22u);
    saveF207(frame, 0x28u, 21u);
    saveF207(frame, 0x20u, 20u);
    const uint32_t r = record.addr;
    (void)Axl_SetRasterTextureState_C04711(sx207(load<uint32_t>(r)), 0);
    const uint32_t width = Axl_GetU16_54(gptr<void>(load<uint32_t>(r)));
    const uint32_t height = Axl_GetU16_56(gptr<void>(load<uint32_t>(r)));
    const float scale = load<float>(r + 0xcu);
    const float level = alpha * ::ga2::floatFromBits(0x43000000u);
    float halfWidth = static_cast<float>(static_cast<int32_t>(width)) * scale;
    float halfHeight = static_cast<float>(static_cast<int32_t>(height)) * scale;
    const uint32_t red = load<uint8_t>(r + 0x10u);
    const uint32_t green = load<uint8_t>(r + 0x11u);
    const uint32_t blue = load<uint8_t>(r + 0x12u);
    const uint32_t opacity = static_cast<uint32_t>(FPU_CVT_W_S(level));
    halfWidth = halfWidth * 0.5f;
    halfHeight = halfHeight * 0.5f;
    Axl_SetRecordBytes_2cf4a0(red, green, blue, opacity);
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    const float x = load<float>(r + 4u);
    const float y = load<float>(r + 8u);
    Axl_SetRecordCorners4_2cf4a0(0u, x - halfWidth, y - halfHeight, x + halfWidth, y + halfHeight);
    (void)Axl_CopyRecordTail_C04798();
}

// orig zettai 0x1c7db0, mugen-1 0x1cc450, mugen-2 0x1c9850, eigou-1 0x1d3ad0, eigou-2 0x1ccfe8; cluster C03046
// When the slot +0x58 is empty, makes the shot object from a parameter block in the frame, places it at +0x60 and stores it.
// mugen-1 and the eigou discs have a larger object and one more parameter.
void Game_EnsureShotObject_C03046(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x48u, w114::kS1);
    w114::save(frame, 0x50u, w114::kS2);
    w114::save(frame, 0x40u, w114::kS0);
    w114::save(frame, 0x58u, w114::kRa);
    const uint32_t matrix = self.addr + 0x60u;
    if (load<uint32_t>(self.addr + 0x58u) != 0u)
        return;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSize = 0x240u, kScaleField = 0x218u;
#else
    constexpr uint32_t kSize = 0x270u, kScaleField = 0x228u;
#endif
    store<float>(sp, ::ga2::floatFromBits(0x41700000u));
    store<uint32_t>(sp + 0x14u, 1u);
    store<uint32_t>(sp + 0x18u, 0x20u);
    store<uint32_t>(sp + 0x28u, 3u);
    store<uint32_t>(sp + 0x10u, 1u);
    store<uint32_t>(sp + 4u, 0xffu);
    store<uint32_t>(sp + 0xcu, 0x80u);
    store<uint32_t>(sp + 0x1cu, 0x10u);
    store<float>(sp + 0x20u, ::ga2::floatFromBits(0x3d4cccccu));
    store<float>(sp + 0x2cu, ::ga2::floatFromBits(0x447a0000u));
    store<float>(sp + 0x30u, ::ga2::floatFromBits(0x42480000u));
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    store<uint32_t>(sp + 0x34u, 1u);
#endif
    store<uint32_t>(sp + 8u, 0x10u);
    store<uint32_t>(sp + 0x24u, 0u);
    const uint32_t object = C00059(kSize).addr;
    Game_ConstructShotObject_C01900(gptr<void>(object), gptr<const void>(sp), sx207(matrix), 0u);
    store<uint32_t>(self.addr + 0x58u, object);
    Game_ResetMatrixBuffers(gptr<void>(object));
    const uint32_t stored = load<uint32_t>(self.addr + 0x58u);
    store<float>(stored + kScaleField, 1.0f);
    Game_SetMatrixWithParent(gptr<void>(stored), gptr<void>(matrix), 0.0f);
}

// orig mugen-1 0x1b74f8, eigou-1 0x1bcfb0, eigou-2 0x1b8090; cluster C02681
// Hides the ten CG lists of the object and releases its two bank slots; the value left is the "no bank" word.
int32_t Game_HideListsReleaseBanks_C02681(gptr<void> self)
{
    return releaseLists207(self.addr);
}

// orig mugen-1 0x1b75e8, eigou-1 0x1bd0a0, eigou-2 0x1b8180; cluster C02682
// The same code as C02681.
int32_t Game_HideListsReleaseBanks_C02682(gptr<void> self)
{
    return releaseLists207(self.addr);
}

// orig mugen-1 0x1b76d8, eigou-1 0x1bd190, eigou-2 0x1b8270; cluster C02683
// The same code as C02681.
int32_t Game_HideListsReleaseBanks_C02683(gptr<void> self)
{
    return releaseLists207(self.addr);
}
GA2_END_DISC_NS
