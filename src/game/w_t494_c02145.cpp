#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t targetOff = 0x364u;
constexpr uint32_t previousOff = 0x360u;
constexpr uint32_t validAOff = 0x184u;
constexpr uint32_t validBOff = 0x3ecu;
constexpr uint32_t countOff = 0x208u;
constexpr uint32_t stateOff = 0x354u;
constexpr uint32_t clearOff = 0x36cu;
constexpr uint32_t randomOff = 0x238u;
constexpr uint32_t resetOff = 0x240u;
#else
constexpr uint32_t targetOff = 0x344u;
constexpr uint32_t previousOff = 0x340u;
constexpr uint32_t validAOff = 0x3bcu;
constexpr uint32_t validBOff = 0u;
constexpr uint32_t countOff = 0x204u;
constexpr uint32_t stateOff = 0x334u;
constexpr uint32_t clearOff = 0x348u;
constexpr uint32_t randomOff = 0x22cu;
constexpr uint32_t resetOff = 0x234u;
#endif
bool validTarget(uint32_t target)
{
    if (target == 0u || load<uint32_t>(target + validAOff) == 0u)
        return false;
#if GA2_DISC_IS(EIGOU_1)
    return load<uint32_t>(target + validBOff) != 0u;
#else
    return true;
#endif
}
int64_t sx21(uint32_t value)
{
    return static_cast<int64_t>(static_cast<int32_t>(value));
}
}

// orig mugen-1 0x18cb80, eigou-1 0x18ede8, eigou-2 0x18d6a0; cluster C02145
// Update the unit emitter and virtual behavior, then retain or retarget the active unit according to its validity fields.
void CUnit_vfn_10_C02145(float dt, gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    store<float>(frame.addr() + 0x10u, ::ga2::g_env.ctx->f[20]);
    struct RestoreF20 {
        uint32_t sp;
        ~RestoreF20() { ::ga2::g_env.ctx->f[20] = load<float>(sp + 0x10u); }
    } restore{frame.addr()};
    const uint32_t p = self.addr;
    ::ga2::g_env.ctx->f[20] = dt;
    const uint32_t initialTarget = load<uint32_t>(p + targetOff);
    if (validTarget(initialTarget)) {
        C02164(dt, self);
        const uint32_t object = load<uint32_t>(p + 0x08u);
        const uint32_t slot = object + 0x28u;
        const int32_t adjust = load<int16_t>(slot);
        const uint32_t function = load<uint32_t>(slot + 4u);
        (void)::ga2::call<void(gptr<void>, float)>(function,
            gptr<void>(p + static_cast<uint32_t>(adjust)), dt);

        uint32_t candidate = load<uint32_t>(p + previousOff);
        if (validTarget(candidate) && load<int32_t>(candidate + countOff) > 0)
            return;

        // The original reloads the target field after the virtual callback before storing it as previous.
        candidate = load<uint32_t>(p + targetOff);
        store<uint32_t>(p + stateOff, 4u);
        store<uint32_t>(p + clearOff, 0u);
        store<uint32_t>(p + previousOff, candidate);
        return;
    }

    const uint32_t randomize = load<uint32_t>(p + randomOff);
    store<uint32_t>(p + stateOff, 0u);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(p + 0x35cu, 0u);
#else
    store<uint32_t>(p + 0x33cu, 0u);
#endif
    store<uint32_t>(p + targetOff, p);
    store<uint32_t>(p + previousOff, p);
    store<uint32_t>(p + resetOff, 0u);
    if (randomize != 0u)
        Game_RandomizeFloatPair(self);
}
#endif
GA2_END_DISC_NS
