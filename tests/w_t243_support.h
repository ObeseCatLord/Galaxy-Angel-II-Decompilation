// t243 test support: kernel calls answered by a stub installed as the guest's override of the call number.
#pragma once
#include "ga2gen.h"

#include "w_t236_support.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace t243test
{
    using namespace t236test;

    // A guest callback sees the original frame; a native call-out may add its minimum frame.
    inline bool callbackSp243(uint32_t sp, uint32_t frameSize)
    {
        return sp == kSp - frameSize || sp == kSp - frameSize - ::t115test::kCalloutGap;
    }

    constexpr uint32_t kKernelStub = 0x002bfc40u, kCallStub = 0x002bfc80u;

    struct Kernel243
    {
        int calls = 0;
        uint64_t arg[4]{};
        uint32_t words[3]{};
        uint64_t result = 0u;
        uint32_t copyWord = 0u; // written to *a0 when copies is set (the copy system call)
        bool copies = false;
    };
    inline Kernel243 &kernel243()
    {
        static Kernel243 k;
        return k;
    }
    inline void kernelStub243(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        Kernel243 &k = kernel243();
        ++k.calls;
        for (unsigned i = 0u; i < 4u; ++i)
            k.arg[i] = get(*ctx, 4u + i);
        const uint32_t block = static_cast<uint32_t>(k.arg[1]);
        if (k.copies)
            put32(static_cast<uint32_t>(k.arg[0]), k.copyWord);
        else if (block >= 0x00100000u && block < 0x02000000u)
            for (unsigned i = 0u; i < 3u; ++i)
                k.words[i] = get32(block + 4u * i);
        set(*ctx, 2u, k.result);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }
    inline void serveKernel243(World &world, uint32_t number)
    {
        kernel243() = Kernel243{};
        world.runtime.registerFunction(kKernelStub, &kernelStub243);
        world.runtime.setEeSyscallOverride(world.ram, number, kKernelStub);
    }

    // A callback reached through a pointer: what it was given, and what it answers.
    struct Called243
    {
        int calls = 0;
        uint64_t arg[4]{};
        uint64_t gp = 0u;
        uint32_t sp = 0u;
        uint64_t result = 0u;
    };
    inline Called243 &called243()
    {
        static Called243 c;
        return c;
    }
    inline void callStub243(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        Called243 &c = called243();
        ++c.calls;
        for (unsigned i = 0u; i < 4u; ++i)
            c.arg[i] = get(*ctx, 4u + i);
        c.gp = get(*ctx, 28u);
        c.sp = static_cast<uint32_t>(get(*ctx, 29u));
        set(*ctx, 2u, c.result);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }
    inline void serveCallback243(World &world)
    {
        called243() = Called243{};
        world.runtime.registerFunction(kCallStub, &callStub243);
    }
}
GA2_END_DISC_NS
