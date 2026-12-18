#pragma once
// Shared helpers of the t114 tests: stub handlers for ga2::call (registered in the test function table at addresses with no
// function) and a recording of what each stub saw.
#include "ga2gen.h"

#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t114
    {
        using namespace ::t36test;

        struct SeenCall
        {
            unsigned stub = 0;
            uint64_t a0 = 0, a1 = 0, a2 = 0, sp = 0, ra = 0;
            uint64_t frame[8] = {}; // the eight doublewords at StubLog::frameBase when the stub ran
        };

        // What the stubs record and answer. answers[n] is the 64-bit v0 of the n-th call (default 0); `hook` runs inside a
        // call (after it was recorded, before it returns) and may change guest memory.
        struct StubLog
        {
            std::vector<SeenCall> calls;
            std::vector<uint64_t> answers;
            std::function<void(unsigned stub, unsigned index)> hook;
            uint32_t frameBase = 0;
            void clear()
            {
                calls.clear();
                answers.clear();
                hook = nullptr;
                frameBase = 0;
            }
        };
        inline StubLog &log()
        {
            static StubLog l;
            return l;
        }

        template <unsigned N>
        void stubHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            StubLog &l = log();
            SeenCall c;
            c.stub = N;
            c.a0 = get(*ctx, 4u);
            c.a1 = get(*ctx, 5u);
            c.a2 = get(*ctx, 6u);
            c.sp = get(*ctx, 29u);
            c.ra = get(*ctx, 31u);
            if (l.frameBase != 0)
                for (unsigned i = 0; i < 8; ++i)
                    std::memcpy(&c.frame[i], mem(l.frameBase + i * 8u), 8);
            const unsigned index = static_cast<unsigned>(l.calls.size());
            l.calls.push_back(c);
            if (l.hook)
                l.hook(N, index);
            set(*ctx, 2u, index < l.answers.size() ? l.answers[index] : 0u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        constexpr unsigned kStubCount = 4;
        constexpr uint32_t kStubBase = 0x002bf000u; // stub n is at kStubBase + n * 0x100 (no function there)
        inline uint32_t stubAddress(unsigned n) { return kStubBase + n * 0x100u; }

        // Registers the stubs for the lifetime of the scope (restoring the previous entries).
        struct StubScope
        {
            PS2Runtime &runtime;
            PS2Runtime::RecompiledFunction old[kStubCount];
            explicit StubScope(PS2Runtime &rt) : runtime(rt)
            {
                const PS2Runtime::RecompiledFunction fns[kStubCount] = {&stubHandler<0>, &stubHandler<1>, &stubHandler<2>,
                                                                        &stubHandler<3>};
                for (unsigned n = 0; n < kStubCount; ++n)
                {
                    old[n] = runtime.hasFunction(stubAddress(n)) ? runtime.lookupFunction(stubAddress(n))
                                                                 : PS2Runtime::RecompiledFunction{};
                    GA2T_CHECK(runtime.registerFunction(stubAddress(n), fns[n]));
                }
                log().clear();
            }
            ~StubScope()
            {
                for (unsigned n = 0; n < kStubCount; ++n)
                    runtime.registerFunction(stubAddress(n), old[n]);
                log().clear();
            }
        };

        inline void w32(uint32_t address, uint32_t value) { put32(address, value); }
        inline uint32_t r32(uint32_t address) { return get32(address); }
        inline void w16(uint32_t address, uint16_t value) { std::memcpy(mem(address), &value, 2); }
        inline void w64(uint32_t address, uint64_t value) { std::memcpy(mem(address), &value, 8); }
        inline uint64_t r64(uint32_t address)
        {
            uint64_t v;
            std::memcpy(&v, mem(address), 8);
            return v;
        }
    }
}
GA2_END_DISC_NS
