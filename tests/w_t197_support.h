// t197 test support. A native is run from a seeded state, then the callee sequence of its listing is run by the test
// from the same state (written out independently): all guest memory below kSnap must come out the same. Scratch for the
// model's copies of the original's frame locals lies above the stack, outside the compared range.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t197.h"
#include "w_t115_support.h"

#include <cmath>
#include <cstdio>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t197test
{
    using namespace ::t115test;
    using ::ga2::gptr;

    constexpr uint32_t kSnap = 0x01f00000u, kScratch = 0x01fd0000u, kPacket = 0x00c00000u;

    inline void putF(uint32_t address, float f) { put32(address, floatBitsOf(f)); }
    inline float getF(uint32_t address) { return floatOf(get32(address)); }
    inline void putHalf(uint32_t address, uint32_t v)
    {
        const uint16_t h = static_cast<uint16_t>(v);
        std::memcpy(mem(address), &h, 2);
    }
    inline uint32_t half(uint32_t address)
    {
        uint16_t h;
        std::memcpy(&h, mem(address), 2);
        return h;
    }
    inline float bitsF(uint32_t v) { return floatOf(v); }
    inline uint64_t wide(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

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

    // Registers as a guest caller leaves them; VU0 vf0 = (0, 0, 0, 1).
    inline void fresh(Env &env)
    {
        env.prepare();
        env.ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
        ::ga2::g_env.ctx = &env.ctx;
    }

    // An open packet and the halfwords the 2D corner setters add.
    inline void openPacket()
    {
        std::memset(mem(kData_StateBlock_7f8d20), 0, 0x70u);
        put32(kData_StateBlock_7f8d20 + 0x10u, kPacket);
        put32(kData_StateBlock_7f8d20 + 0x64u, kPacket);
        putHalf(kData_Half_2cf368, 0x7000u);
        putHalf(kData_Half_2cf36c, 0x7900u);
    }
    // A texture object that can always be bound, with its size at +0x54/+0x56; the first doubleword also holds the
    // power-of-two buffer size 256 x 128.
    inline void seedTexture(uint32_t at, uint32_t width, uint32_t height)
    {
        const uint64_t desc = (8ull << 26) | (7ull << 30) | 0x3210u;
        std::memcpy(mem(at), &desc, 8);
        put32(at + 0x8u, 0x21u);
        put32(at + 0xcu, 1u);
        put32(at + 0x10u, 0xau);
        put32(at + 0x14u, 5u);
        putHalf(at + 0x54u, width);
        putHalf(at + 0x56u, height);
        *mem(at + 0x5au) = 0x10u;
    }

    // The pipeline's +0x20 function, at an address of this test: reports the room of the chunk through its second argument.
    constexpr uint32_t kRoom = 0x002bfe00u;
    inline void roomHandler(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        put32(static_cast<uint32_t>(get(*ctx, 5u)), 100u);
        set(*ctx, 2u, 0u);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }

    // origcheck loads the program's read-only data where memory is still empty when an original is entered: both sides of a
    // comparison must start with it (runNative is a macro only in origcheck builds, so normal runs stay strict).
    inline void clearState()
    {
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
    }

    template <class Seed, class Native, class Model>
    void same(Env &env, Seed seed, Native native, Model model, int line)
    {
        clearState();
        stubs().reset();
        fresh(env);
        seed();
        native();
        const std::vector<uint8_t> got(mem(0), mem(0) + kSnap);
        clearState();
        stubs().reset();
        fresh(env);
        seed();
        model();
        if (std::memcmp(got.data(), mem(0), kSnap) != 0)
        {
            size_t i = 0;
            while (got[i] == mem(0)[i])
                ++i;
            std::fprintf(stderr, "t197 line %d: first difference at %zx: got %02x want %02x\n", line, i, got[i], mem(0)[i]);
            GA2T_CHECK(false);
        }
        else
            GA2T_CHECK(true);
    }
    // Some memory below kSnap must have been written, so that a comparison is not between two untouched states.
    inline bool packetUsed()
    {
        for (uint32_t i = 0; i < 0x40u; i += 4u)
            if (get32(kPacket + i) != 0u)
                return true;
        return false;
    }
}
GA2_END_DISC_NS
