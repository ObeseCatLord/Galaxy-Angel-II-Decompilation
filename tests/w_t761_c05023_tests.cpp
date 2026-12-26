#include "ga2gen.h"
#include "w_t752_diagnostics.h"
#include "ga2/data_addr_wave_t194.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kState[5] = {
    0x002cfa28u, 0x002ec028u, 0x002d1528u, 0x002fa128u, 0x002ed0e8u,
};
constexpr uint32_t kError[5] = {
    0x002cfa20u, 0x002ec020u, 0x002d1520u, 0x002fa120u, 0x002ed0e0u,
};
constexpr uint32_t kDecoder = 0x00a01000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x243e78u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x25da78u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x245928u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x26a780u;
#else
constexpr uint32_t kEntry = 0x25eae8u;
#endif

void seed(bool ringActive, uint32_t returnEnabled)
{
    const uint32_t state = kState[GA2_DISC];
    std::memset(mem(state), 0, 0x220u);
    std::memset(mem(kDecoder), 0, 0x900u);
    put32(state + 0x19cu, ringActive ? 1u : 0u);
    put32(state + 0x1b0u, returnEnabled);
    put32(state + 0x58u, 0x123u);
    put32(state + 0x5cu, 0x456u); // picture flags -> _getpic's decoder-abort branch
    put32(state + 0x1c4u, 0x120u);
    put32(state + 0x1c8u, 0x30u);
    put32(state + 0x198u, 0x55u);
    put32(state + 0x08u + 0x40u, kDecoder);
    put32(kDecoder + 0x878u, 1u);
    put32(state + 0x118u, 0u); // C05069 sees the ring's no-work state
    put32(kError[GA2_DISC], 0x76543210u);

    for (uint32_t core = 0; core < 2u; ++core) {
        put32(kData_Word_SpuFlagA_t194 + 4u * core, 0u);
        put32(kData_Word_SpuFlagB_t194 + 4u * core, 0u);
    }
}

void runError(bool guest, bool ringActive, uint32_t returnEnabled)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    tests::MpegDiagnostics752 diagnostics(e.scope.runtime);
    seed(ringActive, returnEnabled);
    const uint32_t sp = get(e.ctx, 29u);
    const uint64_t result = invoke<&C05023>(e, guest, kEntry);

    GA2T_CHECK(result == 0u);
    GA2T_CHECK(load<uint32_t>(kError[GA2_DISC]) == (returnEnabled == 0u ? 0xffffff9du : 0xffffff9cu));
    GA2T_CHECK(load<uint32_t>(kState[GA2_DISC] + 0x198u) == 0x55u);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xc4u) == 1u);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xecu) == (GA2_DISC_IS(EIGOU_1) ? 0x20000456u : 0x20000123u));
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xf8u) == 0x36u);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xf0u) == 0u && load<uint32_t>(kDecoder + 0xf4u) == 0u);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0x878u) == 1u);
    GA2T_CHECK(load<uint32_t>(kData_Word_SpuFlagA_t194) == 0u);
    GA2T_CHECK(load<uint32_t>(kData_Word_SpuFlagA_t194 + 4u) == 0u);
    GA2T_CHECK(load<uint32_t>(kData_Word_SpuFlagB_t194) == 0u);
    GA2T_CHECK(load<uint32_t>(kData_Word_SpuFlagB_t194 + 4u) == 0u);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    GA2T_CHECK(get64(sp - 0x30u) == pattern(16u));
    GA2T_CHECK(get64(sp - 0x28u) == pattern(17u));
    GA2T_CHECK(get64(sp - 0x20u) == pattern(18u));
    GA2T_CHECK(get64(sp - 0x18u) == pattern(19u));
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
}
}}

namespace tests {
int runW761C05023()
{
    const int before = ::ga2test::counters().failures;
    runError(false, false, 0u);
    runError(true, false, 0u);
    runError(false, true, 1u);
    runError(true, true, 1u);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW761C05023);
}
GA2_END_DISC_NS
