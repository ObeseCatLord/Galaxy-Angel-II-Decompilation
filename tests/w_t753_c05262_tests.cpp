// C05262 tests: native entry through C++ and the guest call-in thunk, with the real C05295 path.
#include "ga2gen.h"
#include "w_t752_diagnostics.h"

#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    int runW753C05262()
    {
        using namespace ::t115test;
        const int before = ::ga2test::counters().failures;
        constexpr uint32_t dec = 0x00600000u, owner = 0x00602000u, callbacks = 0x00603000u;
        constexpr uint32_t record0 = 0x00604000u, record1 = 0x00604100u, record2 = 0x00604200u;
        constexpr uint32_t kD3Qwc = 0x1000b020u, kD4Chcr = 0x1000b400u, kD4Qwc = 0x1000b420u;
        constexpr uint32_t kD3Chcr = 0x1000b000u, kD9Chcr = 0x1000d400u;
        constexpr uint32_t kDecPictureAddress[5] = {0x0024f200u, 0x00268e00u, 0x00250cb0u, 0x00275b78u, 0x00269e70u};
        constexpr uint32_t kIpuCtrl = 0x10002010u;

        // State 0 calls the picture error path; 1 and 2 select their own records and skip it;
        // state 3 reports and clears the pending error, then selects the default record.
        for (bool guest : {false, true})
            for (uint32_t state : {0u, 1u, 2u, 3u, 4u, 0xffffffffu})
            {
                Env e;
                GA2T_CHECK(e.ok);
                if (!e.ok)
                    return ::ga2test::counters().failures - before;
                clearArena();
                e.prepare();
                tests::MpegDiagnostics752 diagnostics(e.scope.runtime);
                std::memset(mem(dec), 0, 0x1000u);
                put32(dec + 0xcu, 1u);
                put32(dec + 0x13cu, 8u);
                put32(dec + 0x140u, 6u);
                put32(dec + 0x184u, state);
                put32(dec + 0x130u, state == 3u ? 0x55u : 0u);
                put32(dec + 0x12cu, 0x55u);
                put32(dec + 0x820u, 0x1234u);
                put32(dec + 0x824u, 0x5678u);
                put32(dec + 0x848u, 0x1b0u); // cached non-slice start code: C05295 returns zero
                put32(dec + 0x84cu, 32u);
                put32(dec + 0x868u, owner);
                put32(dec + 0x1d0u, record0);
                put32(dec + 0x1e0u, record1);
                put32(dec + 0x1f0u, record2);
                put32(record0 + 0x28u, 0xaaaaaaaau);
                put32(record1 + 0x28u, 0xbbbbbbbbu);
                put32(record2 + 0x28u, 0xccccccccu);
                put32(owner + 0x40u, callbacks);
                put32(callbacks + 0xcu, stubAddress(0));
                put32(callbacks + 0x10u, 0x5678u);
                put32(callbacks + 0x14u, 0x00123450u);
                // C05295's two real error callbacks return zero; any C05262 report uses the same callback table.
                stubs().results[0] = {0u, 0u, 0u, 0u};

                const int32_t result = invoke<&_decPicture>(e, guest, kDecPictureAddress[GA2_DISC], ::ga2::gptr<void>(dec));
                const uint32_t selected = state == 1u ? record1 : state == 2u ? record2 : record0;
                const unsigned extraError = (state == 1u || state == 2u) ? 0u : 1u;
                GA2T_CHECK(result == 0);
                GA2T_CHECK(get32(dec + 0x130u) == 0u);
                GA2T_CHECK(get32(selected + 0x28u) == (selected == record0 ? 0xaaaaaaaau : selected == record1 ? 0xbbbbbbbbu : 0xccccccccu));
                GA2T_CHECK(stubs().seen.size() == 2u + extraError);
                if (state == 3u)
                    GA2T_CHECK(stubs().seen.size() == 3u); // pending-error call plus C05295's two callbacks
                GA2T_CHECK(get32(dec + 0x820u) == 0u && get32(dec + 0x824u) == 0u);
                GA2T_CHECK(get32(dec + 0x12cu) == 0u);
                GA2T_CHECK(get32(dec + 0x848u) == 0u && get32(dec + 0x84cu) == 32u);
                GA2T_CHECK(get(e.ctx, 29u) == kStack && get(e.ctx, 31u) == kReturn && e.preserved());
                GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u));
                GA2T_CHECK(get64(kStack - 0x30u + 0x10u) == pattern(17u));
                GA2T_CHECK(get64(kStack - 0x30u + 0x20u) == kReturn);
            }

        // C05295 stop return (4) makes C05262 set the selected record's +0x28 word.
        for (bool guest : {false, true})
        {
            Env e;
            GA2T_CHECK(e.ok);
            if (!e.ok)
                return ::ga2test::counters().failures - before;
            clearArena();
            e.prepare();
            tests::MpegDiagnostics752 diagnostics(e.scope.runtime);
            std::memset(mem(dec), 0, 0x1000u);
            put32(dec + 0xcu, 1u);
            put32(dec + 0x13cu, 8u);
            put32(dec + 0x140u, 6u);
            put32(dec + 0x184u, 2u);
            put32(dec + 0x848u, 0x1b0u);
            put32(dec + 0x84cu, 32u);
            put32(dec + 0x868u, owner);
            put32(dec + 0x878u, 1u); // C05295's stop callback path returns 4
            put32(dec + 0x1f0u, record2);
            put32(record2 + 0x28u, 0xccccccccu);
            put32(owner + 0x40u, callbacks);
            put32(callbacks + 0xcu, stubAddress(0));
            put32(callbacks + 0x10u, 0x5678u);
            put32(callbacks + 0x14u, 0x00123450u);
            ::ga2::store<uint32_t>(kD3Qwc, 1u);
            ::ga2::store<uint32_t>(kD4Qwc, 0u);
            ::ga2::store<uint32_t>(kD4Chcr, 0u);
            ::ga2::store<uint32_t>(kIpuCtrl, 0x10000u);
            GA2T_CHECK(::ga2::load<uint32_t>(kIpuCtrl) == 0x10000u);
            ::ga2::store<uint32_t>(kD9Chcr, 0u);
            ::ga2::store<uint32_t>(kD3Chcr, 0u);
            stubs().results[0] = {0u, 0u, 0u, 0u};

            const int32_t result = invoke<&_decPicture>(e, guest, kDecPictureAddress[GA2_DISC], ::ga2::gptr<void>(dec));
            GA2T_CHECK(result == 4);
            GA2T_CHECK(get32(record2 + 0x28u) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(kD3Qwc) == 0u && ::ga2::load<uint32_t>(kD4Qwc) == 0u);
            GA2T_CHECK(::ga2::load<uint32_t>(kIpuCtrl) == 0u); // reset command clears itself and precision
            GA2T_CHECK(get(e.ctx, 29u) == kStack && get(e.ctx, 31u) == kReturn && e.preserved());
        }
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW753C05262);
}
GA2_END_DISC_NS
