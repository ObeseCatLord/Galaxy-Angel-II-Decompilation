#pragma once
// t115 test support: stub handlers for indirect calls and a call environment that serves a native both as a guest entry
// (through the call-in thunk, registers set, pc == entry) and as a C++ call. Template: tests/w_t110_tests.cpp.
#include "ga2gen.h"

#include "w_t36_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

namespace t115test
{
    using namespace ::t36test;

    constexpr uint32_t kStack = 0x01fc0000u;
    constexpr uint32_t kReturn = 0x00401230u;
    constexpr unsigned kStubs = 4u;
    // ga2::call lowers sp by another 16 bytes (a call-out's own minimum frame) below the native's frame before it enters the
    // callee, so a stub's sp is the native's frame base minus this; the native's frame words are at stub sp + this.
    constexpr uint32_t kCalloutGap = 0x10u;
    inline constexpr uint32_t stubAddress(unsigned n) { return 0x002bff00u + 0x40u * n; }
    // The value the harness puts in every register before a call (distinct per register; upper halves set).
    inline constexpr uint64_t pattern(unsigned reg) { return 0x4b5a690000000000ull + reg; }
    inline uint32_t floatBitsOf(float f)
    {
        uint32_t b;
        std::memcpy(&b, &f, 4);
        return b;
    }
    inline float floatOf(uint32_t b)
    {
        float f;
        std::memcpy(&f, &b, 4);
        return f;
    }

    struct Seen
    {
        unsigned stub = 0;
        uint64_t a0 = 0, a1 = 0, a2 = 0, a3 = 0, gp = 0, sp = 0, ra = 0;
        uint32_t f12 = 0, f20 = 0, f21 = 0, f22 = 0;
        uint32_t peek = 0;            // the word at Stubs::peekAddress when the stub ran
        std::array<uint64_t, 10> frame{}; // the ten doublewords of the frame the native built (at stub sp + kCalloutGap)
    };
    struct StubState
    {
        std::vector<Seen> seen;
        std::array<std::vector<uint64_t>, kStubs> results; // per stub: the v0 of its n-th call (0 beyond the list)
        std::array<unsigned, kStubs> served{};
        uint32_t peekAddress = 0;
        void (*effect)(unsigned stub, R5900Context *ctx) = nullptr; // runs inside the stub (a callee's writes to guest memory)
        void reset()
        {
            seen.clear();
            for (auto &r : results)
                r.clear();
            served.fill(0u);
            peekAddress = 0;
            effect = nullptr;
        }
    };
    inline StubState &stubs()
    {
        static StubState state;
        return state;
    }

    template <unsigned N>
    void stubHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        StubState &s = stubs();
        Seen seen;
        seen.stub = N;
        seen.a0 = get(*ctx, 4u);
        seen.a1 = get(*ctx, 5u);
        seen.a2 = get(*ctx, 6u);
        seen.a3 = get(*ctx, 7u);
        seen.gp = get(*ctx, 28u);
        seen.sp = get(*ctx, 29u);
        seen.ra = get(*ctx, 31u);
        seen.f12 = floatBitsOf(ctx->f[12]);
        seen.f20 = floatBitsOf(ctx->f[20]);
        seen.f21 = floatBitsOf(ctx->f[21]);
        seen.f22 = floatBitsOf(ctx->f[22]);
        if (s.peekAddress != 0u)
            seen.peek = ::ga2::load<uint32_t>(s.peekAddress);
        for (unsigned i = 0; i < seen.frame.size(); ++i)
            seen.frame[i] = ::ga2::load<uint64_t>(static_cast<uint32_t>(seen.sp) + kCalloutGap + 8u * i);
        s.seen.push_back(seen);
        if (s.effect)
            s.effect(N, ctx);
        const unsigned n = s.served[N]++;
        set(*ctx, 2u, n < s.results[N].size() ? s.results[N][n] : 0ull);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }

    // One test case's world: arena, context, runtime and the four stubs registered at stubAddress(0..3) (the old table
    // entries are put back afterwards). prepare() sets every register to pattern(reg) except sp and ra.
    struct Env
    {
        R5900Context &ctx;
        ::t36test::RuntimeScope scope;
        std::array<PS2Runtime::RecompiledFunction, kStubs> old{};
        bool ok = false;
        static R5900Context &boot()
        {
            installArena();
            return installContext();
        }
        Env() : ctx(boot()), scope(ctx)
        {
            ok = scope.ready;
            if (!ok)
                return;
            auto &runtime = scope.runtime;
            const PS2Runtime::RecompiledFunction handlers[kStubs] = {&stubHandler<0>, &stubHandler<1>, &stubHandler<2>,
                                                                      &stubHandler<3>};
            for (unsigned i = 0; i < kStubs; ++i)
            {
                old[i] = runtime.hasFunction(stubAddress(i)) ? runtime.lookupFunction(stubAddress(i))
                                                             : PS2Runtime::RecompiledFunction{};
                ok = runtime.registerFunction(stubAddress(i), handlers[i]) && ok;
            }
            stubs().reset();
        }
        ~Env()
        {
            if (!scope.ready)
                return;
            for (unsigned i = 0; i < kStubs; ++i)
                scope.runtime.registerFunction(stubAddress(i), old[i]);
        }
        void prepare()
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, pattern(reg));
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            for (unsigned f = 0; f < 32u; ++f)
                ctx.f[f] = floatOf(0x3f000000u + f);
        }
        // The registers a native must leave as it found them: s0-s7, fp, gp, sp, ra and f20-f22 (callee-saved).
        bool preserved()
        {
            bool good = true;
            for (unsigned reg : {16u, 17u, 18u, 19u, 20u, 21u, 22u, 23u, 28u, 29u, 30u, 31u})
            {
                const uint64_t expect = reg == 29u ? kStack : reg == 31u ? kReturn : pattern(reg);
                good = good && get(ctx, reg) == expect;
            }
            for (unsigned f : {20u, 21u, 22u})
                good = good && floatBitsOf(ctx.f[f]) == 0x3f000000u + f;
            return good;
        }
    };

    inline void put16(uint32_t addr, uint16_t v) { std::memcpy(mem(addr), &v, 2); }
    inline void put64(uint32_t addr, uint64_t v) { std::memcpy(mem(addr), &v, 8); }
    inline uint16_t get16(uint32_t addr)
    {
        uint16_t v;
        std::memcpy(&v, mem(addr), 2);
        return v;
    }
    inline uint64_t get64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, mem(addr), 8);
        return v;
    }
    // An object whose vtable (at `table`) has the thunk slot at `slot`: halfword adjust, function word.
    inline void vtableSlot(uint32_t object, uint32_t table, uint32_t slot, int16_t adjust, uint32_t function)
    {
        put32(object, table);
        put16(table + slot, static_cast<uint16_t>(adjust));
        put32(table + slot + 4u, function);
    }
}

namespace t115test
{
    template <class T>
    inline void pushArg(R5900Context &c, unsigned &ints, unsigned &, T v)
    {
        set(c, ints++, ::ga2::abi::toRaw(v));
    }
    inline void pushArg(R5900Context &c, unsigned &, unsigned &floats, float v) { c.f[floats++] = v; }

    // Calls Fn as a guest entry (registers per the calling rule, pc == entry, through the call-in thunk) or as a C++ call and
    // returns the result as the 64-bit register image (v0 for a guest entry, the sign-extended value for a C++ call).
    template <auto Fn, class... A>
    uint64_t invoke(Env &env, bool guest, uint32_t entry, A... args)
    {
        using R = decltype(Fn(args...));
        if (guest)
        {
            unsigned ints = 4u, floats = 12u;
            (pushArg(env.ctx, ints, floats, args), ...);
            env.ctx.pc = entry;
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
            return get(env.ctx, 2u);
        }
        env.ctx.pc = 0x00400100u; // not the entry: a C++ call
        if constexpr (std::is_void_v<R>)
        {
            Fn(args...);
            return 0u;
        }
        else
            return ::ga2::abi::toRaw(Fn(args...));
    }
}
