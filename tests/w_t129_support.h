#pragma once
// t129 test helpers: the context guard (the served context is taken away again on every path) and a stub that also records t0/t1.
#include "ga2gen.h"

#include "w_t115_support.h"

#include <cstdint>
#include <vector>

namespace t129test
{
    using namespace ::t115test;

    // Restores g_env.ctx when the test case ends, whatever the path (a leftover context makes later suites spin).
    struct CtxGuard
    {
        R5900Context *old = ::ga2::g_env.ctx;
        ~CtxGuard() { ::ga2::g_env.ctx = old; }
    };

    struct WideCall
    {
        uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, t1 = 0, sp = 0;
    };
    inline std::vector<WideCall> &wideCalls()
    {
        static std::vector<WideCall> calls;
        return calls;
    }
    // Set by a test: the word written by the first call of the wide stub (a callee that changes the caller's list).
    inline uint32_t &wideShrinkAddress() { static uint32_t v = 0; return v; }
    inline uint32_t &wideShrinkValue() { static uint32_t v = 0; return v; }
    inline void wideStub(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        WideCall c;
        c.a0 = get(*ctx, 4u);
        c.a1 = get(*ctx, 5u);
        c.a2 = get(*ctx, 6u);
        c.a3 = get(*ctx, 7u);
        c.t0 = get(*ctx, 8u);
        c.t1 = get(*ctx, 9u);
        c.sp = get(*ctx, 29u);
        if (wideCalls().empty() && wideShrinkAddress() != 0u)
            put32(wideShrinkAddress(), wideShrinkValue());
        wideCalls().push_back(c);
        set(*ctx, 2u, 0x1234567800000000ull | wideCalls().size());
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }

    // Replaces the function table entry at `address` for the scope's lifetime.
    struct Binding
    {
        PS2Runtime &runtime;
        uint32_t address;
        PS2Runtime::RecompiledFunction old;
        Binding(PS2Runtime &rt, uint32_t a, PS2Runtime::RecompiledFunction fn)
            : runtime(rt), address(a), old(rt.hasFunction(a) ? rt.lookupFunction(a) : PS2Runtime::RecompiledFunction{})
        {
            runtime.registerFunction(address, fn);
        }
        ~Binding() { runtime.registerFunction(address, old); }
    };
}
