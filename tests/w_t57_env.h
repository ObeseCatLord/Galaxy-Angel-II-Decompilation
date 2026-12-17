#pragma once
// Shared environment of the t57 tests: a live scheduler context with a valid sp, a heap seeded with one free block (as the
// t47 and t49 tests do), and small helpers.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t36.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t57env
    {
        using namespace ::t36test;
        constexpr uint32_t kBlock57 = 0x00a00000u;
        constexpr uint32_t kBlockSize57 = 0x10000u;
        constexpr uint32_t kStack57 = 0x01fc0000u;

        // The served context is taken away again when the test is done (a leftover one makes later suites' natives spin).
        struct Env57
        {
            R5900Context *old = ::ga2::g_env.ctx;
            R5900Context &ctx;
            RuntimeScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            Env57() : ctx(boot()), scope(ctx) { reseed(); }
            ~Env57() { ::ga2::g_env.ctx = old; }
            void reseed()
            {
                installArena();
                seedHeap(kData_Heap_Default, kBlock57, kBlockSize57);
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // vf0 = (0, 0, 0, 1), Q = 1 as the runtime's main thread has them
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack57);
                set(ctx, 31u, 0x12345678u);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
            }
        };

        inline ::ga2::gptr<void> allocate57(uint32_t bytes)
        {
            return C00022(::ga2::gptr<void>(kData_Heap_Default), bytes, 16u, ::ga2::gptr<const char>(0u), ::ga2::gptr<const char>(0u), 0u);
        }
        inline std::vector<uint8_t> snapshot57(uint32_t from, uint32_t bytes) { return std::vector<uint8_t>(mem(from), mem(from) + bytes); }
        // the heap object, its statistics and the pool the seed made
        inline std::vector<uint8_t> heapImage57()
        {
            std::vector<uint8_t> image = snapshot57(kData_Heap_Default - 0x100u, 0x300u);
            const std::vector<uint8_t> pool = snapshot57(kBlock57, kBlockSize57 + 0x40u);
            image.insert(image.end(), pool.begin(), pool.end());
            return image;
        }
        inline void putString57(uint32_t at, const std::string &text) { std::memcpy(mem(at), text.c_str(), text.size() + 1); }
    }
}
GA2_END_DISC_NS
