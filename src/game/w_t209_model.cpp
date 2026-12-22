// t209: eight constructors of a task object (0x160 bytes, object base) with a cloned model, plus the 0x28 byte record at
// +0x60 that joins the model system's list. They differ in their own code addresses, the model description, what they keep
// and the order of their last stores.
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
    // Offset of the description inside the owner's table for C02468.
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kDesc2468 = 0xa8u;
#else
    constexpr uint32_t kDesc2468 = 0x94u;
#endif

    void saveFloat209(const ::ga2::GuestFrame &frame, uint32_t offset, unsigned number)
    {
        ::ga2::store<uint32_t>(frame.addr() + offset, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[number]));
    }

    // Frame 0x40 of the constructors that keep a position: s4 +0x20, s0..s3 +0..+0x18, ra +0x28, f20 +0x30.
    void savePlaced209(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x20u, w114::kS4);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x28u, w114::kRa);
        saveFloat209(frame, 0x30u, 20u);
    }

    // Frame 0x30 of the plain constructors: s3 +0x18, s0..s2 +0..+0x10, ra +0x20, f20 +0x28.
    void savePlain209(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x18u, w114::kS3);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x20u, w114::kRa);
        saveFloat209(frame, 0x28u, 20u);
    }

    // The object with its record armed (state words +0x18, +0x20, +0x24, +0x10, +0x14) and the clone at +0x64 of the
    // description at descOffset; value goes to +0x68 and the quadword at vec to +0x70.
    uint32_t placed209(uint32_t handler, uint32_t update, uint32_t callback, uint32_t descOffset, uint32_t value,
                       uint32_t vec)
    {
        const uint32_t object = w209::makeObject(C00059(0x160u).addr, 0x82u, handler, update);
        w209::armRecord(at<uint32_t>(object + 0x60u), object, callback);
        const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
        const uint32_t desc = at<uint32_t>(at<uint32_t>(owner + w209::kDescSlot) + descOffset);
        w209::cloneModel(object, owner + w209::kPools, desc);
        at<uint32_t>(object + 0x68u) = value;
        ::ga2::store128(object + 0x70u, ::ga2::load128(vec));
        return object;
    }

    // The plain form: value goes to +0x68 before the owner is read.
    uint32_t plain209(uint32_t handler, uint32_t update, uint32_t callback, uint32_t descOffset, uint32_t value)
    {
        const uint32_t object = w209::makeObject(C00059(0x160u).addr, 0x82u, handler, update);
        w209::armRecord(at<uint32_t>(object + 0x60u), object, callback);
        at<uint32_t>(object + 0x68u) = value;
        const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
        const uint32_t desc = at<uint32_t>(at<uint32_t>(owner + w209::kDescSlot) + descOffset);
        w209::cloneModel(object, owner + w209::kPools, desc);
        return object;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001d5a80, eigou-1 0x001dd270, eigou-2 0x001d6618; cluster C03108
// A model object of the owner's description at +0xc, placed at vec, with f kept at +0x80. Frame 0x40 with f21 at +0x38.
gptr<void> Game_CreateModelObject_C03108(uint32_t value, gptr<void> vec, float f)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1d5840u, kUpdate = 0x1d5a10u, kCallback = 0x1d5910u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1dd030u, kUpdate = 0x1dd200u, kCallback = 0x1dd100u;
#else
    constexpr uint32_t kHandler = 0x1d63d8u, kUpdate = 0x1d65a8u, kCallback = 0x1d64a8u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    savePlaced209(frame);
    saveFloat209(frame, 0x38u, 21u);
    const uint32_t object = placed209(kHandler, kUpdate, kCallback, 0xcu, value, vec.addr);
    at<float>(object + 0x80u) = f;
    return gptr<void>(object);
}

// orig mugen-1 0x001d5db0, eigou-1 0x001dd5a0, eigou-2 0x001d6948; cluster C03113
// The same with the description at +0x10 and no float.
gptr<void> Game_CreateModelObject_C03113(uint32_t value, gptr<void> vec)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1d5f58u, kUpdate = 0x1d5d40u, kCallback = 0x1d5c58u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1dd748u, kUpdate = 0x1dd530u, kCallback = 0x1dd448u;
#else
    constexpr uint32_t kHandler = 0x1d6af0u, kUpdate = 0x1d68d8u, kCallback = 0x1d67f0u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    savePlaced209(frame);
    return gptr<void>(placed209(kHandler, kUpdate, kCallback, 0x10u, value, vec.addr));
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001b9548, mugen-2 0x001bafe8; cluster C07117
// The same shape as C03113 for the description at +0x10.
gptr<void> Game_CreateModelObject_C07117(uint32_t value, gptr<void> vec)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1b96f0u, kUpdate = 0x1b94d8u, kCallback = 0x1b93d8u;
#else
    constexpr uint32_t kHandler = 0x1bb190u, kUpdate = 0x1baf78u, kCallback = 0x1bae78u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    savePlaced209(frame);
    return gptr<void>(placed209(kHandler, kUpdate, kCallback, 0x10u, value, vec.addr));
}

// orig zettai 0x001b9928, mugen-2 0x001bb3c8; cluster C07123
// The same for the description at +0x14.
gptr<void> Game_CreateModelObject_C07123(uint32_t value, gptr<void> vec)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1b9ad0u, kUpdate = 0x1b98b8u, kCallback = 0x1b97d0u;
#else
    constexpr uint32_t kHandler = 0x1bb570u, kUpdate = 0x1bb358u, kCallback = 0x1bb270u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    savePlaced209(frame);
    return gptr<void>(placed209(kHandler, kUpdate, kCallback, 0x14u, value, vec.addr));
}

// orig zettai 0x001adf08, mugen-2 0x001af9a8; cluster C07039
// A model object of the description at +0x28 that keeps value at +0x68.
gptr<void> Game_CreateModelObject_C07039(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1ae098u, kUpdate = 0x1ade98u, kCallback = 0x1add98u;
#else
    constexpr uint32_t kHandler = 0x1afb38u, kUpdate = 0x1af938u, kCallback = 0x1af838u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    savePlain209(frame);
    return gptr<void>(plain209(kHandler, kUpdate, kCallback, 0x28u, value));
}

// orig zettai 0x001aff10, mugen-2 0x001b19b0; cluster C07051
// The same for the description at +0x2c.
gptr<void> Game_CreateModelObject_C07051(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1b00a0u, kUpdate = 0x1afea0u, kCallback = 0x1afda0u;
#else
    constexpr uint32_t kHandler = 0x1b1b40u, kUpdate = 0x1b1940u, kCallback = 0x1b1840u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    savePlain209(frame);
    return gptr<void>(plain209(kHandler, kUpdate, kCallback, 0x2cu, value));
}

// orig zettai 0x001b9170, mugen-2 0x001bac10; cluster C07111
// The same for the description at +0x18.
gptr<void> Game_CreateModelObject_C07111(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x1b9300u, kUpdate = 0x1b9100u, kCallback = 0x1b9000u;
#else
    constexpr uint32_t kHandler = 0x1bada0u, kUpdate = 0x1baba0u, kCallback = 0x1baaa0u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    savePlain209(frame);
    return gptr<void>(plain209(kHandler, kUpdate, kCallback, 0x18u, value));
}
#endif

// orig zettai 0x0019bc78, mugen-1 0x001a9a48, mugen-2 0x0019d718, eigou-1 0x001aefe8, eigou-2 0x001aa5d0; cluster C02468
// The plain form, value stored after the clone; then +0x6c is cleared and the owner's word at +0x448 (mugen-1, eigou-2
// +0x450, eigou-1 +0x4f0) is kept at +0x70. Zettai and mugen-2 read it through C06822 before the clear.
gptr<void> Game_CreateModelObject_C02468(uint32_t value)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler = 0x19b770u, kUpdate = 0x19bc08u, kCallback = 0x19b940u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler = 0x1a9550u, kUpdate = 0x1a99d8u, kCallback = 0x1a9720u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler = 0x19d210u, kUpdate = 0x19d6a8u, kCallback = 0x19d3e0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler = 0x1aeaf0u, kUpdate = 0x1aef78u, kCallback = 0x1aecc0u;
#else
    constexpr uint32_t kHandler = 0x1aa0d8u, kUpdate = 0x1aa560u, kCallback = 0x1aa2a8u;
#endif
    ::ga2::GuestFrame frame(0x30u);
    savePlain209(frame);
    const uint32_t object = w209::makeObject(C00059(0x160u).addr, 0x82u, kHandler, kUpdate);
    const uint32_t record = at<uint32_t>(object + 0x60u);
    at<uint32_t>(record + 0x10u) = 1u;
    at<uint32_t>(record + 0x18u) = 1u;
    const uint32_t owner = at<uint32_t>(kData_Ptr_Owner_t209);
    at<uint32_t>(record + 0x24u) = object;
    const uint32_t table = at<uint32_t>(owner + w209::kDescSlot);
    at<uint32_t>(record + 0x20u) = kCallback;
    const uint32_t desc = at<uint32_t>(table + kDesc2468);
    at<uint32_t>(record + 0x14u) = 0u;
    w209::cloneModel(object, owner + w209::kPools, desc);
    at<uint32_t>(object + 0x68u) = value;
#if GA2_FAMILY_IS(A)
    const uint32_t word = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_Owner_t209)));
    at<uint32_t>(object + 0x6cu) = 0u;
#else
    const uint32_t now = at<uint32_t>(kData_Ptr_Owner_t209);
    const uint32_t word = at<uint32_t>(now + w209::kWord448);
    at<uint32_t>(object + 0x6cu) = 0u;
#endif
    at<uint32_t>(object + 0x70u) = word;
    return gptr<void>(object);
}
GA2_END_DISC_NS
