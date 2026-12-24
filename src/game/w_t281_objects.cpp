// t281: shared task construction and the model task with a supplied descriptor.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/ee.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    uint32_t base281(uint32_t object, uint32_t group, uint32_t handler, uint32_t baseHandler)
    {
        (void)Common_ConstructObjBase_C01461(gptr<void>(object), group, baseHandler, 0u);
        const uint32_t count = load<uint32_t>(kData_Word_SlgObjCount_t196);
        store<uint32_t>(object + 8u, kData_Vtbl_SlgObjA_t196);
        store<uint32_t>(object + 0x2cu, kData_Vtbl_SlgObjB_t196);
        store<uint32_t>(object + 0x24u, kData_Vtbl_SlgObjC_t196);
        store<uint32_t>(kData_Word_SlgObjCount_t196, count + 1u);
        store<uint32_t>(object + 0x50u, handler);
        const uint32_t record = C00059(0x28u).addr;
#if GA2_FAMILY_IS(A)
        ::ga2::g_env.ctx->f[20] = 0.f;
#endif
        store<uint32_t>(record, 3u);
        store<uint32_t>(record + 8u, 0u);
        store<uint32_t>(record + 4u, 0u);
        store<uint32_t>(record + 0x1cu, kData_Vtbl_CallbackDrawObj_t196);
        store<uint32_t>(record + 0xcu, 0u);
        store<uint32_t>(object + 0x60u, record);
        for (uint32_t off : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
            store<uint32_t>(record + off, 0u);
        C00422(gptr<void>(load<uint32_t>(load<uint32_t>(kData_Ptr_DrawRoot_t196) + 4u)), record);
        return object;
    }
    void arm281(uint32_t object, uint32_t callback)
    {
        const uint32_t record = load<uint32_t>(object + 0x60u);
        store<uint32_t>(record + 0x10u, 1u);
        store<uint32_t>(record + 0x18u, 1u);
        store<uint32_t>(record + 0x20u, callback);
        store<uint32_t>(record + 0x24u, object);
        store<uint32_t>(record + 0x14u, 0u);
    }
}
#endif

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x198298, mugen-2 0x199d38; cluster C06990
gptr<void> Game_CreateModelTask_C06990(gptr<void> input)
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0u, w114::kS0);
    w114::save(frame, 8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kRa);
    store<float>(frame.addr() + 0x30u, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t handler = 0x198208u, baseHandler = 0x197ef8u, callback = 0x198018u;
#else
    constexpr uint32_t handler = 0x199ca8u, baseHandler = 0x199998u, callback = 0x199ab8u;
#endif
    const uint32_t object = base281(C00059(0x160u).addr, 0x82u, handler, baseHandler);
    const uint32_t part = object + 0x60u;
    arm281(object, callback);
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(system + 0x5c0u), gptr<void>(load<uint32_t>(load<uint32_t>(system + 0x5b4u)))).addr;
    store<uint32_t>(part + 4u, model);
    if (!model)
    {
        Common_QueueTreeOfWord30_C00090(gptr<void>(object));
        ::ga2::g_env.ctx->f[20] = load<float>(frame.addr() + 0x30u);
        return gptr<void>(object);
    }
    const uint32_t modelData = load<uint32_t>(model + 4u);
    Axl_SetFloat_4(gptr<void>(modelData), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(part + 4u) + 4u)), 1u);
    store<uint32_t>(part + 8u, input.addr);
    store<uint32_t>(part + 0xcu, 6u);
    if (load<uint32_t>(input.addr + 0x168u) == load<uint32_t>(system + 0x544u))
    {
        const auto query = [&]() {
            const uint32_t self = load<uint32_t>(input.addr + 0x624u);
            const uint32_t table = load<uint32_t>(self);
            const int32_t adjust = load<int16_t>(table + 0x60u);
            return ::ga2::call<uint32_t(gptr<void>)>(load<uint32_t>(table + 0x64u), gptr<void>(self + static_cast<uint32_t>(adjust)));
        };
        if (load<uint32_t>(query()) != 0u)
            store<uint32_t>(query(), 0u);
    }
    Game_UpdateModelVoice_C06833(gptr<void>(8u), static_cast<uint64_t>(input.addr + 0x180u));
    if (load<int32_t>(system + 0x708u) > 0)
        store<uint32_t>(object + 0x3cu, load<uint32_t>(object + 0x3cu) | 1u);
    ::ga2::g_env.ctx->f[20] = load<float>(frame.addr() + 0x30u);
    return gptr<void>(object);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1d1460, eigou-1 0x1d8bc0, eigou-2 0x1d1ff8; cluster C03088
gptr<void> Game_CreateEffectTask_C03088(gptr<void> owner, uint32_t a1, gptr<void> src,
                                       gptr<void> a3, gptr<void> t0, int32_t flag)
{
    ::ga2::GuestFrame frame(0x70u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 0x10u + 8u * i, 16u + i);
    w114::save(frame, 0x50u, 30u);
    w114::save(frame, 0x58u, w114::kRa);
    store<float>(frame.addr() + 0x60u, ::ga2::g_env.ctx->f[20]);
    store<int32_t>(frame.addr(), flag);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base = 0x1d0c48u, handler = 0x1d16a0u, draw = 0x1d10c8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x1d8390u, handler = 0x1d8e00u, draw = 0x1d8828u;
#else
    constexpr uint32_t base = 0x1d17e0u, handler = 0x1d2238u, draw = 0x1d1c60u;
#endif
    const uint32_t object = base281(C00059(0x160u).addr, 0x8du, handler, base);
    const uint32_t record = load<uint32_t>(object + 0x60u);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(record + 0x20u, draw);
    const uint32_t effect = C00059(0x60u).addr;
    store<uint32_t>(object + 0xb4u, effect);
    Game_FillEffectRecord_C03082(gptr<void>(effect), owner, a1, src, a3, t0.addr, static_cast<int64_t>(flag));
    const uint32_t matrix = load<uint32_t>(src.addr + 8u);
    const __m128i r0 = ::ga2::load128(matrix), r1 = ::ga2::load128(matrix + 0x10u);
    const __m128i r2 = ::ga2::load128(matrix + 0x20u), r3 = ::ga2::load128(matrix + 0x30u);
    ::ga2::store128(object + 0x70u, r0);
    ::ga2::store128(object + 0x80u, r1);
    ::ga2::store128(object + 0x90u, r2);
    ::ga2::store128(object + 0xa0u, r3);
    const uint32_t shot = C00059(0x270u).addr;
    const uint64_t arg = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(matrix)));
    Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(src.addr + 0x60u), arg, 0u);
    store<uint32_t>(object + 0xb0u, shot);
    Game_ResetMatrixBuffers(gptr<void>(shot));
    // The listing clears f20 before passing it to the matrix setter.
    Game_SetMatrixWithParent(gptr<void>(shot), gptr<void>(object + 0x70u), 0.0f);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    Game_UpdateVoiceReference_C01873(gptr<void>(load<uint32_t>(src.addr + 0x58u)), effect);
    (void)Game_CreateVoiceObject_C01866(gptr<void>(load<uint32_t>(src.addr + 0x5cu)),
                                        effect, gptr<void>(object));
    ::ga2::g_env.ctx->f[20] = load<float>(frame.addr() + 0x60u);
    return gptr<void>(object);
}
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x1a0628, eigou-1 0x1a5b18, eigou-2 0x1a11b0; cluster C02373
gptr<void> Game_CreateGroupEffect_C02373(float x, float y, float z, float a, float b, float c,
                                       gptr<void> owner, gptr<void> source, uint32_t value, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x80u);
    for (uint32_t i = 0; i < 8u; ++i) w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x40u, w114::kRa);
    for (uint32_t i = 0; i < 6u; ++i) store<float>(frame.addr() + 0x48u + i * 8u, ::ga2::g_env.ctx->f[20u + i]);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t base = 0x1a2b30u, handler = 0x1a2c28u, draw = 0x1a2bb8u, table = 0x2ffd48u, matrixOffset = 0x780u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t base = 0x1a8088u, handler = 0x1a8180u, draw = 0x1a8110u, table = 0x30e2a8u, matrixOffset = 0x870u;
#else
    constexpr uint32_t base = 0x1a36b8u, handler = 0x1a37b0u, draw = 0x1a3740u, table = 0x301178u, matrixOffset = 0x780u;
#endif
    const uint32_t object = base281(C00059(0x160u).addr, 0x8fu, handler, base);
    const uint32_t data = object + 0x60u;
    const uint32_t record = load<uint32_t>(data);
    store<uint32_t>(data + 4u, owner.addr);
    store<uint32_t>(record + 0x24u, object);
    store<uint32_t>(record + 0x20u, draw);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t alternate = 0x34u, shotParams = 0x5cu;
#else
    constexpr uint32_t alternate = 0x30u, shotParams = 0x54u;
#endif
    const uint32_t slot = owner.addr + (Game_GetSlotResult(source) ? alternate : 0xcu);
    store<float>(data + 0x10u, x);
    store<float>(data + 0x14u, y);
    store<float>(data + 0x18u, z);
    store<float>(data + 0x1cu, 1.0f);
    store<float>(data + 0x70u, a);
    store<float>(data + 0x74u, b);
    store<float>(data + 0x78u, c);
    store<uint32_t>(data + 0x7cu, 0u);
    store<uint32_t>(data + 0x80u, 0u);
    store<uint32_t>(data + 0x84u, 0u);
    store<uint32_t>(data + 0x90u, source.addr);
    store<uint32_t>(data + 0x94u, value);
    const float radius = load<float>(slot + 0x14u);
    store<float>(data + 0x88u, radius);
    store<float>(data + 0x8cu, radius);
    store<uint32_t>(data + 0x98u, 0u);
    store<uint32_t>(data + 0x9cu, 0u);
    if (!flag)
    {
        for (uint32_t off : {0xa4u, 0xa8u, 0xacu})
        {
            const float r = Game_GetFloatByState16C(gptr<void>(value));
            const int32_t sign = static_cast<int32_t>(Common_RandomNext31() & 1u) * 2 - 1;
            store<float>(data + off, r * static_cast<float>(sign));
        }
    }
    else
        for (uint32_t off : {0xa4u, 0xa8u, 0xacu}) store<uint32_t>(data + off, 0u);
    const uint32_t from = source.addr + matrixOffset;
    const __m128i r0 = ::ga2::load128(from), r1 = ::ga2::load128(from + 0x10u);
    const __m128i r2 = ::ga2::load128(from + 0x20u), r3 = ::ga2::load128(from + 0x30u);
    ::ga2::store128(data + 0x20u, r0); ::ga2::store128(data + 0x30u, r1);
    ::ga2::store128(data + 0x40u, r2); ::ga2::store128(data + 0x50u, r3);
    ::ga2::store128(data + 0x50u, ::ga2::load128(data + 0x10u));
    store<uint32_t>(data + 0xb0u, 0u);
    const uint32_t index = load<uint32_t>(load<uint32_t>(data + 4u) + 8u);
    if (load<uint32_t>(table + index * 12u))
    {
        const uint32_t shot = C00059(0x270u).addr;
        Game_ConstructShotObject_C01900(gptr<void>(shot), gptr<const void>(owner.addr + shotParams), object + 0x80u, 0u);
        store<uint32_t>(data + 0xb0u, shot);
    }
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t active = 0xd98u;
#else
    constexpr uint32_t active = 0xbacu;
#endif
    if (load<int32_t>(load<uint32_t>(kData_Ptr_GameSystem_t196) + active) > 0)
        store<uint32_t>(object + 0x3cu, load<uint32_t>(object + 0x3cu) | 1u);
    Game_UpdateVoiceReference_C01873(gptr<void>(0x64u), object);
    return gptr<void>(object);
}
#endif

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x172bf8; cluster C01684
void Game_StepGroupEffect_C01684(float delta, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    for (uint32_t i = 0; i < 4u; ++i) w114::save(frame, i * 8u, 16u + i);
    w114::save(frame, 0x20u, w114::kRa);
    store<float>(frame.addr() + 0x28u, ::ga2::g_env.ctx->f[20]);
    const uint32_t system = load<uint32_t>(kData_Ptr_GameSystem_t196);
    uint32_t unit = 0u;
    for (uint32_t i = 0; i < 100u; ++i)
    {
        const uint32_t p = load<uint32_t>(system + 0x178u + i * 4u);
        if (p && load<uint32_t>(p + 0x170u) == 0x3du) { unit = p; break; }
    }
    if (!unit) return;
    const uint32_t s = self.addr;
    const uint8_t current = load<uint8_t>(s + 0xb84u);
    switch (current)
    {
    case 1:
        if (!(load<uint32_t>(s + 0xd90u) & 4u))
        {
            const float timer = load<float>(s + 0xb88u) + delta;
            store<float>(s + 0xb88u, timer);
            if (timer >= 0.91499996f)
            {
                store<uint32_t>(s + 0xb88u, 0u);
                store<uint8_t>(s + 0xb85u, 2u);
            }
        }
        [[fallthrough]];
    case 2:
        if (load<uint32_t>(s + 0xb80u)) store<uint8_t>(s + 0xb85u, 3u);
        break;
    case 3:
        if (!load<uint32_t>(s + 0xb80u)) store<uint8_t>(s + 0xb85u, 1u);
        break;
    default: break;
    }
    const uint8_t next = load<uint8_t>(s + 0xb85u);
    if (next == current) return;
    store<uint8_t>(s + 0xb84u, next);
    if (next != 1u && next != 2u && next != 3u && next != 4u) return;
    if (next != 2u)
    {
        constexpr uint32_t tableGlobal = 0x2e0a40u;
        uint32_t table = load<uint32_t>(tableGlobal);
        if (!table)
        {
            table = C00059(0x144cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(tableGlobal, table);
        }
        Common_QueueTreeOfHandle_C00102(table, load<uint32_t>(unit + 0x958u));
        store<uint32_t>(unit + 0x958u, load<uint32_t>(0x5177e0u));
    }
    const uint32_t receiver = load<uint32_t>(unit + 0x764u);
    const uint32_t vtable = load<uint32_t>(receiver);
    const int32_t adjustment = load<int16_t>(vtable + 0x78u);
    const uint64_t matrix = ::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(vtable + 0x7cu),
                                    gptr<void>(receiver + static_cast<uint32_t>(adjustment)));
    const uint32_t tag = next == 1u ? 0x86u : next == 2u ? 0x83u : next == 3u ? 0x87u : 0x89u;
    const uint32_t word = next == 2u || next == 4u ? 2u : 1u;
    const uint32_t sprite = Game_NewIndexedCloneSprite_C02404(static_cast<int32_t>(tag), matrix, word, 1u, 0.0f, 0.0f, 0.0f).addr;
    store<uint32_t>(unit + 0x958u, load<uint32_t>(sprite + 0x30u));
    if (next == 1u) store<uint32_t>(s + 0xb88u, 0u);
    if (next == 3u) Game_UpdateVoiceReference_C01873(gptr<void>(0xaau), unit + 0x180u);
}
#endif
GA2_END_DISC_NS
