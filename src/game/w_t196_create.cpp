// t196: the constructors of two sibling task objects with a callback draw record and a model clone.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The task object (0x160 bytes, group 0x82) with its vtables, the object count, its handler at +0x50 and the 0x28
    // byte callback draw record at +0x60, which joins the draw list. Returns the object.
    uint32_t createBase196(uint32_t object, uint32_t taskHandler, uint32_t handler)
    {
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, taskHandler, 0u);
        const uint32_t count = load<uint32_t>(kData_Word_SlgObjCount_t196);
        store<uint32_t>(object + 0x8u, kData_Vtbl_SlgObjA_t196);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_SlgObjB_t196);
        store<uint32_t>(object + 0x24u, kData_Vtbl_SlgObjC_t196);
        store<uint32_t>(kData_Word_SlgObjCount_t196, count + 1u);
        store<uint32_t>(object + 0x50u, handler);
        const uint32_t record = C00059(0x28u).addr;
        store<uint32_t>(record, 3u);
        store<uint32_t>(record + 8u, 0u);
        store<uint32_t>(record + 4u, 0u);
        store<uint32_t>(record + 0x1cu, kData_Vtbl_CallbackDrawObj_t196);
        store<float>(record + 0xcu, 0.0f);
        store<uint32_t>(object + 0x60u, record);
        store<uint32_t>(record + 0x10u, 0u);
        store<uint32_t>(record + 0x14u, 0u);
        store<uint32_t>(record + 0x18u, 0u);
        store<uint32_t>(record + 0x20u, 0u);
        store<uint32_t>(record + 0x24u, 0u);
        C00422(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_DrawRoot_t196) + 4u)), record);
        return object;
    }

    // the sixteen words of the matrix (lq of all four rows before the first sq)
    void copyMatrix196(uint32_t to, uint32_t from)
    {
        const __m128i row0 = ::ga2::load128(from);
        const __m128i row1 = ::ga2::load128(from + 0x10u);
        const __m128i row2 = ::ga2::load128(from + 0x20u);
        const __m128i row3 = ::ga2::load128(from + 0x30u);
        ::ga2::store128(to, row0);
        ::ga2::store128(to + 0x10u, row1);
        ::ga2::store128(to + 0x20u, row2);
        ::ga2::store128(to + 0x30u, row3);
    }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTaskA196 = 0x0019e628u, kHandlerA196 = 0x0019e3d0u, kDrawA196 = 0x0019e2a0u;
    constexpr uint32_t kModelDesc196 = 0x5b4u, kModelPools196 = 0x5c0u, kModelName196 = 0xfcu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTaskA196 = 0x001ac390u, kHandlerA196 = 0x001ac138u, kDrawA196 = 0x001ac008u;
    constexpr uint32_t kModelDesc196 = 0x664u, kModelPools196 = 0x670u, kModelName196 = 0xdcu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTaskA196 = 0x001a00c8u, kHandlerA196 = 0x0019fe70u, kDrawA196 = 0x0019fd40u;
    constexpr uint32_t kModelDesc196 = 0x5b4u, kModelPools196 = 0x5c0u, kModelName196 = 0xfcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTaskA196 = 0x001b1930u, kHandlerA196 = 0x001b16d8u, kDrawA196 = 0x001b15a8u;
    constexpr uint32_t kModelDesc196 = 0x728u, kModelPools196 = 0x734u, kModelName196 = 0xdcu;
#else
    constexpr uint32_t kTaskA196 = 0x001acf18u, kHandlerA196 = 0x001accc0u, kDrawA196 = 0x001acb90u;
    constexpr uint32_t kModelDesc196 = 0x664u, kModelPools196 = 0x670u, kModelName196 = 0xdcu;
#endif
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTaskB196 = 0x00196798u, kHandlerB196 = 0x00196d38u, kDrawB196 = 0x001969d0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTaskB196 = 0x00198238u, kHandlerB196 = 0x001987d8u, kDrawB196 = 0x00198470u;
#endif

    // the record's callback and owner, and its two "on" words
    void armRecord196(uint32_t record, uint32_t object, uint32_t callback)
    {
        store<uint32_t>(record + 0x10u, 1u);
        store<uint32_t>(record + 0x18u, 1u);
        store<uint32_t>(record + 0x20u, callback);
        store<uint32_t>(record + 0x24u, object);
        store<uint32_t>(record + 0x14u, 0u);
    }
}

// orig zettai 0x0019e440, mugen-1 0x001ac1a8, mugen-2 0x0019fee0, eigou-1 0x001b1748, eigou-2 0x001acd30; cluster C02509
// Constructs the task with the model of the game system's model table: the clone (kept at +0x64) is set to the identity
// (VU0 vf4..vf7) and then to the given matrix, which is also remembered at +0x68. Frame 0x30.
gptr<void> Game_CreateModelTask_C02509(gptr<void> matrix)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    const uint32_t object = createBase196(C00059(0x160u).addr, kTaskA196, kHandlerA196);
    const uint32_t slots = object + 0x60u;
    const uint32_t record = load<uint32_t>(slots);
    armRecord196(record, object, kDrawA196);
    store<uint32_t>(slots + 8u, matrix.addr);
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t table = load<uint32_t>(system + kModelDesc196);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(system + kModelPools196),
                                                    gptr<void>(load<uint32_t>(table + kModelName196))).addr;
    store<uint32_t>(slots + 4u, model);
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::sqc2(model + 0x40u, vf4);
        vu::sqc2(model + 0x30u, vf5);
        vu::sqc2(model + 0x20u, vf6);
        vu::sqc2(model + 0x10u, vf7);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
    }
    copyMatrix196(load<uint32_t>(slots + 4u) + 0x10u, matrix.addr);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(slots + 4u) + 4u)), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(slots + 4u) + 4u)), 1u);
    return gptr<void>(object);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00196fa0, mugen-2 0x00198a40; cluster C06976
// The sibling of C02509: the model to clone is given, no identity is written, +0x6c is cleared, the game system's word
// at +0x448 goes to +0xb4 and the float argument to +0xb0. Frame 0x40.
gptr<void> Game_CreateModelTask_C06976(gptr<void> desc, gptr<void> matrix, float value)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    store<float>(frame.addr() + 0x38u, ::ga2::g_env.ctx->f[21]);
    w114::save(frame, 0x28u, w114::kRa);
    store<float>(frame.addr() + 0x30u, ::ga2::g_env.ctx->f[20]);
    const uint32_t object = createBase196(C00059(0x160u).addr, kTaskB196, kHandlerB196);
    const uint32_t slots = object + 0x60u;
    const uint32_t record = load<uint32_t>(slots);
    armRecord196(record, object, kDrawB196);
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(system + 0x5c0u), desc).addr;
    store<uint32_t>(slots + 4u, model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model + 4u)), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(slots + 4u) + 4u)), 1u);
    copyMatrix196(load<uint32_t>(slots + 4u) + 0x10u, matrix.addr);
    store<uint32_t>(slots + 8u, matrix.addr);
    store<uint32_t>(slots + 0xcu, 0u);
    const uint32_t word = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_GameSystem_t196)));
    store<float>(slots + 0x50u, value);
    store<uint32_t>(slots + 0x54u, word);
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
