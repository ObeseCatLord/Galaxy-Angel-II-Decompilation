#pragma once
// Fixture of the t179 suites: the t169 World (a runtime with the lockstep effect log) with kernel calls answered from a
// script, so that the call numbers, a0..a3 and the results are the test's own and no kernel object has to exist.
#include "w_t169_support.h"

namespace t179test
{
    using namespace ::t169test;

    // A kernel call the script expects: number, a0..a3 as the kernel receives them, and the v0 it answers.
    inline Effect K(int32_t number, uint64_t a0, uint64_t a1, uint64_t a2, uint64_t a3, uint64_t result = 0u)
    {
        Effect e;
        e.kind = Effect::Syscall;
        e.addr = static_cast<uint32_t>(number);
        e.args = {a0, a1, a2, a3};
        e.lo = result;
        return e;
    }

    template <class Fn>
    bool replayKernel(World &world, const std::vector<Effect> &script, Fn &&fn)
    {
        return world.replay(script, [&] {
            ::ga2::diff::detail::log().serveSyscalls = true;
            fn();
        });
    }
}
