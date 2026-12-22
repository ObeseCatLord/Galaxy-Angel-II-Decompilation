// t198: the Mugen and Eigou version of the model set effect (see C07064 in w_t198_effects.cpp).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "game/w_t198_effects.h"
#include "ga2/fpu.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using namespace w198fx;

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
namespace
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kHandler3134 = 0x001d82a8u, kTick3134 = 0x001d9198u, kDraw3134 = 0x001d8e18u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kHandler3134 = 0x001dfb78u, kTick3134 = 0x001e0a88u, kDraw3134 = 0x001e0708u;
#else
    constexpr uint32_t kHandler3134 = 0x001d8e40u, kTick3134 = 0x001d9d30u, kDraw3134 = 0x001d99b0u;
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTable = 0x728u, kPools = 0x734u, kMatrix = 0x870u, kBudget = 0x21cu, kClear = 0x228u,
                       kRate = 0x2e0u, kState = 0x398u, kGameTick = 0x4f0u;
#else
    constexpr uint32_t kTable = 0x664u, kPools = 0x670u, kMatrix = 0x780u, kBudget = 0x210u, kClear = 0x21cu,
                       kRate = 0x2ccu, kState = 0x378u, kGameTick = 0x450u;
#endif

    uint32_t clone3134(uint32_t slot)
    {
        const uint32_t game = load<uint32_t>(kData_Ptr_SlgGame_t198);
        const uint32_t table = load<uint32_t>(game + kTable);
        return Common_CloneModel_C00641(gptr<void>(game + kPools), gptr<void>(load<uint32_t>(table + slot))).addr;
    }

    // a model clone kept at `at`, its frame's float +4 cleared
    void cloneCleared3134(uint32_t at, uint32_t slot)
    {
        const uint32_t model = clone3134(slot);
        const uint32_t frame = load<uint32_t>(model + 4u);
        store<uint32_t>(at, model);
        Axl_SetFloat_4(gptr<void>(frame), 0.0f);
    }
}

// orig mugen-1 0x001d9248, eigou-1 0x001e0b78, eigou-2 0x001d9de0 (not on zettai, mugen-2); cluster C03134
// Descriptive name: an effect with up to four models (+0x64 for the types 0x23f0 and 0x23f1 of params +4 when `flag`,
// +0x68, +0x6c and +0x70 always), placed by the matrix at params +8. Takes params word +0x2c times the source's rate from
// the source's budget, sets the source's state word to 1 for type 0x23f0 (+0x124 = 1 if it was not). Frame 0x50:
// s0..s7 +0..+0x38, ra +0x40, f20 +0x48.
gptr<void> Game_NewModelSetEffect_C03134(gptr<void> source, uint32_t extra, gptr<void> params, uint64_t flag)
{
    ::ga2::GuestFrame frame(0x50u);
    for (uint32_t i = 0; i < 8u; ++i)
        w114::save(frame, 8u * i, w114::kS0 + i);
    w114::save(frame, 0x40u, w114::kRa);
    store<float>(frame.addr() + 0x48u, ::ga2::g_env.ctx->f[20]);
    const uint32_t from = source.addr, set = params.addr;

    const uint32_t obj = newEffect198(kHandler3134, kTick3134);
    const uint32_t record = load<uint32_t>(obj + 0x60u);
    store<uint32_t>(record + 0x18u, 1u);
    store<uint32_t>(record + 0x20u, kDraw3134);
    store<uint32_t>(record + 0x24u, obj);
    store<uint32_t>(record + 0x10u, 1u);
    store<uint32_t>(record + 0x14u, 0u);
    store<uint32_t>(obj + 0x84u, set);

    if (flag != 0u)
    {
        const uint32_t type = load<uint32_t>(set + 4u);
        if (type == 0x23f0u)
            store<uint32_t>(obj + 0x64u, clone3134(0x34u));
        else if (type == 0x23f1u)
            store<uint32_t>(obj + 0x64u, clone3134(0x38u));
        Axl_SetFloat_4(gptr<void>(load<uint32_t>(load<uint32_t>(obj + 0x64u) + 4u)), 0.0f);
        Axl_SetWord_0(gptr<void>(load<uint32_t>(load<uint32_t>(obj + 0x64u) + 4u)), 1u);
        copyQuads198(load<uint32_t>(obj + 0x64u) + 0x10u, from + kMatrix, 4u);
        for (uint32_t i = 0; i < 3u; ++i)
            store<uint32_t>(load<uint32_t>(obj + 0x64u) + 0x40u + 4u * i, load<uint32_t>(from + 0x190u + 4u * i));
    }
    else
        store<uint32_t>(obj + 0x64u, 0u);

    cloneCleared3134(obj + 0x68u, 0x40u);
    cloneCleared3134(obj + 0x6cu, 0x120u);
    const uint32_t fourth = clone3134(0x3cu);
    store<uint32_t>(obj + 0x70u, fourth);

    for (uint32_t slot = obj + 0x64u; slot <= obj + 0x70u; slot += 4u)
    {
        const uint32_t model = load<uint32_t>(slot);
        if (model != 0u)
            copyQuads198(model + 0x10u, load<uint32_t>(set + 8u), 4u);
    }
    const uint32_t place = load<uint32_t>(set + 8u);
    for (uint32_t i = 0; i < 3u; ++i)
        store<uint32_t>(obj + 0xd0u + 4u * i, load<uint32_t>(place + 0x30u + 4u * i));
    identity198(obj + 0x90u);

    const uint32_t word = load<uint32_t>(set + 0x20u);
    store<uint32_t>(obj + 0xf4u, static_cast<uint32_t>(flag));
    store<uint32_t>(obj + 0xf0u, word);
    store<uint32_t>(from + kClear, 0u);
    store<uint32_t>(obj + 0x10cu, 0u);
    const float amount = static_cast<float>(load<int32_t>(set + 0x2cu));
    const uint32_t before = load<uint32_t>(from + kBudget);
    const float rate = load<float>(from + kRate);
    store<uint32_t>(obj + 0x7cu, extra);
    store<uint32_t>(obj + 0x78u, from);
    store<uint32_t>(obj + 0x80u, 0u);
    store<uint32_t>(from + kBudget, before - static_cast<uint32_t>(::ga2::cvtWS(amount * rate)));

    if (load<uint32_t>(set + 4u) == 0x23f0u)
    {
        const uint32_t state = load<uint32_t>(from + kState);
        store<uint32_t>(from + kState, 1u);
        if (state != 1u)
            store<uint32_t>(obj + 0x124u, 1u);
    }
    store<uint32_t>(obj + 0x104u, 1u);
    store<uint32_t>(obj + 0x108u, 0x3f5dddddu);
    store<uint32_t>(obj + 0x100u, 1u);
    store<uint32_t>(obj + 0xfcu, flag != 0u ? 0x3fd55555u : 0u);
    const uint32_t type = load<uint32_t>(set + 4u);
    store<uint32_t>(obj + 0xf8u, type == 0x23f1u && flag != 0u ? 0x3f199999u : 0u);
    store<uint32_t>(obj + 0x114u, load<uint32_t>(set + 4u) == 0x23f1u && flag == 0u ? 1u : 0u);
    store<uint32_t>(obj + 0xecu, 0u);
    store<float>(obj + 0x110u, 1.0f);
    const uint32_t tick = load<uint32_t>(load<uint32_t>(kData_Ptr_SlgGame_t198) + kGameTick);
    store<uint32_t>(obj + 0x74u, 0u);
    store<uint32_t>(obj + 0x11cu, 0u);
    store<uint32_t>(obj + 0x118u, tick);
    store<uint32_t>(obj + 0x120u, 0u);
    return gptr<void>(obj);
}
#endif
GA2_END_DISC_NS
