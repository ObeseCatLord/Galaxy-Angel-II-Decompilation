// Art-free tests of the sound functions of wave t92 whose failure paths call the Deci2 buffered diagnostic printer (C05848): the
// SPU volume lookup C04396 and the stream file search C04397 (which also reaches SOUND_GetStreamInfo C04258 and its messages). The
// printer runs for real on a sparse function table with the output callback replaced by a recorder, as in tests/w_t88_print_tests.cpp,
// so what the natives print is the text collected, one terminated line per printer call. The string and table addresses are the
// literals of each disc's listing (lui + immediate).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "ga2/data_addr_wave_t88.h"
#include "ga2/data_addr_wave_t92.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kS1 = 0x2e81f0u, kS2 = 0x2e7108u, kS3 = 0x2e6c18u, kV1 = 0x2e8080u, kV2 = 0x2e80a0u, kV3 = 0x2e6da0u;
        constexpr uint32_t kTabHigh = 0x2ce190u, kTabLow = 0x2ce1f0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kS1 = 0x305980u, kS2 = 0x304898u, kS3 = 0x3043a8u, kV1 = 0x305810u, kV2 = 0x305830u, kV3 = 0x304530u;
        constexpr uint32_t kTabHigh = 0x2ea790u, kTabLow = 0x2ea7f0u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kS1 = 0x2e9e90u, kS2 = 0x2e8da8u, kS3 = 0x2e88b8u, kV1 = 0x2e9d20u, kV2 = 0x2e9d40u, kV3 = 0x2e8a40u;
        constexpr uint32_t kTabHigh = 0x2cfc90u, kTabLow = 0x2cfcf0u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kS1 = 0x3141e8u, kS2 = 0x313100u, kS3 = 0x312c10u, kV1 = 0x314078u, kV2 = 0x314098u, kV3 = 0x312d98u;
        constexpr uint32_t kTabHigh = 0x2f8890u, kTabLow = 0x2f88f0u;
#else
        constexpr uint32_t kS1 = 0x306e10u, kS2 = 0x305d28u, kS3 = 0x305838u, kV1 = 0x306ca0u, kV2 = 0x306cc0u, kV3 = 0x3059c0u;
        constexpr uint32_t kTabHigh = 0x2eb850u, kTabLow = 0x2eb8b0u;
#endif
        static_assert(kData_Str_2e81f0_t92 == kS1 && kData_Str_2e7108_t92 == kS2 && kData_Str_2e6c18_t92 == kS3);
        static_assert(kData_Str_2e8080_t92 == kV1 && kData_Str_2e80a0_t92 == kV2 && kData_Str_2e6da0_t92 == kV3);
        static_assert(kData_Table_2ce190_t88 == kTabHigh && kData_Table_2ce1f0_t88 == kTabLow);

        constexpr uint32_t kStack = 0x01fc0000u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;

        std::vector<uint32_t> g_chars;

        // The formatter's output callback: records the character (a2), returns 1.
        void recordChar(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            g_chars.push_back(static_cast<uint32_t>(get(*ctx, 6u)) & 0xffu);
            set(*ctx, 2u, 1u);
            ctx->pc = static_cast<uint32_t>(get(*ctx, 31u));
        }

        void seedFormatTable()
        {
            const uint32_t base = kFormatTables[GA2_DISC];
            for (unsigned index = 0u; index < 89u; ++index)
                put32(base + index * 4u, kFormatter + 0x7ccu);
            const auto bind = [&](const char *chars, uint32_t offset) {
                for (; *chars; ++chars)
                    put32(base + 4u * static_cast<uint32_t>(*chars - ' '), kFormatter + offset);
            };
            bind("-", 0xbc); bind("+", 0xc4); bind("0", 0xcc); bind("123456789", 0xd4);
            bind(".", 0x11c); bind(" ", 0x1a4); bind("#", 0x1ac); bind("l", 0x1b4); bind("h", 0x1bc);
            bind("o", 0x1c4); bind("x", 0x278); bind("X", 0x2a4); bind("di", 0x364); bind("u", 0x47c);
            bind("ef", 0x540); bind("s", 0x5a4); bind("c", 0x6e8); bind("p", 0x720);
            std::memcpy(mem(base - 0x30u), "0123456789abcdef", 16u);
            std::memcpy(mem(base - 0x18u), "0123456789ABCDEF", 16u);
        }

        // The strings the natives print (the zettai program's, checked against its image).
        const char *const kTextS1 = ">>>>> Error: SOUND_SetFindStreamFile_ID\n";
        const char *const kTextS2 = "Stream Channel (%d) out of range\n";
        const char *const kTextS3 = "Call SOUND_SetMaxStreamLimit to allow more\n";
        const char *const kTextV1 = "SOUND_GetChannelSPUVolume\n";
        const char *const kTextV2 = "SPU Channel %d out of range\n";
        const char *const kTextV3 = "Must range from 0-47\n";
        // C04258's lines
        const char *const kTextI1 = ">>>>>ERROR: SOUND_GetStreamInfo\n";
        const char *const kTextI2 = "Stream (%d) out of range\n";
        const char *const kTextI3 = "Call SOUND_SetMaxStreamLimit to allow more\n";
        const char *const kTextI4 = "Only NON-STREAM related info is valid\n";
        const char *const kTextI5 = "(such as CD status etc..)\n";

        struct PrinterRig92
        {
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *ctx = nullptr;
            RuntimeScope *scope = nullptr;
            PS2Runtime::RecompiledFunction oldFormatter{}, oldEmit{}, oldProbe{};
            bool ready = false;

            PrinterRig92()
            {
                installArena();
                ctx = &installContext();
                scope = new RuntimeScope(*ctx);
                ready = scope->ready;
                if (!ready)
                    return;
                PS2Runtime &runtime = scope->runtime;
                const auto previous = [&](uint32_t address) {
                    return runtime.hasFunction(address) ? runtime.lookupFunction(address) : PS2Runtime::RecompiledFunction{};
                };
                oldFormatter = previous(kFormatter);
                oldEmit = previous(kEmit);
                oldProbe = previous(kFormatter + 0x59cu);
                GA2T_CHECK(runtime.registerFunction(kFormatter + 0x59cu, &recordChar));
                GA2T_CHECK(runtime.registerFunction(kFormatter, &::ga2::abi::callin<&Libc_DiagnosticFormatter_C05841, 0u>));
                GA2T_CHECK(runtime.registerFunction(kEmit, &recordChar));
                seedFormatTable();
            }
            ~PrinterRig92()
            {
                if (ready)
                {
                    PS2Runtime &runtime = scope->runtime;
                    runtime.registerFunction(kFormatter, oldFormatter);
                    runtime.registerFunction(kEmit, oldEmit);
                    runtime.registerFunction(kFormatter + 0x59cu, oldProbe);
                }
                delete scope;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
            }
            // Registers as a C++ call from a function body: a valid stack, a return address, no entry pc.
            void prepare()
            {
                g_chars.clear();
                ctx->cop0_status |= kEie;
                for (unsigned reg = 1u; reg < 32u; ++reg)
                    set(*ctx, reg, 0x4b5a690000000000ull + reg);
                set(*ctx, 29u, kStack);
                set(*ctx, 31u, 0x00401230u);
                ctx->pc = 0x00400100u;
                ctx->branch_pc = 0x123450u;
                ctx->in_delay_slot = false;
                const auto text = [&](uint32_t address, const char *s) { std::memcpy(mem(address), s, std::strlen(s) + 1u); };
                text(kS1, kTextS1);
                text(kS2, kTextS2);
                text(kS3, kTextS3);
                text(kV1, kTextV1);
                text(kV2, kTextV2);
                text(kV3, kTextV3);
                text(kData_Str_2e7688_t85, kTextI1);
                text(kData_Str_2e6bf8_t85, kTextI2);
                text(kData_Str_2e6c18_t85, kTextI3);
                text(kData_Str_2e76b0_t85, kTextI4);
                text(kData_Str_2e76d8_t85, kTextI5);
            }
        };

        // The characters of one printer call (a number made by the %d of the text), then the terminator.
        void line(std::vector<uint32_t> &out, const char *text, int32_t number = 0)
        {
            std::string expanded(text);
            const size_t at = expanded.find("%d");
            if (at != std::string::npos)
                expanded.replace(at, 2, std::to_string(number));
            for (const char c : expanded)
                out.push_back(static_cast<uint8_t>(c));
            out.push_back(0u);
        }
    }

    // ------------------------------------------------------------------------------------------------ C04396
    int runW92SpuVolume()
    {
        const int before = counters().failures;
        PrinterRig92 rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        // every valid channel on random tables (negative halfwords included)
        rig.prepare();
        Rng rng(0x4396u);
        for (uint32_t i = 0; i < 0x30u; ++i)
        {
            const uint16_t high = static_cast<uint16_t>(i % 5 == 0 ? 0x8000u + i : rng.next());
            const uint16_t low = static_cast<uint16_t>(i % 3 == 0 ? 0xFF00u + i : rng.next());
            std::memcpy(mem(kTabHigh + 2 * i), &high, 2);
            std::memcpy(mem(kTabLow + 2 * i), &low, 2);
        }
        const auto tablesBefore = std::vector<uint8_t>(mem(kTabHigh), mem(kTabHigh) + 0x120);
        for (uint32_t i = 0; i < 0x30u; ++i)
        {
            uint16_t high, low;
            std::memcpy(&high, mem(kTabHigh + 2 * i), 2);
            std::memcpy(&low, mem(kTabLow + 2 * i), 2);
            // sll v0, v0, 16 (sign-extended) or-ed with the sign-extended lh
            const int64_t v0 = static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(static_cast<int16_t>(high)) << 16));
            const int64_t v1 = static_cast<int64_t>(static_cast<int16_t>(low));
            const int64_t whole = v0 | v1;
            GA2T_CHECK(whole == static_cast<int64_t>(static_cast<int32_t>(whole))); // the 64-bit result is a sign-extended word
            GA2T_CHECK(Game_SoundGetChannelSpuVolume_C04396(i) == static_cast<int32_t>(whole));
        }
        GA2T_CHECK(g_chars.empty());
        GA2T_CHECK(std::vector<uint8_t>(mem(kTabHigh), mem(kTabHigh) + 0x120) == tablesBefore);
        // out of range: the whole unsigned register is compared
        const uint64_t bad[] = {0x30u, 0x31u, 0x7Fu, 0x80000000u, 0xFFFFFFFFu, 0x100000000ull, 0x100000005ull, ~0ull};
        for (const uint64_t channel : bad)
        {
            rig.prepare();
            GA2T_CHECK(Game_SoundGetChannelSpuVolume_C04396(channel) == 0x5A5A5A5A);
            std::vector<uint32_t> want;
            line(want, kTextV1);
            line(want, kTextV2, static_cast<int32_t>(static_cast<uint32_t>(channel))); // %d reads the low word
            line(want, kTextV3);
            GA2T_CHECK(g_chars == want);
            GA2T_CHECK(((rig.ctx->cop0_status & kEie) != 0u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92SpuVolume);

    // ------------------------------------------------------------------------------------------------ C04397
    int runW92FindStreamFileId()
    {
        const int before = counters().failures;
        PrinterRig92 rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        // eight streams: the state byte decides whether C04258 reports +0x11 as 1 (any state but 0, 2, 3, 5), 0 (0, 3) or 6 (2, 5)
        const uint8_t states[8] = {0, 1, 4, 2, 1, 3, 1, 5};
        const uint32_t words[8] = {10, 20, 30, 40, 50, 60, 0xFFFFFFF0u, 80};
        struct Case
        {
            int64_t first, last, fileId;
            int64_t expected;
            bool rejects; // the info call rejects the stream number `rejected`
            int64_t rejected;
        };
        const Case cases[] = {
            {0, 7, 20, 1, false, 0},
            {0, 7, 10, -1, false, 0},           // state 0: +0x11 is 0
            {0, 7, 30, 2, false, 0},            // state 4 counts as active
            {0, 7, 40, -1, false, 0},           // state 2: +0x11 is 6
            {3, 7, 50, 4, false, 0},
            {5, 7, 60, -1, false, 0},           // state 3
            {6, 7, -16, 6, false, 0},           // the word is compared sign-extended with the whole register
            {6, 7, 0xFFFFFFF0ll, -1, false, 0}, // ... so the same word as a positive value does not match
            {0, 7, 0x100000014ll, -1, false, 0},
            {7, 7, 80, -1, false, 0},           // state 5
            {2, 2, 30, 2, false, 0},
            {1, 1, 30, -1, false, 0},
            {5, 3, 20, -4, false, 0},           // last below first
            {-1, 3, 20, -2, false, 0},          // first negative
            {-2, -1, 20, -2, false, 0},
            {4, -1, 20, -4, false, 0},          // (last negative with first >= 0 is caught by the first test: -3 never comes from there)
            {6, 9, 999, -3, true, 8},           // stream 8 is out of the count of 8: C04258's lines, then ours
            {0x100000002ll, 0x100000003ll, 1, -3, true, 0x100000002ll}, // a whole-register stream number is out of range at once
            {7, 8, 80, -3, true, 8},
        };
        for (const Case &c : cases)
        {
            rig.prepare();
            put32(kData_Word_2ce0f4_t85, 8u);
            for (uint32_t i = 0; i < 8; ++i)
            {
                *mem(kData_Bytes_7ed708_t85 + i) = states[i];
                put32(kData_Words_7ed588_t85 + 4 * i, words[i]);
            }
            const int64_t got = Game_SoundSetFindStreamFileId_C04397(c.first, c.last, c.fileId);
            GA2T_CHECK(got == c.expected);
            std::vector<uint32_t> want;
            if (c.rejects)
            {
                line(want, kTextI1);
                line(want, kTextI2, static_cast<int32_t>(static_cast<uint32_t>(c.rejected)));
                line(want, kTextI3);
                line(want, kTextI4);
                line(want, kTextI5);
                line(want, kTextS1);
                line(want, kTextS2, static_cast<int32_t>(static_cast<uint32_t>(c.last)));
                line(want, kTextS3);
            }
            GA2T_CHECK(g_chars == want);
            GA2T_CHECK(((rig.ctx->cop0_status & kEie) != 0u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW92FindStreamFileId);
}
GA2_END_DISC_NS
