// t144: art-free test of ReleaseTimerAlarm (C06027, src/sdk/w_t144_sce.cpp). The callees DIntr, EIntr, FreeTimerCounter and
// iFreeTimerCounter run for real on synthetic guest memory (the timer counter table of tests/w_t114_sdk_tests.cpp: id 0xC05 is the
// entry at 0xC0). Each case runs as a guest entry (call-in thunk) and as a C++ call; expected values come from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t106.h"
#include "ga2/data_addr_wave_t144.h"
#include "w_t127_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t127test;

    namespace
    {
        constexpr uint32_t kRecord = 0x00900230u, kOldHead = 0x00900800u, kEntry = 0xC0u;

        // `id` as passed; `valid`: the record is released. `enabled`: interrupts enabled when called.
        void once(uint64_t id, uint32_t wordAt4, bool enabled, bool guest, int32_t want, bool valid, bool freed)
        {
            CtxScope scope;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            auto &ctx = env.ctx;
            ctx.cop0_status = enabled ? 0x00010001u : 0x00000001u;
            const uint32_t statusBefore = ctx.cop0_status;
            put32(kEntry + 8u, 5u);
            put32(kEntry + 0xCu, 1u);
            put32(kEntry, 0x12345678u);
            put32(kData_Word_2d358c_t106, 0x77777777u);
            put32(kData_Word_2d3584_t106, 0x00990000u);
            put32(kData_Word_2d3580_t106, 10u);
            put32(kRecord, 0xAAAAAAAAu);
            put32(kRecord + 4u, wordAt4);
            put32(kData_Word_836500_t144, kOldHead);
            uint64_t result;
            if (guest)
            {
                set(ctx, 4u, id);
                ctx.pc = kAddr_ReleaseTimerAlarm;
                ::ga2::abi::callin<&ReleaseTimerAlarm, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                result = get(ctx, 2u);
                GA2T_CHECK(ctx.pc == kReturn);
            }
            else
            {
                ctx.pc = 0x00400100u;
                result = ::ga2::abi::toRaw(ReleaseTimerAlarm(static_cast<int64_t>(id)));
            }
            GA2T_CHECK(result == sx(static_cast<uint32_t>(want)));
            GA2T_CHECK(ctx.cop0_status == statusBefore); // EIntr only after a DIntr that disabled them
            if (valid)
            {
                GA2T_CHECK(get32(kData_Word_836500_t144) == kRecord && get32(kRecord) == kOldHead && get32(kRecord + 4u) == 0u);
                // FreeTimerCounter(word +4 = 0xC05) freed the counter entry
            }
            else
                GA2T_CHECK(get32(kData_Word_836500_t144) == kOldHead && get32(kRecord) == 0xAAAAAAAAu && get32(kRecord + 4u) == wordAt4);
            if (freed)
            {
                GA2T_CHECK(get32(kEntry + 8u) == 0u && get32(kEntry + 0xCu) == 0u);
                GA2T_CHECK(get32(kEntry) == 0x00990000u && get32(kData_Word_2d3584_t106) == kEntry && get32(kData_Word_2d3580_t106) == 9u);
            }
            else
            {
                GA2T_CHECK(get32(kEntry + 8u) == 5u && get32(kEntry + 0xCu) == 1u && get32(kEntry) == 0x12345678u);
                GA2T_CHECK(get32(kData_Word_2d3584_t106) == 0x00990000u && get32(kData_Word_2d3580_t106) == 10u);
            }
            GA2T_CHECK(env.preserved());
        }
    }

    int runW144ReleaseTimerAlarm()
    {
        const int before = ::ga2test::counters().failures;
        constexpr uint64_t handle = (static_cast<uint64_t>(kRecord >> 4) << 8) | 0x05u; // record index << 8 | low byte of the counter
        for (const bool guest : {true, false})
            for (const bool enabled : {true, false})
            {
                once(handle, 0xC05u, enabled, guest, 0, true, true);
                once(handle | 0x12300000000ull, 0xC05u, enabled, guest, 0, true, true); // only the low word and byte count
                // word +4 negative: only its low byte is compared; FreeTimerCounter refuses the negative id but the record is released
                once(handle, 0xFFFFFC05u, enabled, guest, 0, true, false);
                once(handle, 0xC06u, enabled, guest, static_cast<int32_t>(0x80008002u), false, false); // low byte differs
                once(handle | 0x8000000000000000ull, 0xC05u, enabled, guest, static_cast<int32_t>(0x80008002u), false, false); // negative (whole register)
                once(handle ^ 1u, 0xC05u, enabled, guest, static_cast<int32_t>(0x80008002u), false, false);
            }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW144ReleaseTimerAlarm);
}
GA2_END_DISC_NS
