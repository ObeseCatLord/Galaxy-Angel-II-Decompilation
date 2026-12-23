// t225: a text label draw and the creation of a model object (mugen-1 and both eigou discs).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t225_util.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
// orig mugen-1 0x001bd578, eigou-1 0x001c30a0, eigou-2 0x001be110; cluster C02773
// Draws the string index+1 of the label Idx in the box of the entry at info+0x60 (+4 table, +0x10 current), unless the
// entry has flag 1 or 2 (selector of C00618). The size is 0x10, or 0x12 when the object at box+0xc has the special name
// at +0x34. The corners are truncations of (coordinate + size * scale) + 0.001. Frame 0x30.
void Game_DrawEntryLabel_C02773(gptr<void> mgr, uint32_t unused, int32_t index, gptr<void> box, gptr<void> info)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t entry = info.addr + 0x60u;
    const auto current = [entry]
    {
        const uint32_t which = at<uint32_t>(entry + 0x10u);
        return at<uint32_t>(at<uint32_t>(entry + 4u) + (which << 2));
    };
    if (Cg_TestFlagBySelector(mgr, gptr<void>(current()), 1) != 0u)
        return;
    if (Cg_TestFlagBySelector(mgr, gptr<void>(current()), 2) != 0u)
        return;

    const uint32_t b = box.addr;
    const uint32_t named = at<uint32_t>(b + 0xcu);
    uint32_t size = 0x10u;
    if (named != 0u &&
        Libc_strcmp(gptr<const char>(named + 0x34u), gptr<const char>(kData_Str_LabelSpecial_t225)) == 0)
        size = 0x12u;
    const float unit = std::bit_cast<float>(0x3a83126eu);
    const float f6 = at<float>(b + 0x24u);
    const float f5 = at<float>(b + 0x28u);
    const float f4 = f5 * at<float>(b + 0x3cu) + unit;
    const float f2 = at<float>(b + 0x14u) + f6 + unit;
    const float f3 = at<float>(b + 0x18u) + f5 + unit;
    const float f1 = f6 * at<float>(b + 0x38u) + unit;
    const int32_t height = ::ga2::cvtWS(f4);
    const int32_t right = ::ga2::cvtWS(f2);
    const int32_t bottom = ::ga2::cvtWS(f3);
    const int32_t width = ::ga2::cvtWS(f1);
    const auto text = CIdxRead_GetStrPtrFromIdx(
        gptr<::ga2::types::CIdxRead>(at<uint32_t>(kData_Ptr_LabelIdx_t225)),
        static_cast<int32_t>(static_cast<uint32_t>(index) + 1u), gptr<const char>(0u));
    const float x = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(right) - static_cast<uint32_t>(width)));
    const float y = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(bottom) - static_cast<uint32_t>(height)));
    (void)Common_DrawSjisTextNoOutline_C00288(0u, static_cast<int32_t>(size), 0xffffffffu,
                                               gptr<const uint8_t>(text.addr), x, y);
}

// orig mugen-1 0x001e2080, eigou-1 0x001ebfc0, eigou-2 0x001e2c60; cluster C03205
// A model object (0x160 bytes, task group 0x82) with its 0x28 byte draw record and a clone of the model of the game
// system's table, owned by `owner` (+0x68). Returns the object. Frame 0x30.
gptr<void> Game_CreateModelObject_C03205(uint32_t owner)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1e2210u, kUpdate = 0x1e2010u, kDraw = 0x1e1ed8u, kTable = 0x664u, kPools = 0x670u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1ec150u, kUpdate = 0x1ebf50u, kDraw = 0x1ebe18u, kTable = 0x728u, kPools = 0x734u;
#else
    constexpr uint32_t kHandler = 0x1e2df0u, kUpdate = 0x1e2bf0u, kDraw = 0x1e2ab8u, kTable = 0x664u, kPools = 0x670u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    w225::saveFloat(frame, 0x28u, 20u);

    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, kHandler, 0u);
    const uint32_t count = at<uint32_t>(kData_Word_ModelObjCount_t225) + 1u;
    at<uint32_t>(object + 8u) = kData_Vtbl_ModelObjA_t225;
    at<uint32_t>(object + 0x2cu) = kData_Vtbl_ModelObjB_t225;
    at<uint32_t>(object + 0x24u) = kData_Vtbl_ModelObjC_t225;
    const uint32_t part = object + 0x60u;
    at<uint32_t>(kData_Word_ModelObjCount_t225) = count;
    at<uint32_t>(object + 0x50u) = kUpdate;
    const uint32_t record = C00059(0x28u).addr;
    at<uint32_t>(record) = 3u;
    at<uint32_t>(record + 8u) = 0u;
    at<uint32_t>(record + 4u) = 0u;
    at<uint32_t>(record + 0x1cu) = kData_Vtbl_ModelBlock_t225;
    at<float>(record + 0xcu) = 0.0f;
    at<uint32_t>(part) = record;
    at<uint32_t>(record + 0x10u) = 0u;
    at<uint32_t>(record + 0x14u) = 0u;
    at<uint32_t>(record + 0x18u) = 0u;
    at<uint32_t>(record + 0x20u) = 0u;
    at<uint32_t>(record + 0x24u) = 0u;
    const uint32_t root = at<uint32_t>(kData_Ptr_DrawRoot_t225);
    C00422(gptr<void>(at<uint32_t>(root + 4u)), record);
    const uint32_t linked = at<uint32_t>(part);
    at<uint32_t>(linked + 0x24u) = object;
    at<uint32_t>(linked + 0x20u) = kDraw;
    at<uint32_t>(linked + 0x18u) = 1u;
    at<uint32_t>(linked + 0x10u) = 1u;
    at<uint32_t>(linked + 0x14u) = 0u;
    at<uint32_t>(part + 8u) = owner;
    const uint32_t system = at<uint32_t>(kData_Ptr_GameSystem_t225);
    const uint32_t table = at<uint32_t>(system + kTable);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(system + kPools),
                                                     gptr<void>(at<uint32_t>(table + 0x108u)))
                               .addr;
    at<uint32_t>(part + 4u) = model;
    Axl_SetFloat_4(gptr<void>(at<uint32_t>(model + 4u)), 0.0f);
    Axl_SetWord_0(gptr<void>(at<uint32_t>(at<uint32_t>(part + 4u) + 4u)), 1u);
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
