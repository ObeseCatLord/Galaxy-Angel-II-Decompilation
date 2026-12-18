// Art-free test of the wave t100 diagnostic stub C04339 (compiled once per disc): the SOUND_SetDTSMode error line that continues
// into the DTS banner. The buffered diagnostic printer runs for real behind the t94 style output capture (the formatter's character
// callback records every character); the string address is the listing's lui / addiu pair.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100.h"
#include "ga2/data_addr_wave_t85.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kEie100 = 0x00010000u;
        constexpr uint32_t kFormatTables100[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter100 = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit100 = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        std::vector<uint32_t> g_chars100;

        void captureEmit100(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_chars100.push_back(static_cast<uint32_t>(::t36test::get(*ctx, 6u)) & 0xffu);
            ::t36test::set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(::t36test::get(*ctx, 31u));
        }

        void seedFormatTable100()
        {
            const uint32_t base = kFormatTables100[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                ::t36test::put32(base + index * 4u, kFormatter100 + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    ::t36test::put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter100 + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        std::vector<uint32_t> expectChars(const std::vector<std::string> &messages)
        {
            std::vector<uint32_t> chars;
            for (const std::string &m : messages)
            {
                for (const char ch : m)
                    chars.push_back(static_cast<uint8_t>(ch));
                chars.push_back(0u); // the formatter ends every print with the terminator
            }
            return chars;
        }

        constexpr uint32_t L100(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
        // The lui / addiu pair of each listing (the format string address the stub loads into a0).
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Str_2e7aa0_t100 == L100(0x2E, 0x7AA0));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Str_2e7aa0_t100 == L100(0x30, 0x5230));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Str_2e7aa0_t100 == L100(0x2F, -0x68C0));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Str_2e7aa0_t100 == L100(0x31, 0x3A98));
#else
        static_assert(kData_Str_2e7aa0_t100 == L100(0x30, 0x66C0));
#endif
    } // namespace

    int runWT100SoundSetDtsMode()
    {
        const int before = counters().failures;
        const char *const banner[] = {"DTS not enabled. Set SOUND_DTS_ENABLE to 1 (in Sound.C)\n", "The DTS encode routine that you are attempting to call\n",
                                      "is a propriety technology. In order to utilize this\n", "technology a licensing agreement is required.\n",
                                      "The DTS SDK can be obtained from DTS.\n"};
        for (const bool interrupts : {true, false})
        {
            installArena();
            R5900Context &ctx = installContext();
            ::t36test::RuntimeScope scope(ctx);
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                continue;
            auto &runtime = scope.runtime;
            const auto previous = [&](uint32_t address) {
                return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
            };
            const auto oldFormatter = previous(kFormatter100), oldEmit = previous(kEmit100), oldProbe = previous(kFormatter100 + 0x59cu);
            GA2T_CHECK(runtime.registerFunction(kFormatter100 + 0x59cu, &captureEmit100));
            GA2T_CHECK(runtime.registerFunction(kFormatter100, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
            GA2T_CHECK(runtime.registerFunction(kEmit100, &captureEmit100));
            g_chars100.clear();
            seedFormatTable100();
            for (unsigned reg = 1u; reg < 32u; ++reg)
                ::t36test::set(ctx, reg, 0x4b5a690000000000ull + reg);
            ::t36test::set(ctx, 29u, 0x01fc0000u);
            ::t36test::set(ctx, 31u, 0x00401230u);
            ctx.cop0_status = interrupts ? (ctx.cop0_status | kEie100) : (ctx.cop0_status & ~kEie100);
            ctx.pc = 0x00400100u; // not an entry: C++ calls
            std::memset(mem(0x01fc0000u - 0x400u), 0xa5, 0x800);
            const auto put = [&](uint32_t address, const char *text) { std::memcpy(mem(address), text, std::strlen(text) + 1u); };
            put(kData_Str_2e7aa0_t100, "ERROR: SOUND_SetDTSMode\n");
            put(kData_Str_2e7b28_t85, "ERROR: SOUND_Init_EE_DTS\n");
            put(kData_Str_2e7b48_t85, banner[0]);
            put(kData_Str_2e7b88_t85, banner[1]);
            put(kData_Str_2e7bc0_t85, banner[2]);
            put(kData_Str_2e7bf8_t85, banner[3]);
            put(kData_Str_2e7c28_t85, banner[4]);
            const int64_t result = Game_SoundSetDTSMode_C04339();
            // the stub's own line first, then the six lines of the banner it jumps to
            GA2T_CHECK(g_chars100 == expectChars({"ERROR: SOUND_SetDTSMode\n", "ERROR: SOUND_Init_EE_DTS\n", banner[0], banner[1], banner[2], banner[3], banner[4]}));
            // the tail jump returns the banner's last print: EIntr's (0, DIntr had left them off) when they were on, else the count
            GA2T_CHECK(result == (interrupts ? 0 : static_cast<int64_t>(std::strlen(banner[4]))));
            GA2T_CHECK(::t36test::get(ctx, 29u) == 0x01fc0000u);
            GA2T_CHECK(((ctx.cop0_status & kEie100) != 0u) == interrupts);
            GA2T_CHECK(runtime.registerFunction(kFormatter100, oldFormatter));
            GA2T_CHECK(runtime.registerFunction(kEmit100, oldEmit));
            GA2T_CHECK(runtime.registerFunction(kFormatter100 + 0x59cu, oldProbe));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT100SoundSetDtsMode);
} // namespace tests
GA2_END_DISC_NS
