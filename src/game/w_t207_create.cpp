// t207, game: constructors of mugen-1 and the eigou discs: a model sprite object, a tree task, two effect objects with a
// draw record and model clones, and the set of the six battle cameras. No symbols: the names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t207.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ps2_runtime_macros.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::types::CIdxRead;

namespace
{
    uint64_t sxn207(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    void saveF207c(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        store<uint32_t>(frame.addr() + offset, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[number]));
    }

#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kUpdate02775 = 0x001bd6d8u, kRelease02775 = 0x001bda48u;
    constexpr uint32_t kUpdate03096 = 0x001d18b8u, kRelease03096 = 0x001d3530u, kDraw03096 = 0x001d2460u;
    constexpr uint32_t kUpdate03120 = 0x001d6038u, kRelease03120 = 0x001d6e88u, kDraw03120 = 0x001d6ba0u;
    constexpr uint32_t kUpdate01759 = 0x00170b90u, kRelease01759 = 0x00170638u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUpdate02775 = 0x001c3200u, kRelease02775 = 0x001c3570u;
    constexpr uint32_t kUpdate03096 = 0x001d9018u, kRelease03096 = 0x001dacc8u, kDraw03096 = 0x001d9bf8u;
    constexpr uint32_t kUpdate03120 = 0x001dd828u, kRelease03120 = 0x001de708u, kDraw03120 = 0x001de420u;
    constexpr uint32_t kUpdate01759 = 0x00174860u, kRelease01759 = 0x00174308u;
#else
    constexpr uint32_t kUpdate02775 = 0x001be270u, kRelease02775 = 0x001be5e0u;
    constexpr uint32_t kUpdate03096 = 0x001d2450u, kRelease03096 = 0x001d40c8u, kDraw03096 = 0x001d2ff8u;
    constexpr uint32_t kUpdate03120 = 0x001d6bd0u, kRelease03120 = 0x001d7a20u, kDraw03120 = 0x001d7738u;
    constexpr uint32_t kUpdate01759 = 0x001716b0u, kRelease01759 = 0x00171158u;
#endif
    // fields of the other objects that eigou-1 has further on
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kParentTicks207 = 0x21cu, kParentTime207 = 0x2e0u, kParentFlag21c207 = 0x228u,
                       kParentFlag378207 = 0x398u, kParentOwner207 = 0xd74u, kMgrPools207 = 0x734u,
                       kMgrModels207 = 0x728u, kMgrCurrent207 = 0x5fcu;
#else
    constexpr uint32_t kParentTicks207 = 0x210u, kParentTime207 = 0x2ccu, kParentFlag21c207 = 0x21cu,
                       kParentFlag378207 = 0x378u, kParentOwner207 = 0xc74u, kMgrPools207 = 0x670u,
                       kMgrModels207 = 0x664u, kMgrCurrent207 = 0x554u;
#endif

    // a task object of 0x160 bytes with the vtables of the model sprites, the object count and the handler at +0x50
    uint32_t createSprite207(uint32_t group, uint32_t update, uint32_t release)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), group, update, 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t195) + 1u;
        store<uint32_t>(object + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
        store<uint32_t>(object + 0x8u, kData_Vtbl_ModelSpriteBase_t195);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
        store<uint32_t>(kData_Word_ObjSerial_t195, serial);
        store<uint32_t>(object + 0x50u, release);
        return object;
    }

    // the 0x28 byte draw record kept at +0x60, entered into the draw list
    void addDrawRecord207(uint32_t object)
    {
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
    }

    // the identity matrix through VU0 vf4..vf7
    void identity207(uint32_t to)
    {
        namespace vu = ::ga2::vu0;
        const vu::Vec vf0 = vu::reg(0);
        vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
        vf4 = vu::add<vu::W>(vf4, vf4, vf0);
        const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
        const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
        const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
        vu::sqc2(to + 0x30u, vf4);
        vu::sqc2(to + 0x20u, vf5);
        vu::sqc2(to + 0x10u, vf6);
        vu::sqc2(to, vf7);
        vu::set(4, vf4);
        vu::set(5, vf5);
        vu::set(6, vf6);
        vu::set(7, vf7);
    }

    // a clone of the model `descriptor` of the manager's table, kept at `slot`, with its animation value and word set
    void clone207(uint32_t slot, uint32_t manager, uint32_t descriptor)
    {
        const uint32_t clone = Common_CloneModel_C00641(gptr<void>(manager + kMgrPools207), gptr<void>(descriptor)).addr;
        store<uint32_t>(slot, clone);
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(clone + 4u)), 0.0f);
    }
}

// orig mugen-1 0x1bd788, eigou-1 0x1c32b0, eigou-2 0x1be320; cluster C02775
// Makes a model sprite task of group 0x8C. Frame 0x20.
gptr<void> Game_CreateSpriteTask8C_C02775()
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    return gptr<void>(createSprite207(0x8cu, kUpdate02775, kRelease02775));
}

// orig mugen-1 0x1e1d18, eigou-1 0x1ebc58, eigou-2 0x1e28f8; cluster C03195
// Constructs a tree task and gives it its vtables and four words. v0 is left with the third vtable.
uint32_t Game_ConstructTreeChild_C03195(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t object = self.addr;
    (void)Common_ConstructTreeTask_C00087(self);
    store<uint32_t>(object + 0x24u, kData_Vtbl_TreeThird_t207);
    store<uint32_t>(object + 0x8u, kData_Vtbl_TreeBase_t207);
    store<uint32_t>(object + 0x16b4u, 1u);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_TreeSecond_t207);
    store<uint32_t>(object + 0x16b0u, 1u);
    store<uint32_t>(object + 0x16a8u, 0u);
    store<uint32_t>(object + 0x16acu, 0u);
    return kData_Vtbl_TreeThird_t207;
}

// orig mugen-1 0x1d3740, eigou-1 0x1daf08, eigou-2 0x1d42d8; cluster C03096
// Makes an effect task of group 0x82 for `parent` from `source`: its draw record (+0x60), the source's three coordinates,
// the time of source +0x2C (taken off the parent's ticks, scaled by the parent's factor), two model clones (+0x64, +0x68)
// set to identity, the colour word four times, an identity matrix at +0xD0 and the sprite word of clone 10 (+0xC0).
gptr<void> Game_CreateEffectObject_C03096(gptr<void> parent, gptr<void> source)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, w114::kRa);
    saveF207c(frame, 0x38u, 20u);
    const uint32_t object = createSprite207(0x82u, kUpdate03096, kRelease03096);
    addDrawRecord207(object);
    const uint32_t record = load<uint32_t>(object + 0x60u);
    const uint32_t p = parent.addr, src = source.addr;
    const uint32_t model = load<uint32_t>(src + 8u);
    store<uint32_t>(p + kParentFlag21c207, 0u);
    store<uint32_t>(p + kParentFlag378207, 1u);
    float value = load<float>(model + 0x30u);
    store<float>(object + 0x6cu, value);
    store<float>(object + 0x78u, value);
    float ticks = static_cast<float>(load<int32_t>(src + 0x2cu));
    value = load<float>(model + 0x34u);
    store<float>(object + 0x70u, value);
    store<float>(object + 0x7cu, value);
    store<uint32_t>(record + 0x20u, kDraw03096);
    value = load<float>(model + 0x38u);
    store<float>(object + 0x84u, 5.0f);
    store<float>(object + 0x74u, value);
    store<float>(object + 0x88u, 100.0f);
    store<float>(object + 0x80u, value);
    const uint32_t left = load<uint32_t>(p + kParentTicks207);
    const float factor = load<float>(p + kParentTime207);
    store<uint32_t>(record + 0x24u, object);
    ticks = ticks * factor;
    store<uint32_t>(object + 0x8cu, p);
    store<uint32_t>(object + 0x94u, src);
    store<uint32_t>(p + kParentTicks207, left - static_cast<uint32_t>(FPU_CVT_W_S(ticks)));
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(object + 0x98u, 0u);
    store<uint32_t>(object + 0xa4u, 0u);
    store<uint32_t>(object + 0xa8u, 0u);
    ::ga2::vu0::sqc2(object + 0xb0u, ::ga2::vu0::reg(0));
    uint32_t manager = load<uint32_t>(kData_Ptr_ObjMgr_t195);
    clone207(object + 0x64u, manager, load<uint32_t>(load<uint32_t>(manager + kMgrModels207) + 0x7cu));
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(object + 0x64u) + 4u)), 1u);
    store<float>(object + 0xa0u, 0.0f);
    manager = load<uint32_t>(kData_Ptr_ObjMgr_t195);
    clone207(object + 0x68u, manager, load<uint32_t>(load<uint32_t>(manager + kMgrModels207) + 0x80u));
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(object + 0x68u) + 4u)), 1u);
    identity207(load<uint32_t>(object + 0x64u) + 0x10u);
    identity207(load<uint32_t>(object + 0x68u) + 0x10u);
    store<uint32_t>(object + 0x9cu, 2u);
    store<uint32_t>(object + 0xc4u, load<uint32_t>(kData_Word_ModelColorA_t207));
    store<uint32_t>(object + 0xc0u, load<uint32_t>(kData_Word_ModelColorA_t207));
    store<uint32_t>(object + 0xc8u, load<uint32_t>(kData_Word_ModelColorA_t207));
    store<uint32_t>(object + 0xccu, load<uint32_t>(kData_Word_ModelColorA_t207));
    identity207(object + 0xd0u);
    const uint32_t from = load<uint32_t>(object + 0x94u);
    const uint32_t sprite =
        Game_NewIndexedCloneSprite_C02404(10, sxn207(load<uint32_t>(from + 8u)), 1u, 0u, 0.0f, 0.0f, 0.0f).addr;
    const uint32_t word = load<uint32_t>(sprite + 0x30u);
    store<uint32_t>(object + 0x110u, 1u);
    store<uint32_t>(object + 0xc0u, word);
    return gptr<void>(object);
}

// orig mugen-1 0x1d6f68, eigou-1 0x1de820, eigou-2 0x1d7b00; cluster C03120
// Makes an effect task of group 0x87 for `parent` from `source` with the value `value`: draw record, one model clone
// (+0x64), the source model's vector (+0x80), the parent's flags and ticks, the sprite word of clone 0x4F (+0x100).
gptr<void> Game_CreateEffectObject_C03120(gptr<void> parent, uint32_t value, gptr<void> source)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x38u, w114::kRa);
    saveF207c(frame, 0x40u, 20u);
    const uint32_t object = createSprite207(0x87u, kUpdate03120, kRelease03120);
    addDrawRecord207(object);
    const uint32_t record = load<uint32_t>(object + 0x60u);
    const uint32_t p = parent.addr, src = source.addr;
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x18u, 1u);
    uint32_t manager = load<uint32_t>(kData_Ptr_ObjMgr_t195);
    store<uint32_t>(record + 0x24u, object);
    const uint32_t models = load<uint32_t>(manager + kMgrModels207);
    store<uint32_t>(record + 0x20u, kDraw03120);
    const uint32_t descriptor = load<uint32_t>(models + 0x48u);
    store<uint32_t>(record + 0x14u, 0u);
    clone207(object + 0x64u, manager, descriptor);
    ::ga2::store128(object + 0x80u, ::ga2::load128(load<uint32_t>(src + 8u) + 0x30u));
    const uint32_t kind = load<uint32_t>(src + 0x20u);
    store<uint32_t>(object + 0x6cu, value);
    store<uint32_t>(object + 0xb0u, kind);
    store<uint32_t>(p + kParentFlag378207, 1u);
    store<uint32_t>(p + kParentFlag21c207, 0u);
    const uint32_t current = load<uint32_t>(p + 0x168u);
    manager = load<uint32_t>(kData_Ptr_ObjMgr_t195);
    store<float>(object + 0xa8u, 0.0f);
    const uint32_t shown = load<uint32_t>(manager + kMgrCurrent207);
    store<uint32_t>(object + 0x68u, p);
    store<uint32_t>(object + 0x70u, src);
    store<float>(object + 0xa0u, 0.0f);
    store<float>(object + 0xa4u, 0.0f);
    store<uint32_t>(object + 0xacu, 0u);
    if (current == shown)
        store<uint32_t>(object + 0xb4u, load<uint32_t>(p + kParentOwner207));
    else
        store<uint32_t>(object + 0xb4u, 0u);
    const float ticks = static_cast<float>(load<int32_t>(src + 0x2cu)) * load<float>(p + kParentTime207);
    const uint32_t from = load<uint32_t>(object + 0x70u);
    store<uint32_t>(p + kParentTicks207,
                    load<uint32_t>(p + kParentTicks207) - static_cast<uint32_t>(FPU_CVT_W_S(ticks)));
    const uint32_t sprite =
        Game_NewIndexedCloneSprite_C02404(0x4f, sxn207(load<uint32_t>(from + 8u)), 1u, 0u, 0.0f, 0.0f, 0.0f).addr;
    store<uint32_t>(object + 0x100u, load<uint32_t>(sprite + 0x30u));
    const uint32_t colour = load<uint32_t>(kData_Word_ModelColorB_t207);
    store<float>(object + 0x108u, 0.0f);
    store<uint32_t>(object + 0x10cu, 1u);
    store<uint32_t>(object + 0x104u, colour);
    return gptr<void>(object);
}

// orig mugen-1 0x1706d8, eigou-1 0x1743a8, eigou-2 0x1711f8; cluster C01759
// Makes the camera task (group 0x86) and, from the sections of `reader`, its six cameras: FOVV (default 45 degrees, turned
// into radians), NEARZ (1) and FARZ (100000) go to each constructor; camera i replaces slot i of the holder's list.
gptr<void> Game_CreateBattleCameras_C01759(gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x70u);
    w114::save(frame, 0x30u, 22u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x38u, w114::kRa);
    for (unsigned i = 0; i < 6u; ++i)
        saveF207c(frame, 0x40u + 8u * i, 20u + i);
    const uint32_t object = createSprite207(0x86u, kUpdate01759, kRelease01759);

    using Construct = void (*)(gptr<void>, float, float, float);
    struct Camera
    {
        uint32_t section;
        uint32_t size;
        Construct construct;
    };
    const Camera cameras[]{
        {kData_Str_MapViewCamera_t207, 0x190u, Game_ConstructMapViewCamera_C02583},
        {kData_Str_RearViewCamera_t207, 0x170u, Game_ConstructRearViewCamera_C02637},
        {kData_Str_CockpitViewCamera_t207, 0x160u, Game_ConstructCockpitViewCamera_C02668},
        {kData_Str_CameraViewCamera_t207, 0x1d0u, Game_ConstructCameraViewCamera_C02712},
        {kData_Str_DemoViewCamera_t207, 0x1b0u, Game_ConstructDemoViewCamera_C02943},
        {kData_Str_HyperWeaponCamera_t207, 0x1c0u, Game_ConstructHyperWeaponCamera_C02750},
    };
    int32_t index = 0;
    for (const Camera &camera : cameras)
    {
        (void)CIdxRead_OpenSection(reader, gptr<const char>(camera.section));
        const uint32_t made = C00059(camera.size).addr;
        const int32_t degrees = CIdxRead_GetIntFromKey(reader, gptr<const char>(kData_Str_Fovv_t207), 0x2d);
        const float view = static_cast<float>(degrees);
        const float nearPlane =
            CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(kData_Str_Nearz_t207), 1.0f);
        const float farPlane = CIdxRead_GetFloatFromKey_C00267(reader, gptr<const char>(kData_Str_Farz_t207),
                                                               ::ga2::floatFromBits(0x47c35000u));
        const float angle = ::ga2::fdivS(view * ::ga2::floatFromBits(0x40490fdau), 180.0f);
        camera.construct(gptr<void>(made), angle, nearPlane, farPlane);
        const uint32_t list = load<uint32_t>(load<uint32_t>(kData_Ptr_SceneHolder_t195) + 0xcu);
        Common_ReplaceSlotObject_C00464(gptr<void>(list), index, gptr<void>(made));
        ++index;
    }
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
