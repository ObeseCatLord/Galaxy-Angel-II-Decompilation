// t204: constructor of a shot object with its model and its 0x240 / 0x270 byte effect. No symbols: the name is
// descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx204t(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kUpdate3022 = 0x001c3a70u, kRelease3022 = 0x001c46d0u, kDraw3022 = 0x001c4270u;
    constexpr uint32_t kDesc3022 = 0x5b4u, kPools3022 = 0x5c0u, kName3022 = 0xb4u, kCounter3022 = 0x1dcu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kUpdate3022 = 0x001c80d8u, kRelease3022 = 0x001c8db0u, kDraw3022 = 0x001c8958u;
    constexpr uint32_t kDesc3022 = 0x664u, kPools3022 = 0x670u, kName3022 = 0xa0u, kCounter3022 = 0x210u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kUpdate3022 = 0x001c5510u, kRelease3022 = 0x001c6170u, kDraw3022 = 0x001c5d10u;
    constexpr uint32_t kDesc3022 = 0x5b4u, kPools3022 = 0x5c0u, kName3022 = 0xb4u, kCounter3022 = 0x1dcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kUpdate3022 = 0x001cf700u, kRelease3022 = 0x001d03e8u, kDraw3022 = 0x001cff90u;
    constexpr uint32_t kDesc3022 = 0x728u, kPools3022 = 0x734u, kName3022 = 0xa0u, kCounter3022 = 0x21cu;
#else
    constexpr uint32_t kUpdate3022 = 0x001c8c70u, kRelease3022 = 0x001c9948u, kDraw3022 = 0x001c94f0u;
    constexpr uint32_t kDesc3022 = 0x664u, kPools3022 = 0x670u, kName3022 = 0xa0u, kCounter3022 = 0x210u;
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kEffectSize3022 = 0x240u;
#else
    constexpr uint32_t kEffectSize3022 = 0x270u;
#endif
}

// orig zettai 0x001c4748, mugen-1 0x001c8e28, mugen-2 0x001c61e8, eigou-1 0x001d0460, eigou-2 0x001c99c0; cluster C03022
// descriptive name: constructs a shot object of `owner`: a draw record, the model cloned from the game system's table, the
// matrix (+0x70), position (+0xB0, +0xC0), the 16 bytes at `target` (+0xF0), an effect object (+0xE8) built from a block of
// parameters in the frame, and a random spin (+0x104 = +-1, +0x108). `shooter`'s counter loses the owner's word +0x20.
// Frame 0xC0.
gptr<void> Game_NewShotObject_C03022(gptr<void> owner, gptr<void> shooter, uint32_t value, gptr<void> matrix,
                                     gptr<const void> target, float speed)
{
    ::ga2::GuestFrame frame(0xc0u);
    w114::save(frame, 0x78u, w114::kS5);
    w114::save(frame, 0x50u, w114::kS0);
    w114::save(frame, 0x58u, w114::kS1);
    w114::save(frame, 0x60u, w114::kS2);
    w114::save(frame, 0x68u, w114::kS3);
    w114::save(frame, 0x70u, w114::kS4);
    w114::save(frame, 0x80u, 22u);
    w114::save(frame, 0x88u, 23u);
    w114::save(frame, 0x90u, 30u);
    store<uint32_t>(frame.addr() + 0xb0u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[22]));
    store<uint32_t>(frame.addr() + 0x40u, value);
    w114::save(frame, 0x98u, w114::kRa);
    store<uint32_t>(frame.addr() + 0xa8u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[21]));
    store<uint32_t>(frame.addr() + 0xa0u, ::ga2::bitsOfFloat(::ga2::g_env.ctx->f[20]));

    const uint32_t object = C00059(0x160u).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object), 0x82u, sx204t(kUpdate3022), 0u);
    const uint32_t serial = load<uint32_t>(kData_Word_ObjSerial_t195) + 1u;
    store<uint32_t>(object + 8u, kData_Vtbl_ModelSpriteBase_t195);
    store<uint32_t>(object + 0x2cu, kData_Vtbl_ModelSpriteSecond_t195);
    store<uint32_t>(object + 0x24u, kData_Vtbl_ModelSpriteThird_t195);
    store<uint32_t>(kData_Word_ObjSerial_t195, serial);
    store<uint32_t>(object + 0x50u, kRelease3022);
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
    const uint32_t drawn = load<uint32_t>(object + 0x60u);
    store<uint32_t>(drawn + 0x24u, object);
    store<uint32_t>(drawn + 0x20u, kDraw3022);

    const uint32_t world = object + 0x70u;
    __m128i rows[4];
    for (uint32_t i = 0u; i < 4u; ++i)
        rows[i] = ::ga2::load128(matrix.addr + 0x10u * i);
    for (uint32_t i = 0u; i < 4u; ++i)
        ::ga2::store128(world + 0x10u * i, rows[i]);
    store<float>(object + 0xb0u, load<float>(matrix.addr + 0x30u));
    store<float>(object + 0xb4u, load<float>(matrix.addr + 0x34u));
    const float z = load<float>(matrix.addr + 0x38u);
    store<float>(object + 0xbcu, 1.0f);
    store<float>(object + 0xb8u, z);
    ::ga2::store128(object + 0xc0u, ::ga2::load128(object + 0xb0u));

    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t name = load<uint32_t>(load<uint32_t>(system + kDesc3022) + kName3022);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(system + kPools3022), gptr<void>(name)).addr;
    const uint32_t clump = load<uint32_t>(model + 4u);
    store<uint32_t>(object + 0x64u, model);
    Axl_SetFloat_4(gptr<void>(clump), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(object + 0x64u) + 4u)), 1u);

    store<uint32_t>(object + 0xe4u, owner.addr);
    store<uint32_t>(object + 0xdcu, shooter.addr);
    store<uint32_t>(object + 0xe0u, load<uint32_t>(frame.addr() + 0x40u));
    ::ga2::store128(object + 0xf0u, ::ga2::load128(target.addr));

    const uint32_t params = frame.addr();
    store<float>(params, 20.0f);
    store<uint32_t>(params + 4u, 0xa5u);
    store<uint32_t>(params + 8u, 0xc1u);
    store<uint32_t>(params + 0xcu, 0xfeu);
    store<uint32_t>(params + 0x10u, 1u);
    store<uint32_t>(params + 0x14u, 1u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(params + 0x18u, 0x20u);
    store<uint32_t>(params + 0x1cu, 0x20u);
#else
    store<uint32_t>(params + 0x18u, 0x40u);
    store<uint32_t>(params + 0x1cu, 0x10u);
#endif
    store<uint32_t>(params + 0x20u, 0x3d4cccccu);
    store<uint32_t>(params + 0x24u, 1u);
    store<uint32_t>(params + 0x28u, 6u);
    store<float>(params + 0x2cu, 2000.0f);
    store<float>(params + 0x30u, 25.0f);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
    store<uint32_t>(params + 0x34u, 1u);
#endif
    const uint32_t effect = C00059(kEffectSize3022).addr;
    Game_ConstructShotObject_C01900(gptr<void>(effect), gptr<const void>(params), sx204t(matrix.addr), 0u);
    store<uint32_t>(object + 0xe8u, effect);
    Game_ResetMatrixBuffers(gptr<void>(effect));
    Game_SetMatrixWithParent(gptr<void>(load<uint32_t>(object + 0xe8u)), gptr<void>(world), 0.0f);

    store<float>(object + 0xd0u, load<float>(owner.addr + 0x1cu));
    store<uint32_t>(object + 0x100u, 0u);
    const uint32_t cost = load<uint32_t>(owner.addr + 0x20u);
    const uint32_t left = load<uint32_t>(shooter.addr + kCounter3022);
    store<float>(object + 0xd4u, 0.0f);
    store<float>(object + 0xd8u, speed);
    store<uint32_t>(shooter.addr + kCounter3022, left - cost);

    const int32_t first = static_cast<int32_t>(Common_RandomNext31());
    float angle = static_cast<float>(first % 255) + 1.0f;
    angle = ::ga2::fdivS(1.0f, angle);
    angle = angle + angle;
    angle = angle * ::ga2::floatFromBits(0x40490fdau);
    store<float>(object + 0x108u, angle);
    const uint32_t second = Common_RandomNext31();
    store<float>(object + 0x104u, (second & 1u) != 0u ? 1.0f : -1.0f);
    return gptr<void>(object);
}
GA2_END_DISC_NS
