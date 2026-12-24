// orig zettai 0x00197ef8, mugen-2 0x00199998; cluster C06987
// Model tasks and the destructor of the octave-trick unit: placing an effect model and advancing it, drawing a gauge
// sprite of a model part, deleting the unit's children and its record vector.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t228.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "game/w_t35_vu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::load128;
using ::ga2::store;
using ::ga2::store128;

namespace
{
    uint64_t sx228m(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    void copyMatrix228(uint32_t to, uint32_t from) // four lq, then four sq
    {
        const __m128i row0 = load128(from), row1 = load128(from + 0x10u), row2 = load128(from + 0x20u),
                      row3 = load128(from + 0x30u);
        store128(to, row0);
        store128(to + 0x10u, row1);
        store128(to + 0x20u, row2);
        store128(to + 0x30u, row3);
    }

    // the end of both model tasks: advance the model, and queue self once the animation has ended
    void advanceModel228(gptr<void> self, uint32_t block, uint32_t model, float dt)
    {
        EffectModelAnimUpdate(gptr<void>(model), dt);
        Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(block + 4u)));
        if (Axl_GetBit0OfWord0(gptr<void>(load<uint32_t>(load<uint32_t>(block + 4u) + 4u))) == 0u)
            Common_QueueTreeOfWord30_C00090(self);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// Places the model at self+0x64 at the position block +0x180 of the object at self+0x68 (scaled by 0.001 when the game's
// word +0x448 is 0, kept in self+0x6c) and advances it.
void Game_UpdateFollowModelTask_C06987(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t block = self.addr + 0x60u;
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    store<uint32_t>(frame.addr() + 0x18u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    w114::save(frame, 0x10u, w114::kRa);
    t35vu::makeIdentity(load<uint32_t>(block + 4u) + 0x10u);
    const uint32_t mode = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_GameObject_t228)));
    store<uint32_t>(block + 0xcu, mode);
    const uint32_t model = load<uint32_t>(block + 4u);
    const uint32_t position = load<uint32_t>(block + 8u) + 0x180u;
    if (mode == 0u)
    {
        const float small = ::ga2::floatFromBits(0x3a83126eu);
        store<float>(model + 0x10u, small);
        store<float>(model + 0x24u, small);
        store<float>(model + 0x38u, small);
        const float x = load<float>(position);
        store<uint32_t>(model + 0x44u, 0u);
        store<float>(model + 0x40u, x * small);
        const float z = load<float>(position + 8u);
        store<float>(model + 0x48u, z * small);
    }
    else
    {
        const float x = load<float>(position);
        store<float>(model + 0x40u, x);
        const float y = load<float>(position + 4u);
        store<float>(model + 0x44u, y);
        const float z = load<float>(position + 8u);
        store<float>(model + 0x48u, z);
    }
    advanceModel228(self, block, model, dt);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    constexpr uint32_t kMatrixOfSource228 = 0x870u, kRecordTable228 = 0xb64u;
}
#elif GA2_FAMILY_IS(A)
namespace
{
    constexpr uint32_t kMatrixOfSource228 = 0x710u, kRecordTable228 = 0x984u;
}
#else
namespace
{
    constexpr uint32_t kMatrixOfSource228 = 0x780u, kRecordTable228 = 0xa64u;
}
#endif

// orig zettai 0x0019aa10, mugen-1 0x001a8738, mugen-2 0x0019c4b0, eigou-1 0x001adcd8, eigou-2 0x001a92c0; cluster C02450
// Places the model at self+0x64: with no unit (self+0x6c) under the matrix of self+0x68's +8 object, else under the
// unit's matrix with the position of its part number self+0x70; then advances it.
void Game_UpdateUnitModelTask_C02450(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t block = self.addr + 0x60u;
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    store<uint32_t>(frame.addr() + 0x18u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    w114::save(frame, 0x10u, w114::kRa);
    sceVu0UnitMatrix(gptr<float>(load<uint32_t>(block + 4u) + 0x10u));
    const uint32_t unit = load<uint32_t>(block + 0xcu);
    uint32_t model;
    if (unit == 0u)
    {
        const uint32_t to = load<uint32_t>(block + 4u) + 0x10u;
        copyMatrix228(to, load<uint32_t>(load<uint32_t>(block + 8u) + 8u));
        model = load<uint32_t>(block + 4u);
    }
    else
    {
        copyMatrix228(load<uint32_t>(block + 4u) + 0x10u, unit + kMatrixOfSource228);
        const uint32_t part = load<uint32_t>(block + 0x10u);
        model = load<uint32_t>(block + 4u);
        const uint32_t record = load<uint32_t>(part * 4u + unit + kRecordTable228) + 0x90u;
        const float x = load<float>(record + 0x30u);
        store<float>(model + 0x40u, x);
        const float y = load<float>(record + 0x34u);
        store<float>(model + 0x44u, y);
        const float z = load<float>(record + 0x38u);
        store<float>(model + 0x48u, z);
    }
    advanceModel228(self, block, model, dt);
}

// orig zettai 0x001a7d48, mugen-1 0x001b56a8, mugen-2 0x001a97e8, eigou-1 0x001bb160, eigou-2 0x001b6240; cluster C02672
// Draw callback of a gauge part: sets the clip time of the part's animation, and for the unit state that shows the gauge
// draws `sprite` cut to the remaining share (kind 32), then draws it for kind 31 and kinds 12..15.
void Game_DrawUnitGaugePart_C02672(gptr<void> mgr, uint32_t unusedA1, int64_t kind, gptr<void> sprite, gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame frame(0x30u);
#else
    ::ga2::GuestFrame frame(0x20u);
#endif
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
#if GA2_FAMILY_IS(A)
    store<uint32_t>(frame.addr() + 0x20u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
#endif
    w114::save(frame, 0x18u, w114::kRa);
    const uint32_t block = self.addr + 0x60u, list = self.addr + 0x84u;
    const uint32_t index = load<uint32_t>(list + 0x10u);
    const uint32_t table = load<uint32_t>(list + 4u);
    (void)Cg_SetTime(load<float>(block + 0x48u), mgr, gptr<void>(load<uint32_t>(table + index * 4u)));
    const uint32_t picture = sprite.addr;
    float share = 1.0f;
#if GA2_FAMILY_IS(A)
    const uint32_t unit = load<uint32_t>(block + 0xdcu);
    const uint32_t gauge = load<uint32_t>(unit + 0x2fcu);
    if (gauge != 0u && kind == 0x20 && load<uint32_t>(unit + 0x1d4u) != 0u)
    {
        const float full = static_cast<float>(load<int32_t>(gauge + 0x1ccu));
        const float now = static_cast<float>(load<int32_t>(gauge + 0x1d0u));
        share = 1.0f - ::ga2::fdivS(now, full);
    }
    const bool shown = Game_RangeBaseOfWord168(gptr<void>(load<uint32_t>(unit + 0x2fcu))) == 10;
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kGauge = 0x360u, kFlag = 0x214u, kNow = 0x208u, kShownState = 0x14u;
#else
    constexpr uint32_t kGauge = 0x340u, kFlag = 0x208u, kNow = 0x204u, kShownState = 10u;
#endif
    const uint32_t unit = load<uint32_t>(block + 0xacu);
    const uint32_t gauge = load<uint32_t>(unit + kGauge);
    if (gauge != 0u && kind == 0x20 && load<uint32_t>(unit + kFlag) != 0u)
    {
        const float full = static_cast<float>(load<int32_t>(gauge + 0x200u));
        const float now = static_cast<float>(load<int32_t>(gauge + kNow));
        share = 1.0f - ::ga2::fdivS(now, full);
    }
    const bool shown = load<uint32_t>(load<uint32_t>(unit + kGauge) + 0x16cu) == kShownState;
#endif
    if (!shown)
        return;
    if (share != 1.0f)
    {
        const float right = load<float>(picture + 0x1cu);
        const float left = load<float>(picture + 0x14u);
        store<float>(picture + 0x1cu, right - (right - left) * share);
        Common_DrawSpriteObject_C00527(sprite);
    }
    if (kind == 0x1f || static_cast<uint32_t>(static_cast<uint32_t>(kind) - 0xcu) < 4u)
        Common_DrawSpriteObject_C00527(sprite);
}

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    constexpr uint32_t kChildren228 = 0xba0u;
}
#elif GA2_FAMILY_IS(A)
namespace
{
    constexpr uint32_t kChildren228 = 0x9b0u;
}
#else
namespace
{
    constexpr uint32_t kChildren228 = 0xaa0u;
}
#endif

// orig zettai 0x001794f8, mugen-1 0x001841f0, mugen-2 0x0017af98, eigou-1 0x00188110, eigou-2 0x00184d10; cluster C02044
// Destructor of CUnitOCTrick: the class tables, then every record of the vector at self+0x9b0 has its member at +0x1c
// deleted, the vector's storage is released, then CUnitOldCrest's destructor and (flags bit 0) self.
void CUnitOCTrick_vfn_1(gptr<void> self, uint32_t flags)
{
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t sp = frame.addr(), object = self.addr, vector = object + kChildren228;
    w114::save(frame, 0x10u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS1);
    w114::save(frame, 0x20u, w114::kS2);
    w114::save(frame, 0x28u, w114::kS3);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t end = load<uint32_t>(vector + 8u);
    const uint32_t begin = load<uint32_t>(vector + 4u);
    store<uint32_t>(object + 8u, kData_Vtbl_OCTrickPrimary_t228);
    store<uint32_t>(object + 0x24u, kData_Vtbl_OCTrickSecond_t228);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_OCTrickThird_t228);
    if ((static_cast<int32_t>(end - begin) >> 2) != 0)
    {
        uint32_t i = 0u;
        for (;;)
        {
            const uint32_t child = load<uint32_t>(load<uint32_t>(vector + 4u) + i * 4u);
            ++i;
            if (child != 0u)
            {
                const uint32_t member = child + 0x1cu;
                const uint32_t slot = load<uint32_t>(member + 8u) + 8u;
                const uint32_t target = member + static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(slot)));
                ::ga2::call<void(uint32_t, uint32_t, uint32_t)>(load<uint32_t>(slot + 4u), target, 3u, member);
            }
            const uint32_t first = load<uint32_t>(vector + 4u);
            const uint32_t last = load<uint32_t>(vector + 8u);
            if (!(i < static_cast<uint32_t>(static_cast<int32_t>(last - first) >> 2)))
                break;
        }
    }
    const uint32_t storage = load<uint32_t>(vector + 4u);
    store<uint32_t>(sp, storage);
    if (storage != 0u)
        (void)C00024(gptr<void>(kData_Heap_OCTrick_t228), gptr<void>(storage), sx228m(kData_Str_OCTrickFile_t228), 0x86u);
    CUnitOldCrest_vfn_1(self, 0u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
GA2_END_DISC_NS
