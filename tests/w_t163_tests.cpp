// t163: art-free tests of C00569, C00780, C03261, C04479, C04860, C04861, C04873, C04874, C04876-C04878, C05233 and C05662. Each
// case runs as a guest entry (call-in thunk, registers set) and as a C++ call on synthetic guest memory; printf output goes to a
// string stream behind stdout. g_env is restored on every path (EnvGuard).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t146.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t155.h"
#include "ga2/data_addr_wave_t163.h"
#include "w_strtod_env.h"
#include "w_t127_support.h"
#include "w_t128_support.h"

#include <cstdint>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kOutReent = 0x00900000u, kOutStream = 0x00901000u, kPoint = 0x00905000u, kBuffer = 0x00910000u;
        constexpr uint32_t kObj = 0x00b00000u, kNodes = 0x00b10000u, kText = 0x00b20000u, kOut = 0x00b30000u;
        constexpr uint32_t kReent = 0x00d00000u, kRecs = 0x00d02000u, kPath = 0x00d04000u;

        uint64_t u(int64_t v) { return static_cast<uint64_t>(v); }
        void putText(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

        // stdout: _impure_ptr -> reent, reent + 8 -> a string stream (flags 0x208) into kBuffer.
        void seedStdout()
        {
            constexpr uint32_t locales[]{0x4e5638u, 0x503208u, 0x4e72d8u, 0x511a78u, 0x504698u};
            putText(kData_Str_Blanks_t151, "                ");
            std::memcpy(mem(kData_Str_Zeroes_t151), "0000000000000000", 16u);
            putText(kData_Str_HexLower_t151, "0123456789abcdef");
            putText(kData_Str_Null_t151, "(null)");
            put32(kData_Word_MbCurMax_t151, 1u);
            put32(kData_Ptr_Reent_t151, kOutReent);
            put32(locales[GA2_DISC], kPoint);
            putText(kPoint, ".");
            strtodenv::seedDivisionTables();
            std::memset(mem(kOutReent), 0, 0x100u);
            put32(kOutReent + 8u, kOutStream);
            put32(kOutReent + 0x38u, 1u);
            std::memset(mem(kOutStream), 0, 0x60u);
            std::memset(mem(kBuffer), 0, 0x1000u);
            put32(kOutStream, kBuffer);
            put32(kOutStream + 8u, 0x1000u);
            put16(kOutStream + 0xcu, 0x208u);
            put16(kOutStream + 0xeu, 1u);
            put32(kOutStream + 0x10u, kBuffer);
            put32(kOutStream + 0x14u, 0x1000u);

            putText(kData_Str_Warning_t163, "WARNING: %s: ");
            putText(kData_Str_LayerFunc_t163, "l_AxlMatTexGetTextureMapping");
            putText(kData_Str_LayerMissing_t163, "Not found texture layer %d. (Max layer %d)\n");
            putText(kData_Str_AtomicSetOption_t163, "AxlAtomicSetOption");
            putText(kData_Str_AtomicAlready_t163, "Already set atomic option. size %d");
            putText(kData_Str_ClumpSetOption_t163, "AxlClumpSetOption");
            putText(kData_Str_ClumpAlready_t163, "Already set clump option. size %d");
            putText(kData_Str_AssertFormat_t163, "ASSERT: %s:%u: %s: EXPR='%s'\n");
            putText(kData_Str_AssertFile_t163, "axl/ee/include/axl_clump.h");
            putText(kData_Str_FrameGetLocal_t163, "AxlFrameGetLocal");
            putText(kData_Str_FrameExpr_t163, "pFrame != NULL");
            putText(kData_Str_Script_t163, "SCRIPT %s\n");
            putText(kData_Str_Rmb_t163, "RMB    %d-%d\n");
            putText(kData_Str_Next_t163, "NEXT   %d\n");
        }

        std::string printed()
        {
            return std::string(reinterpret_cast<const char *>(mem(kBuffer)), get32(kOutStream) - kBuffer);
        }

        // The words the last printf spilled (a1..a3 at +0x38.. of its 0x70 frame) below a native frame of `bytes`.
        uint64_t printfArg(uint32_t bytes, unsigned n) { return get64(kStack - bytes - 0x70u + 0x38u + 8u * (n - 1u)); }

        // ---- the layer list
        // `length` layers; element i at kNodes + i * 0x100 with the list link at +0x10.
        void seedLayers(uint32_t length, uint32_t countWord)
        {
            const uint32_t head = kObj + 0x50u;
            std::memset(mem(kObj), 0x11, 0x100u);
            std::memset(mem(kNodes), 0, 0x800u);
            put32(head, length == 0u ? head : kNodes + 0x10u);
            put32(kObj + 0x58u, countWord);
            for (uint32_t i = 0; i < length; ++i)
            {
                const uint32_t element = kNodes + 0x100u * i;
                put32(element, 0x00500000u + 0x1000u * i);
                put32(element + 4u, 0xABCDEF70u + i);
                put32(element + 8u, floatBitsOf(1.5f + static_cast<float>(i)));
                put32(element + 0xCu, 0xF0000000u + i);
                put32(element + 0x10u, i + 1u == length ? head : element + 0x110u);
            }
        }

        std::string missing(uint64_t n, int32_t maximum)
        {
            return "WARNING: l_AxlMatTexGetTextureMapping: Not found texture layer " +
                   std::to_string(static_cast<int32_t>(n)) + ". (Max layer " + std::to_string(maximum) + ")\n";
        }

        struct LayerCase
        {
            uint32_t length;
            uint64_t n;
            int element; // -1: missing (warnings)
        };
        const LayerCase kLayerCases[] = {
            {3u, 0u, 0},  {3u, 1u, 1},  {3u, 2u, 2},  {3u, 3u, -1}, {3u, 7u, -1}, {3u, 0x100000001ull, -1},
            {3u, ~0ull, -1}, {1u, 0u, 0}, {1u, 1u, -1}, {0u, 0u, -1}, {0u, 5u, -1},
        };

        // The warnings (or silence) and the arguments of the second printf, below a native frame of `bytes`.
        void checkWarnings(const LayerCase &c, uint32_t bytes)
        {
            const int32_t maximum = 40 - 1;
            if (c.element < 0)
            {
                GA2T_CHECK(printed() == missing(c.n, maximum));
                GA2T_CHECK(printfArg(bytes, 1u) == c.n && printfArg(bytes, 2u) == u(maximum));
            }
            else
                GA2T_CHECK(printed().empty());
        }

        template <auto Fn>
        void layerCases(uint32_t entry, uint64_t (*expected)(uint32_t))
        {
            for (bool guest : {true, false})
                for (const LayerCase &c : kLayerCases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    seedStdout();
                    seedLayers(c.length, 40u);
                    env.prepare();
                    const uint64_t got = invoke<Fn>(env, guest, entry, gptr<void>(kObj), c.n);
                    const uint64_t want = c.element < 0 ? 0u : expected(static_cast<uint32_t>(c.element));
                    GA2T_CHECK(got == want);
                    checkWarnings(c, 0x20u);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        }

        uint64_t want73(uint32_t i) { return 0x00500034u + 0x1000u * i; }
        uint64_t want74(uint32_t i) { return 0xFFFFFFFFF0000000ull + i; }
        uint64_t want78(uint32_t i) { return (0xABCDEF70u + i) % 16u; }

        // ---- C04860 / C04861
        struct Words
        {
            uint32_t offset, size, base, arg1, arg2, arg3;
        };
        struct OptionCase
        {
            int32_t current;
            int64_t size;
            uint32_t offsetAfter, sizeAfter, baseAfter;
            int warned; // the registered size the messages print, or 0
        };

        template <auto Fn>
        void optionCases(uint32_t entry, const Words &w, const char *name, const char *kind)
        {
            // start: total 0x100, previous offset 0x40
            const OptionCase cases[] = {
                {0x10, 0x10, 0x100u, 0x10u, 0x40u, 0},
                {0, 0x20, 0x120u, 0x20u, 0x100u, 0},
                {-5, 0x20, 0x120u, 0x20u, 0x100u, 0},
                {0x10, 0x30, 0x120u, 0x30u, 0xF0u, 0x10},
                {0x10, 0, 0xF0u, 0u, 0xF0u, 0x10},
                {7, 0x100000007ll, 0x100u, 7u, 0xF9u, 7},
                {-1, -1, 0x100u, 0xFFFFFFFFu, 0x40u, 0},
                {-1, 0xFFFFFFFFll, 0xFFu, 0xFFFFFFFFu, 0x100u, 0},
            };
            for (bool guest : {true, false})
                for (const OptionCase &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return;
                    seedStdout();
                    put32(w.offset, 0x100u);
                    put32(w.size, static_cast<uint32_t>(c.current));
                    put32(w.base, 0x40u);
                    env.prepare();
                    const uint64_t got = invoke<Fn>(env, guest, entry, c.size, 0x81111111u, 0x22222222u, 0x33333333u);
                    GA2T_CHECK(static_cast<uint32_t>(got) == c.baseAfter);
                    GA2T_CHECK(get32(w.offset) == c.offsetAfter && get32(w.size) == c.sizeAfter && get32(w.base) == c.baseAfter);
                    GA2T_CHECK(get32(w.arg1) == 0x81111111u && get32(w.arg2) == 0x22222222u && get32(w.arg3) == 0x33333333u);
                    const std::string text = c.warned == 0 ? std::string()
                                                           : "WARNING: " + std::string(name) + ": Already set " + kind +
                                                                 " option. size " + std::to_string(c.warned);
                    GA2T_CHECK(printed() == text);
                    if (c.warned != 0)
                        GA2T_CHECK(printfArg(0x30u, 1u) == u(c.warned));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
        }

        // ---- C00780
        void frameCase(uint64_t frame, uint32_t matrix, bool guest)
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            seedStdout();
            const uint32_t local = static_cast<uint32_t>(frame) + 0x30u;
            const uint32_t at = local & ~15u;
            for (uint32_t i = 0; i < 0x60u; ++i)
            {
                *mem(at - 0x10u + i) = 0xEEu;
                *mem((matrix & ~15u) + i) = static_cast<uint8_t>(i + 1u);
            }
            env.prepare();
            const uint32_t status = env.ctx.cop0_status;
            env.ctx.cop0_epc = 0u;
            env.ctx.cop0_cause = 0u;
            const uint64_t got = invoke<&Common_AxlFrameCopyLocal_C00780>(env, guest, kAddr_Common_AxlFrameCopyLocal_C00780, frame,
                                                                          gptr<const void>(matrix));
            GA2T_CHECK(static_cast<uint32_t>(got) == local);
            bool copied = true;
            for (uint32_t i = 0; i < 0x40u; ++i)
                copied = copied && *mem(at + i) == static_cast<uint8_t>(i + 1u);
            GA2T_CHECK(copied);
            GA2T_CHECK(*mem(at - 1u) == 0xEEu && *mem(at + 0x40u) == 0xEEu);
            if (frame == 0u)
            {
                GA2T_CHECK(printed() == "ASSERT: axl/ee/include/axl_clump.h:534: AxlFrameGetLocal: EXPR='pFrame != NULL'\n");
                GA2T_CHECK(printfArg(0x20u, 1u) == kData_Str_AssertFile_t163 && printfArg(0x20u, 2u) == 0x216u &&
                           printfArg(0x20u, 3u) == kData_Str_FrameGetLocal_t163);
                GA2T_CHECK(env.ctx.cop0_epc == kAddr_Common_AxlFrameCopyLocal_C00780 + 0x44u);
                GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u); // breakpoint
            }
            else
                GA2T_CHECK(printed().empty() && env.ctx.cop0_epc == 0u);
            env.ctx.cop0_status = status;
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
    }

    int runW163Layers()
    {
        EnvGuard guard;
        const int before = counters().failures;
        layerCases<&Axl_GetLayerWord0Plus34_C04873>(kAddr_Axl_GetLayerWord0Plus34_C04873, &want73);
        layerCases<&Axl_GetLayerWordC_C04874>(kAddr_Axl_GetLayerWordC_C04874, &want74);
        layerCases<&Axl_GetLayerFlagsLow4_C04878>(kAddr_Axl_GetLayerFlagsLow4_C04878, &want78);
        // special first words and the element at address 0 (link 0x10)
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            seedStdout();
            seedLayers(1u, 40u);
            put32(kNodes, 0u);
            env.prepare();
            GA2T_CHECK(invoke<&Axl_GetLayerWord0Plus34_C04873>(env, guest, kAddr_Axl_GetLayerWord0Plus34_C04873, gptr<void>(kObj),
                                                               uint64_t{0}) == 0u);
            put32(kNodes, 0x80000000u);
            env.prepare();
            const uint64_t high = invoke<&Axl_GetLayerWord0Plus34_C04873>(env, guest, kAddr_Axl_GetLayerWord0Plus34_C04873,
                                                                          gptr<void>(kObj), uint64_t{0});
            GA2T_CHECK(static_cast<uint32_t>(high) == 0x80000034u);
            put32(kObj + 0x50u, 0x10u);
            env.prepare();
            GA2T_CHECK(invoke<&Axl_GetLayerWordC_C04874>(env, guest, kAddr_Axl_GetLayerWordC_C04874, gptr<void>(kObj),
                                                         uint64_t{0}) == 0u);
            GA2T_CHECK(printed().empty());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163Layers);

    int runW163LayerFloats()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (const LayerCase &c : kLayerCases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedStdout();
                seedLayers(c.length, 40u);
                env.prepare();
                float got = 0.0f;
                if (guest)
                {
                    set(env.ctx, 4u, kObj);
                    set(env.ctx, 5u, c.n);
                    env.ctx.pc = kAddr_Axl_GetLayerFloat8_C04876;
                    ::ga2::abi::callin<&Axl_GetLayerFloat8_C04876, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                    got = env.ctx.f[0];
                }
                else
                    got = Axl_GetLayerFloat8_C04876(gptr<void>(kObj), c.n);
                const float want = c.element < 0 ? -1.0f : 1.5f + static_cast<float>(c.element);
                GA2T_CHECK(floatBitsOf(got) == floatBitsOf(want));
                checkWarnings(c, 0x20u);
                GA2T_CHECK(env.preserved() && entered(env, guest));

                // the setter
                seedStdout();
                seedLayers(c.length, 40u);
                env.prepare();
                const uint64_t stored = invoke<&Axl_SetLayerFloat8_C04877>(env, guest, kAddr_Axl_SetLayerFloat8_C04877,
                                                                            gptr<void>(kObj), c.n, floatOf(0xC0490FDBu));
                GA2T_CHECK(stored == (c.element < 0 ? 0u : 1u));
                for (uint32_t i = 0; i < c.length; ++i)
                    GA2T_CHECK(get32(kNodes + 0x100u * i + 8u) ==
                               (static_cast<int>(i) == c.element ? 0xC0490FDBu : floatBitsOf(1.5f + static_cast<float>(i))));
                checkWarnings(c, 0x30u);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163LayerFloats);

    int runW163Options()
    {
        EnvGuard guard;
        const int before = counters().failures;
        optionCases<&Axl_AtomicSetOption_C04860>(
            kAddr_Axl_AtomicSetOption_C04860,
            {kData_Word_AtomicOffset_t163, kData_Word_AtomicSize_t163, kData_Word_AtomicBase_t163, kData_Word_AtomicArg1_t163,
             kData_Word_AtomicArg2_t163, kData_Word_AtomicArg3_t163},
            "AxlAtomicSetOption", "atomic");
        optionCases<&Axl_ClumpSetOption_C04861>(
            kAddr_Axl_ClumpSetOption_C04861,
            {kData_Word_ClumpOffset_t163, kData_Word_ClumpSize_t163, kData_Word_ClumpBase_t163, kData_Word_ClumpArg1_t163,
             kData_Word_ClumpArg2_t163, kData_Word_ClumpArg3_t163},
            "AxlClumpSetOption", "clump");
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163Options);

    int runW163Frame()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            frameCase(kObj, kText, guest);
            frameCase(kObj + 4u, kText + 0xCu, guest);
            frameCase(0x100000000ull, kText, guest); // not zero as a whole register: no assert
            frameCase(0u, kText, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163Frame);

    int runW163Getter()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (uint16_t value : {uint16_t{0}, uint16_t{0x1234}, uint16_t{0xFFFF}})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                put32(kObj + 0x54u, 0xAAAA0000u | value);
                env.prepare();
                const uint64_t got = invoke<&Common_GetU16_54_C00569>(env, guest, kAddr_Common_GetU16_54_C00569, gptr<void>(kObj));
                GA2T_CHECK(got == value);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163Getter);

    int runW163Script()
    {
        EnvGuard guard;
        const int before = counters().failures;
        struct Command
        {
            int32_t kind;
            uint32_t word;
            const char *expected;
        };
        const Command commands[] = {
            {0, 0u, nullptr},
            {1, 0xFFFE8005u, "RMB    -2-32773\n"},
            {1, 0x00120034u, "RMB    18-52\n"},
            {2, 5u, ""},
            {3, 0xFFFFFFF9u, "NEXT   -7\n"},
            {4, 5u, ""},
            {-1, 5u, ""},
            {INT32_MIN, 5u, ""},
        };
        for (bool guest : {true, false})
            for (const Command &c : commands)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedStdout();
                put32(kObj, static_cast<uint32_t>(c.kind));
                put32(kObj + 4u, c.word);
                if (c.kind == 0)
                    putText(kObj + 4u, "hello");
                env.prepare();
                invoke<&Game_PrintScriptCommand_C03261>(env, guest, kAddr_Game_PrintScriptCommand_C03261, gptr<void>(kObj));
                GA2T_CHECK(printed() == (c.expected ? std::string(c.expected) : std::string("SCRIPT hello\n")));
                if (c.kind == 0)
                    GA2T_CHECK(printfArg(0u, 1u) == kObj + 4u); // a tail call: printf's frame is below the caller's sp
                if (c.kind == 1)
                    GA2T_CHECK(printfArg(0u, 2u) == (c.word & 0xFFFFu));
                if (c.kind == 3)
                    GA2T_CHECK(printfArg(0x10u, 1u) == u(-7));
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163Script);

    int runW163Sprintf()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
            for (const bool empty : {false, true})
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedStdout();
                std::memset(mem(kOut), 0xAA, 0x100u);
                put32(kOutReent + 0x54u, 0u);
                putText(kText, empty ? "" : "%d %s %ld|%d %u");
                putText(kPath, "ab");
                env.prepare();
                const uint64_t got = invoke<&Libc_sprintf_r_C05662>(
                    env, guest, kAddr_Libc_sprintf_r_C05662, gptr<void>(kOutReent), gptr<char>(kOut), gptr<const char>(kText), u(-4),
                    uint64_t{kPath}, uint64_t{1} << 33, uint64_t{0x100000007ull}, uint64_t{9}, 1.0f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f,
                    7.0f, 8.0f);
                const std::string want = empty ? "" : "-4 ab 8589934592|7 9";
                const uint32_t length = static_cast<uint32_t>(want.size());
                GA2T_CHECK(static_cast<uint32_t>(got) == length);
                GA2T_CHECK(std::memcmp(mem(kOut), want.c_str(), length + 1u) == 0 && *mem(kOut + length + 1u) == 0xAAu);
                const uint32_t frame = kStack - 0xC0u;
                GA2T_CHECK(get32(frame) == kOut + length && get32(frame + 8u) == 0x7FFFFFFFu - length);
                GA2T_CHECK(get32(frame + 0x10u) == kOut && get32(frame + 0x14u) == 0x7FFFFFFFu && get32(frame + 0x54u) == kOutReent);
                GA2T_CHECK(!guest || get64(frame + 0x60u) == kReturn);
                for (uint32_t i = 0; i < 8u; ++i)
                    GA2T_CHECK(get32(frame + 0x78u + 4u * i) == floatBitsOf(static_cast<float>(i + 1u)));
                GA2T_CHECK(get64(frame + 0x98u) == u(-4) && get64(frame + 0xA0u) == kPath && get64(frame + 0xB8u) == 9u);
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163Sprintf);

    // The program's open stub always fails, so the writer only reaches its failure return.
    int runW163WriteFile()
    {
        EnvGuard guard;
        const int before = counters().failures;
        for (bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            for (uint32_t o = 0; o < 0x400u; o += 4u)
                put32(kReent + o, 0x77000000u + o);
            put32(kReent + 0x38u, 1u);
            put32(kReent + 0x1D8u, 0u);
            put32(kReent + 0x1D8u + 4u, 3u);
            put32(kReent + 0x1D8u + 8u, kRecs);
            for (uint32_t i = 0; i < 3u; ++i)
            {
                for (uint32_t o = 0; o < 0x58u; o += 4u)
                    put32(kRecs + i * 0x58u + o, 0x55000000u + o + i);
                put16(kRecs + i * 0x58u + 0xCu, i == 1u ? 0u : 1u);
            }
            put32(kData_Ptr_C05626_Impure_t155, kReent);
            putText(kData_Str_WriteMode_t163, "wb");
            putText(kPath, "cdrom0:\\A.BIN");
            env.prepare();
            const uint64_t got = invoke<&Common_WriteFile_C04479>(env, guest, kAddr_Common_WriteFile_C04479,
                                                                  gptr<const char>(kPath), gptr<void>(kText), uint64_t{0x100000010ull});
            GA2T_CHECK(got == 0u);
            // the stream record was claimed and released again
            GA2T_CHECK(get16(kRecs + 0x58u + 0xCu) == 0u && get32(kRecs + 0x58u + 0x54u) == kReent);
            GA2T_CHECK(env.preserved() && entered(env, guest));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163WriteFile);

    int runW163SdTrans()
    {
        EnvGuard guard;
        const int before = counters().failures;
        struct Transfer
        {
            uint64_t mode;
            uint32_t size;
            int32_t result;
            int call; // the last kernel call number, 0 when none
        };
        const Transfer transfers[] = {
            {0u, 0u, -1, 0},
            {1u, 0u, 0, 0x76},
            {2u, 0u, 0, 0x77},
            {0x100000000ull, 0u, 0, 0x77},
            {0x100000001ull, 0u, 0, 0x77},
            {1u, 0x7FFFFFF0u, -1, 0x77}, // a size the queue rejects: no id
        };
        for (bool guest : {true, false})
            for (const Transfer &t : transfers)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                for (uint32_t i = 0; i < 0x14u; i += 4u)
                    put32(kData_Data_SdDmat_t163 + i, 0xDEADBEEFu);
                env.prepare();
                const uint64_t got = invoke<&sceSdTransToIOP_C05233>(env, guest, kAddr_sceSdTransToIOP_C05233, 0x00B00000u,
                                                                     0x00012340u, t.size, t.mode);
                GA2T_CHECK(static_cast<int32_t>(got) == t.result);
                if (t.call == 0)
                    GA2T_CHECK(get32(kData_Data_SdDmat_t163) == 0xDEADBEEFu);
                else
                {
                    GA2T_CHECK(get32(kData_Data_SdDmat_t163) == 0x00B00000u && get32(kData_Data_SdDmat_t163 + 4u) == 0x00012340u);
                    GA2T_CHECK(get32(kData_Data_SdDmat_t163 + 8u) == t.size && get32(kData_Data_SdDmat_t163 + 0xCu) == 0u);
                    GA2T_CHECK(get32(kData_Data_SdDmat_t163 + 0x10u) == 0xDEADBEEFu);
                    GA2T_CHECK(get(env.ctx, 3u) == u(t.call));
                }
                GA2T_CHECK(env.preserved() && entered(env, guest));
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW163SdTrans);
} // namespace tests
GA2_END_DISC_NS
