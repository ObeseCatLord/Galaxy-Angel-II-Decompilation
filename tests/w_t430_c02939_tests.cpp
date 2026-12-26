#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t1.h"
#include "ga2/data_addr_n1.h"
#include "ga2/bits.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_a.h"

#include <cmath>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t entry[]{0x1BE5F0u, 0x1C1D80u, 0x1C0090u, 0x1C9380u, 0x1C2918u};
constexpr uint32_t self = 0x900000u, state = 0x910000u, angle = 0x920000u, game = 0x930000u;
constexpr uint32_t angleBits = 0x3FA78D35u;
constexpr uint32_t cameraStateGlobalByDisc[]{0x2D3BE8u, 0x2F01E8u, 0x2D56E8u, 0x2FE2E8u, 0x2F12A8u};

void camera(bool guest, bool alreadySet, float x, float y, float z, uint32_t width)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#else
    // clearArena also clears the fdlibm tables. Use the same coefficients as
    // the standalone atanf and kernel_tanf tests when no disc image is loaded.
    static const float atanhi[4] = {4.6364760399e-01f, 7.8539812565e-01f, 9.8279368877e-01f, 1.5707962513e+00f};
    static const float atanlo[4] = {5.0121582440e-09f, 3.7748947079e-08f, 3.4473217170e-08f, 7.5497894159e-08f};
    static const float aT[11] = {3.3333334327e-01f, -2.0000000298e-01f, 1.4285714924e-01f, -1.1111110449e-01f, 9.0908870101e-02f, -7.6918758452e-02f,
                                 6.6610731184e-02f, -5.8335702866e-02f, 4.9768779427e-02f, -3.6531571299e-02f, 1.6285819933e-02f};
    std::memcpy(mem(kData_AtanTable), atanhi, 16);
    std::memcpy(mem(kData_AtanTable + 0x10), atanlo, 16);
    std::memcpy(mem(kData_AtanTable + 0x20), aT, 44);
    const uint32_t kTanTTab[13] = {0x3eaaaaabu, 0x3e088889u, 0x3d5d0dd1u, 0x3cb327a3u, 0x3c11371eu, 0x3b6b6916u, 0x3abede47u, 0x3a1a26c7u, 0x398137b8u, 0x38a3f445u, 0x3895c07au, 0xb79bae5eu, 0x37d95384u};
    std::memcpy(mem(kData_TanT), kTanTTab, sizeof kTanTTab);
#endif
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    put32(self + 0x160u, 0xFFFFFFFFu); // Both per-disc placement callees return at their negative-index branch.
    put32(state + 0x10u, angle);
    put32(angle, alreadySet ? angleBits : 0u);
    put32(angle + 0x1Cu, static_cast<uint32_t>(-2));
    put32(cameraStateGlobalByDisc[GA2_DISC], state);
    put32(kData_GamePtr_2cca6c, game);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    put32(game + 0x448u, 0u);
#elif GA2_DISC_IS(EIGOU_1)
    put32(game + 0x4F0u, 0u);
#else
    put32(game + 0x450u, 0u);
#endif
    put32(self, floatBitsOf(0.f));
    put32(self + 4u, floatBitsOf(0.f));
    put32(self + 8u, floatBitsOf(0.f));
    put32(self + 0x150u, floatBitsOf(x));
    put32(self + 0x154u, floatBitsOf(y));
    put32(self + 0x158u, floatBitsOf(z));
    put32(self + 0x15Cu, floatBitsOf(1.f));
    const uint32_t axlMember = kData_AxlBss - 0x2460u;
    put32(axlMember + 0x1Cu, width);

    env.prepare();
    invoke<&C02939>(env, guest, entry[GA2_DISC], gptr<void>(self), 0.375f);

    GA2T_CHECK(get32(angle) == angleBits);
    const float expectedAspect = (static_cast<float>(width) * 0.5f) / std::tan(::ga2::floatFromBits(angleBits) * 0.5f);
    const float gotAspect = floatOf(get32(angle + 0x1Cu));
    if (!alreadySet)
        GA2T_CHECK(std::fabs(gotAspect - expectedAspect) <= expectedAspect * 0.000001f);
    else
        GA2T_CHECK(get32(angle + 0x1Cu) == static_cast<uint32_t>(-2));
    const float expectedYaw = y == 0.f ? 0.f : -0.7853982f;
    GA2T_CHECK(std::fabs(floatOf(get32(self + 0x10u)) - expectedYaw) < 0.0002f);
    if (x == z && y == 0.f)
        GA2T_CHECK(std::fabs(floatOf(get32(self + 0x14u)) - 0.7853982f) < 0.0002f);
    else
        GA2T_CHECK(get32(self + 0x14u) == 0u);
    GA2T_CHECK(get32(self + 0x18u) == 0u);
    GA2T_CHECK(env.preserved());
}
}

int runW430C02939()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        camera(guest, false, 1.f, 0.f, 1.f, 641u);
        camera(guest, false, 1.f, 0.f, 1.f, 0x80000001u);
        camera(guest, true, 0.f, 1.f, 1.f, 640u);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW430C02939);
}
GA2_END_DISC_NS
