// Controller binding policy: synthetic guest addresses and handlers only.
#include "ga2/pad_host.h"
#include "ga2gen.h"
#include "game_overrides.h"
#include "test_support.h"

#include <array>
#include <cstdint>
#include <span>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kA = 0x002bf100u, kB = 0x002bf140u, kC = 0x002bf180u, kMissing = 0xdead0000u;
        constexpr uint64_t kArg = 0xfedcba9876543210ull;
        constexpr int32_t kWord = -12345;
        constexpr std::array<uint32_t, 3> kAddresses{kA, kB, kC};

        struct Calls
        {
            std::array<unsigned, 3> original{}, native{};
            unsigned overrideCount = 0;
            uint64_t wide = 0;
            int32_t word = 0;
        };
        Calls calls;

        uint64_t result(unsigned tag, uint64_t wide, int32_t word)
        {
            calls.wide = wide;
            calls.word = word;
            return (wide ^ static_cast<uint64_t>(static_cast<int64_t>(word))) + tag;
        }

        uint64_t nativeA(uint64_t wide, int32_t word) { ++calls.native[0]; return result(10u, wide, word); }
        uint64_t nativeB(uint64_t wide, int32_t word) { ++calls.native[1]; return result(11u, wide, word); }
        uint64_t nativeC(uint64_t wide, int32_t word) { ++calls.native[2]; return result(12u, wide, word); }

        uint64_t reg(const R5900Context &ctx, unsigned n)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n]));
        }

        void serve(R5900Context *ctx, unsigned tag)
        {
            const uint64_t wide = reg(*ctx, 4u);
            const int32_t word = static_cast<int32_t>(reg(*ctx, 5u));
            ::ga2::abi::setScalarReg(ctx->r[2], result(tag, wide, word));
            ctx->pc = static_cast<uint32_t>(reg(*ctx, 31u));
        }
        void originalA(uint8_t *, R5900Context *ctx, PS2Runtime *) { ++calls.original[0]; serve(ctx, 20u); }
        void originalB(uint8_t *, R5900Context *ctx, PS2Runtime *) { ++calls.original[1]; serve(ctx, 21u); }
        void originalC(uint8_t *, R5900Context *ctx, PS2Runtime *) { ++calls.original[2]; serve(ctx, 22u); }
        void laterOverride(uint8_t *, R5900Context *ctx, PS2Runtime *) { ++calls.overrideCount; serve(ctx, 30u); }

        // The same typed guard used by a native caller: a host binding goes through the guest call-out.
        uint64_t guarded(uint32_t address, uint64_t wide, int32_t word)
        {
            if (pad_host::useHost(address))
                return ::ga2::abi::callout<uint64_t>(address, wide, word);
            if (address == kA) return nativeA(wide, word);
            if (address == kB) return nativeB(wide, word);
            return nativeC(wide, word);
        }

        const ::ga2::native::Entry entries[]{
            {"PadMockA", 1u, kA, 0u, &::ga2::abi::callin<&nativeA, 0u>, reinterpret_cast<void *>(&nativeA), ""},
            {"PadMockB", 2u, kB, 0u, &::ga2::abi::callin<&nativeB, 0u>, reinterpret_cast<void *>(&nativeB), ""},
            {"PadMockC", 3u, kC, 0u, &::ga2::abi::callin<&nativeC, 0u>, reinterpret_cast<void *>(&nativeC), ""},
        };
        const ::ga2::native::Table table{GA2_DISC_NAME, "pad-mock.elf", 0u, entries, 3u};

        struct Fixture
        {
            ::ga2::Env oldEnv = ::ga2::g_env;
            uint8_t *oldArena = ::ga2::g_arena;
            PS2Runtime runtime;
            R5900Context ctx{};
            std::array<PS2Runtime::RecompiledFunction, 3> saved{};
            bool ready = false, slotsSaved = false;

            Fixture()
            {
                ready = runtime.memory().initialize();
                GA2T_CHECK(ready);
                if (!ready) return;
                // w_t80_table.cpp provides the dense test table shared by the five disc suites.
                for (uint32_t address : kAddresses)
                {
                    const bool inRange = address >= g_ps2RecompiledFunctionTableBase &&
                        address < g_ps2RecompiledFunctionTableEnd &&
                        ((address - g_ps2RecompiledFunctionTableBase) & 3u) == 0u &&
                        (address - g_ps2RecompiledFunctionTableBase) / 4u < g_ps2RecompiledFunctionTableSlotCount;
                    GA2T_CHECK(inRange);
                    if (!inRange) { ready = false; return; }
                }
                for (size_t i = 0; i < kAddresses.size(); ++i)
                {
                    const auto slot = (kAddresses[i] - g_ps2RecompiledFunctionTableBase) / 4u;
                    saved[i] = g_ps2RecompiledFunctionTable[slot];
                }
                slotsSaved = true;
                const bool bound = runtime.registerFunction(kA, originalA) &&
                                   runtime.registerFunction(kB, originalB) &&
                                   runtime.registerFunction(kC, originalC);
                GA2T_CHECK(bound);
                auto *ram = runtime.memory().getRDRAM();
                runtime.eeScheduler().reset(ram, ctx);
                ::ga2::abi::setScalarReg(ctx.r[29], 0x01f00000u);
                ::ga2::abi::setScalarReg(ctx.r[31], 0x00401230u);
                ctx.pc = 0x00400100u;
                ::ga2::g_arena = ram;
                ::ga2::g_env = {ram, &ctx, &runtime, 0u};
                calls = {};
                ready = bound;
            }
            ~Fixture()
            {
                pad_host::detachForTest(runtime);
                if (slotsSaved)
                {
                    ::ga2::native::clearInstalledForTest(runtime);
                    for (size_t i = 0; i < kAddresses.size(); ++i)
                        runtime.replaceFunction(kAddresses[i], saved[i]);
                }
                ::ga2::g_env = oldEnv;
                ::ga2::g_arena = oldArena;
            }
            bool install(const char *spec, size_t count)
            {
                const auto r = ::ga2::native::install(runtime, table, {.spec = spec});
                const bool ok = r.errors.empty() && r.installed == count;
                GA2T_CHECK(ok);
                return ok;
            }
        };

        int runW271Selection()
        {
            const int before = ::ga2test::counters().failures;
            struct Case { const char *spec; size_t count; std::array<bool, 3> selected; };
            const Case cases[]{
                {"none", 0u, {false, false, false}},
                {"PadMockA", 1u, {true, false, false}},
                {"all", 3u, {true, true, true}},
            };
            const PS2Runtime::RecompiledFunction originals[]{originalA, originalB, originalC};
            for (const auto &c : cases)
            {
                Fixture f;
                if (!f.ready || !f.install(c.spec, c.count)) continue;
                for (size_t i = 0; i < kAddresses.size(); ++i)
                {
                    GA2T_CHECK(!pad_host::useHost(kAddresses[i]));
                    const auto *installed = ::ga2::native::findInstalled(kAddresses[i]);
                    GA2T_CHECK((installed != nullptr) == c.selected[i]);
                    if (c.selected[i])
                    {
                        const uint64_t want = (kArg ^ static_cast<uint64_t>(static_cast<int64_t>(kWord))) + 10u + i;
                        GA2T_CHECK(guarded(kAddresses[i], kArg, kWord) == want);
                        GA2T_CHECK(::ga2::abi::callout<uint64_t>(kAddresses[i], kArg, kWord) == want);
                        GA2T_CHECK(calls.native[i] == 2u && calls.wide == kArg && calls.word == kWord);
                    }
                }
                calls = {};
                pad_host::restore(f.runtime, kAddresses);
                pad_host::restore(f.runtime, kAddresses); // must not restore or invoke twice
                for (size_t i = 0; i < kAddresses.size(); ++i)
                {
                    GA2T_CHECK(f.runtime.lookupFunction(kAddresses[i]) == originals[i]);
                    GA2T_CHECK(pad_host::useHost(kAddresses[i]));
                    GA2T_CHECK(calls.original[i] == 0u && calls.native[i] == 0u);
                    const uint64_t got = guarded(kAddresses[i], kArg + i, kWord);
                    const uint64_t want = ((kArg + i) ^ static_cast<uint64_t>(static_cast<int64_t>(kWord))) + 20u + i;
                    GA2T_CHECK(got == want && calls.wide == kArg + i && calls.word == kWord);
                    GA2T_CHECK(calls.original[i] == 1u && calls.native[i] == 0u);
                }
                GA2T_CHECK(!pad_host::useHost(kMissing));
                PS2Runtime other;
                pad_host::detachForTest(other);
                GA2T_CHECK(pad_host::useHost(kA));
                ::ga2::g_env.runtime = &other;
                for (size_t i = 0; i < kAddresses.size(); ++i)
                    if (!c.selected[i]) GA2T_CHECK(!pad_host::useHost(kAddresses[i]));
                ::ga2::g_env.runtime = &f.runtime;
                pad_host::detachForTest(f.runtime);
                if (!c.selected[0]) GA2T_CHECK(!pad_host::useHost(kA));
            }
            return ::ga2test::counters().failures - before;
        }

        // Use the real disc registry and the same override lookup as ELF loading.
        unsigned hostCalls;
        void padReply(uint8_t *, R5900Context *ctx, PS2Runtime *)
        {
            ++hostCalls;
            ::ga2::abi::setScalarReg(ctx->r[2], ctx->pc);
            ctx->pc = static_cast<uint32_t>(reg(*ctx, 31u));
        }

        int runW271Bindings()
        {
            const int before = ::ga2test::counters().failures;
            const auto *disc = ::ga2::native::findTable(GA2_DISC_NAME);
            GA2T_CHECK(disc != nullptr);
            if (!disc) return ::ga2test::counters().failures - before;
            constexpr const char *names[]{"scePadInit", "scePadPortOpen", "scePadPortClose",
                "scePadRead", "scePadGetState", "scePadGetReqState", "scePadInfoAct", "scePadInfoMode",
                "scePadSetMainMode", "scePadSetActDirect", "scePadSetActAlign", "scePadInfoPressMode",
                "scePadEnterPressMode"};
            std::array<::ga2::native::Entry, 13> rows{};
            for (size_t i = 0; i < rows.size(); ++i)
            {
                const auto *entry = ::ga2::native::findEntry(GA2_DISC_NAME, names[i]);
                GA2T_CHECK(entry && entry->address >= g_ps2RecompiledFunctionTableBase &&
                           entry->address < g_ps2RecompiledFunctionTableEnd);
                if (!entry || entry->address < g_ps2RecompiledFunctionTableBase ||
                    entry->address >= g_ps2RecompiledFunctionTableEnd)
                    return ::ga2test::counters().failures - before;
                rows[i] = *entry;
            }
            const ::ga2::native::Table pad{disc->disc, disc->elf, disc->entryPc, rows.data(), rows.size()};
            for (const char *spec : {"none", "+scePadRead", "all"})
            {
                Fixture f;
                if (!f.ready) break;
                std::array<PS2Runtime::RecompiledFunction, 13> saved{};
                for (size_t i = 0; i < rows.size(); ++i)
                {
                    saved[i] = g_ps2RecompiledFunctionTable[(rows[i].address - g_ps2RecompiledFunctionTableBase) / 4u];
                    GA2T_CHECK(f.runtime.registerFunction(rows[i].address, padReply));
                }
                const auto r = ::ga2::native::install(f.runtime, pad, {.spec = spec, .fibers = true});
                GA2T_CHECK(r.errors.empty() && r.installed == (spec[0] == 'n' ? 0u : spec[0] == '+' ? 1u : 13u));
                ps2_game_overrides::applyMatching(f.runtime, disc->elf, disc->entryPc, 0u, false);
                bool ok = r.errors.empty();
                for (const auto &entry : rows)
                {
                    const bool routed = f.runtime.lookupFunction(entry.address) == padReply &&
                                        pad_host::useHost(entry.address);
                    GA2T_CHECK(routed);
                    ok &= routed;
                }
                if (ok)
                {
                    using ::ga2::gptr;
                    hostCalls = 0;
                    GA2T_CHECK(scePadInit(0) == int32_t(kAddr_scePadInit));
                    GA2T_CHECK(scePadPortOpen(0, 0, gptr<void>(0x600000u)) == int32_t(kAddr_scePadPortOpen));
                    GA2T_CHECK(scePadPortClose(0, 0) == int32_t(kAddr_scePadPortClose));
                    GA2T_CHECK(scePadRead(0, 0, gptr<void>(0x600000u)) == int32_t(kAddr_scePadRead));
                    GA2T_CHECK(scePadGetState(0, 0) == int32_t(kAddr_scePadGetState));
                    GA2T_CHECK(scePadGetReqState(0, 0) == int32_t(kAddr_scePadGetReqState));
                    GA2T_CHECK(scePadInfoAct(0, 0, 0, 1) == int32_t(kAddr_scePadInfoAct));
                    GA2T_CHECK(scePadInfoMode(0, 0, 1, 0) == int32_t(kAddr_scePadInfoMode));
                    GA2T_CHECK(scePadSetMainMode(0, 0, 1, 0) == int32_t(kAddr_scePadSetMainMode));
                    GA2T_CHECK(scePadSetActDirect(0, 0, gptr<const uint8_t>(0x600000u)) == kAddr_scePadSetActDirect);
                    GA2T_CHECK(scePadSetActAlign(0, 0, gptr<const uint8_t>(0x600000u)) == int32_t(kAddr_scePadSetActAlign));
                    GA2T_CHECK(scePadInfoPressMode(0, 0) == int32_t(kAddr_scePadInfoPressMode));
                    GA2T_CHECK(scePadEnterPressMode(0, 0) == int32_t(kAddr_scePadEnterPressMode));
                    GA2T_CHECK(hostCalls == 13u);
                }
                ::ga2::native::clearInstalledForTest(f.runtime);
                for (size_t i = 0; i < rows.size(); ++i)
                    f.runtime.replaceFunction(rows[i].address, saved[i]);
            }
            return ::ga2test::counters().failures - before;
        }

        int runW271Override()
        {
            const int before = ::ga2test::counters().failures;
            Fixture f;
            if (!f.ready || !f.install("all", 3u)) return ::ga2test::counters().failures - before;
            // An override installed after the native must survive both the first restore and retries.
            GA2T_CHECK(f.runtime.replaceFunction(kB, laterOverride));
            GA2T_CHECK(::ga2::native::replaced(kB) && pad_host::useHost(kB));
            const std::array<uint32_t, 2> subset{kA, kB};
            pad_host::restore(f.runtime, subset);
            GA2T_CHECK(f.runtime.lookupFunction(kA) == originalA);
            GA2T_CHECK(f.runtime.lookupFunction(kB) == laterOverride);
            GA2T_CHECK(!pad_host::useHost(kC)); // its native thunk was not selected for restoration
            const uint64_t want = (kArg ^ static_cast<uint64_t>(static_cast<int64_t>(kWord))) + 30u;
            GA2T_CHECK(guarded(kB, kArg, kWord) == want);
            GA2T_CHECK(calls.overrideCount == 1u && calls.original[1] == 0u && calls.native[1] == 0u);
            GA2T_CHECK(calls.wide == kArg && calls.word == kWord);
            GA2T_CHECK(f.runtime.replaceFunction(kA, laterOverride));
            pad_host::restore(f.runtime, kAddresses);
            GA2T_CHECK(f.runtime.lookupFunction(kA) == laterOverride && f.runtime.lookupFunction(kB) == laterOverride);
            GA2T_CHECK(f.runtime.lookupFunction(kC) == originalC);
            GA2T_CHECK(guarded(kA, kArg, kWord) == want);
            GA2T_CHECK(calls.overrideCount == 2u && calls.original[0] == 0u);
            return ::ga2test::counters().failures - before;
        }
    }
    GA2T_REGISTER(runW271Selection);
    GA2T_REGISTER(runW271Override);
    GA2T_REGISTER(runW271Bindings);
}
GA2_END_DISC_NS
