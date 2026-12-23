// t225: the enemy unit's destructor and a textured rectangle from an offset entry.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t225_util.h"
#include "ga2/data_addr_wave_t225.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

#if GA2_DISC_IS(EIGOU_1)
namespace
{
    // Hands the handle in `slot` (unless it is the empty one) to the queue of the handle tables, which are made on first
    // use, and empties the slot.
    void releaseHandle225(uint32_t slot)
    {
        uint32_t handle = at<uint32_t>(slot);
        if (handle == at<uint32_t>(kData_Word_NullHandle_t225))
            return;
        uint32_t tables = at<uint32_t>(kData_Ptr_HandleTables_t225);
        if (tables == 0u)
        {
            tables = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            at<uint32_t>(kData_Ptr_HandleTables_t225) = tables;
            handle = at<uint32_t>(slot);
        }
        Common_QueueTreeOfHandle_C00102(w225::sext(tables), handle);
        at<uint32_t>(slot) = at<uint32_t>(kData_Word_NullHandle_t225);
    }
}
#endif

// orig zettai 0x0017d9b8, mugen-1 0x001882c8, mugen-2 0x0017f458, eigou-1 0x0018bf88, eigou-2 0x00188de8; cluster C02124
// name: RTTI (CUnitEnemy vtable slot 1, the destructor): its three vtables, on eigou-1 the two handles at +0xc8c and
// +0xc90, the CUnit destructor, and the release of the object when bit 0 of flags is set.
void CUnitEnemy_vfn_1(gptr<void> self, uint32_t flags)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x38u, w114::kRa);
#else
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
#endif
    at<uint32_t>(self.addr + 8u) = kData_Vtbl_EnemyA_t225;
    at<uint32_t>(self.addr + 0x24u) = kData_Vtbl_EnemyB_t225;
    at<uint32_t>(self.addr + 0x2cu) = kData_Vtbl_EnemyC_t225;
#if GA2_DISC_IS(EIGOU_1)
    releaseHandle225(self.addr + 0xc8cu);
    releaseHandle225(self.addr + 0xc90u);
#endif
    CUnit_vfn_1(self, 0u);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x001d1ce0, mugen-1 0x001e9d88, mugen-2 0x001d3780, eigou-1 0x001f3d40, eigou-2 0x001ea968; cluster C03312
// Draws the texture of the entry (+0 texture, +4 x offset, +8 y offset) in the rectangle of its size at (x, y) moved by
// the offsets; when mirrored (the whole register) the x offset is subtracted and the rectangle goes left. Mugen-1 and
// both eigou discs set the texture through C04712. The routine after it in the range is not translated. Frame 0x40.
gptr<void> Game_DrawTextureEntry_C03312(gptr<void> entry, uint32_t target, uint64_t mirrored, float x, float y)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w225::saveFloat(frame, 0x38u, 21u);
    w225::saveFloat(frame, 0x30u, 20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    const uint32_t self = entry.addr;
    if (mirrored != 0u)
        x = x - static_cast<float>(at<int32_t>(self + 4u));
    else
        x = x + static_cast<float>(at<int32_t>(self + 4u));
    y = y + static_cast<float>(at<int32_t>(self + 8u));
    const uint32_t width = Axl_GetU16_54(gptr<void>(at<uint32_t>(self)));
    const uint32_t height = Axl_GetU16_56(gptr<void>(at<uint32_t>(self)));
    const uint64_t texture = w225::sext(at<uint32_t>(self));
#if GA2_FAMILY_IS(A)
    (void)Axl_SetRasterTextureState_C04711(texture, 0);
#else
    (void)Axl_SetRasterTextureStateModified_C04712(texture, 0, 1u, 0u, 0u, 0u, 0u);
#endif
    Axl_SetRect(0, 0, static_cast<int32_t>(width), static_cast<int32_t>(height));
    const float w = static_cast<float>(static_cast<int32_t>(width)), h = static_cast<float>(static_cast<int32_t>(height));
    if (mirrored != 0u)
        Axl_SetRecordCorners4_2cf4a0(target, x, y, x - w, y + h);
    else
        Axl_SetRecordCorners4_2cf4a0(target, x, y, x + w, y + h);
    return Axl_CopyRecordTail_C04798();
}
GA2_END_DISC_NS
