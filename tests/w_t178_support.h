#pragma once
// t178 test support: diagnostics captured from C05848 (format table seeded, the formatter C05841 run for real) and the Axl
// packet state of a steady frame.
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "w_t115_support.h"

#include <cstring>
#include <string>
#include <utility>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t178
    {
        using namespace ::t115test;

        constexpr uint32_t kBlk20 = kData_StateBlock_7f8d20;
        constexpr uint32_t kBlk80 = kData_StateBlock_7f8d20 + 0x60u;
        constexpr uint32_t kBuf = 0x00c00000u;

        inline std::string &printed()
        {
            static std::string text;
            return text;
        }
        inline void captureEmit(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            const char c = static_cast<char>(get(*ctx, 6u));
            if (c != '\0')
                printed().push_back(c);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }
        inline void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        struct Diagnostics
        {
            PS2Runtime &runtime;
            std::vector<std::pair<uint32_t, PS2Runtime::RecompiledFunction>> saved;
            explicit Diagnostics(PS2Runtime &r) : runtime(r)
            {
                constexpr uint32_t tables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
                constexpr uint32_t formatter = kAddr_Libc_DiagnosticFormatter_C05841;
                const std::pair<uint32_t, PS2Runtime::RecompiledFunction> handlers[]{
                    {formatter + 0x59cu, &captureEmit},
                    {formatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>},
                    {kAddr_Libc_EmitBufferedDiagnosticChar_C05842, &captureEmit}};
                for (const auto &h : handlers)
                {
                    saved.emplace_back(h.first, runtime.hasFunction(h.first) ? runtime.lookupFunction(h.first)
                                                                            : PS2Runtime::RecompiledFunction{});
                    ::ga2test::check(runtime.registerFunction(h.first, h.second), "diagnostic stub", GA2_DISC_NAME, __LINE__);
                }
                const uint32_t base = tables[GA2_DISC];
                for (unsigned index = 0u; index < 89u; ++index)
                    put32(base + index * 4u, formatter + 0x7ccu);
                const auto bind = [&](const char *chars, uint32_t offset) {
                    for (; *chars; ++chars)
                        put32(base + 4u * static_cast<uint32_t>(*chars - ' '), formatter + offset);
                };
                bind("-", 0xbc);
                bind("+", 0xc4);
                bind("0", 0xcc);
                bind("123456789", 0xd4);
                bind("di", 0x364);
                bind("x", 0x278);
                bind("s", 0x5a4);
                std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
                std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
                printed().clear();
            }
            ~Diagnostics()
            {
                for (auto it = saved.rbegin(); it != saved.rend(); ++it)
                    runtime.registerFunction(it->first, it->second);
            }
        };

        // Nothing open, no double-buffer switch: the next packet starts at kBuf.
        inline void packetState()
        {
            std::memset(mem(kBlk20), 0, 0x70u);
            put32(kBlk20 + 0xcu + 4u, kBuf);
            put32(kBlk80 + 4u, kBuf);
            std::memset(mem(kBuf), 0, 0x2000u);
        }
        inline uint32_t packetBase() { return get32(kBlk80 + 4u); }
    }
}
GA2_END_DISC_NS
