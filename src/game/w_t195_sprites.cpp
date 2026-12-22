// t195: two constructors of model sprite objects (0x160 bytes, object group 0x82). Names are descriptive (no symbols).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/ee.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx195s(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveF195(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

    // the handler functions the constructors name (labels of the program)
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSpriteUpdate195 = 0x001c0af8u, kSpriteRelease195 = 0x001bf730u, kSpriteDraw195 = 0x001c0ba8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kSpriteUpdate195 = 0x001c5120u, kSpriteRelease195 = 0x001c31b8u, kSpriteDraw195 = 0x001c51d0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSpriteUpdate195 = 0x001c2598u, kSpriteRelease195 = 0x001c11d0u, kSpriteDraw195 = 0x001c2648u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSpriteUpdate195 = 0x001cc6c0u, kSpriteRelease195 = 0x001ca758u, kSpriteDraw195 = 0x001cc770u;
#else
    constexpr uint32_t kSpriteUpdate195 = 0x001c5cb8u, kSpriteRelease195 = 0x001c3d50u, kSpriteDraw195 = 0x001c5d68u;
#endif
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kCloneUpdate195 = 0x001a4890u, kCloneRelease195 = 0x001a4eb0u, kCloneDraw195 = 0x001a4b00u;
    constexpr uint32_t kClonePools195 = 0x670u, kEntryIndex195 = 0x450u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kCloneUpdate195 = 0x001a9e10u, kCloneRelease195 = 0x001aa440u, kCloneDraw195 = 0x001aa090u;
    constexpr uint32_t kClonePools195 = 0x734u, kEntryIndex195 = 0x4f0u;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kCloneUpdate195 = 0x001a5418u, kCloneRelease195 = 0x001a5a38u, kCloneDraw195 = 0x001a5688u;
    constexpr uint32_t kClonePools195 = 0x670u, kEntryIndex195 = 0x450u;
#endif

    // The object's base: allocated, constructed, numbered and given the three vtables, the handler at +0x50 and a cleared
    // 0x28 byte draw record at +0x60 that is added to the scene's list.
    uint32_t newSprite195(uint32_t update, uint32_t release)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, sx195s(update), 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t195) + 1u;
        store<uint32_t>(object + 8u, kData_Vtbl_ModelSpriteBase_t195);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
        store<uint32_t>(object + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
        store<uint32_t>(kData_Word_ObjSerial_t195, serial);
        store<uint32_t>(object + 0x50u, release);
        const uint32_t record = C00059(0x28u).addr;
        store<uint32_t>(record, 3u);
        store<uint32_t>(record + 8u, 0u);
        store<uint32_t>(record + 4u, 0u);
        store<uint32_t>(record + 0x1cu, kData_Vtbl_DrawRecord_t195);
        store<float>(record + 0xcu, 0.0f);
        store<uint32_t>(object + 0x60u, record);
        store<uint32_t>(record + 0x10u, 0u);
        store<uint32_t>(record + 0x14u, 0u);
        store<uint32_t>(record + 0x18u, 0u);
        store<uint32_t>(record + 0x20u, 0u);
        store<uint32_t>(record + 0x24u, 0u);
        C00422(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_SceneHolder_t195) + 4u)), record);
        return object;
    }
}

// orig zettai 0x001bf7b0, mugen-1 0x001c3238, mugen-2 0x001c1250, eigou-1 0x001ca7d8, eigou-2 0x001c3dd0; cluster C02970
// descriptive name: constructs the sprite object of model slot `slot` (0x20 byte table entries): takes as many nodes as
// the entry's word +0xC asks for and stores the three floats and `value`. Returns the object. Frame 0x50.
gptr<void> Game_NewSlotSprite_C02970(uint32_t slot, uint32_t value, float x, float y, float z)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    saveF195(frame, 0x48u, 23u);
    saveF195(frame, 0x40u, 22u);
    saveF195(frame, 0x38u, 21u);
    w114::save(frame, 0x28u, w114::kRa);
    saveF195(frame, 0x30u, 20u);
    const uint32_t object = newSprite195(kSpriteUpdate195, kSpriteRelease195);
    const uint32_t part = object + 0x60u;
    const uint32_t record = load<uint32_t>(part);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x20u, kSpriteDraw195);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(record + 0x24u, object);
    const uint32_t entry = kData_Table_ModelSlots_t195 + (slot << 5u);
    store<uint32_t>(part + 4u, entry);
    const int32_t count = load<int32_t>(entry + 0xcu);
    const uint32_t nodes =
        Game_PopFreeNodes_C01735(gptr<void>(load<uint32_t>(kData_Ptr_ObjMgr_t195)), static_cast<int64_t>(count)).addr;
    store<uint32_t>(part + 0xcu, 0u);
    store<uint32_t>(part + 8u, nodes);
    store<float>(part + 0x14u, 0.0f);
    store<float>(part + 0x1cu, x);
    store<float>(part + 0x20u, y);
    store<float>(part + 0x24u, z);
    store<uint32_t>(part + 0x28u, value);
    store<float>(part + 0x10u, 0.0f);
    store<uint32_t>(part + 0x2cu, 0u);
    store<uint32_t>(part + 0x18u, 0u);
    return gptr<void>(object);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001a4f20, eigou-1 0x001aa4b0, eigou-2 0x001a5aa8; cluster C02401
// descriptive name: constructs the sprite object of a cloned model: clones `desc` from the object manager's pools, sets its
// float and word, gives it (and the object) the matrix when `matrix` is not null (whole register), updates it once and
// stores the parameters. Returns the object. Frame 0x60.
gptr<void> Game_NewCloneSprite_C02401(gptr<void> desc, uint64_t matrix, uint32_t word, uint32_t tag, float a, float b, float c)
{
    ::ga2::GuestFrame frame(0x60u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    saveF195(frame, 0x58u, 23u);
    saveF195(frame, 0x50u, 22u);
    saveF195(frame, 0x40u, 20u);
    w114::save(frame, 0x38u, w114::kRa);
    saveF195(frame, 0x48u, 21u);
    const uint32_t object = newSprite195(kCloneUpdate195, kCloneRelease195);
    const uint32_t part = object + 0x60u;
    const uint32_t record = load<uint32_t>(part);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x18u, 1u);
    const uint32_t manager = load<uint32_t>(kData_Ptr_ObjMgr_t195);
    store<uint32_t>(record + 0x20u, kCloneDraw195);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(record + 0x14u, 0u);
    const uint32_t clone = Common_CloneModel_C00641(gptr<void>(manager + kClonePools195), desc).addr;
    const uint32_t first = load<uint32_t>(clone + 4u);
    store<uint32_t>(part + 4u, clone);
    Axl_SetFloat_4(gptr<void>(first), b);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(part + 4u) + 4u)), word);
    store<uint32_t>(part + 8u, static_cast<uint32_t>(matrix));
    if (matrix != 0u)
    {
        const uint32_t from = static_cast<uint32_t>(matrix);
        const auto copy = [from](uint32_t to) {
            __m128i row[4];
            for (uint32_t i = 0; i < 4u; ++i)
                row[i] = ::ga2::load128(from + 0x10u * i);
            for (uint32_t i = 0; i < 4u; ++i)
                ::ga2::store128(to + 0x10u * i, row[i]);
        };
        copy(load<uint32_t>(part + 4u) + 0x10u);
        copy(object + 0x70u);
    }
    EffectModelAnimUpdate(gptr<void>(load<uint32_t>(part + 4u)), 0.0f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(part + 4u)));
    store<uint32_t>(part + 0xcu, 0u);
    const uint32_t index = load<uint32_t>(load<uint32_t>(kData_Ptr_ObjMgr_t195) + kEntryIndex195);
    store<float>(part + 0x58u, 0.0f);
    store<float>(part + 0x50u, a);
    store<uint32_t>(part + 0x5cu, tag);
    store<float>(part + 0x54u, c);
    store<uint32_t>(part + 0x60u, index);
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
