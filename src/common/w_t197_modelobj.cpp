// t197: two constructors of a model object (0x160 bytes, object base of group 0x82) with a cloned model, plus the
// 0x28 byte record at +0x60 that is registered with the model system.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    // Code addresses of the object's own functions: the base handler, the function at +0x50 and the record's callback.
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler197 = 0x1996b8u, kUpdate197 = 0x1994b8u, kCallback197 = 0x1993b8u;
    constexpr uint32_t kHandlerAt197 = 0x196798u, kUpdateAt197 = 0x196d38u, kCallbackAt197 = 0x1969d0u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler197 = 0x1a7720u, kUpdate197 = 0x1a7520u, kCallback197 = 0x1a7420u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler197 = 0x19b158u, kUpdate197 = 0x19af58u, kCallback197 = 0x19ae58u;
    constexpr uint32_t kHandlerAt197 = 0x198238u, kUpdateAt197 = 0x1987d8u, kCallbackAt197 = 0x198470u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler197 = 0x1accc0u, kUpdate197 = 0x1acac0u, kCallback197 = 0x1ac9c0u;
#else
    constexpr uint32_t kHandler197 = 0x1a82a8u, kUpdate197 = 0x1a80a8u, kCallback197 = 0x1a7fa8u;
#endif

    // Offsets in the owner of the model pools and in its table.
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kDescSlot197 = 0x5b4u, kPools197 = 0x5c0u, kDesc197 = 0x1cu;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t kDescSlot197 = 0x664u, kPools197 = 0x670u, kDesc197 = 0x18u;
#else
    constexpr uint32_t kDescSlot197 = 0x728u, kPools197 = 0x734u, kDesc197 = 0x18u;
#endif

    // The object base, its vtables, the serial number and the function at +0x50; then the 0x28 byte record.
    uint32_t makeModelObject197(uint32_t handler, uint32_t update)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, handler, 0u);
        const uint32_t serial = at<uint32_t>(kData_Word_ModelSerial_t197);
        at<uint32_t>(object + 0x8u) = kData_Vtbl_ModelObj_t197;
        at<uint32_t>(object + 0x2cu) = kData_Vtbl_ModelObj2C_t197;
        at<uint32_t>(object + 0x24u) = kData_Vtbl_ModelObj24_t197;
        at<uint32_t>(kData_Word_ModelSerial_t197) = serial + 1u;
        at<uint32_t>(object + 0x50u) = update;
        const uint32_t record = C00059(0x28u).addr;
        at<uint32_t>(record) = 3u;
        at<uint32_t>(record + 0x8u) = 0u;
        at<uint32_t>(record + 0x4u) = 0u;
        at<uint32_t>(record + 0x1cu) = kData_Vtbl_ModelRecord_t197;
        at<uint32_t>(record + 0xcu) = 0u; // 0.0f
        at<uint32_t>(object + 0x60u) = record;
        for (uint32_t offset = 0x10u; offset <= 0x18u; offset += 4u)
            at<uint32_t>(record + offset) = 0u;
        at<uint32_t>(record + 0x20u) = 0u;
        at<uint32_t>(record + 0x24u) = 0u;
        const uint32_t system = at<uint32_t>(kData_Ptr_ModelSystem_t197);
        C00422(gptr<void>(at<uint32_t>(system + 0x4u)), record);
        return object;
    }

    // The clone at +0x64 with its clump value cleared and its flag set.
    void setUpClone197(uint32_t object, uint32_t pools, uint32_t desc)
    {
        const uint32_t clone = Common_CloneModel_C00641(gptr<void>(pools), gptr<void>(desc)).addr;
        at<uint32_t>(object + 0x64u) = clone;
        Axl_SetFloat_4(gptr<void>(at<uint32_t>(clone + 0x4u)), 0.0f);
        Axl_SetWord_0(gptr<void>(at<uint32_t>(at<uint32_t>(object + 0x64u) + 0x4u)), 1u);
    }
}

// orig zettai 0x00199528, mugen-1 0x001a7590, mugen-2 0x0019afc8, eigou-1 0x001acb30, eigou-2 0x001a8118; cluster C02432
// A model object whose model is the owner's fixed descriptor; value is stored at +0x68. Frame 0x30: s0..s3 +0..+0x18,
// ra +0x20, f20 +0x28.
gptr<void> Common_CreateModelObject_C02432(uint32_t value)
{
    ::ga2::GuestFrame frame(0x30u);
    for (unsigned i = 0; i < 4u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x20, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));

    const uint32_t object = makeModelObject197(kHandler197, kUpdate197);
    const uint32_t record = at<uint32_t>(object + 0x60u);
    at<uint32_t>(record + 0x24u) = object;
    at<uint32_t>(record + 0x20u) = kCallback197;
    at<uint32_t>(record + 0x18u) = 1u;
    at<uint32_t>(record + 0x10u) = 1u;
    at<uint32_t>(record + 0x14u) = 0u;
    const uint32_t owner = at<uint32_t>(kData_Ptr_ModelOwner_t197);
    const uint32_t slot = at<uint32_t>(owner + kDescSlot197);
    setUpClone197(object, owner + kPools197, at<uint32_t>(slot + kDesc197));
    at<uint32_t>(object + 0x68u) = value;
    return gptr<void>(object);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00196da8, mugen-2 0x00198848; cluster C06975
// A model object from a given descriptor, placed by a 64 byte matrix (copied to the clone's +0x10 and to the object's
// +0x70); value is stored at +0x6c, f at +0xb0 and Game_GetWord448 of the owner at +0xb4. Frame 0x50: s0..s3 +0..+0x18,
// s4 +0x20, s5 +0x28, ra +0x30, f20 +0x38, f21 +0x40.
gptr<void> Common_CreateModelObjectAt_C06975(gptr<void> desc, gptr<void> matrix, uint32_t value, float f)
{
    ::ga2::GuestFrame frame(0x50u);
    for (unsigned i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30, w114::kRa);
    ::ga2::store<uint32_t>(frame.addr() + 0x38u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    ::ga2::store<uint32_t>(frame.addr() + 0x40u, std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[21]));

    const uint32_t object = makeModelObject197(kHandlerAt197, kUpdateAt197);
    const uint32_t record = at<uint32_t>(object + 0x60u);
    at<uint32_t>(record + 0x10u) = 1u;
    at<uint32_t>(record + 0x18u) = 1u;
    const uint32_t owner = at<uint32_t>(kData_Ptr_ModelOwner_t197);
    at<uint32_t>(record + 0x20u) = kCallbackAt197;
    at<uint32_t>(record + 0x24u) = object;
    at<uint32_t>(record + 0x14u) = 0u;
    setUpClone197(object, owner + kPools197, desc.addr);

    const uint32_t targets[2] = {at<uint32_t>(object + 0x64u) + 0x10u, object + 0x70u};
    for (const uint32_t target : targets)
    {
        const __m128i a = ::ga2::load128(matrix.addr);
        const __m128i b = ::ga2::load128(matrix.addr + 0x10u);
        const __m128i c = ::ga2::load128(matrix.addr + 0x20u);
        const __m128i d = ::ga2::load128(matrix.addr + 0x30u);
        ::ga2::store128(target, a);
        ::ga2::store128(target + 0x10u, b);
        ::ga2::store128(target + 0x20u, c);
        ::ga2::store128(target + 0x30u, d);
    }
    at<uint32_t>(object + 0x6cu) = value;
    at<uint32_t>(object + 0x68u) = 0u;
    const uint32_t word = Game_GetWord448(gptr<void>(at<uint32_t>(kData_Ptr_ModelOwner_t197)));
    at<float>(object + 0xb0u) = f;
    at<uint32_t>(object + 0xb4u) = word;
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
