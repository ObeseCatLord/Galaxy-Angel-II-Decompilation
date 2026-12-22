// t209: the steps the constructors of the 0x160 byte task objects share (the same instruction run in every one of them).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t209.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace w209
{
    // Offsets in the owner: the model description table, the model pools and the word C06822 returns.
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kDescSlot = 0x5b4u, kPools = 0x5c0u, kWord448 = 0x448u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kDescSlot = 0x664u, kPools = 0x670u, kWord448 = 0x450u;
#else
    constexpr uint32_t kDescSlot = 0x728u, kPools = 0x734u, kWord448 = 0x4f0u;
#endif

    // The object base with its vtables, the serial number, the function at +0x50 and the 0x28 byte record at +0x60, which
    // joins the model system's list. `object` is the new block. Returns it.
    inline uint32_t makeObject(uint32_t object, uint32_t group, uint32_t handler, uint32_t update)
    {
        using ::ga2::at;
        (void)Common_ConstructObjBase_C01461(::ga2::gptr<void>(object), group, handler, 0u);
        const uint32_t serial = at<uint32_t>(kData_Word_ObjSerial_t209);
        at<uint32_t>(object + 0x8u) = kData_Vtbl_Obj8_t209;
        at<uint32_t>(object + 0x2cu) = kData_Vtbl_Obj2C_t209;
        at<uint32_t>(object + 0x24u) = kData_Vtbl_Obj24_t209;
        at<uint32_t>(kData_Word_ObjSerial_t209) = serial + 1u;
        at<uint32_t>(object + 0x50u) = update;
        const uint32_t record = C00059(0x28u).addr;
        at<uint32_t>(record) = 3u;
        at<uint32_t>(record + 0x8u) = 0u;
        at<uint32_t>(record + 0x4u) = 0u;
        at<uint32_t>(record + 0x1cu) = kData_Vtbl_Record_t209;
        at<uint32_t>(record + 0xcu) = 0u; // 0.0f
        at<uint32_t>(object + 0x60u) = record;
        for (uint32_t offset = 0x10u; offset <= 0x18u; offset += 4u)
            at<uint32_t>(record + offset) = 0u;
        at<uint32_t>(record + 0x20u) = 0u;
        at<uint32_t>(record + 0x24u) = 0u;
        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t209);
        C00422(::ga2::gptr<void>(at<uint32_t>(system + 0x4u)), record);
        return object;
    }

    // The record's two "on" words, callback and owner.
    inline void armRecord(uint32_t record, uint32_t object, uint32_t callback)
    {
        using ::ga2::at;
        at<uint32_t>(record + 0x18u) = 1u;
        at<uint32_t>(record + 0x20u) = callback;
        at<uint32_t>(record + 0x24u) = object;
        at<uint32_t>(record + 0x10u) = 1u;
        at<uint32_t>(record + 0x14u) = 0u;
    }

    // The clone at +0x64 with its clump value cleared and its flag set.
    inline void cloneModel(uint32_t object, uint32_t pools, uint32_t desc)
    {
        using ::ga2::at;
        const uint32_t clone = Common_CloneModel_C00641(::ga2::gptr<void>(pools), ::ga2::gptr<void>(desc)).addr;
        at<uint32_t>(object + 0x64u) = clone;
        Axl_SetFloat_4(::ga2::gptr<void>(at<uint32_t>(clone + 0x4u)), 0.0f);
        Axl_SetWord_0(::ga2::gptr<void>(at<uint32_t>(at<uint32_t>(object + 0x64u) + 0x4u)), 1u);
    }
}
GA2_END_DISC_NS
