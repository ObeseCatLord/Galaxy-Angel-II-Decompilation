#pragma once
// Shared helpers of the t111 indirect-call tests: stub handlers registered in the test function table at addresses that
// hold no function (tests/w_t80_table.cpp), each recording what the callee sees (a0, a1, a2, sp, ra, s0) and returning a
// scripted v0. The original table entries are restored afterwards.
#include "ga2gen.h"

#include "w_t57_env.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t111test
    {
        using namespace ::t36test;
        using namespace t57env;

        constexpr uint32_t kStubAddr[4] = {0x002bff00u, 0x002bff40u, 0x002bff80u, 0x002bffc0u};
        constexpr uint64_t kJunk = 0x4b5a690000000000ull;
        constexpr uint32_t kReturn = 0x00401230u;

        struct Rec
        {
            unsigned id;
            uint64_t a0, a1, a2, sp, ra, s0;
        };
        inline std::vector<Rec> &recs()
        {
            static std::vector<Rec> r;
            return r;
        }
        // scripted results per stub, consumed one per call (0 when the script is empty)
        inline std::vector<uint64_t> &script(unsigned id)
        {
            static std::vector<uint64_t> s[4];
            return s[id];
        }
        using HookFn = void (*)(unsigned id, size_t callIndex);
        inline HookFn &hook()
        {
            static HookFn h = nullptr;
            return h;
        }

        template <unsigned Id>
        void stubFn(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            recs().push_back({Id, get(*ctx, 4u), get(*ctx, 5u), get(*ctx, 6u), get(*ctx, 29u), get(*ctx, 31u), get(*ctx, 16u)});
            const size_t index = recs().size() - 1u;
            uint64_t result = 0;
            std::vector<uint64_t> &queue = script(Id);
            if (!queue.empty())
            {
                result = queue.front();
                queue.erase(queue.begin());
            }
            if (hook())
                hook()(Id, index);
            set(*ctx, 2u, result);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        struct StubScope
        {
            PS2Runtime &runtime;
            PS2Runtime::RecompiledFunction old[4];
            explicit StubScope(PS2Runtime &rt) : runtime(rt)
            {
                for (unsigned i = 0; i < 4u; ++i)
                    old[i] = runtime.hasFunction(kStubAddr[i]) ? runtime.lookupFunction(kStubAddr[i]) : PS2Runtime::RecompiledFunction{};
                GA2T_CHECK(runtime.registerFunction(kStubAddr[0], &stubFn<0>));
                GA2T_CHECK(runtime.registerFunction(kStubAddr[1], &stubFn<1>));
                GA2T_CHECK(runtime.registerFunction(kStubAddr[2], &stubFn<2>));
                GA2T_CHECK(runtime.registerFunction(kStubAddr[3], &stubFn<3>));
                clear();
            }
            ~StubScope()
            {
                for (unsigned i = 0; i < 4u; ++i)
                    runtime.registerFunction(kStubAddr[i], old[i]);
                clear();
            }
            static void clear()
            {
                recs().clear();
                for (unsigned i = 0; i < 4u; ++i)
                    script(i).clear();
                hook() = nullptr;
            }
        };

        // every general register junk, then the stack and return address of the call
        inline void junkRegisters(R5900Context &ctx, uint32_t sp)
        {
            for (unsigned reg = 1u; reg < 32u; ++reg)
                set(ctx, reg, kJunk + reg);
            set(ctx, 29u, sp);
            set(ctx, 31u, kReturn);
        }
        inline void put16(uint32_t at, uint16_t v) { std::memcpy(mem(at), &v, 2); }
        inline void put64(uint32_t at, uint64_t v) { std::memcpy(mem(at), &v, 8); }
        inline uint64_t get64(uint32_t at)
        {
            uint64_t v;
            std::memcpy(&v, mem(at), 8);
            return v;
        }
        // the callee-saved registers, sp and ra the caller had are the caller's again
        inline bool callerState(const R5900Context &ctx, uint32_t sp)
        {
            bool ok = get(ctx, 29u) == sp && get(ctx, 31u) == kReturn;
            for (unsigned reg = 16u; reg <= 23u; ++reg)
                ok = ok && get(ctx, reg) == kJunk + reg;
            return ok && get(ctx, 28u) == kJunk + 28u && get(ctx, 30u) == kJunk + 30u;
        }
    }
}
GA2_END_DISC_NS
