#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t30.h"
#include "ga2/data_addr_wave_t71.h"
#include "ga2/data_addr_wave_t425.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t selected = 0x5fc, enabled = 0xb90, command = 0x4f0, slot = 0x48;
constexpr uint32_t state = 0x354, pending = 0x35c, target = 0x360, hold = 0x398;
constexpr uint32_t rangeMode = 0x3a4, list = 0x3c0, aim = 0x720, animator = 0x764;
constexpr uint32_t animation = 0xb50, radius = 0x968, current = 0x224, limit = 0x228;
constexpr uint32_t randomize = 0x238;
#else
constexpr uint32_t selected = 0x554, enabled = 0xa84, command = 0x450, slot = 0x40;
constexpr uint32_t state = 0x334, pending = 0x33c, target = 0x340, hold = 0x378;
constexpr uint32_t rangeMode = 0x384, list = 0x390, aim = 0x648, animator = 0x684;
constexpr uint32_t animation = 0xa50, radius = 0x860, current = 0x218, limit = 0x21c;
constexpr uint32_t randomize = 0x22c;
#endif

bool validTarget1957(uint32_t p)
{
    if (!p) return false;
#if GA2_DISC_IS(EIGOU_1)
    return load<uint32_t>(p + 0x184) && load<uint32_t>(p + 0x3ec) && load<int32_t>(p + 0x208) > 0;
#else
    return load<uint32_t>(p + 0x3bc) && load<int32_t>(p + 0x204) > 0;
#endif
}

gptr<void> adjusted1957(uint32_t object, uint32_t entry)
{
    return gptr<void>(object + static_cast<int32_t>(load<int16_t>(entry)));
}

void setAnimation1957(uint32_t s, uint32_t value)
{
    const uint32_t object = load<uint32_t>(s + animator);
    store<uint32_t>(s + animation, value);
    const uint32_t entry = load<uint32_t>(object) + 0x28;
    ::ga2::call<void(gptr<void>, uint32_t, gptr<void>)>(
        load<uint32_t>(entry + 4), adjusted1957(object, entry), value, gptr<void>(object));
}

struct Restore1957 {
    uint32_t sp;
    ~Restore1957()
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->f[21] = load<float>(sp + 0x30);
        ctx->f[20] = load<float>(sp + 0x28);
    }
};
}

// orig mugen-1 0x17daa0, eigou-1 0x1818c0, eigou-2 0x17e5c0; cluster C01957
// CUnitCrest vtable slot 12 (14 on eigou-1). Update target, animation, effects and aim.
void CUnitCrest_vfn_12(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame, 8, 17);
    auto *ctx = ::ga2::g_env.ctx;
    store<float>(frame.addr() + 0x30, ctx->f[21]);
    w114::save(frame, 0, 16);
    w114::save(frame, 0x10, 18);
    w114::save(frame, 0x18, 19);
    w114::save(frame, 0x20, 31);
    store<float>(frame.addr() + 0x28, ctx->f[20]);
    Restore1957 restore{frame.addr()};

    const uint32_t s = self.addr;
    const uint32_t game = load<uint32_t>(kData_Holder_t71);
    const bool selectedUnit = load<uint32_t>(s + 0x168) == load<uint32_t>(game + selected);
    ctx->f[21] = dt;
    if (selectedUnit && load<uint32_t>(game + enabled) && !load<uint32_t>(s + hold) &&
        (load<uint32_t>(s + 0x170) != 3 || load<uint32_t>(kData_SceneSaveLoadGlobalWord_t30)))
    {
        const uint32_t action = load<uint32_t>(game + command);
        if (action == 1 || action == 2)
        {
            const uint32_t table = load<uint32_t>(s + 8);
            store<uint32_t>(s + state, 2);
            const uint32_t entry = table + slot;
            store<uint32_t>(s + aim, 0);
            ::ga2::call<void(gptr<void>)>(load<uint32_t>(entry + 4), adjusted1957(s, entry));
            return;
        }
        if (load<int32_t>(s + aim) >= 6)
            store<uint32_t>(s + aim, 2);
    }

    uint32_t other = load<uint32_t>(s + target);
    if (!validTarget1957(other) && !load<uint32_t>(s + hold))
    {
        const uint32_t reroll = load<uint32_t>(s + randomize);
        store<uint32_t>(s + state, 0);
        store<uint32_t>(s + pending, 0);
        store<uint32_t>(s + aim, 0);
        store<uint32_t>(s + target, s);
        store<uint32_t>(s + (GA2_DISC_IS(EIGOU_1) ? 0x240u : 0x234u), 0);
        if (reroll) Game_RandomizeFloatPair(self);
        return;
    }
    if (!validTarget1957(other)) return;

    const float scale = Game_GetFloatByState16C(gptr<void>(other));
    other = load<uint32_t>(s + target);
    vu::set(4, vu::lqc2(s + 0x190));
    vu::set(5, vu::lqc2(other + 0x190));
    vu::set(5, vu::sub<vu::XYZ>(vu::reg(5), vu::reg(4), vu::reg(5)));
    vu::set(5, vu::mul<vu::XYZ>(vu::reg(5), vu::reg(5), vu::reg(5)));
    vu::set(5, vu::add<vu::X>(vu::reg(5), vu::reg(5), vu::bc<vu::y>(vu::reg(5))));
    vu::set(5, vu::add<vu::X>(vu::reg(5), vu::reg(5), vu::bc<vu::z>(vu::reg(5))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5))));
    const float size = load<float>(other + radius);
    const uint32_t mode = load<uint32_t>(s + rangeMode);
    const float offset = scale * size;
#if GA2_DISC_IS(EIGOU_1)
    const float threshold = load<float>(kData_CrestThreshold_t425);
#endif
    const float distance = vu::q() - offset;
    ctx->f[20] = distance;
    if (!mode)
    {
        uint32_t phase = load<uint32_t>(s + animation);
#if !GA2_DISC_IS(EIGOU_1)
        // On mugen-1 and eigou-2 the threshold is local to the crest.
        const float threshold = phase == 0 ? load<float>(s + 0x3a0) : 0.0f;
#endif
        if (phase == 0 && distance <= threshold)
        {
            setAnimation1957(s, 1);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b), s + 0x190, self);
            phase = load<uint32_t>(s + animation);
        }
        if (phase == 1)
        {
            const uint32_t object = load<uint32_t>(s + animator);
            const uint32_t entry = load<uint32_t>(object) + 0x38;
            const uint64_t result = ::ga2::call<uint64_t(gptr<void>, gptr<void>)>(
                load<uint32_t>(entry + 4), adjusted1957(object, entry), gptr<void>(object));
            if (result != 1)
            {
                setAnimation1957(s, 2);
                Game_QueueTreesOfKind9D_C01878(s);
            }
        }
    }

    const bool process = load<uint32_t>(s + 0x170) != 3 || load<uint32_t>(kData_SceneSaveLoadGlobalWord_t30);
    const bool effects = process && load<uint32_t>(s + animation) == 2;
    int32_t upper = load<int32_t>(s + limit);
    if (effects && !load<uint32_t>(s + hold) && upper >= load<int32_t>(s + current))
    {
        // The first type 3 is a required marker, possibly at the end pointer.
        uint32_t cursor = load<uint32_t>(s + list + 4);
        uint32_t descriptor = load<uint32_t>(cursor);
        while (load<uint32_t>(descriptor) != 3)
        {
            cursor += 4;
            descriptor = load<uint32_t>(cursor);
        }
        if (cursor != load<uint32_t>(s + list + 8))
        {
            do {
                cursor += 4;
                C01926(dt, distance, gptr<void>(descriptor), self);
                if (cursor == load<uint32_t>(s + list + 8)) break;
                descriptor = load<uint32_t>(cursor);
            } while (true);
            upper = load<int32_t>(s + limit);
        }
    }

    const int32_t lower = load<int32_t>(s + current);
    if (upper < lower && !load<uint32_t>(s + hold))
    {
        if (load<uint32_t>(s + 0x170) == 3 && !load<uint32_t>(kData_SceneSaveLoadGlobalWord_t30))
        {
            const uint32_t reroll = load<uint32_t>(s + randomize);
            store<uint32_t>(s + state, 0);
            store<uint32_t>(s + pending, 0);
            if (reroll) Game_RandomizeFloatPair(self);
            return;
        }
        if (validTarget1957(load<uint32_t>(s + target)))
        {
            store<uint32_t>(s + pending, 0);
            store<uint32_t>(s + state, 2);
            return;
        }
    }

    if (load<uint32_t>(s + rangeMode) == 1)
    {
        const int32_t value = load<int32_t>(s + aim);
        const uint32_t last = load<uint32_t>(s + list + 8) - 4;
        if (value < 3)
            store<uint32_t>(s + aim, distance <= load<float>(load<uint32_t>(last) + 0x18) ? 4 : 3);
        Game_UnitAimUpdate_C01955(self, dt, distance);
        return;
    }
    const uint32_t kind = load<uint32_t>(s + 0x170);
    if ((kind == 3 || kind == 0xe) && !load<uint32_t>(kData_SceneSaveLoadGlobalWord_t30))
    {
        if (upper >= lower && load<uint32_t>(s + pending) == 2)
            store<uint32_t>(s + state, 2);
        return;
    }
    Game_UnitAimUpdate_C01955(self, dt, distance);
}
#endif
GA2_END_DISC_NS
