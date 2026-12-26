#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

uint32_t sceneSlot6885()
{
#if GA2_DISC_IS(ZETTAI)
    return 0x2cca6cu;
#else
    return 0x2ce58cu;
#endif
}

void clearTransition6885(uint32_t self, uint32_t fallback)
{
    store<uint32_t>(self + 0x2f4u, 0u);
    store<uint32_t>(self + 0x2f8u, 0u);
    store<uint32_t>(self + 0x5ecu, 0u);
    store<uint32_t>(self + 0x2fcu, self);
    if (fallback != 0u)
        Game_RandomizeFloatPair(gptr<void>(self));
}

struct RestoreF20_6885
{
    uint32_t sp;
    R5900Context *ctx;
    ~RestoreF20_6885() { ctx->f[20] = load<float>(sp + 0x20u); }
};
}

// orig zettai 0x17e330, mugen-2 0x17fdd0; cluster C06885
// Dispatch the unit's tactical mode, resolve or clear its target, and preserve the guest frame.
void CUnit_vfn_4_C06885(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, 16u);
    w114::save(frame, 0x18u, 31u);
    store<float>(frame.addr() + 0x20u, ::ga2::g_env.ctx->f[20]);
    auto *ctx = ::ga2::g_env.ctx;
    ctx->f[20] = dt;
    RestoreF20_6885 restore{frame.addr(), ctx};

    const uint32_t unit = self.addr;
    if (load<uint32_t>(unit + 0x2f0u) != 1u)
        return;

    const uint32_t mode = load<uint32_t>(unit + 0x2f4u);
    if (mode >= 0xcu)
        return;
    if (mode == 0u) {
        Game_SelectNearbyUnit_C06887(self, dt);
        return;
    }
    if (mode == 1u) {
        Game_UpdateBoundarySteering_C06888(self, dt);
        return;
    }

    const uint32_t target = load<uint32_t>(unit + 0x2fcu);
    if (mode == 2u) {
        if (target != 0u && load<uint32_t>(target + 0x364u) != 0u &&
            load<uint32_t>(target + 0x1d0u) != 0u) {
            Game_UpdateRangeEmitters_C06897(dt, self);
            const uint32_t entry = load<uint32_t>(unit + 8u) + 0x28u;
            const int32_t adjustment = load<int16_t>(entry);
            ::ga2::call<void(gptr<void>, float)>(load<uint32_t>(entry + 4u),
                gptr<void>(unit + static_cast<uint32_t>(adjustment)), dt);
            return;
        }
        clearTransition6885(unit, load<uint32_t>(unit + 0x1f4u));
        return;
    }
    if (mode == 3u) {
        if (target != 0u && load<uint32_t>(target + 0x364u) != 0u) {
            store<uint32_t>(unit + 0x2f4u, 2u);
            (void)Game_CallResolveTransitionIfNoCrossing_C01699(
                gptr<void>(load<uint32_t>(sceneSlot6885())), gptr<float>(frame.addr()),
                gptr<float>(unit + 0x180u), gptr<float>(target + 0x180u));
            Game_TrackTargetDirection_C06891(self, gptr<float>(frame.addr()), dt);
            return;
        }
        clearTransition6885(unit, load<uint32_t>(unit + 0x1f4u));
    }
}
#endif
GA2_END_DISC_NS
