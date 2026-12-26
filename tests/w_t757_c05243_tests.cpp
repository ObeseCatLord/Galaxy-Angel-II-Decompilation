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
constexpr uint32_t kGetpicEntry = 0x24e4e0u, kDecodeEntry = 0x24f068u, kHeaderEntry = 0x258158u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kGetpicEntry = 0x2680e0u, kDecodeEntry = 0x268c68u, kHeaderEntry = 0x271d58u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kGetpicEntry = 0x24ff90u, kDecodeEntry = 0x250b18u, kHeaderEntry = 0x259c08u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kGetpicEntry = 0x274e58u, kDecodeEntry = 0x2759e0u, kHeaderEntry = 0x27ead8u;
#else
constexpr uint32_t kGetpicEntry = 0x269150u, kDecodeEntry = 0x269cd8u, kHeaderEntry = 0x272dc8u;
#endif
constexpr uint32_t kMpeg = 0x00a00000u;
constexpr uint32_t kDec = 0x00a01000u;
constexpr uint32_t kD0 = 0x00a02000u, kD1 = 0x00a02100u, kD2 = 0x00a02200u;
constexpr uint32_t kD3 = 0x00a02300u;

void prepareReadOnlyData()
{
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
}

void seedMpeg(uint32_t status)
{
    std::memset(mem(kMpeg), 0, 0x100u);
    std::memset(mem(kDec), 0, 0x900u);
    std::memset(mem(kD0), 0, 0x100u);
    std::memset(mem(kD1), 0, 0x100u);
    std::memset(mem(kD2), 0, 0x100u);
    std::memset(mem(kD3), 0, 0x100u);
    put32(kMpeg + 0x40u, kDec);
    put32(kMpeg + 0x08u, 0x76543210u);
    put32(kDec + 0x08u, 1u);
    put32(kDec + 0x184u, status);
    put32(kDec + 0x160u, 2u);
    put32(kDec + 0x04u, 0u);
    put32(kDec + 0xc0u, 4u);
    put32(kDec + 0x128u, 9u);
    put32(kDec + 0x130u, 0u);
    put32(kDec + 0x108u, 1u);
    put32(kDec + 0x878u, 1u); // stop before _decPicture, picture output, and IPU/DMA waits
    if (status == 3u) {
        // Frame updater's descriptor set, as in the t754 native fixture.
        put32(kDec + 0x1c8u, kD0); put32(kDec + 0x1ccu, kD0 + 0x20u);
        put32(kDec + 0x1d8u, kD1); put32(kDec + 0x1dcu, kD1 + 0x20u);
        put32(kDec + 0x1e8u, kD2); put32(kDec + 0x1ecu, kD2 + 0x20u);
    } else {
        // Field updater's four descriptor pointers, matching the t755 fixture.
        put32(kDec + 0x1c8u, kD0); put32(kDec + 0x1ccu, kD1);
        put32(kDec + 0x1d8u, kD2); put32(kDec + 0x1dcu, kD3);
        put32(kDec + 0x1e8u, kD0 + 0x80u); put32(kDec + 0x1ecu, kD1 + 0x80u);
        put32(kDec + 0x1d0u, kD2 + 0x80u); put32(kDec + 0x1e0u, kD3 + 0x80u);
        put32(kDec + 0x1f0u, kD0 + 0x80u);
    }
}

void getpicAbort(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
    prepareReadOnlyData();
    e.prepare();
    tests::t178::Diagnostics diagnostics(e.scope.runtime);
    seedMpeg(3u);
    put32(kDec + 0xecu, 0u);       // valid low six flag bits
    put32(kDec + 0x878u, 1u);      // actual _getpic diagnostic-abort path
    put32(kDec + 0x834u, 0x13579bdfu);
    const uint32_t sp = get(e.ctx, 29u);
    const int32_t result = static_cast<int32_t>(invoke<&_getpic>(e, guest, kGetpicEntry, gptr<void>(kMpeg)));
    GA2T_CHECK(result == -1);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    const uint32_t frame = sp - 0x50u;
    for (uint32_t i = 0; i < 4u; ++i)
        GA2T_CHECK(get64(frame + 0x10u * i) == pattern(16u + i));
    GA2T_CHECK(get64(frame + 0x40u) == kReturn);
    GA2T_CHECK(load<uint32_t>(kDec + 0x834u) == 0x13579bdfu);
}

void decodeAbort(bool guest, uint32_t status)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
    e.prepare();
    tests::t178::Diagnostics diagnostics(e.scope.runtime);
    seedMpeg(status);
    const uint32_t sp = get(e.ctx, 29u);
    const int32_t result = static_cast<int32_t>(invoke<&_decodeOrSkip>(e, guest, kDecodeEntry,
        gptr<void>(kMpeg), int32_t{0}, int32_t{-1}));
    GA2T_CHECK(result == 0);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    GA2T_CHECK(get64(sp - 0x10u) == kReturn);
    GA2T_CHECK(load<uint32_t>(kMpeg + 0x08u) == 0x76543210u);
    GA2T_CHECK(load<uint32_t>(kDec + 0x08u) == 1u);
    GA2T_CHECK(load<uint32_t>(kDec + 0x878u) == 1u);
}

void headerAbort(bool guest)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    clearArena();
    e.prepare();
    tests::t178::Diagnostics diagnostics(e.scope.runtime);
    std::memset(mem(kDec), 0, 0x900u);
    put32(kDec + 0x878u, 1u);
    const uint32_t sp = get(e.ctx, 29u);
    const int32_t result = static_cast<int32_t>(invoke<&_sceMpegNextHeader>(e, guest,
        kHeaderEntry, gptr<void>(kDec)));
    GA2T_CHECK(result == -1);
    GA2T_CHECK(get(e.ctx, 29u) == sp && get(e.ctx, 31u) == kReturn && e.preserved());
    const uint32_t frame = sp - 0xb0u;
    for (uint32_t i = 0; i < 8u; ++i)
        GA2T_CHECK(get64(frame + 0x20u + 0x10u * i) == pattern(16u + i));
    GA2T_CHECK(get64(frame + 0xa0u) == kReturn);
}
}

int runW757C05243()
{
    const int before = ::ga2test::counters().failures;
    getpicAbort(false);
    getpicAbort(true);
    headerAbort(false);
    headerAbort(true);
    // Exercise both real _decodeOrSkipFrame and _decodeOrSkipField entries through
    // _decodeOrSkip; the decoder abort flag keeps the fixture above hardware work.
    decodeAbort(false, 3u);
    decodeAbort(true, 3u);
    decodeAbort(false, 1u);
    decodeAbort(true, 1u);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW757C05243);
}
GA2_END_DISC_NS
