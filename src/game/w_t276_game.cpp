// t276: scene transitions and model collision effects.
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "ga2gen.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
gptr<void> ptr276(uint32_t p) { return gptr<void>(load<uint32_t>(p)); }
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t sceneCode276 = 0x153730, pool276 = 0x2cca6c, budget276 = 0x2cd120;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t sceneCode276 = 0x157650, pool276 = 0x2e8fbc, budget276 = 0x2e96a8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t sceneCode276 = 0x154020, pool276 = 0x2ce58c, budget276 = 0x2cec40;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t sceneCode276 = 0x159600, pool276 = 0x2f7070, budget276 = 0x2f7758;
#else
constexpr uint32_t sceneCode276 = 0x1584c0, pool276 = 0x2ea06c, budget276 = 0x2ea758;
#endif
} // namespace

// orig zettai 0x1535c0, mugen-1 0x1574e0, mugen-2 0x153eb0, eigou-1 0x1594e8, eigou-2 0x158370; cluster C01359
void Game_BeginPostEffect_C01359(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10);
    w114::save(f, 0, w114::kS0);
    w114::save(f, 8, w114::kRa);
    store<uint32_t>(self.addr + 0x10,
#if GA2_DISC_IS(EIGOU_1)
                    0x73
#else
                    0x40
#endif
    );
    Game_SetWordPair1FC(ptr276(self.addr + 8), sceneCode276, self.addr);
    Game_UpdatePendingScene_C01362(self);
}

// orig zettai 0x157770, mugen-1 0x15d818, mugen-2 0x159208, eigou-1 0x15f878, eigou-2 0x15e248; cluster C01485
void Game_StartPostEffect_C01485(gptr<void> self)
{
    ::ga2::GuestFrame f(0x10);
    w114::save(f, 0, w114::kS0);
    w114::save(f, 8, w114::kRa);
    if (Game_GetFlagBit0(self))
        return;
#if GA2_FAMILY_IS(A)
    Game_UpdateGroupReferences_C06775(self);
    constexpr uint32_t slot = 0xb8, flags = 0xa8;
#else
    Game_UpdateGroupReferences_C01474(self);
    constexpr uint32_t slot = 0x1a8, flags = 0x198;
#endif
    (void)Cg_Start(0.f, ptr276(self.addr + 0x48), ptr276(self.addr + slot), 1);
    store<uint32_t>(self.addr + flags, load<uint32_t>(self.addr + flags) | 1u);
    (void)Game_CallCallbackWithWordArg_C01502(self.addr, 4);
    (void)Common_C00842(3);
}

// orig zettai 0x177848, mugen-1 0x1824e8, mugen-2 0x1792e8, eigou-1 0x186408, eigou-2 0x183008; cluster C02015
void Game_EmitCollisionEffect_C02015(gptr<void> self, gptr<void> index)
{
    ::ga2::GuestFrame f(0x30);
    for (unsigned i = 0; i < 5; ++i)
        w114::save(f, 8u * i, w114::kS0 + i);
    w114::save(f, 0x28, w114::kRa);
    const uint32_t s = self.addr;
    if (load<uint32_t>(s + 0x48) != 2)
        return;
    uint32_t kind = Game_GetWord2F4(ptr276(s + 0x54));
    if (kind != 2 && Game_GetWord2F4(ptr276(s + 0x54)) != 5)
        return;
#if GA2_FAMILY_IS(A)
    const uint32_t source = load<uint32_t>(load<uint32_t>(pool276) + 0x800) + load<uint32_t>(index.addr + 8) * 0x7cu;
#else
    const uint32_t source = load<uint32_t>(load<uint32_t>(pool276) +
#if GA2_DISC_IS(EIGOU_1)
                                           0xea4
#else
                                           0xcb8
#endif
                                           ) +
                            load<uint32_t>(index.addr + 8) * 0x80u;
#endif
    (void)Game_NewOwnedEffect_C03034(gptr<void>(source), ptr276(s + 0x54), gptr<float>(s + 0x70));
#if GA2_FAMILY_IS(A)
    (void)Game_CreateIndexedModelTask_C06979(0x36, gptr<void>(s + 0x70), 0.f);
    Game_UpdateModelVoice_C06833(ptr276(source + 0x24), s + 0xa0);
#else
    (void)Game_NewIndexedCloneSprite_C02404(0x31, s + 0x70, 1, 0, 0.f, 0.f, 0.f);
    Game_UpdateVoiceReference_C01873(ptr276(source + 0x28), s + 0xa0);
#endif
}

// orig zettai 0x1784d0, mugen-1 0x183238, mugen-2 0x179f70, eigou-1 0x187158, eigou-2 0x183d58; cluster C02023
void Game_UpdateCollisionEffect_C02023(gptr<void> self, float dt)
{
    ::ga2::GuestFrame f(0x30);
    for (unsigned i = 0; i < 3; ++i)
        w114::save(f, 8u * i, w114::kS0 + i);
    w114::save(f, 0x18, w114::kRa);
    store<float>(f.addr() + 0x20, ::ga2::g_env.ctx->f[20]);
    const uint32_t s = self.addr;
    const float time = load<float>(s + 0x100) - dt;
    store<float>(s + 0x100, time);
    if (0.f < time)
        return;
    store<float>(s + 0x100, 0.f);
    if (!C02026(self).addr)
        return;
    const uint32_t source = load<uint32_t>(s + 0x60);
    if (load<uint32_t>(source + 4) != 7)
        return;
    (void)Game_NewOwnedEffect_C03034(gptr<void>(source), ptr276(s + 0x54), gptr<float>(s + 0x70));
#if GA2_FAMILY_IS(A)
    (void)Game_CreateIndexedModelTask_C06979(0x36, gptr<void>(s + 0x70), 0.f);
    Game_UpdateModelVoice_C06833(ptr276(load<uint32_t>(s + 0x60) + 0x24), s + 0xa0);
#else
    (void)Game_NewIndexedCloneSprite_C02404(0x31, s + 0x70, 1, 0, 0.f, 0.f, 0.f);
    Game_UpdateVoiceReference_C01873(ptr276(load<uint32_t>(s + 0x60) + 0x28), s + 0xa0);
#endif
    const uint32_t next = load<uint32_t>(source + 8);
    const uint32_t amount = load<uint32_t>(source + 0x1c);
    store<uint32_t>(s + 0x100, next);
    store<uint32_t>(budget276, load<uint32_t>(budget276) + amount);
}

namespace
{
uint64_t sx276(uint32_t x) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(x))); }
void saveF276(const ::ga2::GuestFrame &f, uint32_t off, unsigned reg)
{
    store<float>(f.addr() + off, ::ga2::g_env.ctx->f[reg]);
}
// All four constructors allocate the same base and draw record.
uint32_t base276(uint32_t group, uint32_t handler, uint32_t release)
{
    const uint32_t obj = C00059(0x160).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(obj), group, sx276(handler), 0);
    const uint32_t count = load<uint32_t>(kData_Word_ObjSerial_t195) + 1u;
    store<uint32_t>(obj + 8, kData_Vtbl_ModelSpriteBase_t195);
    store<uint32_t>(obj + 0x2c, kData_Vtbl_ModelSpriteSecond_t195);
    store<uint32_t>(obj + 0x24, kData_Vtbl_ModelSpriteThird_t195);
    store<uint32_t>(kData_Word_ObjSerial_t195, count);
    store<uint32_t>(obj + 0x50, release);
    const uint32_t rec = C00059(0x28).addr;
    store<uint32_t>(rec, 3);
    store<uint32_t>(rec + 8, 0);
    store<uint32_t>(rec + 4, 0);
    store<uint32_t>(rec + 0x1c, kData_Vtbl_DrawRecord_t195);
    store<uint32_t>(rec + 0xc, 0);
    store<uint32_t>(obj + 0x60, rec);
    for (uint32_t off : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
        store<uint32_t>(rec + off, 0);
    C00422(ptr276(load<uint32_t>(kData_Ptr_SceneHolder_t195) + 4), rec);
    return obj;
}
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t h2232 = 0x185d78, r2232 = 0x1864f0, d2232 = 0x186010;
constexpr uint32_t h2474 = 0x19be40, r2474 = 0x19c3e8, d2474 = 0x19c018;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t h2232 = 0x192ae0, r2232 = 0x193230, d2232 = 0x192d50;
constexpr uint32_t h2474 = 0x1a9c10, r2474 = 0x1aa1b0, d2474 = 0x1a9de8;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t h2232 = 0x187818, r2232 = 0x187f90, d2232 = 0x187ab0;
constexpr uint32_t h2474 = 0x19d8e0, r2474 = 0x19de88, d2474 = 0x19dab8;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t h2232 = 0x198168, r2232 = 0x1988c0, d2232 = 0x1983e0;
constexpr uint32_t h2474 = 0x1af1b0, r2474 = 0x1af750, d2474 = 0x1af388;
#else
constexpr uint32_t h2232 = 0x193640, r2232 = 0x193d90, d2232 = 0x1938b0;
constexpr uint32_t h2474 = 0x1aa798, r2474 = 0x1aad38, d2474 = 0x1aa970;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void voice276(uint32_t self, uint64_t flag) { Game_UpdateModelVoice_C06833(gptr<void>(self), flag); }
#else
void voice276(uint32_t self, uint64_t flag) { Game_UpdateVoiceReference_C01873(gptr<void>(self), flag); }
#endif
void arm276(uint32_t rec, uint32_t obj, uint32_t draw)
{
    store<uint32_t>(rec + 0x10, 1);
    store<uint32_t>(rec + 0x18, 1);
    store<uint32_t>(rec + 0x20, draw);
    store<uint32_t>(rec + 0x24, obj);
    store<uint32_t>(rec + 0x14, 0);
}
} // namespace

// orig zettai 0x186290, mugen-1 0x192fd0, mugen-2 0x187d30, eigou-1 0x198660, eigou-2 0x193b30; cluster C02232
gptr<void> Game_CreateTimedEffect_C02232(gptr<void> owner, gptr<void> source, float x, float y, float endX, float endY)
{
    ::ga2::GuestFrame f(0x60);
    for (unsigned i = 0; i < 5; ++i)
        w114::save(f, 8u * i, w114::kS0 + i);
    w114::save(f, 0x28, w114::kRa);
    saveF276(f, 0x30, 20);
    saveF276(f, 0x38, 21);
    saveF276(f, 0x40, 22);
    saveF276(f, 0x48, 23);
    saveF276(f, 0x50, 24);
    const uint32_t obj = base276(0, h2232, r2232), part = obj + 0x60, rec = load<uint32_t>(part);
    const float dx = x - endX, dy = y - endY;
    store<uint32_t>(obj + 0x8c, owner.addr);
    store<uint32_t>(rec + 0x20, d2232);
    store<float>(part + 0x28, 40.f);
    store<float>(part + 0x38, dy);
    store<uint32_t>(rec + 0x24, obj);
    store<float>(part + 0x1c, x);
    store<float>(part + 0x20, y);
    store<float>(part + 4, endX);
    store<float>(part + 0x10, endX);
    store<float>(part + 8, endY);
    store<float>(part + 0x14, endY);
    store<float>(part + 0x24, 0.f);
    store<uint32_t>(part + 0x30, source.addr);
    store<float>(part + 0x34, dx);
    if (dx != 0.f)
        store<float>(part + 0x34, ::ga2::fdivS(dx, 3.f));
    const float diff = load<float>(part + 0x38);
    if (diff != 0.f)
        store<float>(part + 0x38, ::ga2::fdivS(diff, 3.f));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t amountOff = 0xbc, rateOff = 0x2e0, budgetOff = 0x21c, countOff = 0xd98;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t amountOff = 0xbc, rateOff = 0x2cc, budgetOff = 0x210, countOff = 0xc98;
#else
    constexpr uint32_t amountOff = 0x8c, rateOff = 0x280, budgetOff = 0x1dc, countOff = 0xac8;
#endif
    const float amount = static_cast<float>(load<int32_t>(source.addr + amountOff));
    const uint32_t own = load<uint32_t>(part + 0x2c);
    const uint32_t before = load<uint32_t>(own + budgetOff);
    const int32_t cost = ::ga2::cvtWS(amount * load<float>(own + rateOff));
    store<uint32_t>(own + budgetOff, before - static_cast<uint32_t>(cost));
    store<uint32_t>(own + countOff, load<uint32_t>(own + countOff) + 1);
    store<uint32_t>(rec + 0x18, 1);
    store<uint32_t>(rec + 0x10, 1);
    store<uint32_t>(rec + 0x14, 0);
    voice276(0x4a, 0);
    return gptr<void>(obj);
}

// orig zettai 0x19c458, mugen-1 0x1aa220, mugen-2 0x19def8, eigou-1 0x1af7c0, eigou-2 0x1aada8; cluster C02474
gptr<void> Game_CreateModelEffect_C02474(uint32_t value, uint32_t tag)
{
    ::ga2::GuestFrame f(0x40);
    for (unsigned i = 0; i < 6; ++i)
        w114::save(f, 8u * i, w114::kS0 + i);
    w114::save(f, 0x30, w114::kRa);
    saveF276(f, 0x38, 20);
    const uint32_t obj = base276(0x82, h2474, r2474), part = obj + 0x60, rec = load<uint32_t>(part);
    arm276(rec, obj, d2474);
    const uint32_t sys = load<uint32_t>(pool276);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t pools = 0x734, table = 0x728, desc = 0x90, status = 0x4f0, pos = 0x190;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t pools = 0x5c0, table = 0x5b4, desc = 0xa4, status = 0x448, pos = 0x180;
#else
    constexpr uint32_t pools = 0x670, table = 0x664, desc = 0x90, status = 0x450, pos = 0x190;
#endif
    const uint32_t descriptor = load<uint32_t>(load<uint32_t>(sys + table) + desc);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(sys + pools), gptr<void>(descriptor)).addr;
    store<uint32_t>(part + 4, model);
    Axl_SetFloat_4(ptr276(model + 4), 0.f);
    Axl_SetWord_0(ptr276(load<uint32_t>(part + 4) + 4), 1);
    store<uint32_t>(part + 8, value);
    store<uint32_t>(part + 0xc, tag);
#if GA2_FAMILY_IS(A)
    const uint32_t tick = Game_GetWord448(gptr<void>(load<uint32_t>(pool276)));
#else
    const uint32_t tick = load<uint32_t>(load<uint32_t>(pool276) + status);
#endif
    store<uint32_t>(part + 0x14, 0);
    store<uint32_t>(part + 0x10, tick);
    voice276(0xc, value + pos);
    return gptr<void>(obj);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x186e48, mugen-2 0x1888e8; cluster C06930
gptr<void> Game_CreateBudgetEffect_C06930(gptr<void> source, uint32_t tag, float x, float y, float z, float w, float u,
                                          float v)
{
    ::ga2::GuestFrame f(0x80);
    for (unsigned i = 0; i < 5; ++i)
        w114::save(f, 0x10 + 8 * i, w114::kS0 + i);
    w114::save(f, 0x38, w114::kRa);
    for (unsigned i = 0; i < 7; ++i)
        saveF276(f, 0x40 + 8 * i, 20 + i);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t h = 0x186568, r = 0x187070, d = 0x186840;
#else
    constexpr uint32_t h = 0x188008, r = 0x188b10, d = 0x1882e0;
#endif
    const uint32_t obj = base276(0x8d, h, r), part = obj + 0x60, rec = load<uint32_t>(part);
    store<uint32_t>(rec + 0x20, d);
    store<float>(part + 0x1c, w);
    const float amount = static_cast<float>(load<int32_t>(tag + 0x28));
    store<float>(part + 0x20, u);
    store<float>(part + 0x24, v);
    store<float>(part + 0x28, 0.0f); // f20 was cleared before initializing the record
    store<float>(part + 0x10, x);
    store<float>(part + 4, x);
    store<float>(part + 0x14, y);
    store<float>(part + 8, y);
    store<float>(part + 0x18, z);
    store<float>(part + 0xc, z);
    store<uint32_t>(rec + 0x24, obj);
    const float rate = load<float>(source.addr + 0x280);
    const uint32_t before = load<uint32_t>(source.addr + 0x1dc);
    const int32_t cost = ::ga2::cvtWS(amount * rate);
    store<uint32_t>(part + 0x30, tag);
    store<uint32_t>(part + 0x2c, source.addr);
    store<float>(f.addr(), x);
    store<float>(f.addr() + 4, y);
    store<float>(f.addr() + 8, z);
    store<float>(f.addr() + 0xc, 1.f);
    store<uint32_t>(source.addr + 0x1dc, before - static_cast<uint32_t>(cost));
    store<uint32_t>(rec + 0x18, 1);
    store<uint32_t>(rec + 0x10, 1);
    store<uint32_t>(rec + 0x14, 0);
    voice276(0x4a, f.addr());
    return gptr<void>(obj);
}
#endif

#if !GA2_FAMILY_IS(A)
namespace
{
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t h2459 = 0x1a9420, r2459 = 0x1a90a0, d2459 = 0x1a8da8, count2459 = 0x2e98c4;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t h2459 = 0x1ae9c0, r2459 = 0x1ae640, d2459 = 0x1ae348, count2459 = 0x2f7974;
#else
constexpr uint32_t h2459 = 0x1a9fa8, r2459 = 0x1a9c28, d2459 = 0x1a9930, count2459 = 0x2ea974;
#endif
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t pools2459 = 0x734, table2459 = 0x728, check2459 = 0x3ec;
#else
constexpr uint32_t pools2459 = 0x670, table2459 = 0x664, check2459 = 0x3bc;
#endif
} // namespace

// orig mugen-1 0x1a9120, eigou-1 0x1ae6c0, eigou-2 0x1a9ca8; cluster C02459
gptr<void> Game_CreateRandomModelEffect_C02459(gptr<void> matrix, uint32_t word, int32_t index, gptr<void> parent,
                                               uint32_t tag, float min, float max)
{
    ::ga2::GuestFrame f(0x70);
    for (unsigned i = 0; i < 8; ++i)
        w114::save(f, 8 * i, w114::kS0 + i);
    w114::save(f, 0x40, 30);
    w114::save(f, 0x48, w114::kRa);
    for (unsigned i = 0; i < 3; ++i)
        saveF276(f, 0x50 + 8 * i, 20 + i);
    if (static_cast<int32_t>(load<uint32_t>(count2459)) >= 100)
        return gptr<void>(0);
    const uint32_t obj = base276(0x87, h2459, r2459), part = obj + 0x60, rec = load<uint32_t>(part);
    arm276(rec, obj, d2459);
    store<uint32_t>(part + 0x20, parent.addr && load<uint32_t>(parent.addr + check2459) ? parent.addr : 0u);
    ::ga2::store128(part + 0x10, ::ga2::load128(matrix.addr));
    store<uint32_t>(rec + 0x18, 1);
    store<uint32_t>(rec + 0x10, 1);
    store<uint32_t>(rec + 0x14, 0);
    store<float>(part + 0x1c, 1.f);
    const uint32_t sys = load<uint32_t>(pool276);
    const uint32_t desc = load<uint32_t>(load<uint32_t>(sys + table2459) + static_cast<uint32_t>(index) * 4u);
    const uint32_t model = Common_CloneModel_C00641(gptr<void>(sys + pools2459), gptr<void>(desc)).addr;
    store<uint32_t>(part + 0x24, word);
    store<uint32_t>(part + 4, model);
    const uint32_t linked = load<uint32_t>(part + 0x20);
    if (linked)
    {
        namespace vu = ::ga2::vu0;
        const auto a = vu::lqc2(linked + 0x190), b = vu::lqc2(part + 0x10);
        const auto sum = vu::add<vu::XYZ>(a, a, b);
        vu::sqc2(model + 0x40, sum);
        vu::set(4, sum);
        vu::set(5, b);
    }
    else
        ::ga2::store128(model + 0x40, ::ga2::load128(part + 0x10));
    Axl_SetFloat_4(ptr276(load<uint32_t>(part + 4) + 4), 0.f);
    Axl_SetWord_0(ptr276(load<uint32_t>(part + 4) + 4), 1);
    // Both updates take the model itself. Only the setters above use its animation.
    EffectModelAnimUpdate(ptr276(part + 4), 0.f);
    Common_UpdateObjectFrames(ptr276(part + 4));
    voice276(0x46, part + 0x10);
    store<uint32_t>(part + 0x28, tag);
    const uint32_t random = Rng_NextGlobal();
    float unit;
    if (static_cast<int32_t>(random) < 0)
    {
        unit = static_cast<float>(static_cast<int32_t>((random >> 1) | (random & 1u)));
        unit = unit + unit;
    }
    else
        unit = static_cast<float>(static_cast<int32_t>(random));
    const float share = ::ga2::fdivS(unit, ::ga2::floatFromBits(0x4f7fffff));
    store<float>(part + 0x2c, min + (max - min) * share);
    store<uint32_t>(count2459, load<uint32_t>(count2459) + 1u);
    return gptr<void>(obj);
}
#endif
GA2_END_DISC_NS
