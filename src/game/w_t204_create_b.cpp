// t204: constructors of task objects that carry a 0x28 byte draw record at +0x60 (added to the scene's list). No symbols:
// the names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t204.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

namespace
{
    uint64_t sx204b(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kUpdate2275 = 0x001889f0u, kRelease2275 = 0x001892c0u, kDraw2275 = 0x00188e38u,
                       kUpdate2285 = 0x00189980u, kRelease2285 = 0x00189990u, kDraw2285 = 0x00189398u,
                       kUpdate6937 = 0x001870e8u, kRelease6937 = 0x00187e00u, kDraw6937 = 0x00187978u;
    constexpr uint32_t kWordRefresh204 = 0x007eb554u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kUpdate2275 = 0x00196028u, kRelease2275 = 0x001968f0u, kDraw2275 = 0x00196468u,
                       kUpdate2285 = 0x00196fb0u, kRelease2285 = 0x00196fc0u, kDraw2285 = 0x001969c8u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kUpdate2275 = 0x0018a490u, kRelease2275 = 0x0018ad60u, kDraw2275 = 0x0018a8d8u,
                       kUpdate2285 = 0x0018b420u, kRelease2285 = 0x0018b430u, kDraw2285 = 0x0018ae38u,
                       kUpdate6937 = 0x00188b88u, kRelease6937 = 0x001898a0u, kDraw6937 = 0x00189418u;
    constexpr uint32_t kWordRefresh204 = 0x007ed1e4u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUpdate2275 = 0x0019b6d8u, kRelease2275 = 0x0019bfa0u, kDraw2275 = 0x0019bb18u,
                       kUpdate2285 = 0x0019c660u, kRelease2285 = 0x0019c670u, kDraw2285 = 0x0019c078u;
#else
    constexpr uint32_t kUpdate2275 = 0x00196b88u, kRelease2275 = 0x00197450u, kDraw2275 = 0x00196fc8u,
                       kUpdate2285 = 0x00197b10u, kRelease2285 = 0x00197b20u, kDraw2285 = 0x00197528u;
#endif

    // The shared body: object in `group` with its three vtables, the handler at +0x50 and a cleared draw record at +0x60
    // that is added to the scene's list.
    uint32_t newDrawTask204(uint32_t group, uint32_t update, uint32_t release)
    {
        const uint32_t object = C00059(0x160u).addr;
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), group, sx204b(update), 0u);
        const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t195) + 1u;
        store<uint32_t>(object + 8u, kData_Vtbl_ModelSpriteBase_t195);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
        store<uint32_t>(object + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
        store<uint32_t>(kData_Word_ObjSerial_t195, serial);
        store<uint32_t>(object + 0x50u, release);
        const uint32_t record = C00059(0x28u).addr;
        store<uint32_t>(record, 3u);
        store<uint32_t>(record + 8u, 0u);
        store<uint32_t>(record + 4u, 0u);
        store<uint32_t>(record + 0x1cu, kData_Vtbl_DrawRecord_t195);
        store<float>(record + 0xcu, 0.0f);
        store<uint32_t>(object + 0x60u, record);
        for (const uint32_t offset : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
            store<uint32_t>(record + offset, 0u);
        C00422(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_SceneHolder_t195) + 4u)), record);
        return object;
    }
}

// orig zettai 0x001890b8, mugen-1 0x001966e8, mugen-2 0x0018ab58, eigou-1 0x0019bd98, eigou-2 0x00197248; cluster C02275
// descriptive name: new object whose direction (+0x6C..+0x74) is the negated, normalised vector of the scene's view (the
// word +8 of the scene holder) scaled by 10000. Frame 0x30.
gptr<void> Game_NewViewFacingObject_C02275()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x20u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t object = newDrawTask204(0x89u, kUpdate2275, kRelease2275);
    const uint32_t part = object + 0x60u;
    const uint32_t record = load<uint32_t>(part);
    store<float>(part + 0x34u, 0.0f);
    store<uint32_t>(record + 0x10u, 1u);
    store<float>(part + 0x18u, 0.0f);
    const uint32_t holder = load<uint32_t>(kData_Ptr_SceneHolder_t195);
    for (uint32_t offset = 0x1cu; offset <= 0x30u; offset += 4u)
        store<float>(part + offset, 0.0f);
    const uint32_t view = load<uint32_t>(holder + 8u);
    store<uint32_t>(record + 0x18u, 1u);
    float x = -load<float>(view);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(record + 0x20u, kDraw2275);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(part + 4u, 0u);
    store<uint32_t>(part + 8u, 0u);
    store<float>(part + 0xcu, x);
    float sum = x * x;
    store<uint32_t>(part + 0x38u, 0u);
    float y = -load<float>(view + 4u);
    store<float>(part + 0x10u, y);
    const float yy = y * y;
    float z = -load<float>(view + 8u);
    sum = sum + yy;
    const float zz = z * z;
    store<float>(part + 0x14u, z);
    sum = sum + zz;
    const float length = sqrtf(fabsf(sum));
    z = ::ga2::fdivS(z, length);
    x = ::ga2::fdivS(x, length);
    z = z * 10000.0f;
    y = ::ga2::fdivS(y, length);
    store<float>(part + 0x14u, z);
    x = x * 10000.0f;
    store<float>(part + 0xcu, x);
    y = y * 10000.0f;
    store<float>(part + 0x10u, y);
    return gptr<void>(object);
}

// orig zettai 0x001896c8, mugen-1 0x00196cf8, mugen-2 0x0018b168, eigou-1 0x0019c3a8, eigou-2 0x00197858; cluster C02285
// descriptive name: new object with a white colour word and the screen centre (320, 240). Frame 0x30.
gptr<void> Game_NewScreenCentreObject_C02285()
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x20u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t object = newDrawTask204(0x89u, kUpdate2285, kRelease2285);
    const uint32_t part = object + 0x60u;
    const uint32_t record = load<uint32_t>(part);
    store<float>(part + 0x10u, 0.0f);
    store<float>(part + 8u, 0.0f);
    store<float>(part + 0xcu, 0.0f);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x20u, kDraw2285);
    store<float>(part + 0x14u, 320.0f);
    store<float>(part + 0x18u, 240.0f);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(part + 0x1cu, 0x00ffffffu);
    store<uint32_t>(part + 4u, 0u);
    return gptr<void>(object);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00187e70, mugen-2 0x00189910; cluster C06937
// descriptive name: new model colour object for entry `index` of `owner` (table of pointers at +0x984): resets the entry's
// matrix (+0x90) to identity, keeps the owner, the 16 bytes at `colour` and the index. Frame 0x40.
gptr<void> Game_NewModelColourObject_C06937(gptr<void> owner, gptr<const void> colour, uint32_t index)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x30u, w114::kRa);
    store<uint32_t>(frame.addr() + 0x38u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));
    const uint32_t object = newDrawTask204(0x82u, kUpdate6937, kRelease6937);
    const uint32_t record = load<uint32_t>(object + 0x60u);
    const uint32_t matrix = load<uint32_t>(owner.addr + (index << 2u) + 0x984u) + 0x90u;
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(record + 0x20u, kDraw6937);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(object + 0xb0u, 0u);
    store<uint32_t>(object + 0xb8u, 0u);
    const vu::Vec vf0 = vu::reg(0);
    vu::Vec vf4 = vu::sub<vu::XYZW>(vu::reg(4), vf0, vf0);
    vf4 = vu::add<vu::W>(vf4, vf4, vf0);
    const vu::Vec vf5 = vu::mr32<vu::XYZW>(vu::reg(5), vf4);
    const vu::Vec vf6 = vu::mr32<vu::XYZW>(vu::reg(6), vf5);
    const vu::Vec vf7 = vu::mr32<vu::XYZW>(vu::reg(7), vf6);
    vu::sqc2(matrix + 0x30u, vf4);
    vu::sqc2(matrix + 0x20u, vf5);
    vu::sqc2(matrix + 0x10u, vf6);
    vu::sqc2(matrix, vf7);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    store<uint32_t>(object + 0x68u, owner.addr);
    ::ga2::store128(object + 0x70u, ::ga2::load128(colour.addr));
    store<uint32_t>(object + 0x80u, index);
    store<float>(object + 0xbcu, static_cast<float>(static_cast<int32_t>(index)) + 0.0f);
    vu::sqc2(object + 0xc0u, vf0);
    store<float>(object + 0xc4u, 1.0f);
    store<uint32_t>(kWordRefresh204, 0u);
    return gptr<void>(object);
}
#endif
GA2_END_DISC_NS
