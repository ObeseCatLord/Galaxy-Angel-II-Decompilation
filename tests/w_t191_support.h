// t191 test support: a spy for the diagnostic formatter (each print's format and first argument) and the image oracle
// (the memory below the stacks after the native equals the memory after the listing's steps written out by hand).
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t91.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace t191test
{
    using namespace ::t36test;

    // The formats (of those printed here) that read an argument. The others leave whatever is in a1.. unused.
    inline bool takesArgument(uint32_t format)
    {
        return format == kData_Str_SndStartPrevious_t191 || format == kData_Str_SndModeBad_t191 ||
               format == kData_Str_SndStreamNumber_t191 || format == kData_Str_MpegWorkAlign_t191 ||
               format == kData_Str_2ee6e0_t91;
    }
    struct Print
    {
        uint32_t format;
        uint64_t first, second;
        bool operator==(const Print &o) const
        {
            return format == o.format && (!takesArgument(format) || first == o.first);
        }
    };
    inline std::vector<Print> &prints()
    {
        static std::vector<Print> all;
        return all;
    }
    // run after each print: what ends a loop that prints every round, native or recompiled
    inline std::function<void()> &onPrint()
    {
        static std::function<void()> action;
        return action;
    }
    inline void spyFormatter(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        const uint32_t list = static_cast<uint32_t>(get(*ctx, 8u));
        uint64_t two[2];
        std::memcpy(two, ::ga2::g_arena + list, 16);
        prints().push_back({static_cast<uint32_t>(get(*ctx, 7u)), two[0], two[1]});
        if (onPrint())
            onPrint()();
        set(*ctx, 2u, 1u);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }
    struct PrintSpy
    {
        PS2Runtime &runtime;
        PS2Runtime::RecompiledFunction old;
        explicit PrintSpy(PS2Runtime &rt)
            : runtime(rt), old(rt.hasFunction(kAddr_Libc_DiagnosticFormatter_C05841)
                                   ? rt.lookupFunction(kAddr_Libc_DiagnosticFormatter_C05841)
                                   : PS2Runtime::RecompiledFunction{})
        {
            GA2T_CHECK(runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, &spyFormatter));
            prints().clear();
            onPrint() = nullptr;
        }
        ~PrintSpy()
        {
            onPrint() = nullptr;
            runtime.registerFunction(kAddr_Libc_DiagnosticFormatter_C05841, old);
        }
    };

    constexpr uint32_t kImage = 0x01e00000u; // below every stack the tests use

    // Runs `native`, keeps the memory, puts the start back, runs `reference` and compares. True when equal and, unless
    // `unchanged`, different from the start.
    template <class Native, class Reference>
    bool sameImage(Native native, Reference reference, bool unchanged = false)
    {
        uint8_t *const base = ::ga2::g_arena;
        const std::vector<uint8_t> start(base, base + kImage);
        native();
        const std::vector<uint8_t> got(base, base + kImage);
        std::memcpy(base, start.data(), kImage);
        reference();
        if (std::memcmp(base, got.data(), kImage) != 0)
        {
            unsigned shown = 0;
            for (uint32_t i = 0; i < kImage && shown < 8u; i += 4u)
                if (std::memcmp(base + i, got.data() + i, 4) != 0)
                {
                    uint32_t g, w;
                    std::memcpy(&g, got.data() + i, 4);
                    std::memcpy(&w, base + i, 4);
                    std::fprintf(stderr, "t191 image %08x: got %08x want %08x\n", i, g, w);
                    ++shown;
                }
            return false;
        }
        const bool changed = start != got;
        std::memcpy(base, got.data(), kImage);
        if (changed == unchanged)
            std::fprintf(stderr, "t191 image: %s\n", unchanged ? "changed" : "nothing changed");
        return changed != unchanged;
    }
}
GA2_END_DISC_NS
