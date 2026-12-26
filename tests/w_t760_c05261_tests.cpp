#include "ga2gen.h"
#include "w_t178_support.h"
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
constexpr uint32_t kEntry = 0x24f108u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x268d08u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x250bb8u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x275a80u;
#else
constexpr uint32_t kEntry = 0x269d78u;
#endif
constexpr uint32_t kMpeg = 0x00a00000u;
constexpr uint32_t kDec = 0x00a01000u;

void seedFixture()
{
    std::memset(mem(kMpeg), 0, 0x100u);
    std::memset(mem(kDec), 0, 0x900u);
    put32(kMpeg + 0x40u, kDec);
    put32(kDec + 0x184u, 3u);
    put32(kDec + 0xecu, 0u);
    put32(kDec + 0x878u, 1u); // _getpic's real diagnostic-abort exit, before decoder work
}

void exercise(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    tests::t178::Diagnostics diagnostics(e.scope.runtime);
    seedFixture();
    constexpr uint32_t flags = 0x0f123440u;
    constexpr int32_t width = -3;
    constexpr int32_t height = 7;
    const uint32_t sp = get(e.ctx, 29u);
    const int32_t result = static_cast<int32_t>(invoke<&sceMpegGetPictureRAW8xy>(
        e, guest, kEntry, gptr<void>(kMpeg), flags, width, height));
    GA2T_CHECK(result == -1);
    GA2T_CHECK(load<uint32_t>(kDec + 0xf4u) == (static_cast<uint32_t>(height) << 4u));
    GA2T_CHECK(load<uint32_t>(kDec + 0xecu) == ((flags & 0x0fffffffu) | 0x20000000u));
    GA2T_CHECK(load<uint32_t>(kDec + 0xf8u) ==
               (static_cast<uint32_t>(width) * static_cast<uint32_t>(height)));
    GA2T_CHECK(load<uint32_t>(kDec + 0xf0u) == (static_cast<uint32_t>(width) << 4u));
    GA2T_CHECK(load<uint32_t>(kDec + 0xc4u) == 0u);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    GA2T_CHECK(load<uint32_t>(kDec + 0x834u) == 0u);
}
}

int runW760C05261()
{
    const int before = ::ga2test::counters().failures;
    exercise(false);
    exercise(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW760C05261);
}
GA2_END_DISC_NS
