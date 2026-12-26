#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    using ::ga2::load;

    namespace
    {
        constexpr uint32_t kEntry[5] = {0x24f068u, 0x268c68u, 0x250b18u, 0x2759e0u, 0x269cd8u};
        constexpr uint32_t kMpeg = 0x00600000u, kDec = 0x00602000u;
        constexpr uint32_t kDescA = 0x00604000u, kDescB = 0x00604100u;
        constexpr uint32_t kDescC = 0x00604200u, kDescD = 0x00604300u;

        // Real C05245 path. The decoder picture state and descriptor records make
        // Mpeg_updateRefImage return zero, so the fixture exits at +0x878 before IPU work.
        void seedFrame()
        {
            std::memset(mem(kMpeg), 0, 0x100u);
            std::memset(mem(kDec), 0, 0x900u);
            std::memset(mem(kDescA), 0, 0x100u);
            std::memset(mem(kDescB), 0, 0x100u);
            std::memset(mem(kDescC), 0, 0x100u);
            std::memset(mem(kDescD), 0, 0x100u);
            put32(kMpeg + 0x40u, kDec);
            put32(kMpeg + 0x08u, 0x76543210u);
            put32(kDec + 0x160u, 2u);
            put32(kDec + 0x184u, 3u);
            put32(kDec + 0x1c8u, kDescA);       put32(kDec + 0x1ccu, kDescB);
            put32(kDec + 0x1d8u, kDescC);       put32(kDec + 0x1dcu, kDescD);
            put32(kDec + 0x1e8u, kDescA + 0x80u); put32(kDec + 0x1ecu, kDescB + 0x80u);
            put32(kDec + 0x1d0u, kDescC + 0x80u); put32(kDec + 0x1e0u, kDescD + 0x80u);
            put32(kDec + 0x1f0u, kDescA + 0x80u);
            put32(kDec + 0x878u, 1u);
        }

        // Real C05246 path from the staged t755 early-exit fixture. It returns at
        // +0x878 after its first reference-image update, before header/IPU hardware access.
        void seedField()
        {
            std::memset(mem(kMpeg), 0, 0x100u);
            std::memset(mem(kDec), 0, 0x900u);
            std::memset(mem(kDescA), 0, 0x100u);
            std::memset(mem(kDescB), 0, 0x100u);
            std::memset(mem(kDescC), 0, 0x100u);
            std::memset(mem(kDescD), 0, 0x100u);
            put32(kMpeg + 0x40u, kDec);
            put32(kMpeg + 0x08u, 0x76543210u);
            put32(kDec + 0x08u, 1u);
            put32(kDec + 0x878u, 1u);
            put32(kDec + 0x160u, 0u);
            put32(kDec + 0x184u, 1u);
            put32(kDec + 0x1c8u, kDescA);             put32(kDec + 0x1ccu, kDescB);
            put32(kDec + 0x1d8u, kDescC);             put32(kDec + 0x1dcu, kDescD);
            put32(kDec + 0x1e8u, kDescA + 0x80u);     put32(kDec + 0x1ecu, kDescB + 0x80u);
            put32(kDec + 0x1d0u, kDescC + 0x80u);     put32(kDec + 0x1e0u, kDescD + 0x80u);
            put32(kDec + 0x1f0u, kDescA + 0x80u);
        }

        void runCase(bool guest, bool framePath)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            clearArena();
            env.prepare();
            if (framePath)
                seedFrame();
            else
                seedField();

            const uint32_t sp = get(env.ctx, 29u);
            const int32_t a = framePath ? -1 : 0;
            const int32_t b = 0;
            const uint64_t result = invoke<&_decodeOrSkip>(
                env, guest, kEntry[GA2_DISC], gptr<void>(kMpeg), a, b);

            GA2T_CHECK(static_cast<int32_t>(result) == 0);
            GA2T_CHECK(get(env.ctx, 29u) == sp && get(env.ctx, 31u) == kReturn && env.preserved());
            GA2T_CHECK(load<uint64_t>(sp - 0x10u) == static_cast<uint64_t>(kReturn));
            GA2T_CHECK(load<uint32_t>(kDec + 0x878u) == 1u);
            if (framePath)
            {
                // C05245 starts the frame decode and clears the mpeg output word on this path.
                GA2T_CHECK(load<uint32_t>(kDec + 0x08u) == 1u);
                GA2T_CHECK(load<uint32_t>(kMpeg + 0x08u) == 0u);
                GA2T_CHECK(load<uint32_t>(kDec + 0x130u) == 0u);
            }
            else
            {
                // C05246 stores +0x130 in its delay slot, keeps an already-started decode,
                // and exits before output accounting when the callback-stop word is set.
                GA2T_CHECK(load<uint32_t>(kDec + 0x08u) == 1u);
                GA2T_CHECK(load<uint32_t>(kMpeg + 0x08u) == 0x76543210u);
                GA2T_CHECK(load<uint32_t>(kDec + 0x130u) == 0u);
            }
        }
    }

    int runW756C05259()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {false, true})
        {
            runCase(guest, true);
            runCase(guest, false);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW756C05259);
}
GA2_END_DISC_NS
