#include "ga2gen.h"
#include "w_t178_support.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
int32_t C05251StopCallback(::ga2::gptr<void> mpeg);
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    using ::ga2::load;

    namespace
    {
        constexpr uint32_t kMpeg = 0x00a00000u;
        constexpr uint32_t kDec = 0x00a01000u;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry = 0x24edc8u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry = 0x2689c8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry = 0x250878u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry = 0x275740u;
#else
        constexpr uint32_t kEntry = 0x269a38u;
#endif

        void seedStoppedDecoder()
        {
            std::memset(mem(kMpeg), 0, 0x100u);
            std::memset(mem(kDec), 0, 0x900u);
            put32(kMpeg + 0x40u, kDec);
            put32(kDec + 0x878u, 1u); // _getpic's real diagnostic-abort path, before IPU work
        }

        void raw8Request(bool guest)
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
            seedStoppedDecoder();
            constexpr uint32_t flags = 0xfabcdec0u;
            constexpr uint32_t arg = 0x89abcdefu;
            const uint32_t sp = get(env.ctx, 29u);
            const int32_t result = static_cast<int32_t>(invoke<&sceMpegGetPictureRAW8>(
                env, guest, kEntry, gptr<void>(kMpeg), flags, arg));

            GA2T_CHECK(result == -1); // real _getpic sees the stop request and returns its abort result
            GA2T_CHECK(load<uint32_t>(kDec + 0xf8u) == arg);
            GA2T_CHECK(load<uint32_t>(kDec + 0xecu) == 0x2abcdec0u);
            GA2T_CHECK(load<uint32_t>(kDec + 0xf0u) == 0u);
            GA2T_CHECK(load<uint32_t>(kDec + 0xc4u) == 0u);
            GA2T_CHECK(load<uint32_t>(kDec + 0xf4u) == 0u);
            GA2T_CHECK(load<uint32_t>(kDec + 0x878u) == 1u);
            GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
            GA2T_CHECK(load<uint64_t>(sp - 0x10u) == static_cast<uint64_t>(kReturn)); // wrapper frame
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }

        void stopCallbackEntry(bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            clearArena();
            env.prepare();
            tests::t178::Diagnostics diagnostics(env.scope.runtime);
            seedStoppedDecoder();
            put32(kDec + 0x878u, 0u);
            const uint32_t sp = get(env.ctx, 29u);
            const int32_t result = static_cast<int32_t>(invoke<&C05251StopCallback>(
                env, guest, kEntry + 0x48u, gptr<void>(kMpeg)));
            GA2T_CHECK(result == 1);
            GA2T_CHECK(load<uint32_t>(kDec + 0x878u) == 1u);
            GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
        }
    }

    int runW759C05251()
    {
        const int before = ::ga2test::counters().failures;
        raw8Request(false);
        raw8Request(true);
        stopCallbackEntry(false);
        stopCallbackEntry(true);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW759C05251);
}
GA2_END_DISC_NS
