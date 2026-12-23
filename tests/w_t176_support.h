#pragma once
// t176: a busy wait that polls RAM or a register does not let an equal-priority EE thread run, so what ends it is done from
// the checkpoint the wait holds at its back edge.
#include "w_t169_support.h"

#include <cstdlib>

namespace t176test
{
    inline std::function<void()> &atCheckpoint()
    {
        static std::function<void()> action;
        return action;
    }
#ifdef runNative
    // The comparison with the recompiled originals (origcheck): only the scheduler's own service handles the event that is
    // due. Without it every later checkpoint is due too, and an original stops at its first one for good.
    inline decltype(::ga2::abi::g_checkpointService) &schedulerService()
    {
        static decltype(::ga2::abi::g_checkpointService) service = nullptr;
        return service;
    }
#endif
    inline bool checkpoint([[maybe_unused]] PS2Runtime &runtime, [[maybe_unused]] R5900Context *ctx)
    {
        if (atCheckpoint())
            atCheckpoint()();
#ifdef runNative
        if (schedulerService())
        {
            // The scheduler goes on only at an address with a function, as every address is in the game. The wait goes on
            // in place, so this one never runs.
            if (ctx && !runtime.hasFunction(ctx->pc))
                (void)runtime.registerFunction(ctx->pc, [](uint8_t *, R5900Context *, PS2Runtime *) { std::abort(); });
            return schedulerService()(runtime, ctx);
        }
#endif
        return true;
    }
    // Call from the waiting thread; the World restores the service when it ends.
    inline void onWait(PS2Runtime &runtime, std::function<void()> action)
    {
        atCheckpoint() = std::move(action);
#ifdef runNative
        if (::ga2::abi::g_checkpointService != &checkpoint)
            schedulerService() = ::ga2::abi::g_checkpointService;
#endif
        ::ga2::abi::g_checkpointService = &checkpoint;
        runtime.eeScheduler().postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, 1u);
    }
}
