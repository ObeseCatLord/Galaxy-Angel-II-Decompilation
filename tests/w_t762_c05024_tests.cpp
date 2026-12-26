#include "ga2gen.h"
#include "w_t178_support.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

struct Fixture05024
{
    uint32_t mpeg;
    uint32_t state;
    uint32_t entry;
};

#if GA2_DISC_IS(ZETTAI)
constexpr Fixture05024 kFixture{0x2cfa30u, 0x2cfa28u, 0x244058u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Fixture05024 kFixture{0x2ec030u, 0x2ec028u, 0x25dc58u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Fixture05024 kFixture{0x2d1530u, 0x2d1528u, 0x245b08u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Fixture05024 kFixture{0x2fa130u, 0x2fa128u, 0x26a960u};
#else
constexpr Fixture05024 kFixture{0x2ed0f0u, 0x2ed0e8u, 0x25ecc8u};
#endif

constexpr uint32_t kDecoder = 0x00a01000u;

void runOne(bool guest, uint32_t flags, uint32_t sizeWord, uint32_t factor, uint32_t outputReady,
            uint32_t expectedPictureArg)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    tests::t178::Diagnostics diagnostics(env.scope.runtime);

    // C05250 is called as the real SDK native. _getpic sees the initialized abort flag after committing its request.
    std::memset(mem(kDecoder), 0xa5, 0x900u);
    put32(kFixture.mpeg + 0x40u, kDecoder);
    put32(kFixture.state + 0x58u, GA2_DISC_IS(EIGOU_1) ? ~flags : flags);
    put32(kFixture.state + 0x5cu, GA2_DISC_IS(EIGOU_1) ? flags : ~flags);
    put32(kFixture.state + 0x1b0u, outputReady);
    put32(kFixture.state + 0x1c4u, sizeWord);
    put32(kFixture.state + 0x1c8u, factor);
    put32(kDecoder + 0x878u, 1u);

    const uint32_t entrySp = get(env.ctx, 29u);
    const int32_t result = static_cast<int32_t>(invoke<&C05024>(env, guest, kFixture.entry));
    const uint32_t encodedFlags = (flags & 0x0fffffffu) | 0x20000000u;

    // C05250 receives the listing-derived global pointer, unmodified flags and shifted low-word product.
    GA2T_CHECK(result == 0); // _getpic returns -1 on the abort path, so +0x1b0 must not be read as the result.
    GA2T_CHECK(get32(kDecoder + 0xc4u) == 1u);
    GA2T_CHECK(get32(kDecoder + 0xecu) == encodedFlags);
    GA2T_CHECK(get32(kDecoder + 0xf8u) == expectedPictureArg);
    GA2T_CHECK(get32(kDecoder + 0xf0u) == 0u && get32(kDecoder + 0xf4u) == 0u);
    GA2T_CHECK(get32(kFixture.state + 0x1b0u) == outputReady);

    GA2T_CHECK(get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get(env.ctx, 31u) == kReturn);
    GA2T_CHECK(get64(entrySp - 0x10u) == pattern(16u));
    GA2T_CHECK(get64(entrySp - 8u) == kReturn);
    GA2T_CHECK(env.preserved());
}
} // namespace

int runW762C05024()
{
    const int before = ::ga2test::counters().failures;
    runOne(false, 0xa3456780u, 0x01234567u, 0x00000045u, 1u, 0x004e81b2u);
    runOne(true, 0x71234500u, 0xf1234567u, 0x12345679u, 0u, 0x0eaa7a0au);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW762C05024);
} // namespace tests
GA2_END_DISC_NS
