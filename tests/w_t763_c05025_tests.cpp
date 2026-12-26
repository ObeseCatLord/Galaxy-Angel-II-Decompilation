#include "ga2gen.h"
#include "w_t752_diagnostics.h"
#include "ga2/data_addr_wave_t194.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x2440b8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x25dcb8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x245b68u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x26a9c0u;
#else
constexpr uint32_t kEntry = 0x25ed28u;
#endif
constexpr uint32_t kMode[5] = {
    0x002cfa28u, 0x002ec028u, 0x002d1528u, 0x002fa128u, 0x002ed0e8u,
};
constexpr uint32_t kClear[5] = {
    0x002cfa1cu, 0x002ec01cu, 0x002d151cu, 0x002fa11cu, 0x002ed0dcu,
};
constexpr uint32_t kError[5] = {
    0x002cfa20u, 0x002ec020u, 0x002d1520u, 0x002fa120u, 0x002ed0e0u,
};
constexpr uint32_t kMpeg[5] = {
    0x002cfa30u, 0x002ec030u, 0x002d1530u, 0x002fa130u, 0x002ed0f0u,
};
constexpr uint32_t kDecoder = 0x00a01000u;

void seed(uint32_t mode)
{
    const uint32_t state = kMode[GA2_DISC];
    std::memset(mem(state), 0, 0x220u);
    std::memset(mem(kDecoder), 0, 0x900u);
    put32(kMode[GA2_DISC], mode);
    put32(kClear[GA2_DISC], 0x76543210u);
    put32(kError[GA2_DISC], 0x12345678u);

    // C05023/t761 state and real MPEG abort fixture.
    put32(state + 0x19cu, 0u);
    put32(state + 0x1b0u, 0u);
    put32(state + 0x58u, 0u);
    put32(state + 0x1c4u, 0x120u);
    put32(state + 0x1c8u, 0x30u);
    put32(state + 0x08u + 0x40u, kDecoder);
    put32(state + 0x118u, 0u);

    // C05024/t762 state uses the same request fields and its own mpeg global.
    put32(kMpeg[GA2_DISC] + 0x40u, kDecoder);
    put32(kDecoder + 0x878u, 1u);
    for (uint32_t core = 0; core < 2u; ++core) {
        put32(kData_Word_SpuFlagA_t194 + 4u * core, 0u);
        put32(kData_Word_SpuFlagB_t194 + 4u * core, 0u);
    }
}

void exercise(bool guest, uint32_t mode)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    tests::MpegDiagnostics752 diagnostics(env.scope.runtime);
    seed(mode);

    const uint32_t sp = get(env.ctx, 29u);
    const int32_t result = static_cast<int32_t>(invoke<&C05025>(env, guest, kEntry));
    // Both real t761/t762 abort fixtures return zero through their own listing paths.
    GA2T_CHECK(result == 0);
    GA2T_CHECK(load<uint32_t>(kClear[GA2_DISC]) == 0u);
    GA2T_CHECK(load<uint32_t>(kMode[GA2_DISC]) == mode);

    if (mode == 1u) {
        GA2T_CHECK(load<uint32_t>(kError[GA2_DISC]) == 0xffffff9du); // t761 C05023 stores -99 when +0x1b0 is zero
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xc4u) == 1u);
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xecu) == 0x20000000u);
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xf8u) == 0x36u);
    } else if (mode == 2u) {
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xc4u) == 1u);
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xecu) == 0x20000000u);
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xf8u) == 0x36u);
    } else {
        GA2T_CHECK(load<uint32_t>(kError[GA2_DISC]) == 0x12345678u);
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xecu) == 0u);
        GA2T_CHECK(load<uint32_t>(kDecoder + 0xf8u) == 0u);
    }
    GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
}
}

int runW763C05025()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        exercise(guest, 1u);
        exercise(guest, 2u);
        exercise(guest, 0u);
        exercise(guest, 3u);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW763C05025);
}
GA2_END_DISC_NS
