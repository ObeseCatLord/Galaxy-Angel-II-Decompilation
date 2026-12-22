// t198: three constructors of 0x160 byte effect objects with a 0x28 byte draw record. The handler, per frame and draw
// routines they store are other functions of the program; their addresses differ per disc.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t198_effects.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using namespace w198fx;

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
namespace
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler2438 = 0x001a7f08u, kTick2438 = 0x001a7c10u, kDraw2438 = 0x001a7820u;
    constexpr uint32_t kModels2438 = 0x664u, kPools2438 = 0x670u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler2438 = 0x001ad4a8u, kTick2438 = 0x001ad1b0u, kDraw2438 = 0x001acdc0u;
    constexpr uint32_t kModels2438 = 0x728u, kPools2438 = 0x734u;
#else
    constexpr uint32_t kHandler2438 = 0x001a8a90u, kTick2438 = 0x001a8798u, kDraw2438 = 0x001a83a8u;
    constexpr uint32_t kModels2438 = 0x664u, kPools2438 = 0x670u;
#endif
}

// orig mugen-1 0x001a7c80, eigou-1 0x001ad220, eigou-2 0x001a8808 (not on zettai, mugen-2); cluster C02438
// Descriptive name: a scaled model effect. Null unless the pools have 100 and 200 free entries (+0xc, +0x24). Copies the
// quadword at `position` to +0x70, draws the scale +0x80 from [min, max] with the global random generator, keeps `value`
// at +0x84 and clones model `index` of the game's table to +0x64. Frame 0x50: s0..s6 +0..+0x30, ra +0x38, f20 +0x40,
// f21 +0x48.
gptr<void> Game_NewScaledModelEffect_C02438(gptr<float> position, int32_t index, uint32_t value, float min, float max)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 7u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x38u, w114::kRa);
    store<float>(frame.addr() + 0x40u, ::ga2::g_env.ctx->f[20]);
    store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[21]);

    const uint32_t free = load<uint32_t>(kData_Ptr_SlgGame_t198) + kPools2438;
    if (load<int32_t>(free + 0xcu) < 0x64 || load<int32_t>(free + 0x24u) < 0xc8)
        return gptr<void>(0u);
    const uint32_t obj = newEffect198(kHandler2438, kTick2438);
    uint32_t record = load<uint32_t>(obj + 0x60u);
    store<uint32_t>(record + 0x24u, obj);
    store<uint32_t>(record + 0x20u, kDraw2438);
    copyQuads198(obj + 0x70u, position.addr, 1u);

    const uint32_t random = Rng_NextGlobal();
    const float span = max - min;
    float unit;
    if (static_cast<int32_t>(random) < 0)
    {
        unit = static_cast<float>(static_cast<int32_t>((random >> 1u) | (random & 1u)));
        unit = unit + unit;
    }
    else
        unit = static_cast<float>(static_cast<int32_t>(random));
    record = load<uint32_t>(obj + 0x60u);
    const float share = unit / __builtin_bit_cast(float, 0x4f7fffffu);
    store<uint32_t>(obj + 0x84u, value);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<float>(obj + 0x80u, min + span * share);

    const uint32_t game = load<uint32_t>(kData_Ptr_SlgGame_t198);
    const uint32_t entry = load<uint32_t>(game + kModels2438) + (static_cast<uint32_t>(index) << 2u);
    const uint32_t model =
        Common_CloneModel_C00641(gptr<void>(game + kPools2438), gptr<void>(load<uint32_t>(entry))).addr;
    store<uint32_t>(obj + 0x64u, model);
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(model + 4u)), 0.0f);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(obj + 0x64u) + 4u)), 1u);
    copyQuads198(load<uint32_t>(obj + 0x64u) + 0x40u, obj + 0x70u, 1u);
    EffectModelAnimUpdate(gptr<void>(load<uint32_t>(obj + 0x64u)), 0.0f);
    Common_UpdateObjectFrames(gptr<void>(load<uint32_t>(obj + 0x64u)));
    return gptr<void>(obj);
}
#endif

namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler3034 = 0x001c58f0u, kTick3034 = 0x001c64d0u, kDraw3034 = 0x001c5c38u, kBudget3034 = 0x1dcu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler3034 = 0x001c9fa8u, kTick3034 = 0x001cab50u, kDraw3034 = 0x001ca2e8u, kBudget3034 = 0x210u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kHandler3034 = 0x001c7390u, kTick3034 = 0x001c7f70u, kDraw3034 = 0x001c76d8u, kBudget3034 = 0x1dcu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler3034 = 0x001d15f8u, kTick3034 = 0x001d21b0u, kDraw3034 = 0x001d1948u, kBudget3034 = 0x21cu;
#else
    constexpr uint32_t kHandler3034 = 0x001cab40u, kTick3034 = 0x001cb6e8u, kDraw3034 = 0x001cae80u, kBudget3034 = 0x210u;
#endif
}

// orig zettai 0x001c6280, mugen-1 0x001ca900, mugen-2 0x001c7d20, eigou-1 0x001d1f60, eigou-2 0x001cb498; cluster C03034
// Descriptive name: an effect at the matrix' translation. +0x68 gets that position, +0x74 the vector (0, 0, source word
// +0xc, 0) through the matrix plus the position, +0x80 the owner, +0x84 source word +0x18, +0x88 the matrix, +0x8c 1 and
// +0x90 a global word; source word +0x1c is taken from the owner's counter. Frame 0x60: two vectors at +0 and +0x10,
// s0..s5 +0x20..+0x48, ra +0x50, f20 +0x58.
gptr<void> Game_NewOwnedEffect_C03034(gptr<void> source, gptr<void> owner, gptr<float> matrix)
{
    ::ga2::GuestFrame frame(0x60u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 0x20u + 8u * i, w114::kS0 + i);
    w114::save(frame, 0x50u, w114::kRa);
    store<float>(frame.addr() + 0x58u, ::ga2::g_env.ctx->f[20]);
    const uint32_t a = frame.addr(), b = frame.addr() + 0x10u;

    const uint32_t obj = newEffect198(kHandler3034, kTick3034);
    const uint32_t record = load<uint32_t>(obj + 0x60u);
    const uint32_t from = source.addr, m = matrix.addr;
    const uint32_t x = load<uint32_t>(m + 0x30u), y = load<uint32_t>(m + 0x34u), z = load<uint32_t>(m + 0x38u);
    const uint32_t depth = load<uint32_t>(from + 0xcu);
    store<uint32_t>(record + 0x20u, kDraw3034);
    store<uint32_t>(record + 0x24u, obj);
    store<uint32_t>(a, x);
    store<uint32_t>(a + 4u, y);
    store<uint32_t>(a + 8u, z);
    store<float>(a + 0xcu, 1.0f);
    store<uint32_t>(b + 8u, depth);
    store<uint32_t>(b + 0xcu, 0u);
    store<uint32_t>(obj + 0x64u, from);
    store<uint32_t>(b, 0u);
    store<uint32_t>(b + 4u, 0u);

    const vu::Vec row0 = vu::lqc2(m), row1 = vu::lqc2(m + 0x10u), row2 = vu::lqc2(m + 0x20u), row3 = vu::lqc2(m + 0x30u);
    const vu::Vec in = vu::lqc2(b);
    vu::Vec acc = vu::mula<vu::XYZW>(vu::acc(), row0, vu::bc<vu::x>(in));
    acc = vu::madda<vu::XYZW>(acc, row1, vu::bc<vu::y>(in));
    acc = vu::madda<vu::XYZW>(acc, row2, vu::bc<vu::z>(in));
    const vu::Vec turned = vu::madd<vu::XYZW>(vu::reg(9), acc, row3, vu::bc<vu::w>(in));
    vu::sqc2(b, turned);
    vu::Vec sum = vu::lqc2(b);
    const vu::Vec at = vu::lqc2(a);
    sum = vu::add<vu::XYZ>(sum, sum, at);
    vu::sqc2(b, sum);
    vu::set(4, sum);
    vu::set(5, at);
    vu::set(6, row2);
    vu::set(7, row3);
    vu::set(8, in);
    vu::set(9, turned);
    vu::setAcc(acc);

    store<uint32_t>(obj + 0x8cu, 1u);
    store<uint32_t>(obj + 0x68u, load<uint32_t>(a));
    store<uint32_t>(obj + 0x88u, m);
    store<uint32_t>(obj + 0x80u, owner.addr);
    store<uint32_t>(obj + 0x6cu, load<uint32_t>(a + 4u));
    const uint32_t drawn = load<uint32_t>(obj + 0x60u);
    store<uint32_t>(obj + 0x70u, load<uint32_t>(a + 8u));
    store<uint32_t>(obj + 0x74u, load<uint32_t>(b));
    store<uint32_t>(obj + 0x78u, load<uint32_t>(b + 4u));
    store<uint32_t>(obj + 0x7cu, load<uint32_t>(b + 8u));
    store<uint32_t>(obj + 0x84u, load<uint32_t>(from + 0x18u));
    store<uint32_t>(obj + 0x90u, load<uint32_t>(kData_Word_SlgFrame_t198));
    const uint32_t cost = load<uint32_t>(from + 0x1cu);
    const uint32_t budget = owner.addr + kBudget3034;
    store<uint32_t>(budget, load<uint32_t>(budget) - cost);
    store<uint32_t>(drawn + 0x18u, 1u);
    store<uint32_t>(drawn + 0x10u, 1u);
    store<uint32_t>(drawn + 0x14u, 0u);
    return gptr<void>(obj);
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kHandler7064 = 0x001b0e88u, kTick7064 = 0x001b1b30u, kDraw7064 = 0x001b1768u;
#else
    constexpr uint32_t kHandler7064 = 0x001b2928u, kTick7064 = 0x001b35d0u, kDraw7064 = 0x001b3208u;
#endif

    // the game's model table entry at `slot`, cloned from the pools at +0x5c0
    uint32_t clone7064(uint32_t slot)
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_SlgGame_t198);
        const uint32_t table = load<uint32_t>(game + 0x5b4u);
        return Common_CloneModel_C00641(gptr<void>(game + 0x5c0u), gptr<void>(load<uint32_t>(table + slot))).addr;
    }
}

// orig zettai 0x001b1bd0, mugen-2 0x001b3670 (not on mugen-1, eigou-1, eigou-2); cluster C07064
// Descriptive name: an effect with up to three models (+0x64 for the types 0x23f0 and 0x23f1 of params +4 when `flag`,
// +0x68 and +0x6c always), placed by the matrix at params +8. Takes params word +0x28 times source float +0x280 from
// source +0x1dc; sets source +0x338 for type 0x23f0; +0xf4 marks type 0x23f1 without the flag. Frame 0x40: s0..s5
// +0..+0x28, ra +0x30.
gptr<void> Game_NewModelSetEffect_C07064(gptr<void> source, gptr<void> params, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x40u);
    for (uint32_t i = 0; i < 6u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x30u, w114::kRa);
    const uint32_t from = source.addr, set = params.addr;

    const uint32_t obj = newEffect198(kHandler7064, kTick7064);
    const uint32_t record = load<uint32_t>(obj + 0x60u);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x20u, kDraw7064);
    store<uint32_t>(record + 0x24u, obj);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(obj + 0x74u, set);

    if (flag != 0u)
    {
        const uint32_t type = load<uint32_t>(set + 4u);
        if (type == 0x23f0u)
            store<uint32_t>(obj + 0x64u, clone7064(0x38u));
        else if (type == 0x23f1u)
            store<uint32_t>(obj + 0x64u, clone7064(0x3cu));
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(obj + 0x64u) + 4u)), 0.0f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(obj + 0x64u) + 4u)), 1u);
        copyQuads198(load<uint32_t>(obj + 0x64u) + 0x10u, from + 0x710u, 4u);
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint32_t>(load<uint32_t>(obj + 0x64u) + 0x40u + 4u * i, load<uint32_t>(from + 0x180u + 4u * i));
    }
    else
        store<uint32_t>(obj + 0x64u, 0u);
    store<uint32_t>(obj + 0xdcu, 0u);

    const uint32_t second = clone7064(0x48u);
    store<uint32_t>(obj + 0x68u, second);
    const float scale = flag != 0u ? 0.0f : 1.0f;
    Axl_SetFloat_4(gptr<void>(load<uint32_t>(second + 4u)), scale);
    Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(obj + 0x68u) + 4u)), flag != 0u ? 1u : 0u);
    {
        const uint32_t model = load<uint32_t>(obj + 0x68u);
        const uint32_t place = load<uint32_t>(obj + 0x74u);
        copyQuads198(model + 0x10u, load<uint32_t>(place + 8u), 4u);
    }
    const uint32_t third = clone7064(0x4cu);
    const uint32_t thirdFrame = load<uint32_t>(third + 4u);
    store<uint32_t>(obj + 0x6cu, third);
    Axl_SetFloat_4(gptr<void>(thirdFrame), 0.0f);

    for (uint32_t slot = obj + 0x68u; slot <= obj + 0x6cu; slot += 4u)
    {
        const uint32_t model = load<uint32_t>(slot);
        copyQuads198(model + 0x10u, load<uint32_t>(set + 8u), 4u);
    }
    const uint32_t place = load<uint32_t>(set + 8u);
    for (uint32_t i = 0; i < 3u; ++i)
        store<uint32_t>(obj + 0xc0u + 4u * i, load<uint32_t>(place + 0x30u + 4u * i));

    identity198(obj + 0x80u);

    const uint32_t word = load<uint32_t>(set + 0x1cu);
    store<uint32_t>(obj + 0xe4u, static_cast<uint32_t>(flag));
    store<uint32_t>(obj + 0xe0u, word);
    store<uint32_t>(from + 0x1e8u, 0u);
    store<uint32_t>(obj + 0xe8u, 0u);
    const float amount = static_cast<float>(load<int32_t>(set + 0x28u));
    store<uint32_t>(obj + 0xecu, 0u);
    store<uint32_t>(obj + 0xf0u, 0u);
    const uint32_t before = load<uint32_t>(from + 0x1dcu);
    const float rate = load<float>(from + 0x280u);
    store<uint32_t>(obj + 0x70u, from);
    store<uint32_t>(from + 0x1dcu, before - static_cast<uint32_t>(::ga2::cvtWS(amount * rate)));

    uint32_t type = load<uint32_t>(set + 4u);
    if (type == 0x23f0u)
    {
        if (load<uint32_t>(from + 0x338u) != 1u)
        {
            store<uint32_t>(from + 0x338u, 1u);
            type = load<uint32_t>(set + 4u);
        }
    }
    store<uint32_t>(obj + 0xf4u, type == 0x23f1u && flag == 0u ? 1u : 0u);
    const uint32_t tick = Game_GetWord448(gptr<void>(load<uint32_t>(kData_Ptr_SlgGame_t198)));
    store<uint32_t>(obj + 0xfcu, 0u);
    store<uint32_t>(obj + 0xf8u, tick);
    store<uint32_t>(obj + 0x100u, 0u);
    return gptr<void>(obj);
}
#endif
GA2_END_DISC_NS
