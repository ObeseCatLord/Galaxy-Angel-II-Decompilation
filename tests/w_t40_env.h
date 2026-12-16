#pragma once
// Test environment for wave t40: a live scheduler call environment (the natives run as they do when entered from
// recompiled code when a test calls enter(kAddr_X) first, and as plain C++ when it calls enter(0)).
#include "ga2gen.h"

#include "ps2_runtime.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t40
    {
        inline uint32_t rd(uint32_t addr)
        {
            uint32_t v;
            std::memcpy(&v, ::ga2test::mem(addr), sizeof v);
            return v;
        }
        inline void wr(uint32_t addr, uint32_t v) { std::memcpy(::ga2test::mem(addr), &v, sizeof v); }
        inline uint8_t rb(uint32_t addr) { return *::ga2test::mem(addr); }
        inline void wb(uint32_t addr, uint8_t v) { *::ga2test::mem(addr) = v; }
        inline void put(uint32_t addr, const char *s) { std::memcpy(::ga2test::mem(addr), s, std::strlen(s) + 1); }
        inline uint32_t fbits(float f)
        {
            uint32_t b;
            std::memcpy(&b, &f, sizeof b);
            return b;
        }
        inline float bitsf(uint32_t b)
        {
            float f;
            std::memcpy(&f, &b, sizeof f);
            return f;
        }
        // One literal per disc, in the order zettai, mugen-1, mugen-2, eigou-1, eigou-2.
        template <class T>
        inline T perDisc(T z, T m1, T m2, T e1, T e2)
        {
            const T all[]{z, m1, m2, e1, e2};
            return all[GA2_DISC];
        }

        struct GEnv
        {
            static constexpr uint32_t kStack = 0x001ff000u;
            static constexpr uint32_t kReturn = 0x002b0000u;
            R5900Context *oldContext = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            uint8_t *oldArena = ::ga2::g_arena;
            PS2Runtime runtime;
            R5900Context *ctx{};
            uint64_t seeded[32]{};
            GEnv()
            {
                ::ga2test::installArena();
                ctx = &::ga2test::installContext();
                runtime.eeScheduler().reset(::ga2::g_arena, *ctx);
                runtime.eeScheduler().bindMainContextForSyscall(*ctx, ::ga2::g_arena);
                ::ga2::g_env.runtime = &runtime;
                for (unsigned i = 1; i < 32; ++i)
                {
                    seeded[i] = 0x1234000000000000ull + i;
                    ctx->r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull + i), static_cast<int64_t>(seeded[i]));
                }
                enter(0u);
            }
            ~GEnv()
            {
                ::ga2::g_env.ctx = oldContext;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_arena = oldArena;
            }
            void set(unsigned r, uint64_t v)
            {
                seeded[r] = v;
                ::ga2::abi::setScalarReg(ctx->r[r], v);
            }
            uint64_t reg(unsigned r) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[r])); }
            uint64_t upper(unsigned r) const { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx->r[r], 8))); }
            void enter(uint32_t pc)
            {
                // a fresh scheduler turn each time: the delay loops of the natives spin many cycles and a checkpoint that
                // came due would otherwise end the run (natives cannot serve one without fibers)
                runtime.eeScheduler().reset(::ga2::g_arena, *ctx);
                runtime.eeScheduler().bindMainContextForSyscall(*ctx, ::ga2::g_arena);
                ctx->pc = pc;
                ctx->branch_pc = 0x00dec0deu;
                ctx->in_delay_slot = true;
                set(29u, kStack);
                set(31u, kReturn);
            }
            // back at the return address through the JR at jrSite, frame popped, ra and the callee-saved registers intact
            bool returned(uint32_t jrSite) const
            {
                if (ctx->pc != kReturn || ctx->branch_pc != jrSite || ctx->in_delay_slot || reg(29u) != kStack || reg(31u) != kReturn)
                    return false;
                for (unsigned r = 16; r <= 23; ++r)
                    if (reg(r) != seeded[r] || upper(r) != 0xabc0000000000000ull + r)
                        return false;
                return reg(30u) == seeded[30] && upper(30u) == 0xabc0000000000000ull + 30u;
            }
        };
    }
}
GA2_END_DISC_NS
