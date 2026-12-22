#pragma once
// t176: a busy wait that polls RAM or a register does not let an equal-priority EE thread run, so what ends it is done from
// the checkpoint the wait holds at its back edge.
#include "w_t169_support.h"

namespace t176test
{
    inline std::function<void()> &atCheckpoint()
    {
        static std::function<void()> action;
        return action;
    }
    inline bool checkpoint(PS2Runtime &, R5900Context *)
    {
        if (atCheckpoint())
            atCheckpoint()();
        return true;
    }
    // Call from the waiting thread; the World restores the service when it ends.
    inline void onWait(PS2Runtime &runtime, std::function<void()> action)
    {
        atCheckpoint() = std::move(action);
        ::ga2::abi::g_checkpointService = &checkpoint;
        runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
    }
}
