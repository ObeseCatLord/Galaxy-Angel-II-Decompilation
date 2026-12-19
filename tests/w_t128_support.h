#pragma once
// t128 test support: restores the served context, the arena and the runtime of g_env on every path (a context left installed makes
// later suites' natives spin), on top of the t115 stub environment.
#include "ga2gen.h"

#include "w_t115_support.h"

namespace t128test
{
    using namespace ::t115test;

    struct EnvGuard
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        uint8_t *rdram = ::ga2::g_env.rdram;
        PS2Runtime *runtime = ::ga2::g_env.runtime;
        uint8_t *arena = ::ga2::g_arena;
        ~EnvGuard()
        {
            ::ga2::g_env.ctx = ctx;
            ::ga2::g_env.rdram = rdram;
            ::ga2::g_env.runtime = runtime;
            ::ga2::g_arena = arena;
        }
    };

    inline bool entered(const Env &env, bool guest) { return !guest || env.ctx.pc == kReturn; }
    inline uint64_t sext32(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}
