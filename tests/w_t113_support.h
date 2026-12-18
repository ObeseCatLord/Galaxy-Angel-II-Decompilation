#pragma once
// Shared by the t113 tests: stub handlers for indirect calls (ga2::call). A stub is registered in the test function table at an
// address that holds no function; it records the registers the callee would see (a0-a3, f12, sp, the word the call-out leaves
// at sp + 0x10, which is the caller's ra), runs an optional hook, puts a result in v0 and returns through ra. Several stubs
// (slot 0..3) are available so a test can tell targets apart.
#include "w_t36_support.h"

#include <cstdint>
#include <functional>
#include <vector>

namespace t113test
{
    using namespace ::t36test;

    struct Seen
    {
        unsigned slot = 0;
        uint64_t a[4] = {};
        uint64_t sp = 0, ra = 0, savedAtSp16 = 0;
        float f12 = 0.0f;
        uint64_t v0 = 0; // what v0 held when the stub was entered
    };
    struct StubState
    {
        std::vector<Seen> seen;
        uint64_t result[4] = {0x8877665544332211ull, 0x8877665544332211ull, 0x8877665544332211ull, 0x8877665544332211ull};
        std::function<void(unsigned slot, const Seen &)> hook;
    };
    inline StubState &stubs()
    {
        static StubState s;
        return s;
    }

    template <unsigned N>
    void stubHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        Seen s;
        s.slot = N;
        for (unsigned i = 0; i < 4; ++i)
            s.a[i] = get(*ctx, 4u + i);
        s.sp = get(*ctx, 29u);
        s.ra = get(*ctx, 31u);
        s.savedAtSp16 = ::ga2::load<uint64_t>(static_cast<uint32_t>(s.sp) + 16u);
        s.f12 = ctx->f[12];
        s.v0 = get(*ctx, 2u);
        auto &st = stubs();
        st.seen.push_back(s);
        if (st.hook)
            st.hook(N, s);
        set(*ctx, 2u, st.result[N]);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }

    // Registers stubs in a runtime's function table and puts the old entries back.
    class StubTable
    {
    public:
        explicit StubTable(PS2Runtime &runtime) : runtime_(runtime) { stubs() = StubState{}; }
        ~StubTable()
        {
            for (auto it = olds_.rbegin(); it != olds_.rend(); ++it)
                runtime_.registerFunction(it->first, it->second);
            stubs() = StubState{};
        }
        template <unsigned N>
        bool add(uint32_t address)
        {
            olds_.emplace_back(address, runtime_.hasFunction(address) ? runtime_.lookupFunction(address) : PS2Runtime::RecompiledFunction{});
            return runtime_.registerFunction(address, &stubHandler<N>);
        }

    private:
        PS2Runtime &runtime_;
        std::vector<std::pair<uint32_t, PS2Runtime::RecompiledFunction>> olds_;
    };

    inline void fillRegisters(R5900Context &ctx)
    {
        for (unsigned reg = 1u; reg < 32u; ++reg)
            set(ctx, reg, 0x4b5a690000000000ull + reg);
    }
}
