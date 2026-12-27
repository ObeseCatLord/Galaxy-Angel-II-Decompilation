#pragma once
#include "w_t115_support.h"

#include <cstdint>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t734test
{
    // The dispatch table is shared by every disc and runtime in this process.
    // Unwind in reverse order so a nested registration restores its predecessor.
    class ScopedCallbacks
    {
        using Handler = PS2Runtime::RecompiledFunction;
        struct Entry { uint32_t pc; Handler previous; };
        PS2Runtime &runtime;
        std::vector<Entry> saved;

    public:
        explicit ScopedCallbacks(PS2Runtime &rt) : runtime(rt) {}
        ScopedCallbacks(const ScopedCallbacks &) = delete;
        ScopedCallbacks &operator=(const ScopedCallbacks &) = delete;

        bool install(uint32_t pc, Handler fn)
        {
            saved.push_back({pc, runtime.hasFunction(pc) ? runtime.lookupFunction(pc) : Handler{}});
            if (runtime.registerFunction(pc, fn))
                return true;
            saved.pop_back();
            return false;
        }

        ~ScopedCallbacks()
        {
            for (auto i = saved.rbegin(); i != saved.rend(); ++i)
                GA2T_CHECK(runtime.replaceFunction(i->pc, i->previous));
        }
    };
}
GA2_END_DISC_NS
