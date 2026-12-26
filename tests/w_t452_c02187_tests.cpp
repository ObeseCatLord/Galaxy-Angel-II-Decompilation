#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00910000u;
constexpr uint32_t kInput = 0x00911000u;
constexpr uint32_t kParams = 0x00912000u;
constexpr uint32_t kOther = 0x00913000u;
constexpr uint32_t kTransform = 0x00914000u;
constexpr uint32_t kEntry =
#if GA2_DISC_IS(MUGEN_1)
    0x0018d0f0u;
#elif GA2_DISC_IS(EIGOU_1)
    0x00192700u;
#else
    0x0018dc10u;
#endif

void prepare(Env &env, float dotX)
{
    clearArena();
    env.prepare();
    stubs().reset();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    env.ctx.vu0_q = 1.f;
    put32(kInput + 0x190u, floatBitsOf(1.f));
    put32(kInput + 0x194u, floatBitsOf(0.f));
    put32(kInput + 0x198u, floatBitsOf(0.f));
    put32(kInput + 0x19cu, floatBitsOf(1.f));
    put32(kParams + 4u, kTransform);
    put32(kParams + 0x10u, floatBitsOf(2.f));
    put32(kTransform + 0x20u, floatBitsOf(dotX));
    put32(kTransform + 0x24u, floatBitsOf(0.f));
    put32(kTransform + 0x28u, floatBitsOf(0.f));
    put32(kTransform + 0x2cu, floatBitsOf(0.f));
    put32(kTransform + 0x30u, floatBitsOf(0.f));
    put32(kTransform + 0x34u, floatBitsOf(0.f));
    put32(kTransform + 0x38u, floatBitsOf(0.f));
    put32(kTransform + 0x3cu, floatBitsOf(1.f));
    put32(kOther + 8u, floatBitsOf(0.f));
    put32(kOther + 0x0cu, floatBitsOf(0.75f));
    put32(kOther + 0x10u, floatBitsOf(3.f));
    put32(kOther + 0x14u, floatBitsOf(1.f));
}

void inRange(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env, 1.f);
    (void)invoke<&C02187_W100>(env, guest, kEntry, gptr<void>(kSelf), gptr<void>(kInput),
                               gptr<void>(kParams), gptr<void>(kOther), 2.f, 0.5f);
    GA2T_CHECK(get32(kParams + 0x10u) == floatBitsOf(1.5f));
    GA2T_CHECK(env.preserved()); // f20/f21, saved registers, sp and ra
    GA2T_CHECK(stubs().seen.empty());
}

void facingReject(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env, 0.f);
    (void)invoke<&C02187_W100>(env, guest, kEntry, gptr<void>(kSelf), gptr<void>(kInput),
                               gptr<void>(kParams), gptr<void>(kOther), 2.f, 0.5f);
    GA2T_CHECK(get32(kParams + 0x10u) == floatBitsOf(2.f));
    GA2T_CHECK(env.preserved());
}

void rangeReject(bool guest)
{
    Env env;
    if (!env.ok) return;
    prepare(env, 1.f);
    (void)invoke<&C02187_W100>(env, guest, kEntry, gptr<void>(kSelf), gptr<void>(kInput),
                               gptr<void>(kParams), gptr<void>(kOther), 4.f, 0.5f);
    GA2T_CHECK(get32(kParams + 0x10u) == floatBitsOf(2.f));
    GA2T_CHECK(env.preserved());
}
}

int runW452C02187()
{
    const int before = ::ga2test::counters().failures;
    inRange(false);
    inRange(true);
    facingReject(false);
    facingReject(true);
    rangeReject(false);
    rangeReject(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW452C02187);
}
#endif
GA2_END_DISC_NS
