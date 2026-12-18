// Art-free tests of the sound stream searches of wave t88 (compiled once per disc): SOUND_FindFreeStream C04326 and
// SOUND_FindFreeStreamRange C04398, whose failure paths call the Deci2 buffered diagnostic printer (C05848). The printer runs for
// real on a sparse function table: the formatter's output callback is replaced by a recorder (the setup of tests/w_t80_tests.cpp),
// so what the natives print is the text the recorder collects, one terminated line per printer call. The addresses are the literals
// of each disc's listing.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t88.h"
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
        constexpr uint32_t kCount = 0x2ce0f4u, kBytes = 0x7ed708u, kStr1 = 0x2e6ce8u, kStr2 = 0x2e6d00u, kStr3 = 0x2e6d18u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kCount = 0x2ea6f4u, kBytes = 0x50b248u, kStr1 = 0x304478u, kStr2 = 0x304490u, kStr3 = 0x3044a8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 0x2cfbf4u, kBytes = 0x7ef388u, kStr1 = 0x2e8988u, kStr2 = 0x2e89a0u, kStr3 = 0x2e89b8u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kCount = 0x2f87f4u, kBytes = 0x519ac8u, kStr1 = 0x312ce0u, kStr2 = 0x312cf8u, kStr3 = 0x312d10u;
#else
        constexpr uint32_t kCount = 0x2eb7b4u, kBytes = 0x50c6c8u, kStr1 = 0x305908u, kStr2 = 0x305920u, kStr3 = 0x305938u;
#endif
        static_assert(kData_Word_2ce0f4_t88 == kCount && kData_Bytes_7ed708_t88 == kBytes);
        static_assert(kData_Str_2e6ce8_t88 == kStr1 && kData_Str_2e6d00_t88 == kStr2 && kData_Str_2e6d18_t88 == kStr3);

        constexpr uint32_t kStack = 0x01fc0000u, kEie = 0x10000u;
        constexpr uint32_t kFormatTables[]{0x4e58e0u, 0x5034b0u, 0x4e7580u, 0x511d20u, 0x504940u};
        constexpr uint32_t kFormatter = kAddr_Libc_DiagnosticFormatter_C05841;
        constexpr uint32_t kEmit = kAddr_Libc_EmitBufferedDiagnosticChar_C05842;
        const char *const kText1 = "SOUND_FindFreeStream\n";
        const char *const kText2 = "No Spare streams free\n";
        const char *const kText3 = "SOUND_FindFreeStreamRange(): Error, maximum exceeds available streams.\n";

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

        // A runtime with the printer's callees registered; restores them and the native call environment afterwards.
        struct PrinterRig
        {
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *ctx = nullptr;
            RuntimeScope *scope = nullptr;
            PS2Runtime::RecompiledFunction oldFormatter{}, oldEmit{}, oldProbe{};
            bool ready = false;

            PrinterRig()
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
            ~PrinterRig()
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
                std::memcpy(mem(kStr1), kText1, std::strlen(kText1) + 1u);
                std::memcpy(mem(kStr2), kText2, std::strlen(kText2) + 1u);
                std::memcpy(mem(kStr3), kText3, std::strlen(kText3) + 1u);
            }
        };

        // What the printer collects for the given texts: the characters of each, then a terminator.
        std::vector<uint32_t> printed(std::initializer_list<const char *> texts)
        {
            std::vector<uint32_t> want;
            for (const char *text : texts)
            {
                for (const char *c = text; *c; ++c)
                    want.push_back(static_cast<uint8_t>(*c));
                want.push_back(0u);
            }
            return want;
        }
    }

    // ------------------------------------------------------------------------------------------------ C04326
    int runW88FindFreeStream()
    {
        const int before = counters().failures;
        PrinterRig rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        struct Case
        {
            int32_t count;
            std::vector<uint8_t> bytes;
            int32_t expected; // -1: nothing free, both messages
        };
        std::vector<uint8_t> big(0x200, 1u);
        big[0x1ff] = 3u;
        const Case cases[] = {
            {0, {0, 0, 0}, -1},
            {-5, {0, 0, 0}, -1},
            {4, {1, 2, 3, 0}, 2},
            {4, {1, 1, 1, 0}, 3},
            {3, {1, 2, 4, 0, 3}, -1},            // the bytes past the count are not looked at
            {1, {0}, 0},
            {5, {0x80, 0xFF, 0x83, 2, 3}, 4},    // signed bytes: only exactly 0 or 3 qualify
            {5, {0x80, 0xFF, 0x83, 2, 0x13}, -1},
            {0x200, big, 0x1ff},
        };
        for (const Case &c : cases)
        {
            rig.prepare();
            put32(kCount, static_cast<uint32_t>(c.count));
            std::memset(mem(kBytes), 0x55, 0x240);
            std::memcpy(mem(kBytes), c.bytes.data(), c.bytes.size());
            const auto bytesBefore = std::vector<uint8_t>(mem(kBytes), mem(kBytes) + 0x240);
            const int32_t got = Common_SoundFindFreeStream_C04326();
            GA2T_CHECK(got == c.expected);
            GA2T_CHECK(g_chars == (c.expected == -1 ? printed({kText1, kText2}) : std::vector<uint32_t>{}));
            GA2T_CHECK(get32(kCount) == static_cast<uint32_t>(c.count));
            GA2T_CHECK(std::memcmp(mem(kBytes), bytesBefore.data(), 0x240) == 0);
            GA2T_CHECK(((rig.ctx->cop0_status & kEie) != 0u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88FindFreeStream);

    // ------------------------------------------------------------------------------------------------ C04398
    int runW88FindFreeStreamRange()
    {
        const int before = counters().failures;
        PrinterRig rig;
        GA2T_CHECK(rig.ready);
        if (!rig.ready)
            return counters().failures - before;
        struct Range
        {
            int64_t first, last;
        };
        const std::vector<uint8_t> statuses = {1, 2, 4, 3, 1, 0x83, 0, 0x80};
        const Range ranges[] = {
            {0, 0}, {0, 2}, {0, 3}, {1, 7}, {4, 5}, {4, 4}, {4, 6}, {7, 7}, {2, 1}, {5, 4}, {0, -1}, {3, 3},
            {0, 8}, {0, 9}, {8, 8}, {0, 0x100000003ll},                         // last at or above the count
            {0, static_cast<int64_t>(0xFFFFFFFF00000003ull)},                   // a negative last (the upper half counts)
            {static_cast<int64_t>(0xFFFFFFFF00000002ull), 5},                   // an index with upper bits: low word addresses
            {static_cast<int64_t>(0xFFFFFFFF00000004ull), 5},
            {-3, 5}, {-1, 2},
        };
        for (const int32_t count : {8, 3, 0})
            for (const Range &r : ranges)
            {
                rig.prepare();
                put32(kCount, static_cast<uint32_t>(count));
                std::memset(mem(kBytes - 8u), 0x55, 0x40);
                std::memcpy(mem(kBytes), statuses.data(), statuses.size());
                // the bytes below the table: the walk of a negative index reads them
                const uint8_t below[3] = {1, 1, 3};
                std::memcpy(mem(kBytes - 3u), below, 3);
                // the model: the listing's tests on whole registers, the index stepping with addiu
                bool tooBig = !(r.last < static_cast<int64_t>(count));
                int64_t result = -1;
                bool found = false;
                if (!tooBig)
                {
                    int64_t index = r.first;
                    while (!(r.last < index))
                    {
                        const int8_t b = static_cast<int8_t>(*mem(kBytes + static_cast<uint32_t>(index)));
                        if (b == 0 || b == 3)
                        {
                            result = index;
                            found = true;
                            break;
                        }
                        index = static_cast<int32_t>(static_cast<uint32_t>(index) + 1u);
                    }
                }
                const int64_t got = Common_SoundFindFreeStreamRange_C04398(r.first, r.last);
                GA2T_CHECK(got == result);
                if (tooBig)
                    GA2T_CHECK(g_chars == printed({kText3}));
                else if (found)
                    GA2T_CHECK(g_chars.empty());
                else
                    GA2T_CHECK(g_chars == printed({kText1, kText2}));
                GA2T_CHECK(get32(kCount) == static_cast<uint32_t>(count));
                GA2T_CHECK(((rig.ctx->cop0_status & kEie) != 0u));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW88FindFreeStreamRange);
}
GA2_END_DISC_NS
