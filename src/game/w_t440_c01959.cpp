#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace vu = ::ga2::vu0;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kActive = 0x300, kTarget = 0x2fc, kTargetValid = 0x364, kHp = 0x1d0;
constexpr uint32_t kPhase = 0x970, kTimer = 0x34c, kScale = 0x7f0, kAnimator = 0x624;
constexpr uint32_t kResetFlag = 0x1f4, kGameSlot = 0x002cca6c, kResetA = 0x2f4, kResetB = 0x2f8;
constexpr uint32_t kResetC = 0x5ec, kResetPtrA = 0x300, kResetPtrB = 0x2fc, kResetTail = 0x1fc, kResetTail2 = 0x304;
constexpr uint32_t kFinalSlot = 0x40;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kActive = 0x344, kTarget = 0x340, kTargetValid = 0x3bc, kHp = 0x204;
constexpr uint32_t kPhase = 0xa50, kTimer = 0x3a0, kScale = 0x860, kAnimator = 0x684;
constexpr uint32_t kResetFlag = 0x22c, kResetA = 0x334, kResetB = 0x33c;
constexpr uint32_t kResetC = 0x648, kResetPtrA = 0x344, kResetPtrB = 0x340, kResetTail = 0x234, kResetTail2 = 0x348;
constexpr uint32_t kFinalSlot = 0x40;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kActive = 0x300, kTarget = 0x2fc, kTargetValid = 0x364, kHp = 0x1d0;
constexpr uint32_t kPhase = 0x970, kTimer = 0x34c, kScale = 0x7f0, kAnimator = 0x624;
constexpr uint32_t kResetFlag = 0x1f4, kGameSlot = 0x002ce58c, kResetA = 0x2f4, kResetB = 0x2f8;
constexpr uint32_t kResetC = 0x5ec, kResetPtrA = 0x300, kResetPtrB = 0x2fc, kResetTail = 0x1fc, kResetTail2 = 0x304;
constexpr uint32_t kFinalSlot = 0x40;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kActive = 0x364, kTarget = 0x360, kTargetValid = 0x184, kHp = 0x208;
constexpr uint32_t kPhase = 0xb50, kTimer = 0x3d0, kScale = 0x968, kAnimator = 0x764;
constexpr uint32_t kResetFlag = 0x238, kResetA = 0x354, kResetB = 0x35c;
constexpr uint32_t kResetC = 0x720, kResetPtrA = 0x364, kResetPtrB = 0x360, kResetTail = 0x240, kResetTail2 = 0x36c;
constexpr uint32_t kFinalSlot = 0x48;
#else
constexpr uint32_t kActive = 0x344, kTarget = 0x340, kTargetValid = 0x3bc, kHp = 0x204;
constexpr uint32_t kPhase = 0xa50, kTimer = 0x3a0, kScale = 0x860, kAnimator = 0x684;
constexpr uint32_t kResetFlag = 0x22c, kResetA = 0x334, kResetB = 0x33c;
constexpr uint32_t kResetC = 0x648, kResetPtrA = 0x344, kResetPtrB = 0x340, kResetTail = 0x234, kResetTail2 = 0x348;
constexpr uint32_t kFinalSlot = 0x40;
#endif

uint64_t callAdjusted1959(uint32_t object, uint32_t slot, uint64_t value, bool withValue)
{
    const uint32_t table = load<uint32_t>(object);
    const uint32_t entry = table + slot;
    const int16_t adjustment = load<int16_t>(entry);
    const uint32_t function = load<uint32_t>(entry + 4u);
    const gptr<void> adjusted(object + static_cast<uint32_t>(static_cast<int32_t>(adjustment)));
    if (withValue)
        return ::ga2::call<uint64_t(gptr<void>, uint64_t, gptr<void>)>(function, adjusted, value, gptr<void>(object));
    return ::ga2::call<uint64_t(gptr<void>, gptr<void>)>(function, adjusted, gptr<void>(object));
}

uint64_t callObjectSlot1959(uint32_t object, uint32_t slot, float dt)
{
    const uint32_t entry = load<uint32_t>(object + 8u) + slot;
    const int16_t adjustment = load<int16_t>(entry);
    const uint32_t function = load<uint32_t>(entry + 4u);
    return ::ga2::call<uint64_t(gptr<void>, float)>(function,
        gptr<void>(object + static_cast<uint32_t>(static_cast<int32_t>(adjustment))), dt);
}

void setAnimation1959(uint32_t self, uint64_t phase)
{
    store<uint32_t>(self + kPhase, static_cast<uint32_t>(phase));
    const uint32_t object = load<uint32_t>(self + kAnimator);
    (void)callAdjusted1959(object, 0x28u, phase, true);
}

void reset1959(gptr<void> self, uint32_t savedFlag)
{
    const uint32_t s = self.addr;
    store<uint32_t>(s + kResetA, 0);
    store<uint32_t>(s + kResetB, 0);
    store<uint32_t>(s + kResetC, 0);
    store<uint32_t>(s + kResetPtrA, s);
    store<uint32_t>(s + kResetPtrB, s);
    store<uint32_t>(s + kResetTail, 0);
    if (savedFlag == 0u)
        store<uint32_t>(s + kResetTail2, 0);
    if (savedFlag != 0u)
        Game_RandomizeFloatPair(self);
}
}

// orig zettai 0x1734d0, mugen-1 0x17e0c8, mugen-2 0x174f70, eigou-1 0x181f28, eigou-2 0x17ebe8; cluster C01959
// Update a crest unit's proximity animation and perform its disc-specific continuation dispatch.
void CUnitCrest_vfn_10(gptr<void> self, float dt)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x00u, 16u);
    w114::save(frame, 0x08u, 17u);
    w114::save(frame, 0x10u, 18u);
    w114::save(frame, 0x18u, 31u);
    const uint32_t s = self.addr;
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::store<float>(frame.addr() + 0x20u, ctx->f[20]);
    struct Restore1959 { uint32_t sp; ~Restore1959() { ::ga2::g_env.ctx->f[20] = ::ga2::load<float>(sp + 0x20u); } } restore{frame.addr()};
    ctx->f[20] = dt;

    const uint32_t active = load<uint32_t>(s + kActive);
    bool valid = active != 0u && load<uint32_t>(active + kTargetValid) != 0u;
#if GA2_DISC_IS(EIGOU_1)
    valid = valid && load<uint32_t>(active + 0x3ecu) != 0u;
#endif
    valid = valid && load<int32_t>(active + kHp) > 0;
    const uint32_t resetFlag = load<uint32_t>(s + kResetFlag);
    if (!valid) {
        reset1959(self, resetFlag);
        return;
    }

    const uint32_t target = load<uint32_t>(s + kTarget);
    const uint32_t selfPosition = s +
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        0x180u;
#else
        0x190u;
#endif
    const uint32_t targetPosition = target +
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        0x180u;
#else
        0x190u;
#endif
    const float scale =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        Game_GetFloatByRange168(gptr<void>(target));
#else
        Game_GetFloatByState16C(gptr<void>(target));
#endif
    uint32_t phase = load<uint32_t>(s + kPhase);
    vu::set(4u, vu::lqc2(selfPosition));
    vu::set(5u, vu::lqc2(targetPosition));
    vu::set(5u, vu::sub<vu::XYZ>(vu::reg(5u), vu::reg(4u), vu::reg(5u)));
    vu::set(5u, vu::mul<vu::XYZ>(vu::reg(5u), vu::reg(5u), vu::reg(5u)));
    vu::set(5u, vu::add<vu::X>(vu::reg(5u), vu::reg(5u), vu::bc<vu::y>(vu::reg(5u))));
    vu::set(5u, vu::add<vu::X>(vu::reg(5u), vu::reg(5u), vu::bc<vu::z>(vu::reg(5u))));
    vu::setQ(vu::sqrt(vu::lane<vu::x>(vu::reg(5u))));
    const float distance = vu::q() - scale * load<float>(target + kScale);

    if (phase == 0u && distance <= load<float>(s + kTimer)) {
        store<uint32_t>(s + kPhase, 1u);
        (void)callAdjusted1959(load<uint32_t>(s + kAnimator), 0x28u, 1u, true);
        (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1bu), static_cast<uint64_t>(selfPosition), self);
        phase = load<uint32_t>(s + kPhase);
    }
    if (phase == 1u) {
        const uint32_t animator = load<uint32_t>(s + kAnimator);
        if (callAdjusted1959(animator, 0x38u, 0u, false) != 1u) {
            setAnimation1959(s, 2u);
            Game_QueueTreesOfKind9D_C01878(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(s))));
        }
    }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    const uint32_t game = load<uint32_t>(kGameSlot);
    if (load<uint32_t>(s + 0x168u) == load<uint32_t>(game + 0x544u)) {
        CUnitCrestPC_vfn_8(dt, self);
        return;
    }
#endif
    (void)callObjectSlot1959(s, kFinalSlot, dt);
}
GA2_END_DISC_NS
