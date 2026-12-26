#include "ga2gen.h"
#include "w_t752_diagnostics.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kMpeg = 0x00a00000u;
constexpr uint32_t kDecoder = 0x00a01000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x24ed80u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x268980u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x250830u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x2756f8u;
#else
constexpr uint32_t kEntry = 0x2699f0u;
#endif
void seed()
{
    std::memset(mem(kMpeg), 0, 0x80u);
    std::memset(mem(kDecoder), 0xa5, 0x120u);
    put32(kMpeg + 0x40u, kDecoder);
    put32(kDecoder + 0x878u, 1u); // _getpic's real early-abort return, before any hardware path.
}

void run(bool guest, uint32_t flags, uint32_t arg)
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
    seed();
    const uint32_t sp = get(e.ctx, 29u);
    const uint32_t encoded = (flags & 0x0fffffffu) | 0x20000000u;
    const uint64_t result = invoke<&sceMpegGetPicture>(e, guest, kEntry,
        gptr<void>(kMpeg), flags, arg);

    GA2T_CHECK(result == static_cast<uint64_t>(static_cast<int64_t>(-1)));
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xc4u) == 1u);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xecu) == encoded);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xf8u) == arg);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xf0u) == 0u);
    GA2T_CHECK(load<uint32_t>(kDecoder + 0xf4u) == 0u);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
}
}

namespace tests {
int runW758C05250()
{
    const int before = ::ga2test::counters().failures;
    run(false, 0xa3456780u, 0x87654321u);
    run(true, 0xa3456780u, 0x87654321u);
    run(false, 0xfffffff0u, 0x10203040u);
    run(true, 0xfffffff0u, 0x10203040u);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW758C05250);
}
GA2_END_DISC_NS
