// t184: the three non-returning handler calls of the C++ runtime (C05515, C05586, C05588). The handler leaves by a C++
// unwind, which the call-out does not catch. A handler that returns must end the process through ga2::fatal; that is
// observed in a forked child with a time limit.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t184.h"
#include "w_t36_support.h"

#include <cstdio>
#include <string>
#ifdef __linux__
#include <sys/prctl.h>
#endif
#include <sys/wait.h>
#include <unistd.h>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t kSpCxx = 0x01f00000u;
        constexpr uint32_t kHandlerA = 0x00100400u, kHandlerB = 0x00100440u;

        struct Left
        {
        };
        struct Seen
        {
            int calls;
            uint32_t which, sp, pc;
            uint64_t a[4], ra, saved;
        };
        Seen gSeen;
        bool gReturns;

        template <uint32_t Address>
        void handlerT184(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++gSeen.calls;
            gSeen.which = Address;
            gSeen.pc = ctx->pc;
            gSeen.sp = static_cast<uint32_t>(get(*ctx, 29u));
            gSeen.ra = get(*ctx, 31u);
            for (unsigned i = 0; i < 4u; ++i)
                gSeen.a[i] = get(*ctx, 4u + i);
            std::memcpy(&gSeen.saved, mem(gSeen.sp + 0x10u), 8);
            if (!gReturns)
                throw Left{};
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        using Native = void (*)();

        // Runs `native` in a child whose handler returns: it must abort with the fatal message.
        std::string fatalOutput(Native native, int &status)
        {
            int ends[2];
            status = 0;
            if (pipe(ends) != 0)
                return {};
            std::fflush(nullptr);
            const pid_t child = fork();
            if (child == 0)
            {
#ifdef __linux__
                prctl(PR_SET_DUMPABLE, 0); // the abort is expected: no core dump (seconds each)
#endif
                alarm(20);
                dup2(ends[1], 2);
                close(ends[0]);
                native();
                _exit(0); // the native returned: the parent sees a normal exit and fails
            }
            close(ends[1]);
            std::string out;
            char buffer[256];
            ssize_t n;
            while ((n = read(ends[0], buffer, sizeof buffer)) > 0)
                out.append(buffer, static_cast<size_t>(n));
            close(ends[0]);
            if (child < 0 || waitpid(child, &status, 0) != child)
                status = 0;
            return out;
        }
    }

    int runW184CxxRt()
    {
        const int before = counters().failures;
        installArena();
        const ::ga2::Env saved = ::ga2::g_env;
        {
            R5900Context c{};
            RuntimeScope scope(c);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return counters().failures - before;
            ::ga2::g_env.ctx = &c;
            ::ga2::g_env.rdram = ::ga2::g_arena;
            scope.runtime.registerFunction(kHandlerA, &handlerT184<kHandlerA>);
            scope.runtime.registerFunction(kHandlerB, &handlerT184<kHandlerB>);

            struct Case
            {
                Native native;
                uint32_t pointer, other, address;
                const char *what;
            };
            const Case cases[] = {
                {&Libc_CallTerminateHandler_C05515, kData_Ptr_TerminateHandler_t184, kData_Ptr_UnexpectedHandler_t184,
                 kAddr_Libc_CallTerminateHandler_C05515, "C05515"},
                {&Libc_StdTerminate_C05586, kData_Ptr_TerminateHandler_t184, kData_Ptr_UnexpectedHandler_t184,
                 kAddr_Libc_StdTerminate_C05586, "C05586"},
                {&Libc_StdUnexpected_C05588, kData_Ptr_UnexpectedHandler_t184, kData_Ptr_TerminateHandler_t184,
                 kAddr_Libc_StdUnexpected_C05588, "C05588"}};
            const uint64_t kRa = 0x8877665500401230ull;
            for (const Case &k : cases)
                for (const uint32_t handler : {kHandlerA, kHandlerB})
                {
                    // the other pointer holds the other handler: reading the wrong word is visible
                    put32(k.pointer, handler);
                    put32(k.other, handler == kHandlerA ? kHandlerB : kHandlerA);
                    gReturns = false;
                    gSeen = {};
                    std::memset(mem(kSpCxx - 0x40u), 0x5e, 0x60u);
                    for (unsigned i = 0; i < 4u; ++i)
                        set(c, 4u + i, 0x1122334400000000ull + i);
                    set(c, 29u, kSpCxx);
                    set(c, 31u, kRa);
                    c.pc = k.address;
                    bool left = false;
                    try
                    {
                        k.native();
                    }
                    catch (const Left &)
                    {
                        left = true;
                    }
                    GA2T_CHECK(left && gSeen.calls == 1 && gSeen.which == handler && gSeen.pc == handler);
                    // the native's 0x10-byte frame, then the 0x10 ga2::call takes below it
                    GA2T_CHECK(gSeen.sp == kSpCxx - 0x20u);
                    GA2T_CHECK(gSeen.saved == kRa);
                    for (unsigned i = 0; i < 4u; ++i)
                        GA2T_CHECK(gSeen.a[i] == 0x1122334400000000ull + i);
                    // only the saved ra is written
                    uint64_t word = 0u;
                    std::memcpy(&word, mem(kSpCxx - 8u), 8);
                    GA2T_CHECK(word == 0x5e5e5e5e5e5e5e5eull);
                    std::memcpy(&word, mem(kSpCxx), 8);
                    GA2T_CHECK(word == 0x5e5e5e5e5e5e5e5eull);
                    GA2T_CHECK(get32(k.pointer) == handler);

                    // through the call-in thunk
                    gSeen = {};
                    set(c, 29u, kSpCxx);
                    set(c, 31u, kRa);
                    set(c, 4u, 7u);
                    c.pc = k.address;
                    left = false;
                    try
                    {
                        if (k.native == &Libc_CallTerminateHandler_C05515)
                            ::ga2::abi::callin<&Libc_CallTerminateHandler_C05515, 0u>(::ga2::g_arena, &c, &scope.runtime);
                        else if (k.native == &Libc_StdTerminate_C05586)
                            ::ga2::abi::callin<&Libc_StdTerminate_C05586, 0u>(::ga2::g_arena, &c, &scope.runtime);
                        else
                            ::ga2::abi::callin<&Libc_StdUnexpected_C05588, 0u>(::ga2::g_arena, &c, &scope.runtime);
                    }
                    catch (const Left &)
                    {
                        left = true;
                    }
                    ::ga2::g_env.ctx = &c;
                    GA2T_CHECK(left && gSeen.calls == 1 && gSeen.which == handler && gSeen.a[0] == 7u);
                    GA2T_CHECK(gSeen.sp == kSpCxx - 0x20u && gSeen.saved == kRa);

                    // a handler that returns: the process stops, the native never gets back to its caller
                    gReturns = true;
                    set(c, 29u, kSpCxx);
                    set(c, 31u, kRa);
                    c.pc = k.address;
                    int status = 0;
                    const std::string out = fatalOutput(k.native, status);
                    GA2T_CHECK(WIFSIGNALED(status) && WTERMSIG(status) == SIGABRT);
                    char expected[64];
                    std::snprintf(expected, sizeof expected, "the handler 0x%08x returned", handler);
                    GA2T_CHECK(out.find("[native] fatal: ") != std::string::npos);
                    GA2T_CHECK(out.find(k.what) != std::string::npos && out.find(expected) != std::string::npos);
                }
        }
        ::ga2::g_env = saved;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW184CxxRt);
} // namespace tests
GA2_END_DISC_NS
