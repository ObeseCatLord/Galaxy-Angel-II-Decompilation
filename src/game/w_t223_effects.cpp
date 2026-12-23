// t223: the per-frame functions of single-model effects. Each keeps its block at +0x60 of the object: the model at
// block +4, the source (position, or a matrix) at block +8, and a copy of a game word whose zero means "shrink to
// 0.001 and follow the source on the diagonal". Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t223.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kSource223 = 0x180u;
#else
    constexpr uint32_t kSource223 = 0x190u;
#endif

    uint64_t sxFx223(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void saveFloatFx223(const ::ga2::GuestFrame &frame, uint32_t offset, int number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // The game's current word: a call on zettai and mugen-2, a field of the game object elsewhere.
    uint32_t current223()
    {
#if GA2_FAMILY_IS(A)
        return Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_GameGlobal_t223)));
#elif GA2_DISC_IS(EIGOU_1)
        return load<uint32_t>(load<uint32_t>(kData_Ptr_GameGlobal_t223) + 0x4f0u);
#else
        return load<uint32_t>(load<uint32_t>(kData_Ptr_GameGlobal_t223) + 0x450u);
#endif
    }

    float word223(uint32_t address) { return ::ga2::floatFromBits(load<uint32_t>(address)); }
    void putWord223(uint32_t address, float value) { store<uint32_t>(address, ::ga2::bitsOfFloat(value)); }

    // The diagonal of the model's matrix at 0.001, the position scaled by the same (y is zero).
    void shrink223(uint32_t block, uint32_t sourceOffset)
    {
        const uint32_t model = load<uint32_t>(block + 4u);
        const float scale = ::ga2::floatFromBits(0x3a83126eu);
        const uint32_t source = load<uint32_t>(block + 8u) + sourceOffset;
        putWord223(model + 0x10u, scale);
        putWord223(model + 0x24u, scale);
        putWord223(model + 0x38u, scale);
        const float sx = word223(source);
        store<uint32_t>(model + 0x44u, 0u);
        putWord223(model + 0x40u, sx * scale);
        putWord223(model + 0x48u, word223(source + 8u) * scale);
    }

    // The source's three words as the model's position.
    void follow223(uint32_t block, uint32_t sourceOffset)
    {
        const uint32_t source = load<uint32_t>(block + 8u) + sourceOffset;
        const uint32_t model = load<uint32_t>(block + 4u);
        store<uint32_t>(model + 0x40u, load<uint32_t>(source));
        store<uint32_t>(model + 0x44u, load<uint32_t>(source + 4u));
        store<uint32_t>(model + 0x48u, load<uint32_t>(source + 8u));
    }

    void animate223(uint32_t block, float delta)
    {
        EffectModelAnimUpdate(gptr<void>(load<uint32_t>(block + 4u)), delta);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(block + 4u)));
    }

    // When the word at self + keyOffset differs from the game's: the model is placed again and the word copied.
    void refresh223(uint32_t self, uint32_t keyOffset)
    {
        const uint32_t block = self + 0x60u;
        const uint32_t now = current223();
        if (load<uint32_t>(block + keyOffset) == now)
            return;
        sceVu0UnitMatrix(gptr<float>(load<uint32_t>(block + 4u) + 0x10u));
        const uint32_t word = current223();
        store<uint32_t>(block + keyOffset, word);
        if (word == 0u)
            shrink223(block, kSource223);
        else
            follow223(block, kSource223);
        animate223(block, 0.0f);
    }

    // The draw state around the clump's frame update.
    void beginDraw223(uint32_t block, bool presetFirst)
    {
        (void)Gs_SetZStateContext(0u, 1u, 2u, 0u);
        if (presetFirst)
            (void)Gs_SetAlphaPreset(0u, 1u);
        AxlPlgSetPlugInID(1u);
        (void)Gs_SetZState(6u, 0u);
        (void)Gs_SetZState(5u, 0u);
        (void)Gs_SetZState(4u, 1u);
        (void)Axl_SetRenderParam7_C04746(sxFx223(load<uint32_t>(kData_Ptr_RenderParam7_t223)));
        Axl_SetFlag(4);
        const uint32_t model = load<uint32_t>(block + 4u);
        (void)EffectModelClumpUpdateFrame(sxFx223(load<uint32_t>(model)), gptr<float>(model + 0x10u));
    }

    void endDraw223()
    {
        (void)Gs_SetAlphaPreset(0u, 0u);
        (void)Gs_SetZStateContext(0u, 1u, 2u, 1u);
    }

    // Draws every atomic of the model; the atomics whose frame word +4 is 20000 are blended additively.
    void drawByAtomic223(uint32_t block)
    {
        beginDraw223(block, false);
        const uint32_t model = load<uint32_t>(block + 4u);
        int32_t count = load<int32_t>(load<uint32_t>(model) + 0x1cu);
        if (count > 0)
        {
            uint32_t node = load<uint32_t>(model + 8u);
            do
            {
                const uint32_t atomic = load<uint32_t>(node);
                if (load<uint32_t>(load<uint32_t>(atomic + 0x10u) + 4u) == 0x4e20u)
                    (void)Gs_SetAlphaPreset(0u, 1u);
                else
                    (void)Gs_SetAlphaPreset(0u, 0u);
                (void)AxlAtomicRender(sxFx223(load<uint32_t>(node)));
                --count;
                node = load<uint32_t>(node + 0x18u);
            } while (count != 0);
        }
        endDraw223();
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x00198018, mugen-2 0x00199ab8; cluster C06988
// Places the model again when the game's word changed (copy at block +0xc), then draws it. Returns 1. Frame 0x20.
int32_t Game_UpdateAndDrawEffect_C06988(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    refresh223(self.addr, 0xcu);
    drawByAtomic223(self.addr + 0x60u);
    return 1;
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001a6068, eigou-1 0x001ab608, eigou-2 0x001a6bf0; cluster C02413
// The same as C06988 for these discs. Returns 1. Frame 0x20.
int32_t Game_UpdateAndDrawEffect_C02413(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    refresh223(self.addr, 0xcu);
    drawByAtomic223(self.addr + 0x60u);
    return 1;
}
#endif

// orig zettai 0x0019d4f8, mugen-1 0x001ab270, mugen-2 0x0019ef98, eigou-1 0x001b0810, eigou-2 0x001abdf8; cluster C02490
// As C06988 with the copy at block +0x10, and every atomic drawn additively. Returns 1. Frame 0x20.
int32_t Game_UpdateAndDrawAdditiveEffect_C02490(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
#if GA2_FAMILY_IS(A)
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kRa);
#else
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
#endif
    refresh223(self.addr, 0x10u);
    const uint32_t block = self.addr + 0x60u;
    beginDraw223(block, true);
    const uint32_t model = load<uint32_t>(block + 4u);
    int32_t count = load<int32_t>(load<uint32_t>(model) + 0x1cu);
    if (count > 0)
    {
        uint32_t node = load<uint32_t>(model + 8u);
        do
        {
            (void)AxlAtomicRender(sxFx223(load<uint32_t>(node)));
            --count;
            node = load<uint32_t>(node + 0x18u);
        } while (count != 0);
    }
    endDraw223();
    return 1;
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x0019b068, mugen-2 0x0019cb08; cluster C07007
// Places the model over a game object: unit matrix, shrunk to 0.3 while the game's word is 2, then composed with the
// matrix (+0x60) of the object that word names; the position is block +0x10, offset by the frame's +0x180 when block
// +0x20 is set. Animates unless the game's word +0x708 is set, and queues the object for removal once the model has
// finished. Frame 0x30: f20 = the time step.
void Game_UpdateAttachedEffect_C07007(gptr<void> self, float delta)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x18u, w114::kS3);
        saveFloatFx223(frame, 0x28u, 20);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x20u, w114::kRa);
        const uint32_t block = self.addr + 0x60u;
        sceVu0UnitMatrix(gptr<float>(load<uint32_t>(block + 4u) + 0x10u));
        const uint32_t global = kData_Ptr_GameGlobal_t223;
        if (Game_GetWord448(gptr<void>(load<uint32_t>(global))) == 2u)
        {
            uint32_t at = load<uint32_t>(block + 4u) + 0x10u;
            for (int32_t i = 2; i >= 0; --i, at += 0x14u)
                putWord223(at, word223(at) * ::ga2::floatFromBits(0x3e999999u));
        }
        const uint32_t root = load<uint32_t>(kData_Ptr_SceneRoot_t223);
        const uint32_t game = load<uint32_t>(global);
        const uint32_t table = load<uint32_t>(root + 0xcu);
        const uint32_t index = Game_GetWord448(gptr<void>(game));
        const uint32_t object = load<uint32_t>(table + (index << 2));
        const uint32_t matrix = load<uint32_t>(block + 4u) + 0x10u;
        sceVu0MulMatrix(gptr<float>(matrix), gptr<float>(object + 0x60u), gptr<float>(matrix));
        const uint32_t offset = load<uint32_t>(block + 0x20u);
        const uint32_t position = load<uint32_t>(block + 4u) + 0x40u;
        if (offset != 0u)
        {
            namespace vu = ::ga2::vu0;
            const vu::Vec base = vu::lqc2(offset + 0x180u);
            const vu::Vec add = vu::lqc2(block + 0x10u);
            const vu::Vec sum = vu::add<vu::XYZ>(base, base, add);
            vu::sqc2(position, sum);
            vu::set(4, sum);
            vu::set(5, add);
        }
        else
        {
            ::ga2::store128(position, ::ga2::load128(block + 0x10u));
        }
        if (load<uint32_t>(load<uint32_t>(global) + 0x708u) == 0u)
            animate223(block, delta);
        const uint32_t model = load<uint32_t>(block + 4u);
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4u))) != 0u)
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}
#endif

namespace
{
    // What C02465 and C02471 share: unit matrix, the word copied to block +0x10, then either the shrunk placement or the
    // unit matrix composed with the source's matrix and the source's position.
    void placeByWord223(uint32_t block, float delta)
    {
        sceVu0UnitMatrix(gptr<float>(load<uint32_t>(block + 4u) + 0x10u));
        const uint32_t word = current223();
        store<uint32_t>(block + 0x10u, word);
        if (word == 0u)
        {
            shrink223(block, kSource223);
        }
        else
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kMatrix = 0x870u;
#elif GA2_FAMILY_IS(B)
            constexpr uint32_t kMatrix = 0x780u;
#else
            constexpr uint32_t kMatrix = 0x710u;
#endif
            const uint32_t matrix = load<uint32_t>(block + 4u) + 0x10u;
            const uint32_t source = load<uint32_t>(block + 8u) + kMatrix;
            sceVu0MulMatrix(gptr<float>(matrix), gptr<float>(matrix), gptr<float>(source));
            follow223(block, kSource223);
        }
        animate223(block, delta);
    }
}

// orig zettai 0x0019b770, mugen-1 0x001a9550, mugen-2 0x0019d210, eigou-1 0x001aeaf0, eigou-2 0x001aa0d8; cluster C02465
// Once (flag at block +0xc) adds a sprite of slot kind 4 (5 on mugen-1 and the eigou discs) at the source's position,
// then places and animates the model, and queues the object for removal once the model has finished. Frame 0x20.
void Game_UpdateEffectWithSprite_C02465(gptr<void> self, float delta)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        saveFloatFx223(frame, 0x18u, 20);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t block = self.addr + 0x60u;
        if (load<uint32_t>(block + 0xcu) == 0u)
        {
#if GA2_FAMILY_IS(A)
            constexpr uint32_t kSlot = 4u;
#else
            constexpr uint32_t kSlot = 5u;
#endif
            const uint32_t owner = load<uint32_t>(block + 8u);
            const uint32_t source = owner + kSource223;
            (void)Game_NewSlotSprite_C02970(kSlot, owner, word223(source), word223(source + 4u), word223(source + 8u));
            store<uint32_t>(block + 0xcu, 1u);
        }
        placeByWord223(block, delta);
        const uint32_t model = load<uint32_t>(block + 4u);
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4u))) != 0u)
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}

// orig zettai 0x0019be40, mugen-1 0x001a9c10, mugen-2 0x0019d8e0, eigou-1 0x001af1b0, eigou-2 0x001aa798; cluster C02471
// As C02465 without the sprite, with a timer at block +0x14 that stops at 2.0: the object is queued for removal only when
// the model has finished and the timer is full. Frame 0x30.
void Game_UpdateTimedEffect_C02471(gptr<void> self, float delta)
{
    {
        ::ga2::GuestFrame frame(0x30u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        saveFloatFx223(frame, 0x20u, 21);
        w114::save(frame, 0x10u, w114::kRa);
        saveFloatFx223(frame, 0x18u, 20);
        const uint32_t block = self.addr + 0x60u;
        placeByWord223(block, delta);
        const float time = word223(block + 0x14u) + delta;
        putWord223(block + 0x14u, time);
        if (2.0f <= time)
            putWord223(block + 0x14u, 2.0f);
        const uint32_t model = load<uint32_t>(block + 4u);
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(model + 4u))) != 0u)
            return;
        if (!(2.0f <= word223(block + 0x14u)))
            return;
    }
    Common_QueueTreeOfWord30_C00090(self);
}
GA2_END_DISC_NS
