// t209: four more task object constructors: two that attach to a unit (C03060, C07174), one placed by an optional matrix
// (C02520) and the animation record task of C01853.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t209_object.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // s3 +0x18, s0..s2 +0..+0x10, ra +0x20 of a 0x30 byte frame.
    void saveRegs209(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x20u, w114::kRa);
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001cd200, eigou-1 0x001d4880, eigou-2 0x001cdd98; cluster C03060
// A task of a unit: the unit's flag word at +0x378 is set and the word at +0x21c cleared (eigou-1 +0x398 and +0x228);
// the task keeps the unit (+0x68) and the owner's word at +0x450 (eigou-1 +0x4f0). It has no model. Frame 0x30 with f20.
gptr<void> Game_CreateUnitTask_C03060(gptr<void> unit)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1cca60u, kUpdate = 0x1cd190u, kCallback = 0x1ccf20u;
    constexpr uint32_t kUnitOn = 0x378u, kUnitOff = 0x21cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1d40e0u, kUpdate = 0x1d4810u, kCallback = 0x1d45a0u;
    constexpr uint32_t kUnitOn = 0x398u, kUnitOff = 0x228u;
#else
    constexpr uint32_t kHandler = 0x1cd5f8u, kUpdate = 0x1cdd28u, kCallback = 0x1cdab8u;
    constexpr uint32_t kUnitOn = 0x378u, kUnitOff = 0x21cu;
#endif
    ::ga2::GuestFrame frame(0x30u);
    saveRegs209(frame);
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t object = w209::makeObject(C00059(0x160u).addr, 0x82u, kHandler, kUpdate);
    w209::armRecord(at<uint32_t>(object + 0x60u), object, kCallback);
    const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
    const uint32_t word = at<uint32_t>(owner + w209::kWord448);
    at<uint32_t>(object + 0x6cu) = 0u;
    at<float>(object + 0x70u) = 0.0f;
    at<uint32_t>(unit.addr + kUnitOn) = 1u;
    at<uint32_t>(unit.addr + kUnitOff) = 0u;
    at<uint32_t>(object + 0x68u) = unit.addr;
    at<uint32_t>(object + 0x78u) = word;
    at<uint32_t>(object + 0x74u) = 0u;
    at<uint32_t>(object + 0x64u) = 0u;
    return gptr<void>(object);
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001c8b30, mugen-2 0x001ca5d0; cluster C07174
// The zettai and mugen-2 unit task: the owner's word comes from C06822, the unit's words are +0x338 and +0x1e8.
gptr<void> Game_CreateUnitTask_C07174(gptr<void> unit)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1c83b8u, kUpdate = 0x1c8ac0u, kCallback = 0x1c8840u;
#else
    constexpr uint32_t kHandler = 0x1c9e58u, kUpdate = 0x1ca560u, kCallback = 0x1ca2e0u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    saveRegs209(frame);
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    const uint32_t object = w209::makeObject(C00059(0x160u).addr, 0x82u, kHandler, kUpdate);
    w209::armRecord(at<uint32_t>(object + 0x60u), object, kCallback);
    const uint32_t word = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Owner_t209)));
    at<uint32_t>(object + 0x64u) = 0u;
    at<uint32_t>(object + 0x6cu) = 0u;
    at<uint32_t>(object + 0x78u) = word;
    at<uint32_t>(unit.addr + 0x338u) = 1u;
    at<float>(object + 0x70u) = 0.0f;
    at<uint32_t>(unit.addr + 0x1e8u) = 0u;
    at<uint32_t>(object + 0x68u) = unit.addr;
    at<uint32_t>(object + 0x74u) = 0u;
    return gptr<void>(object);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001b2110; cluster C02520
// A task with a record and no model: the matrix pointer is kept at +0x64 and, when the whole register is not zero, its
// four quadwords are copied to +0x70. The owner's word at +0x4f0 goes to +0xb0. Frame 0x30.
gptr<void> Game_CreatePlacedTask_C02520(uint64_t matrix)
{
    constexpr uint32_t kHandler = 0x1b2298u, kUpdate = 0x1b22e0u, kCallback = 0x1b1e78u;
    ::ga2::GuestFrame frame(0x30u);
    saveRegs209(frame);
    const uint32_t object = w209::makeObject(C00059(0x160u).addr, 0x82u, kHandler, kUpdate);
    w209::armRecord(at<uint32_t>(object + 0x60u), object, kCallback);
    const uint32_t from = static_cast<uint32_t>(matrix);
    at<uint32_t>(object + 0x64u) = from;
    if (matrix != 0u)
    {
        const __m128i row0 = ::ga2::load128(from);
        const __m128i row1 = ::ga2::load128(from + 0x10u);
        const __m128i row2 = ::ga2::load128(from + 0x20u);
        const __m128i row3 = ::ga2::load128(from + 0x30u);
        ::ga2::store128(object + 0x70u, row0);
        ::ga2::store128(object + 0x80u, row1);
        ::ga2::store128(object + 0x90u, row2);
        ::ga2::store128(object + 0xa0u, row3);
    }
    const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
    at<uint32_t>(object + 0xb0u) = at<uint32_t>(owner + w209::kWord448);
    return gptr<void>(object);
}
#endif

// orig zettai 0x0016ba00, mugen-1 0x001763e0, mugen-2 0x0016d4a0, eigou-1 0x0017a0a0, eigou-2 0x00176f00; cluster C01853
// A task for animation group `index` (object base of group 0x85): +0x60 the group, +0x68 one, +0x84 the number of its
// 0x38 byte entries; with entries, +0x6c..+0x78 get the values of C01847..C01850 for the first one, else they are cleared.
// +0x7c is cleared either way, +0x88 gets the owner's word (C06822's). Frame 0x30.
gptr<void> Game_CreateAnimTask_C01853(int32_t index)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x16b878u, kUpdate = 0x16bb88u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x176268u, kUpdate = 0x176568u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler = 0x16d318u, kUpdate = 0x16d628u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x179f28u, kUpdate = 0x17a228u;
#else
    constexpr uint32_t kHandler = 0x176d88u, kUpdate = 0x177088u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    saveRegs209(frame);
    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x85u, kHandler, 0u);
    const uint32_t serial = at<uint32_t>(kData_Word_ObjSerial_t209);
    at<uint32_t>(object + 0x8u) = kData_Vtbl_Obj8_t209;
    at<uint32_t>(object + 0x2cu) = kData_Vtbl_Obj2C_t209;
    at<uint32_t>(object + 0x24u) = kData_Vtbl_Obj24_t209;
    at<uint32_t>(kData_Word_ObjSerial_t209) = serial + 1u;
    at<uint32_t>(object + 0x50u) = kUpdate;
    at<uint32_t>(object + 0x68u) = 1u;
    at<uint32_t>(object + 0x60u) = static_cast<uint32_t>(index);
    at<uint32_t>(object + 0x64u) = 0u;
    at<uint32_t>(object + 0x80u) = 0u;
    const uint32_t group = at<uint32_t>(kData_Ptr_AnimTable_t209) + (static_cast<uint32_t>(index) << 4);
    const uint32_t begin = at<uint32_t>(group + 0x4u);
    const uint32_t end = at<uint32_t>(group + 0x8u);
    // the exact division of the byte length by 0x38: an arithmetic shift by 3, then the inverse of 7
    const uint32_t shifted = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3);
    const int32_t count = static_cast<int32_t>(shifted * 0xb6db6db7u);
    at<uint32_t>(object + 0x84u) = static_cast<uint32_t>(count);
    if (count > 0)
    {
        at<float>(object + 0x6cu) = Game_RandomFloatInRecord_C01847(index, 0);
        at<float>(object + 0x70u) = Game_RandomInRangeRecord_C01848(index, 0);
        at<float>(object + 0x74u) = Game_RandomInRangeRecord_C01849(index, 0);
        at<float>(object + 0x78u) = Game_RandomInRangeRecord_C01850(index, 0);
    }
    else
    {
        for (uint32_t offset = 0x6cu; offset <= 0x78u; offset += 4u)
            at<uint32_t>(object + offset) = 0u;
    }
    at<uint32_t>(object + 0x7cu) = 0u;
#if GA2_FAMILY_IS(A)
    at<uint32_t>(object + 0x88u) = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Owner_t209)));
#else
    const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
    at<uint32_t>(object + 0x88u) = at<uint32_t>(owner + w209::kWord448);
#endif
    return gptr<void>(object);
}
GA2_END_DISC_NS
