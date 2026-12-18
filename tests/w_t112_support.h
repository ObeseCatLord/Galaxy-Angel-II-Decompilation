#pragma once
// Shared helpers of the t112 tests (indirect calls): up to four stub handlers registered in the test function table at addresses with
// no function (the table of tests/w_t80_table.cpp covers 0x100000 .. 0x2c0000), a fixture that installs the arena, a context and a
// runtime for natives that call through ga2::call, and the register pattern the cases start from. A stub records what the callee
// sees (a0-a3, t0, sp, gp, ra, f12 and the word at its sp), runs an optional hook (to change memory the way a callee could), sets
// v0 from a list of results (the last one repeats) and returns to ra as `jr ra` does.
#include "w_t36_support.h"

#include <algorithm>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

namespace t112test
{
    using namespace ::t36test;

    constexpr uint32_t kStack = 0x01fc0000u;
    constexpr uint32_t kStubBase = 0x002bff00u;
    constexpr uint64_t kReturn = 0x0000000000401230ull;
    constexpr uint64_t kJunk = 0x4b5a690000000000ull;

    struct Seen
    {
        uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, t0 = 0, sp = 0, gp = 0, ra = 0;
        uint32_t f12 = 0, stackWord = 0;
    };
    struct Stub
    {
        std::vector<Seen> seen;
        std::vector<uint64_t> results;
        uint64_t fallback = 0;
        void (*hook)(R5900Context &, unsigned) = nullptr;
    };
    inline Stub g_stubs[4];
    inline uint32_t stubAddress(unsigned n) { return kStubBase + 0x10u * n; }

    template <unsigned N>
    void stubHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        Stub &s = g_stubs[N];
        Seen v;
        v.a0 = get(*ctx, 4u);
        v.a1 = get(*ctx, 5u);
        v.a2 = get(*ctx, 6u);
        v.a3 = get(*ctx, 7u);
        v.t0 = get(*ctx, 8u);
        v.sp = get(*ctx, 29u);
        v.gp = get(*ctx, 28u);
        v.ra = get(*ctx, 31u);
        std::memcpy(&v.f12, &ctx->f[12], 4);
        v.stackWord = ::ga2::load<uint32_t>(static_cast<uint32_t>(v.sp));
        const unsigned index = static_cast<unsigned>(s.seen.size());
        s.seen.push_back(v);
        if (s.hook)
            s.hook(*ctx, index);
        const uint64_t result = s.results.empty() ? s.fallback : s.results[std::min<size_t>(index, s.results.size() - 1)];
        set(*ctx, 2u, result);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }
    inline PS2Runtime::RecompiledFunction stubFunction(unsigned n)
    {
        static const PS2Runtime::RecompiledFunction functions[4] = {&stubHandler<0>, &stubHandler<1>, &stubHandler<2>, &stubHandler<3>};
        return functions[n];
    }

    // Registers the first `count` stubs for the length of a case and puts the old table entries back.
    struct StubGuard
    {
        PS2Runtime &runtime;
        unsigned count;
        PS2Runtime::RecompiledFunction old[4]{};
        bool ok = true;
        StubGuard(PS2Runtime &rt, unsigned n) : runtime(rt), count(n)
        {
            for (unsigned i = 0; i < 4; ++i)
            {
                g_stubs[i] = Stub{};
                if (i < count)
                {
                    old[i] = runtime.hasFunction(stubAddress(i)) ? runtime.lookupFunction(stubAddress(i)) : PS2Runtime::RecompiledFunction{};
                    ok = runtime.registerFunction(stubAddress(i), stubFunction(i)) && ok;
                }
            }
        }
        ~StubGuard()
        {
            for (unsigned i = 0; i < count; ++i)
                runtime.registerFunction(stubAddress(i), old[i]);
            for (unsigned i = 0; i < 4; ++i)
                g_stubs[i] = Stub{};
        }
        StubGuard(const StubGuard &) = delete;
        StubGuard &operator=(const StubGuard &) = delete;
    };

    // A zeroed arena, a fresh context with every register but sp / ra set to a pattern, a runtime and the stubs.
    struct Fixture
    {
        R5900Context &ctx;
        RuntimeScope scope;
        StubGuard stubs;
        static R5900Context &prepare()
        {
            installArena();
            return installContext();
        }
        explicit Fixture(unsigned stubCount) : ctx(prepare()), scope(ctx), stubs(scope.runtime, stubCount)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, kJunk + reg);
            for (unsigned reg = 0u; reg < 32u; ++reg)
            {
                const float junk = 7.0f + static_cast<float>(reg);
                ctx.f[reg] = junk;
            }
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
        }
        bool ready() const { return scope.ready && stubs.ok; }
        PS2Runtime &runtime() { return scope.runtime; }
    };

    inline uint32_t floatBitsOf(float value)
    {
        uint32_t bits;
        std::memcpy(&bits, &value, 4);
        return bits;
    }
    inline uint64_t ld64(uint32_t address) { return ::ga2::load<uint64_t>(address); }
    inline uint16_t get16(uint32_t address)
    {
        uint16_t v;
        std::memcpy(&v, mem(address), 2);
        return v;
    }
    inline void put16(uint32_t address, uint16_t value) { std::memcpy(mem(address), &value, 2); }
}
