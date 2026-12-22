// t201: two task constructors, each with a callback draw record; one clones a model, one creates a shot object.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/vu0.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    // The task object (0x160 bytes) with its vtables, the object count, its handler at +0x50 and the 0x28 byte callback
    // draw record at +0x60, which joins the draw list.
    void initTask201(uint32_t object, uint32_t group, uint32_t taskHandler, uint32_t handler)
    {
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), group, taskHandler, 0u);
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
    }

    void copyMatrix201(uint32_t to, uint32_t from)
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
    constexpr uint32_t kTaskC201 = 0x0019ea90u, kHandlerC201 = 0x0019e838u, kDrawC201 = 0x0019e708u;
    constexpr uint32_t kTaskS201 = 0x001c2dd0u, kHandlerS201 = 0x001c39f0u, kDrawS201 = 0x001c32f8u;
    constexpr uint32_t kDesc201 = 0x5b4u, kPools201 = 0x5c0u, kName201 = 0x100u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTaskC201 = 0x001ac7f8u, kHandlerC201 = 0x001ac5a0u, kDrawC201 = 0x001ac470u;
    constexpr uint32_t kTaskS201 = 0x001c73b8u, kHandlerS201 = 0x001c8058u, kDrawS201 = 0x001c7968u;
    constexpr uint32_t kDesc201 = 0x664u, kPools201 = 0x670u, kName201 = 0xe0u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTaskC201 = 0x001a0530u, kHandlerC201 = 0x001a02d8u, kDrawC201 = 0x001a01a8u;
    constexpr uint32_t kTaskS201 = 0x001c4870u, kHandlerS201 = 0x001c5490u, kDrawS201 = 0x001c4d98u;
    constexpr uint32_t kDesc201 = 0x5b4u, kPools201 = 0x5c0u, kName201 = 0x100u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTaskC201 = 0x001b1d98u, kHandlerC201 = 0x001b1b40u, kDrawC201 = 0x001b1a10u;
    constexpr uint32_t kTaskS201 = 0x001ce9d0u, kHandlerS201 = 0x001cf680u, kDrawS201 = 0x001cef90u;
    constexpr uint32_t kDesc201 = 0x728u, kPools201 = 0x734u, kName201 = 0xe0u;
#else
    constexpr uint32_t kTaskC201 = 0x001ad380u, kHandlerC201 = 0x001ad128u, kDrawC201 = 0x001acff8u;
    constexpr uint32_t kTaskS201 = 0x001c7f50u, kHandlerS201 = 0x001c8bf0u, kDrawS201 = 0x001c8500u;
    constexpr uint32_t kDesc201 = 0x664u, kPools201 = 0x670u, kName201 = 0xe0u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kShotBytes201 = 0x240u, kStock201 = 0x1dcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kShotBytes201 = 0x270u, kStock201 = 0x21cu;
#else
    constexpr uint32_t kShotBytes201 = 0x270u, kStock201 = 0x210u;
#endif
}

// orig zettai 0x0019e8a8, mugen-1 0x001ac610, mugen-2 0x001a0348, eigou-1 0x001b1bb0, eigou-2 0x001ad198; cluster C02515
// Sibling of C02509 with its own handlers and table entry: the model clone is set to the identity (VU0) and then to the
// given matrix, which is remembered at +0x68. Frame 0x30.
gptr<void> Game_CreateModelTask_C02515(gptr<const void> matrix)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kRa);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    const uint32_t object = C00059(0x160u).addr;
    initTask201(object, 0x82u, kTaskC201, kHandlerC201);
    const uint32_t slots = object + 0x60u;
    const uint32_t record = load<uint32_t>(slots);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x20u, kDrawC201);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(slots + 8u, matrix.addr);
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t table = load<uint32_t>(system + kDesc201);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(system + kPools201),
                                                    gptr<void>(load<uint32_t>(table + kName201))).addr;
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
    copyMatrix201(load<uint32_t>(slots + 4u) + 0x10u, matrix.addr);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(slots + 4u) + 4u)), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(slots + 4u) + 4u)), 1u);
    return gptr<void>(object);
}

// orig zettai 0x001c3698, mugen-1 0x001c7cf8, mugen-2 0x001c5138, eigou-1 0x001cf320, eigou-2 0x001c8890; cluster C03015
// descriptive name: the task of a fired shot. Object: the matrix at +0x70, the position (+0xb0, the matrix translation
// moved one thirtieth of the speed params+0x1c along the third row) and a copy at +0xc0, `vector` at +0xf0, and a shot
// object built from a copy of params+0x2c..+0x5f (+0xe4). The owner's stock word (per disc offset) goes down by
// params+0x20. Frame 0xc0: a cleared vector at +0, the shot parameters at +0x10.
gptr<void> Game_NewShotTask_C03015(gptr<const void> params, gptr<void> owner, uint32_t word, gptr<const void> matrix,
                                   gptr<const void> vector)
{
    ::ga2::GuestFrame frame(0xc0u);
    const uint32_t sp = frame.addr();
    w114::save(frame, 0x98u, 23u);
    w114::save(frame, 0x60u, w114::kS0);
    w114::save(frame, 0x68u, w114::kS1);
    w114::save(frame, 0x70u, w114::kS2);
    w114::save(frame, 0x78u, w114::kS3);
    w114::save(frame, 0x80u, w114::kS4);
    w114::save(frame, 0x88u, w114::kS5);
    w114::save(frame, 0x90u, 22u);
    w114::save(frame, 0xa0u, 30u);
    w114::save(frame, 0xa8u, w114::kRa);
    store<float>(sp + 0xb0u, ::ga2::g_env.ctx->f[20]);
    const uint32_t object = C00059(0x160u).addr;
    const uint32_t slots = object + 0x60u;
    initTask201(object, 0x8du, kTaskS201, kHandlerS201);
    const uint32_t record = load<uint32_t>(slots);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(record + 0x20u, kDrawS201);
    copyMatrix201(object + 0x70u, matrix.addr);
    store<float>(slots + 0x50u, load<float>(matrix.addr + 0x30u));
    store<float>(slots + 0x54u, load<float>(matrix.addr + 0x34u));
    const float z = load<float>(matrix.addr + 0x38u);
    store<float>(slots + 0x5cu, 1.0f);
    store<float>(slots + 0x58u, z);
    store<float>(slots + 0x70u, load<float>(params.addr + 0x1cu));
    (void)Libc_memset(gptr<void>(sp), 0, 0x10u);
    const float thirtieth = std::bit_cast<float>(0x3d088888u);
    const float axisX = load<float>(slots + 0x30u);
    store<float>(sp, axisX);
    store<float>(sp + 4u, load<float>(slots + 0x34u));
    store<float>(sp + 8u, load<float>(slots + 0x38u));
    const float speed = load<float>(slots + 0x70u);
    float px = load<float>(slots + 0x50u);
    float py = load<float>(slots + 0x54u);
    float pz = load<float>(slots + 0x58u);
    px = px + axisX * speed * thirtieth;
    store<float>(slots + 0x50u, px);
    py = py + load<float>(sp + 4u) * speed * thirtieth;
    store<float>(slots + 0x54u, py);
    const float axisZ = load<float>(sp + 8u);
    store<float>(slots + 0x40u, px);
    store<float>(slots + 0x44u, py);
    pz = pz + axisZ * speed * thirtieth;
    store<float>(slots + 0x48u, pz);
    store<float>(slots + 0x58u, pz);
    ::ga2::store128(object + 0xc0u, ::ga2::load128(object + 0xb0u));
    store<uint32_t>(slots + 0x80u, params.addr);
    store<uint32_t>(slots + 0x78u, owner.addr);
    store<uint32_t>(slots + 0x7cu, word);
    ::ga2::store128(object + 0xf0u, ::ga2::load128(vector.addr));
    uint32_t copy[13];
    for (uint32_t i = 0; i < 13u; ++i)
        copy[i] = load<uint32_t>(params.addr + 0x2cu + 4u * i);
    for (uint32_t i = 0; i < 13u; ++i)
        store<uint32_t>(sp + 0x10u + 4u * i, copy[i]);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    store<uint32_t>(sp + 0x44u, 1u);
#endif
    const uint32_t shot = C00059(kShotBytes201).addr;
    Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(sp + 0x10u),
                                    static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object + 0x70u))), 0u);
    store<uint32_t>(slots + 0x84u, shot);
    Game_ResetMatrixBuffers(gptr<void>(shot));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(slots + 0x84u)), gptr<void>(object + 0x70u), 0.0f);
    store<uint32_t>(slots + 0xa0u, 0u);
    const uint32_t drawRecord = load<uint32_t>(slots);
    const uint32_t cost = load<uint32_t>(params.addr + 0x20u);
    const uint32_t stock = load<uint32_t>(owner.addr + kStock201);
    store<float>(slots + 0x74u, 0.0f);
    store<uint32_t>(owner.addr + kStock201, stock - cost);
    store<uint32_t>(drawRecord + 0x18u, 1u);
    store<uint32_t>(drawRecord + 0x10u, 1u);
    store<uint32_t>(drawRecord + 0x14u, 0u);
    return gptr<void>(object);
}
GA2_END_DISC_NS
