// Constructors of wave t203: a task, the enemy unit, two effect objects, the adventure control and a shot object.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t203.h"
#include "ga2/field.h"
#include "ga2/vu0.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    namespace vu0 = ::ga2::vu0;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandlerA203 = 0x189d38u, kHandlerB203 = 0x189da0u, kHandlerC203 = 0x189dc8u,
                       kHandlerD203 = 0x18a3c0u, kButtonCall203 = 0x1fee80u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandlerA203 = 0x197368u, kHandlerB203 = 0x1973b8u, kHandlerC203 = 0x1973e0u,
                       kHandlerD203 = 0x1979d8u, kButtonCall203 = 0x218520u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandlerA203 = 0x18b7d8u, kHandlerB203 = 0x18b840u, kHandlerC203 = 0x18b868u,
                       kHandlerD203 = 0x18be60u, kButtonCall203 = 0x200928u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandlerA203 = 0x19ca18u, kHandlerB203 = 0x19ca68u, kHandlerC203 = 0x19ca90u,
                       kHandlerD203 = 0x19d088u, kButtonCall203 = 0x225120u;
#else
    constexpr uint32_t kHandlerA203 = 0x197ec8u, kHandlerB203 = 0x197f18u, kHandlerC203 = 0x197f40u,
                       kHandlerD203 = 0x198538u, kButtonCall203 = 0x219590u;
#endif

    void bumpSerial203()
    {
        store<uint32_t>(kData_Word_ObjSerial_t203, load<uint32_t>(kData_Word_ObjSerial_t203) + 1u);
    }

    // The 0x160-byte effect object: object base of group 0x89, the three vtables, the next serial number and +0x50.
    gptr<void> makeEffect203(uint32_t handler, uint32_t second)
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x89u, handler, 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t203);
        store<uint32_t>(object + 0x24u, kData_VTab_Obj24_t203);
        store<uint32_t>(object + 0x8u, kData_VTab_Obj8_t203);
        store<uint32_t>(object + 0x2cu, kData_VTab_Obj2c_t203);
        store<uint32_t>(kData_Word_ObjSerial_t203, serial + 1u);
        store<uint32_t>(object + 0x50u, second);
        return gptr<void>(object);
    }
}

// orig zettai 0x001e5028, mugen-1 0x001fd708, mugen-2 0x001e6ad0, eigou-1 0x00207f40, eigou-2 0x001fe2e8; cluster C03677
// Constructor of a task of group 0x11: the task base, the three vtables, `value` at +0x48 and three cleared words. Frame
// 0x20: s0 +0, s1 +8, ra +0x10.
void Common_ConstructValueTask_C03677(gptr<void> self, uint32_t value)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = self.addr;
    (void)Common_ConstructTaskBase_C00086(self, 0x11u, 0u);
    store<uint32_t>(object + 0x24u, kData_VTab_Task24_t203);
    store<uint32_t>(object + 0x48u, value);
    store<uint32_t>(object + 0x8u, kData_VTab_Task8_t203);
    store<uint32_t>(object + 0x2cu, kData_VTab_Task2c_t203);
    store<uint32_t>(object + 0x5cu, 0u);
    store<uint32_t>(object + 0x4cu, 0u);
    store<uint32_t>(object + 0x50u, 0u);
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00188250, eigou-1 0x0018bed8, eigou-2 0x00188d70; cluster C02123
// CUnitEnemy's constructor (vtable symbol): the unit base, the three vtables, the reset and eight vectors (0, 0, 0, 1)
// behind a cleared word. eigou-1 first clears its own words +0xc78..+0xc90 and copies the word at 0x517900 into the last
// two; its vectors are at +0xb60, elsewhere at +0xa60. Frame 0x10: s0 +0, ra +8.
void CUnitEnemy_CUnitEnemy(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kRa);
    const uint32_t object = self.addr;
    CUnit_CUnit(self);
    store<uint32_t>(object + 0x8u, kData_VTab_Unit8_t203);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(object + 0x2cu, kData_VTab_Unit2c_t203);
    store<uint32_t>(object + 0x24u, kData_VTab_Unit24_t203);
    for (const uint32_t off : {0xc8cu, 0xc90u, 0xc78u, 0xc7cu, 0xc80u, 0xc84u, 0xc88u})
        store<uint32_t>(object + off, 0u);
    store<uint32_t>(object + 0xc8cu, load<uint32_t>(kData_Word_UnitTime_t203));
    store<uint32_t>(object + 0xc90u, load<uint32_t>(kData_Word_UnitTime_t203));
    constexpr uint32_t kVectors = 0xb60u, kCleared = 0xb50u;
#else
    store<uint32_t>(object + 0x24u, kData_VTab_Unit24_t203);
    store<uint32_t>(object + 0x2cu, kData_VTab_Unit2c_t203);
    constexpr uint32_t kVectors = 0xa60u, kCleared = 0xa50u;
#endif
    Game_ResetLargeObjectAndClear_C02131(self);
    for (uint32_t i = 0; i < 8u; ++i)
    {
        vu0::sqc2(object + kVectors + 0x10u * i, vu0::reg(0));
        if (i != 7u)
            ::ga2::abi::spin(7u);
    }
    store<uint32_t>(object + kCleared, 0u);
}
#endif

// orig zettai 0x00189c98, mugen-1 0x001972c8, mugen-2 0x0018b738, eigou-1 0x0019c978, eigou-2 0x00197e28; cluster C02299
// Makes an effect object (see makeEffect203). Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra +0x18.
gptr<void> Game_NewEffectObjectA_C02299()
{
    return makeEffect203(kHandlerA203, kHandlerB203);
}

// orig zettai 0x0018a320, mugen-1 0x00197938, mugen-2 0x0018bdc0, eigou-1 0x0019cfe8, eigou-2 0x00198498; cluster C02305
// As C02299 with other handlers. The second one is the empty function behind this one in the block.
gptr<void> Game_NewEffectObjectB_C02305()
{
    return makeEffect203(kHandlerC203, kHandlerD203);
}

// orig zettai 0x001fcd08, mugen-1 0x002162b8, mugen-2 0x001fe7b0, eigou-1 0x00222c30, eigou-2 0x00217018; cluster C04041
// AdvMode::CAdvCtrl's constructor (vtable symbol): task base of group 0xb, the vtables, cleared members and the current
// control pointer; builds the handle table and the interface manager when missing, gives the handle's object the
// callback with this control (twice on eigou-1, for the manager's words 9 and 10) and makes the thumbnail maker, whose
// +0x30 goes to +0x9c. Frame 0x40 (eigou-1 0x50).
void AdvMode_CAdvCtrl_CAdvCtrl(gptr<void> self, uint32_t source)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x38u, 23u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x40u, w114::kRa);
    constexpr uint32_t kManagerSize = 0x4cu;
#else
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x30u, w114::kRa);
    constexpr uint32_t kManagerSize = 0x48u;
#endif
    const uint32_t object = self.addr;
    (void)Common_ConstructTaskBase_C00086(self, 0xbu, 0u);
    uint32_t table = load<uint32_t>(kData_Word_RaTables_t203);
    store<uint32_t>(object + 0x8u, kData_VTab_AdvCtrl8_t203);
    store<uint32_t>(object + 0x24u, kData_VTab_AdvCtrl24_t203);
    store<uint32_t>(object + 0x2cu, kData_VTab_AdvCtrl2c_t203);
    for (const uint32_t off : {0x48u, 0x4cu, 0x50u, 0x9cu, 0xa0u})
        store<uint32_t>(object + off, 0u);
    store<uint32_t>(kData_Word_AdvCurrentCtrl_t203, object);

    const auto bind = [&](uint32_t word) {
        if (table == 0u)
        {
            table = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(kData_Word_RaTables_t203, table);
        }
        uint32_t manager = load<uint32_t>(kData_Ptr_AdvInterfaceMgr_t203);
        if (manager == 0u)
        {
            manager = C00059(kManagerSize).addr;
            AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(manager));
            store<uint32_t>(kData_Ptr_AdvInterfaceMgr_t203, manager);
        }
        const uint32_t handle = Game_GetTableWord4OrDefault(gptr<void>(manager), word);
        const uint32_t target = HandleTable_GetValue(gptr<void>(table), handle);
        Game_SetWords78And7C(gptr<void>(target), kButtonCall203, object);
    };
    bind(9u);
#if GA2_DISC_IS(EIGOU_1)
    table = load<uint32_t>(kData_Word_RaTables_t203);
    bind(10u);
#endif
    const uint32_t maker = C00059(0x68u).addr;
    (void)AdvMode_CThumbnailMaker_Construct_C04170(gptr<void>(maker), 0xffu, source);
    store<uint32_t>(object + 0x9cu, load<uint32_t>(maker + 0x30u));
}
GA2_END_DISC_NS
