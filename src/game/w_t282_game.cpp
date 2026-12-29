// t282: task constructors with callback records and model or voice setup.
#include "common/w_t114_frame.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"
#include "ga2gen.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t count282 = 0x2bceb8, root282 = 0x2b6640;
constexpr uint32_t va282 = 0x2d4e90, vb282 = 0x2d4eb8, vc282 = 0x2d4ed0, vr282 = 0x2d3f28;
constexpr uint32_t sys282 = 0x2cca6c, status282 = 0x708, pools282 = 0x5c0;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t count282 = 0x2be9b8, root282 = 0x2b8140;
constexpr uint32_t va282 = 0x2d69d8, vb282 = 0x2d6a00, vc282 = 0x2d6a18, vr282 = 0x2d5a28;
constexpr uint32_t sys282 = 0x2ce58c, status282 = 0x708, pools282 = 0x5c0;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t count282 = 0x2d93b8, root282 = 0x2d2b40;
constexpr uint32_t va282 = 0x2f1588, vb282 = 0x2f15b0, vc282 = 0x2f15c8, vr282 = 0x2f0528;
constexpr uint32_t sys282 = 0x2e8fbc, status282 = 0xbac, pools282 = 0x670, models282 = 0x664;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t count282 = 0x2e7438, root282 = 0x2e0bc0;
constexpr uint32_t va282 = 0x2ff718, vb282 = 0x2ff740, vc282 = 0x2ff758, vr282 = 0x2fe628;
constexpr uint32_t sys282 = 0x2f7070, status282 = 0xd98, pools282 = 0x734, models282 = 0x728;
#else
constexpr uint32_t count282 = 0x2da460, root282 = 0x2d3bc0;
constexpr uint32_t va282 = 0x2f2648, vb282 = 0x2f2670, vc282 = 0x2f2688, vr282 = 0x2f15e8;
constexpr uint32_t sys282 = 0x2ea06c, status282 = 0xbac, pools282 = 0x670, models282 = 0x664;
#endif
uint32_t word282(uint32_t p) { return load<uint32_t>(p); }
void put282(uint32_t p, uint32_t v) { store<uint32_t>(p, v); }
gptr<void> p282(uint32_t p) { return gptr<void>(p); }
uint32_t base282(uint32_t group, uint32_t handler, uint32_t draw)
{
    uint32_t obj = C00059(0x160).addr;
    (void)Common_ConstructObjBase_C01461(p282(obj), group, handler, 0);
    uint32_t count = word282(count282);
    put282(obj + 8, va282);
    put282(obj + 0x2c, vb282);
    put282(obj + 0x24, vc282);
    put282(count282, count + 1);
    put282(obj + 0x50, draw);
    uint32_t rec = C00059(0x28).addr;
    put282(rec, 3);
    put282(rec + 8, 0);
    put282(rec + 4, 0);
    put282(rec + 0xc, 0);
    put282(rec + 0x1c, vr282);
    put282(obj + 0x60, rec);
    for (unsigned off : {0x10u, 0x14u, 0x18u, 0x20u, 0x24u})
        put282(rec + off, 0);
    C00422(p282(word282(word282(root282) + 4)), rec);
    return obj;
}
void transform282(uint32_t matrix, uint32_t dst, uint32_t stack)
{
    namespace vu = ::ga2::vu0;
    auto a = vu::lqc2(matrix), b = vu::lqc2(matrix + 16), c = vu::lqc2(matrix + 32), d = vu::lqc2(matrix + 48);
    auto v = vu::lqc2(dst);
    auto acc = vu::mula<vu::XYZW>(a, a, vu::bc<0>(v));
    acc = vu::madda<vu::XYZW>(acc, b, vu::bc<1>(v));
    acc = vu::madda<vu::XYZW>(acc, c, vu::bc<2>(v));
    auto res = vu::madd<vu::XYZW>(v, acc, d, vu::bc<3>(v));
    vu::sqc2(dst, res);
    vu::setAcc(acc);
    vu::set(9, res);
    res = vu::add<vu::XYZ>(res, res, vu::lqc2(stack));
    vu::sqc2(dst, res);
    vu::set(4, res);
    vu::set(5, vu::lqc2(stack));
    vu::set(6, c);
    vu::set(7, d);
    vu::set(8, v);
}
void position282(uint32_t f, uint32_t matrix, uint32_t target)
{
    store<float>(f, load<float>(matrix + 0x30));
    store<float>(f + 4, load<float>(matrix + 0x34));
    store<float>(f + 8, load<float>(matrix + 0x38));
    store<float>(f + 12, 1.f);
    put282(f + 16, 0);
    put282(f + 20, 0);
    store<float>(f + 24, load<float>(target + 12));
    put282(f + 28, 0);
    transform282(matrix, f + 16, f);
}
void arm282(uint32_t obj)
{
    uint32_t rec = word282(obj + 0x60);
    put282(rec + 0x10, 1);
    put282(rec + 0x18, 1);
    put282(rec + 0x14, 0);
}
void copy282(uint32_t dst, uint32_t src)
{
    auto a = ::ga2::load128(src), b = ::ga2::load128(src + 16), c = ::ga2::load128(src + 32),
         d = ::ga2::load128(src + 48);
    ::ga2::store128(dst, a);
    ::ga2::store128(dst + 16, b);
    ::ga2::store128(dst + 32, c);
    ::ga2::store128(dst + 48, d);
}
uint32_t clone282(uint32_t desc) { return Common_CloneModel_C00641(p282(word282(sys282) + pools282), p282(desc)).addr; }
void setup282(uint32_t obj, uint32_t model, float value)
{
    uint32_t rec = word282(obj + 0x60);
    put282(obj + 0x64, model);
    Axl_SetFloat_4(p282(word282(model + 4)), value);
    Axl_SetWord_0(p282(word282(word282(obj + 0x64) + 4)), 1);
    (void)rec;
}
#if !GA2_FAMILY_IS(A)
void callback282(uint32_t peer)
{
    uint32_t entry = word282(peer) + 0x60;
    int32_t adjust = load<int16_t>(entry);
    (void)::ga2::call<uint32_t(gptr<void>)>(word282(entry + 4), p282(peer + static_cast<uint32_t>(adjust)));
}
uint32_t callbackResult282(uint32_t peer)
{
    uint32_t entry = word282(peer) + 0x60;
    int32_t adjust = load<int16_t>(entry);
    return ::ga2::call<uint32_t(gptr<void>)>(word282(entry + 4), p282(peer + static_cast<uint32_t>(adjust)));
}
#endif
} // namespace

// orig mugen-1 0x1a02e0, eigou-1 0x1a57d0, eigou-2 0x1a0e68; cluster C02368
#if !GA2_FAMILY_IS(A)
gptr<void> Game_CreatePositionVoice_C02368(gptr<void> input, uint32_t selector, gptr<void> link, gptr<void> matrix,
                                           float value)
{
    ::ga2::GuestFrame f(0x70);
    w114::save(f, 0x20, w114::kS0 + 0);
    w114::save(f, 0x28, w114::kS0 + 1);
    w114::save(f, 0x30, w114::kS0 + 2);
    w114::save(f, 0x38, w114::kS0 + 3);
    w114::save(f, 0x40, w114::kS0 + 4);
    w114::save(f, 0x48, w114::kS0 + 5);
    w114::save(f, 0x50, w114::kS0 + 6);
    w114::save(f, 0x58, w114::kRa);
    store<float>(f.addr() + 0x60, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t h = 0x19ea10, d = 0x1a0590, id = 0x509118;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t h = 0x1a3ed0, d = 0x1a5a80, id = 0x517998;
#else
    constexpr uint32_t h = 0x19f598, d = 0x1a1118, id = 0x50a598;
#endif
    uint32_t obj = base282(0x90, h, d), part = obj + 0x60, rec = word282(part);
    put282(obj + 0x64, input.addr);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callback = 0x19f498;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callback = 0x1a4988;
#else
    constexpr uint32_t callback = 0x1a0020;
#endif
    put282(rec + 0x24, obj);
    put282(rec + 0x20, callback);
#if GA2_DISC_IS(EIGOU_1)
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x24 : 8);
#else
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x20 : 8);
#endif
    position282(f.addr(), matrix.addr, target);
    put282(part + 0x38, 1);
    store<float>(part + 8, load<float>(f.addr()));
    put282(part + 0x40, 0);
    put282(part + 0x2c, matrix.addr);
    store<float>(part + 0xc, load<float>(f.addr() + 4));
    put282(part + 0x20, selector);
    put282(part + 0x24, link.addr);
    store<float>(part + 0x10, load<float>(f.addr() + 8));
    put282(part + 0x30, 0);
    put282(part + 0x34, 0);
    store<float>(part + 0x14, load<float>(f.addr() + 16));
    store<float>(part + 0x18, load<float>(f.addr() + 20));
    store<float>(part + 0x1c, load<float>(f.addr() + 24));
    store<float>(part + 0x3c, value);
    store<float>(part + 0x28, load<float>(target + 16));
    put282(part + 0x44, word282(id));
    arm282(obj);
    if (static_cast<int32_t>(word282(word282(sys282) + status282)) > 0)
    {
        put282(obj + 0x3c, word282(obj + 0x3c) | 1);
    }
    (void)Game_CreateVoiceObject_C01866(p282(0x65), matrix.addr + 0x30, p282(obj));
    return p282(obj);
}

// orig mugen-1 0x1a4520, eigou-1 0x1a9aa0, eigou-2 0x1a50a8; cluster C02394
gptr<void> Game_CreatePositionModel_C02394(gptr<void> input, uint32_t selector, gptr<void> link, gptr<void> matrix,
                                           float value, float extra)
{
    ::ga2::GuestFrame f(0x80);
    w114::save(f, 0x20, w114::kS0 + 0);
    w114::save(f, 0x28, w114::kS0 + 1);
    w114::save(f, 0x30, w114::kS0 + 2);
    w114::save(f, 0x38, w114::kS0 + 3);
    w114::save(f, 0x40, w114::kS0 + 4);
    w114::save(f, 0x48, w114::kS0 + 5);
    w114::save(f, 0x50, w114::kS0 + 6);
    w114::save(f, 0x58, w114::kS0 + 7);
    w114::save(f, 0x60, w114::kRa);
    store<float>(f.addr() + 0x68, ::ga2::g_env.ctx->f[20]);
    store<float>(f.addr() + 0x70, ::ga2::g_env.ctx->f[21]);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t h = 0x1a2e88, d = 0x1a44b0, id = 0x509130;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t h = 0x1a83e0, d = 0x1a9a30, id = 0x5179b0;
#else
    constexpr uint32_t h = 0x1a3a10, d = 0x1a5038, id = 0x50a5b0;
#endif
    uint32_t obj = base282(0x90, h, d), part = obj + 0x60, rec = word282(part);
    put282(obj + 0x68, input.addr);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t callback = 0x1a39b0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t callback = 0x1a8f30;
#else
    constexpr uint32_t callback = 0x1a4538;
#endif
    put282(rec + 0x24, obj);
    put282(rec + 0x20, callback);
#if GA2_DISC_IS(EIGOU_1)
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x28 : 0xc);
#else
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x24 : 0xc);
#endif
    position282(f.addr(), matrix.addr, target);
    put282(part + 0x3c, 1);
    store<float>(part + 0xc, load<float>(f.addr()));
    put282(part + 0x44, 0);
    put282(part + 0x24, selector);
    put282(part + 0x28, link.addr);
    put282(part + 0x30, matrix.addr);
    store<float>(part + 0x10, load<float>(f.addr() + 4));
    store<float>(part + 0x14, load<float>(f.addr() + 8));
    put282(part + 0x34, 0);
    put282(part + 0x38, 0);
    store<float>(part + 0x18, load<float>(f.addr() + 16));
    store<float>(part + 0x1c, load<float>(f.addr() + 20));
    store<float>(part + 0x48, extra);
    store<float>(part + 0x20, load<float>(f.addr() + 24));
    store<float>(part + 0x40, value);
    store<float>(part + 0x2c, load<float>(target + 16));
    put282(part + 0x4c, word282(id));
    arm282(obj);
    uint32_t desc = static_cast<uint32_t>(Game_GetModelResourceVariant_C02389(load<int32_t>(input.addr + 8)));
    uint32_t model = clone282(desc);
    put282(obj + 0x64, model);
    Axl_SetFloat_4(p282(word282(model + 4)), 0.f);
    Axl_SetWord_0(p282(word282(word282(obj + 0x64) + 4)), 1);
    copy282(word282(obj + 0x64) + 0x10, matrix.addr);
    if (static_cast<int32_t>(word282(word282(sys282) + status282)) > 0)
        put282(obj + 0x3c, word282(obj + 0x3c) | 1);
    (void)Game_CreateVoiceObject_C01866(p282(0x67), matrix.addr + 0x30, p282(obj));
    return p282(obj);
}

// orig mugen-1 0x1a62d0, eigou-1 0x1ab870, eigou-2 0x1a6e58; cluster C02415
gptr<void> Game_CreateLinkedModel_C02415(gptr<void> input)
{
    ::ga2::GuestFrame f(0x40);
    w114::save(f, 0x0, w114::kS0 + 0);
    w114::save(f, 0x8, w114::kS0 + 1);
    w114::save(f, 0x10, w114::kS0 + 2);
    w114::save(f, 0x18, w114::kS0 + 3);
    w114::save(f, 0x20, w114::kS0 + 4);
    w114::save(f, 0x28, w114::kRa);
    store<float>(f.addr() + 0x30, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t h = 0x1a5f60, d = 0x1a6250, check = 0x554, peerOff = 0x684;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t h = 0x1ab500, d = 0x1ab7f0, check = 0x5fc, peerOff = 0x764;
#else
    constexpr uint32_t h = 0x1a6ae8, d = 0x1a6dd8, check = 0x554, peerOff = 0x684;
#endif
    uint32_t obj = base282(0x82, h, d), rec = word282(obj + 0x60);
    put282(rec + 0x10, 1);
    put282(rec + 0x18, 1);
    put282(rec + 0x20, h + 0x108);
    put282(rec + 0x24, obj);
    put282(rec + 0x14, 0);
    uint32_t model = clone282(word282(word282(word282(sys282) + models282)));
    put282(obj + 0x64, model);
    if (!model)
    {
        Common_QueueTreeOfWord30_C00090(p282(obj));
        return p282(obj);
    }
    Axl_SetFloat_4(p282(word282(model + 4)), 0.f);
    Axl_SetWord_0(p282(word282(word282(obj + 0x64) + 4)), 1);
    put282(obj + 0x68, input.addr);
    put282(obj + 0x6c, 6);
    if (word282(input.addr + 0x168) == word282(word282(sys282) + check))
    {
        uint32_t result = callbackResult282(word282(input.addr + peerOff));
        if (word282(result) != 0)
        {
            uint32_t second = callbackResult282(word282(word282(obj + 0x68) + peerOff));
            put282(second, 0);
        }
    }
    Game_UpdateVoiceReference_C01873(p282(word282(obj + 0x68) + 0x190), 8);
    if (static_cast<int32_t>(word282(word282(sys282) + status282)) > 0)
        put282(obj + 0x3c, word282(obj + 0x3c) | 1);
    return p282(obj);
}
#endif

// orig zettai 0x192a78, mugen-2 0x194518; cluster C06957
#if GA2_FAMILY_IS(A)
gptr<void> Game_CreatePositionVoiceA_C06957(gptr<void> input, uint32_t selector, gptr<void> link, gptr<void> matrix,
                                            float value)
{
    ::ga2::GuestFrame f(0x70);
    w114::save(f, 0x20, w114::kS0 + 0);
    w114::save(f, 0x28, w114::kS0 + 1);
    w114::save(f, 0x30, w114::kS0 + 2);
    w114::save(f, 0x38, w114::kS0 + 3);
    w114::save(f, 0x40, w114::kS0 + 4);
    w114::save(f, 0x48, w114::kS0 + 5);
    w114::save(f, 0x50, w114::kS0 + 6);
    w114::save(f, 0x58, w114::kRa);
    store<float>(f.addr() + 0x60, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t h = 0x1911d0, d = 0x192d28, id = 0x7eb5a8;
#else
    constexpr uint32_t h = 0x192c70, d = 0x1947c8, id = 0x7ed238;
#endif
    uint32_t obj = base282(0x90, h, d), part = obj + 0x60, rec = word282(part);
    put282(obj + 0x64, input.addr);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callback = 0x191c40;
#else
    constexpr uint32_t callback = 0x1936e0;
#endif
    put282(rec + 0x24, obj);
    put282(rec + 0x20, callback);
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x20 : 8);
    position282(f.addr(), matrix.addr, target);
    put282(part + 0x38, 1);
    store<float>(part + 8, load<float>(f.addr()));
    put282(part + 0x40, 0);
    put282(part + 0x2c, matrix.addr);
    store<float>(part + 0xc, load<float>(f.addr() + 4));
    put282(part + 0x20, selector);
    put282(part + 0x24, link.addr);
    store<float>(part + 0x10, load<float>(f.addr() + 8));
    put282(part + 0x30, 0);
    put282(part + 0x34, 0);
    store<float>(part + 0x14, load<float>(f.addr() + 16));
    store<float>(part + 0x18, load<float>(f.addr() + 20));
    store<float>(part + 0x1c, load<float>(f.addr() + 24));
    store<float>(part + 0x3c, value);
    store<float>(part + 0x28, load<float>(target + 16));
    put282(part + 0x44, word282(id));
    arm282(obj);
    if (static_cast<int32_t>(word282(word282(sys282) + status282)) > 0)
        put282(obj + 0x3c, word282(obj + 0x3c) | 1);
    (void)Game_CreateVoiceObject_C01866(p282(0x65), matrix.addr + 0xc0, p282(obj));
    return p282(obj);
}

// orig zettai 0x192dc0, mugen-2 0x194860; cluster C06962
gptr<void> Game_CreateRandomVoice_C06962(gptr<void> input, uint32_t selector, gptr<void> range, uint32_t randomize,
                                         float a, float b, float c, float d, float e, float fval)
{
    ::ga2::GuestFrame f(0x70);
    w114::save(f, 0x0, w114::kS0 + 0);
    w114::save(f, 0x8, w114::kS0 + 1);
    w114::save(f, 0x10, w114::kS0 + 2);
    w114::save(f, 0x18, w114::kS0 + 3);
    w114::save(f, 0x20, w114::kS0 + 4);
    w114::save(f, 0x28, w114::kS0 + 5);
    w114::save(f, 0x30, w114::kS0 + 6);
    w114::save(f, 0x38, w114::kRa);
    store<float>(f.addr() + 0x40, ::ga2::g_env.ctx->f[20]);
    store<float>(f.addr() + 0x48, ::ga2::g_env.ctx->f[21]);
    store<float>(f.addr() + 0x50, ::ga2::g_env.ctx->f[22]);
    store<float>(f.addr() + 0x58, ::ga2::g_env.ctx->f[23]);
    store<float>(f.addr() + 0x60, ::ga2::g_env.ctx->f[24]);
    store<float>(f.addr() + 0x68, ::ga2::g_env.ctx->f[25]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t h = 0x194c98, draw = 0x194d90;
#else
    constexpr uint32_t h = 0x196738, draw = 0x196830;
#endif
    uint32_t obj = base282(0x8f, h, draw), part = obj + 0x60, rec = word282(part);
    put282(obj + 0x64, input.addr);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callback = 0x194d20;
#else
    constexpr uint32_t callback = 0x1967c0;
#endif
    put282(rec + 0x24, obj);
    put282(rec + 0x20, callback);
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x28 : 8);
    store<float>(part + 0x10, a);
    store<float>(part + 0x14, b);
    store<float>(part + 0x18, c);
    store<float>(part + 0x1c, 1.f);
    store<float>(part + 0x30, d);
    store<float>(part + 0x34, e);
    store<float>(part + 0x38, fval);
    put282(part + 0x3c, 0);
    put282(part + 0x40, 0);
    put282(part + 0x44, 0);
    put282(part + 0x50, selector);
    put282(part + 0x54, range.addr);
    store<float>(part + 0x48, load<float>(target + 20));
    put282(part + 0x5c, 0);
    put282(part + 0x58, 0);
    store<float>(part + 0x4c, load<float>(target + 20));
    for (unsigned i = 0; i < 3; ++i)
    {
        float v = 0.f;
        if (!randomize)
        {
            float span = Game_GetFloatByRange168(range);
            uint32_t r = Common_RandomNext31();
            uint32_t rem = r - (((r + (r >> 31)) >> 1) << 1);
            int32_t sign = static_cast<int32_t>((rem << 1) - 1);
            v = span * static_cast<float>(sign);
        }
        store<float>(part + 0x64 + 4 * i, v);
    }
    arm282(obj);
    if (static_cast<int32_t>(word282(word282(sys282) + status282)) > 0)
        put282(obj + 0x3c, word282(obj + 0x3c) | 1);
    Game_UpdateModelVoice_C06833(p282(0x64), part + 0x10);
    return p282(obj);
}

// orig zettai 0x196438, mugen-2 0x197ed8; cluster C06970
gptr<void> Game_CreatePositionModelA_C06970(gptr<void> input, uint32_t selector, gptr<void> link, gptr<void> matrix,
                                            float value, float extra)
{
    ::ga2::GuestFrame f(0x80);
    w114::save(f, 0x20, w114::kS0 + 0);
    w114::save(f, 0x28, w114::kS0 + 1);
    w114::save(f, 0x30, w114::kS0 + 2);
    w114::save(f, 0x38, w114::kS0 + 3);
    w114::save(f, 0x40, w114::kS0 + 4);
    w114::save(f, 0x48, w114::kS0 + 5);
    w114::save(f, 0x50, w114::kS0 + 6);
    w114::save(f, 0x58, w114::kS0 + 7);
    w114::save(f, 0x60, w114::kRa);
    store<float>(f.addr() + 0x68, ::ga2::g_env.ctx->f[20]);
    store<float>(f.addr() + 0x70, ::ga2::g_env.ctx->f[21]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t h = 0x194e70, d = 0x1963c8, id = 0x7eb5b8, desc = 0x838e70;
#else
    constexpr uint32_t h = 0x196910, d = 0x197e68, id = 0x7ed248, desc = 0x83ab00;
#endif
    uint32_t obj = base282(0x90, h, d), part = obj + 0x60, rec = word282(part);
    put282(obj + 0x68, input.addr);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t callback = 0x195928;
#else
    constexpr uint32_t callback = 0x1973c8;
#endif
    put282(rec + 0x24, obj);
    put282(rec + 0x20, callback);
    uint32_t target = input.addr + (Game_GetSlotResult(p282(selector)) ? 0x20 : 8);
    position282(f.addr(), matrix.addr, target);
    put282(part + 0x3c, 1);
    store<float>(part + 0xc, load<float>(f.addr()));
    put282(part + 0x44, 0);
    put282(part + 0x24, selector);
    put282(part + 0x28, link.addr);
    put282(part + 0x30, matrix.addr);
    store<float>(part + 0x10, load<float>(f.addr() + 4));
    store<float>(part + 0x14, load<float>(f.addr() + 8));
    put282(part + 0x34, 0);
    put282(part + 0x38, 0);
    store<float>(part + 0x18, load<float>(f.addr() + 16));
    store<float>(part + 0x1c, load<float>(f.addr() + 20));
    store<float>(part + 0x48, extra);
    store<float>(part + 0x20, load<float>(f.addr() + 24));
    store<float>(part + 0x40, value);
    store<float>(part + 0x2c, load<float>(target + 16));
    put282(part + 0x4c, word282(id));
    arm282(obj);
    uint32_t model = Common_CloneModel_C00641(p282(word282(sys282) + pools282), p282(word282(desc))).addr;
    put282(obj + 0x64, model);
    Axl_SetFloat_4(p282(word282(model + 4)), 0.f);
    Axl_SetWord_0(p282(word282(word282(obj + 0x64) + 4)), 1);
    for (unsigned i = 0; i < 4; ++i)
        ::ga2::store128(word282(obj + 0x64) + 0x10 + 16 * i, ::ga2::load128(matrix.addr + 16 * i));
    if (static_cast<int32_t>(word282(word282(sys282) + status282)) > 0)
        put282(obj + 0x3c, word282(obj + 0x3c) | 1);
    (void)Game_CreateVoiceObject_C01866(p282(0x67), matrix.addr + 0xc0, p282(obj));
    return p282(obj);
}

// orig zettai 0x1b2568, mugen-2 0x1b4008; cluster C07070
gptr<void> Game_CreateRotatedModels_C07070(gptr<void> matrix)
{
    ::ga2::GuestFrame f(0x60);
    w114::save(f, 0x20, w114::kS0 + 0);
    w114::save(f, 0x28, w114::kS0 + 1);
    w114::save(f, 0x30, w114::kS0 + 2);
    w114::save(f, 0x38, w114::kS0 + 3);
    w114::save(f, 0x40, w114::kS0 + 4);
    w114::save(f, 0x48, w114::kRa);
    store<float>(f.addr() + 0x50, ::ga2::g_env.ctx->f[20]);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t h = 0x1b2010, d = 0x1b24e0;
#else
    constexpr uint32_t h = 0x1b3ab0, d = 0x1b3f80;
#endif
    uint32_t obj = base282(0x82, h, d), rec = word282(obj + 0x60);
    uint32_t part = obj + 0x60;
#if GA2_DISC_IS(ZETTAI)
    put282(rec + 0x20, 0x1b2118);
#else
    put282(rec + 0x20, 0x1b3bb8);
#endif
    put282(rec + 0x24, obj);
    store<float>(part + 0x50, load<float>(matrix.addr + 0x30));
    store<float>(part + 0x54, load<float>(matrix.addr + 0x34));
    store<float>(part + 0x58, load<float>(matrix.addr + 0x38));
    namespace vu = ::ga2::vu0;
    auto zero = vu::sub<vu::XYZW>(vu::reg(4), vu::reg(0), vu::reg(0));
    auto id = vu::add<vu::W>(zero, zero, vu::reg(0));
    auto i5 = vu::mr32<vu::XYZW>(vu::reg(5), id);
    auto i6 = vu::mr32<vu::XYZW>(vu::reg(6), i5);
    auto i7 = vu::mr32<vu::XYZW>(vu::reg(7), i6);
    uint32_t dest = obj + 0x70;
    vu::sqc2(dest + 48, id);
    vu::sqc2(dest + 32, i5);
    vu::sqc2(dest + 16, i6);
    vu::sqc2(dest, i7);
    vu::set(4, id);
    vu::set(5, i5);
    vu::set(6, i6);
    vu::set(7, i7);
    store<float>(f.addr(), load<float>(matrix.addr + 16));
    store<float>(f.addr() + 4, load<float>(matrix.addr + 20));
    store<float>(f.addr() + 8, load<float>(matrix.addr + 24));
    Axl_QuatIdentity(gptr<float>(f.addr() + 0x10));
    Axl_AxisAngleToQuat(gptr<float>(f.addr() + 0x10), gptr<float>(f.addr()), ::ga2::floatFromBits(0x40490fdau));
    Axl_QuatToMatrix(gptr<float>(dest), gptr<float>(f.addr() + 0x10));
    auto a = vu::lqc2(matrix.addr), b = vu::lqc2(matrix.addr + 16), c = vu::lqc2(matrix.addr + 32),
         dd = vu::lqc2(matrix.addr + 48);
    for (unsigned off = 0; off < 64; off += 16)
    {
        auto v = vu::lqc2(dest + off);
        auto acc = vu::mula<vu::XYZW>(a, a, vu::bc<0>(v));
        acc = vu::madda<vu::XYZW>(acc, b, vu::bc<1>(v));
        acc = vu::madda<vu::XYZW>(acc, c, vu::bc<2>(v));
        vu::sqc2(dest + off, vu::madd<vu::XYZW>(v, acc, dd, vu::bc<3>(v)));
    }
    store<float>(part + 0x40, 0.f);
    arm282(obj);
    store<float>(part + 0x44, 0.f);
    store<float>(part + 0x48, 0.f);
    uint32_t desc = word282(word282(sys282) + 0x5b4);
    setup282(obj, clone282(word282(desc + 0x98)), 0.f);
    desc = word282(word282(sys282) + 0x5b4);
    uint32_t model = clone282(word282(desc + 0x9c));
    put282(obj + 0x68, model);
    Axl_SetFloat_4(p282(word282(model + 4)), 0.f);
    Axl_SetWord_0(p282(word282(word282(obj + 0x68) + 4)), 1);
    Game_UpdateModelVoice_C06833(p282(0x44), obj + 0xb0);
    return p282(obj);
}
#endif
GA2_END_DISC_NS
