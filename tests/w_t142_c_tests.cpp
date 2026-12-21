// t142: art-free test of C05840 (printfloat, src/lib/w_t142_printfloat.cpp). The emitter is a stub of tests/w_t115_support.h, the
// diagnostic formatter C05841 that _sceSnprintf_pf enters is replaced by a spy (as in tests/w_t85_snprintf_tests.cpp) that records
// its emitter, context, limit, format and first argument. The soft double natives (Libgcc_*) are the references for the double
// arithmetic; the exponent and the formats come from the listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t142.h"
#include "w_t128_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kCounter = 0x00900100u, kBlock = kData_PrintFloatBlock_C05840_t142;
        constexpr uint64_t kTen = 0x4024000000000000ull, kOne = 0x3FF0000000000000ull;
        constexpr uint64_t kD1 = 0x3FF0000000000000ull, kD2 = 0x3FB999999999999Aull, kD3 = 0x412E848000000000ull; // 1.0, 0.1, 1e6

        struct Spy
        {
            struct Call
            {
                uint64_t a0, a1, a2, a3, arg;
            };
            std::vector<Call> calls;
            uint64_t results[2] = {5, 7};
        };
        Spy g_spy;
        void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const uint64_t t0 = get(*ctx, 8u);
            g_spy.calls.push_back({get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 7u), ::ga2::load<uint64_t>(static_cast<uint32_t>(t0))});
            set(*ctx, 2u, g_spy.results[g_spy.calls.size() > 1u ? 1 : 0]);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        uint64_t doubleOf(double d)
        {
            uint64_t b;
            std::memcpy(&b, &d, 8);
            return b;
        }

        int runPrintFloat()
        {
            EnvGuard guard;
            const int before = counters().failures;
            struct Case
            {
                double x;
                uint32_t room;
                int32_t exponent;
            };
            const std::vector<Case> cases = {{5.0, 100u, 1}, {0.05, 100u, -1}, {-250.0, 100u, 3}, {1.0, 100u, 1}, {0.1, 100u, 0},
                                             {123456.0, 3u, 6}, {5.0, 0u, 0}};
            for (bool guest : {true, false})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    const PS2Runtime::RecompiledFunction oldFormatter =
                        env.scope.runtime.hasFunction(kAddr_Libc_DiagnosticFormatter_C05841)
                            ? env.scope.runtime.lookupFunction(kAddr_Libc_DiagnosticFormatter_C05841)
                            : PS2Runtime::RecompiledFunction{};
                    GA2T_CHECK(env.scope.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &spyFormatter));
                    env.prepare();
                    g_spy = Spy{};
                    put64(kBlock + 0x18u, kD1);
                    put64(kBlock + 0x20u, kD2);
                    put64(kBlock + 0x28u, kD3);
                    put32(kCounter, c.room);
                    const uint64_t emit = 0x7777000000000000ull | stubAddress(0), context = 0x1234567800000000ull | 0x00900200u;
                    const uint64_t value = doubleOf(c.x);
                    const uint64_t result = invoke<&Libc_PrintFloat_C05840>(env, guest, kAddr_Libc_PrintFloat_C05840, emit, context,
                                                                           uint64_t{kCounter}, value);
                    if (c.room == 0u)
                    {
                        GA2T_CHECK(static_cast<int32_t>(result) == 0 && g_spy.calls.empty() && stubs().seen.empty());
                        GA2T_CHECK(get32(kCounter) == 0u);
                    }
                    else
                    {
                        const bool negative = c.x < 0.0;
                        // the sign: the emitter is called with (context, counter, '-') and the room word goes down by one
                        GA2T_CHECK(stubs().seen.size() == (negative ? 1u : 0u));
                        if (negative && !stubs().seen.empty())
                            GA2T_CHECK(stubs().seen[0].a0 == context && stubs().seen[0].a1 == kCounter && stubs().seen[0].a2 == 0x2du);
                        GA2T_CHECK(g_spy.calls.size() == 2u);
                        if (g_spy.calls.size() == 2u)
                        {
                            // the reference chain: |x| scaled by 10 to the exponent with the soft double natives
                            uint64_t s0 = negative ? Libgcc_subdf3(0u, value) : value;
                            if (c.exponent > 0)
                                for (int32_t i = 0; i < c.exponent; ++i)
                                    s0 = Libgcc_divdf3(s0, kTen);
                            else
                                for (int32_t i = 0; i < -c.exponent; ++i)
                                    s0 = Libgcc_muldf3(s0, kTen);
                            const int64_t fraction = Libc_RoundDiagnosticFraction_C05839(Libgcc_fixunsdfdi(Libgcc_muldf3(s0, kD3)));
                            GA2T_CHECK(g_spy.calls[0].a3 == kBlock && g_spy.calls[0].arg == static_cast<uint64_t>(fraction));
                            GA2T_CHECK(g_spy.calls[1].a3 == (c.exponent < 0 ? kBlock + 0x10u : kBlock + 0x8u));
                            GA2T_CHECK(g_spy.calls[1].arg == static_cast<uint64_t>(static_cast<int64_t>(c.exponent)));
                            for (const auto &call : g_spy.calls)
                                GA2T_CHECK(call.a0 == (emit | 0u) || static_cast<uint32_t>(call.a0) == static_cast<uint32_t>(emit));
                            GA2T_CHECK(static_cast<int32_t>(result) == (negative ? 1 : 0) + 5 + 7);
                            // each snprintf call lowers the room by the characters the formatter reported
                            GA2T_CHECK(get32(kCounter) == c.room - (negative ? 1u : 0u) - 12u);
                        }
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    env.scope.runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, oldFormatter);
                }
            return counters().failures - before;
        }
    }

    int runW142PrintFloatC05840() { return runPrintFloat(); }
    GA2T_REGISTER(runW142PrintFloatC05840);
}
GA2_END_DISC_NS
