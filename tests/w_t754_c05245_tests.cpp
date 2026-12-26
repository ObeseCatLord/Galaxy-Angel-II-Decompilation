#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    namespace
    {
        constexpr uint32_t kMpeg = 0x00600000u, kDec = 0x00601000u;
        constexpr uint32_t kD0 = 0x00602000u, kD1 = 0x00602100u, kD2 = 0x00602200u;
#if GA2_DISC == GA2_DISC_ZETTAI
        constexpr uint32_t kEntry = 0x0024e950u;
#elif GA2_DISC == GA2_DISC_MUGEN_1
        constexpr uint32_t kEntry = 0x00268550u;
#elif GA2_DISC == GA2_DISC_MUGEN_2
        constexpr uint32_t kEntry = 0x00250400u;
#elif GA2_DISC == GA2_DISC_EIGOU_1
        constexpr uint32_t kEntry = 0x002752c8u;
#else
        constexpr uint32_t kEntry = 0x002695c0u;
#endif
        void seedMpeg()
        {
            std::memset(mem(kMpeg), 0, 0x100u);
            std::memset(mem(kDec), 0, 0x900u);
            std::memset(mem(kD0), 0, 0x100u);
            std::memset(mem(kD1), 0, 0x100u);
            std::memset(mem(kD2), 0, 0x100u);
            put32(kMpeg + 0x40u, kDec);
            // A valid three-descriptor set for Mpeg_updateRefImage; no display request is made.
            put32(kDec + 0x1c8u, kD0); put32(kDec + 0x1ccu, kD0 + 0x20u);
            put32(kDec + 0x1d8u, kD1); put32(kDec + 0x1dcu, kD1 + 0x20u);
            put32(kDec + 0x1e8u, kD2); put32(kDec + 0x1ecu, kD2 + 0x20u);
            put32(kDec + 0x184u, 3u); put32(kDec + 0x160u, 2u);
            put32(kDec + 4u, 0u); put32(kDec + 0xc0u, 4u);
            put32(kDec + 0x128u, 9u); put32(kDec + 0x130u, 0u);
            put32(kDec + 0x108u, 1u); put32(kDec + 0x878u, 1u); // stop before hardware/display work
        }
    }

    int runW754C05245()
    {
        const int before = ::ga2test::counters().failures;
        for (const bool guest : {false, true})
        {
            Env e;
            GA2T_CHECK(e.ok);
            if (!e.ok) return ::ga2test::counters().failures - before;
            e.prepare();
            seedMpeg();
            const int32_t got = invoke<&_decodeOrSkipFrame>(e, guest, kEntry, ::ga2::gptr<void>(kMpeg), -1, 0);
            GA2T_CHECK(got == 0);
            GA2T_CHECK(get32(kDec + 8u) == 1u);
            GA2T_CHECK(get32(kMpeg + 8u) == 0u);
            GA2T_CHECK(get32(kDec + 0x878u) == 1u);
            GA2T_CHECK(e.preserved());
            GA2T_CHECK(get(e.ctx, 29u) == kStack && get(e.ctx, 31u) == kReturn);
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
        }

        // The a >= b branch exercises both the callback-null delay path and a live guest thunk.
        for (const bool guest : {false, true})
            for (const bool callback : {false, true})
        {
            Env e;
            GA2T_CHECK(e.ok);
            if (!e.ok) return ::ga2test::counters().failures - before;
            e.prepare();
            seedMpeg();
            put32(kDec + 0x18u, callback ? stubAddress(1) : 0u);
            put32(kDec + 0x1cu, 0x76543210u);
            put32(kDec + 0x20u, 0x00123450u);
            put32(kDec + 0x184u, 2u);
            put32(kDec + 0x160u, 1u);
            put32(kDec + 0x878u, 0u);
            const int32_t got = invoke<&_decodeOrSkipFrame>(e, guest, kEntry, ::ga2::gptr<void>(kMpeg), 7, 3);
            GA2T_CHECK(got == 1);
            GA2T_CHECK(stubs().seen.size() == (callback ? 1u : 0u));
            if (callback && stubs().seen.size() == 1u)
            {
                const auto &s = stubs().seen[0];
                GA2T_CHECK(s.a0 == kMpeg && s.a1 == kStack - 0x70u && s.a2 == 0x76543210u);
                GA2T_CHECK(s.gp == 0x00123450u);
                uint32_t gap = kCalloutGap;
#ifdef runNative
                // A guest jalr passes its own stack directly to the callback.
                if (guest && ::origcheck::find(reinterpret_cast<void *>(&_decodeOrSkipFrame)))
                    gap = 0u;
#endif
                GA2T_CHECK(s.sp == kStack - 0x70u - gap);
                GA2T_CHECK(get32(static_cast<uint32_t>(s.a1)) == 1u);
            }
            GA2T_CHECK(get32(kMpeg + 8u) == 5u);
            GA2T_CHECK(get32(kDec + 0x128u) == 10u);
            GA2T_CHECK(get32(kDec + 4u) == 1u);
            GA2T_CHECK(get32(kDec + 0x130u) == 0u);
            GA2T_CHECK(get32(kDec + 0x108u) == 2u);
            GA2T_CHECK(e.preserved());
            GA2T_CHECK(get(e.ctx, 29u) == kStack && get(e.ctx, 31u) == kReturn);
            GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW754C05245);
}
GA2_END_DISC_NS
