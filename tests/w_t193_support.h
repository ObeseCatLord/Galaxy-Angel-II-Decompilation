// t193 test support: printf of the diagnostic printer captured, and a thread to run a native on (the sound lock asks for
// the thread id). Built on the t169 World.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t165.h"
#include "ga2/data_addr_wave_t185.h"
#include "w_t169_support.h"

#include <cstring>
#include <initializer_list>
#include <string>

GA2_BEGIN_DISC_NS
namespace t193test
{
    using namespace ::t169test;

    constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
    inline std::string g_printed;

    inline void captureEmit(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        const char c = static_cast<char>(get(*ctx, 6u) & 0xffu);
        if (c != '\0')
            g_printed.push_back(c);
        set(*ctx, 2u, 1u);
        ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
    }
    inline void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
    inline uint32_t half(uint32_t at)
    {
        uint16_t h;
        std::memcpy(&h, mem(at), 2);
        return h;
    }
    inline void putHalf(uint32_t at, uint32_t v)
    {
        const uint16_t h = static_cast<uint16_t>(v);
        std::memcpy(mem(at), &h, 2);
    }
    inline void seedPrinter(PS2Runtime &runtime)
    {
        constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        const uint32_t base = tables[GA2_DISC];
        for (unsigned i = 0u; i < 89u; ++i)
            put32(base + i * 4u, kFormatter + 0x7ccu);
        put32(base + 4u * static_cast<uint32_t>('d' - ' '), kFormatter + 0x364u);
        std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
        runtime.registerFunction(kFormatter + 0x59cu, &captureEmit);
        runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>);
        runtime.registerFunction(kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit);
        g_printed.clear();
    }
    // Runs `body` on an EE thread.
    template <class Fn>
    void onThread(World &world, Fn body)
    {
        world.run(body, [](R5900Context &, PS2Runtime &) {}, 2);
    }
}
GA2_END_DISC_NS
