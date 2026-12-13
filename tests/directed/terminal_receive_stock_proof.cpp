#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "ps2_syscalls.h"
#include "runtime/ga2_abi.h"

#include <algorithm>
#include <array>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <string>

struct C05801StockBinding
{
    uint32_t pc;
    PS2Runtime::RecompiledFunction function;
};
#include "ga2_stock_file_stubs.inc"

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kArgs = 0x00900200u;
    constexpr uint32_t kControl = 0x00900300u, kIncoming = 0x00900400u, kRing = 0x00900600u;
    constexpr uint32_t kData = kRing + 0x10u, kUncached = 0x20000000u;
    constexpr uint8_t kGuard = 0xa5u;
    constexpr std::array<uint8_t, 6> kPayload{0x80u, 'x', '\r', '\n', 0u, 0xffu};

    struct Case
    {
        const char *name;
        int32_t event;
        uint32_t count, pending, packetLength, endPending, diagnosticReturn{};
        bool invalidRange{};
        uint32_t cursor{6u};
        bool boundary{};
    };

    constexpr Case cases[]{
        {"ignore event zero", 0, 5u, 7u, 16u, 7u},
        {"ignore negative event", -1, 5u, 9u, 16u, 9u},
        {"receive request with no attached debugger", 1, 5u, 7u, 16u, 7u},
        {"reported receive error is added to the pending count", 1, 5u, 7u, 16u, 2u, 0x9cu, true},
        {"oversize reports before reading", 2, 320u, 12u, 16u, 12u, 0x6cu},
        {"receive request keeps only the low sixteen length bits", 2, 0x10005u, 7u, 16u, 7u, 0x6cu},
        {"completed packet wraps the write cursor", 2, 0u, 16u, 16u, 0u},
        {"header-only packet resets pending", 2, 0u, 12u, 12u, 0u},
        {"WRITE_DONE reports residual bytes", 4, 0u, 9u, 16u, 9u, 0x178u},
    };

    constexpr Case callbackEdges[]{
        {"ignore unknown positive event", 5, 0u, 7u, 16u, 7u},
        {"ExSend outside WRITE reports the failure", 3, 0u, 7u, 16u, 7u, 0x138u},
    };

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0x2a0> stack{};
        std::array<uint8_t, 0x19> incoming{};
        std::array<uint8_t, 8> payload{};
        std::array<uint32_t, 7> control{};
        std::array<uint32_t, 4> ring{};
        uint64_t cycles{};
        std::array<uint32_t, 3> diagnostic{};
        unsigned diagnostics{};
        bool halted{};
    };
    Outcome *capture{};
    uint64_t start{};

    uint32_t word(const R5900Context &ctx, unsigned reg)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[reg]));
    }

    int32_t deci(PS2Runtime &runtime, uint8_t *ram, uint32_t command, uint32_t first)
    {
        const std::array<uint32_t, 4> args{first, kControl, kC05832StockEntry, 0u};
        std::memcpy(ram + kArgs, args.data(), sizeof(args));
        R5900Context ctx{};
        ::ga2::abi::setScalarReg(ctx.r[4], command);
        ::ga2::abi::setScalarReg(ctx.r[5], kArgs);
        ps2_syscalls::Deci2Call(ram, &ctx, &runtime);
        return static_cast<int32_t>(word(ctx, 2u));
    }

    void report(uint8_t *, R5900Context *ctx, PS2Runtime *)
    {
        ++capture->diagnostics;
        capture->diagnostic = {word(*ctx, 4u), word(*ctx, 5u), word(*ctx, 31u)};
        ctx->pc = word(*ctx, 31u);
    }

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = *capture;
        out.ctx = *ctx;
        out.cycles = runtime->eeScheduler().eeCycleCount() - start;
        std::memcpy(out.stack.data(), ram + kStack - out.stack.size(), out.stack.size());
        std::memcpy(out.incoming.data(), ram + kIncoming, out.incoming.size());
        std::memcpy(out.control.data(), ram + kControl, sizeof(out.control));
        std::memcpy(out.ring.data(), ram + kRing, sizeof(out.ring));
        std::memcpy(out.payload.data(), ram + kData, out.payload.size());
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    const ::ga2::native::Entry receiveEntry{
        "TerminalExReceiveProof", 6038u, kC06038StockEntry, 0u,
        &::ga2::abi::callin<&Libc_DeciExReceive_C06038, 0u>,
        reinterpret_cast<void *>(&Libc_DeciExReceive_C06038), "", true};
    const ::ga2::native::Table receiveTable{GA2_DISC_NAME, "terminal-exreceive-proof.elf", 0u, &receiveEntry, 1u};
    const ::ga2::native::TableRegistrar receiveRegistrar(receiveTable);

    const ::ga2::native::Entry callbackEntry{
        "TerminalCallbackProof", 5832u, kC05832StockEntry, 0u,
        &::ga2::abi::callin<&Libc_TerminalDeciCallback_C05832, 0u>,
        reinterpret_cast<void *>(&Libc_TerminalDeciCallback_C05832), "Libc_DiagnosticFormatter_C05841", true};
    const ::ga2::native::Entry emitterEntry{
        "TerminalCallbackEmitterProof", 5843u, kC05843StockEntry, 0u,
        &::ga2::abi::callin<&Libc_EmitDiagnosticChar_C05843, 0u>,
        reinterpret_cast<void *>(&Libc_EmitDiagnosticChar_C05843), "", true};
    const ::ga2::native::Entry callbackEntries[]{callbackEntry, emitterEntry};
    const ::ga2::native::Table callbackTable{GA2_DISC_NAME, "terminal-callback-proof.elf", 0u,
                                            callbackEntries, std::size(callbackEntries)};
    const ::ga2::native::TableRegistrar callbackRegistrar(callbackTable);

    bool run(PS2Runtime &runtime, uint8_t *ram, const Case &input, int32_t socket, bool native, Outcome &out,
             const char *fixtureDirectory = nullptr, bool fullCallback = false)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        for (const auto &binding : kC05801StockBindings)
        {
            auto function = binding.function;
            if (native && !fullCallback && !fixtureDirectory && binding.pc == kC06038StockEntry)
                function = receiveEntry.thunk;
            if (native && !fullCallback && binding.pc == kC05830StockEntry)
                function = &::ga2::abi::callin<&Libc_AdvanceIoRingWrite_C05830, 0u>;
            if (native && fullCallback && !fixtureDirectory && binding.pc == kC05843StockEntry)
                function = emitterEntry.thunk;
            if (!runtime.registerFunction(binding.pc, function))
                return false;
        }
        const auto callback = native && fullCallback && !fixtureDirectory ? callbackEntry.thunk : kTerminalStockCallback;
        auto diagnostic = &report;
        if (fullCallback)
            diagnostic = native && !fixtureDirectory ? &::ga2::abi::callin<&Libc_PrintDiagnostic_C05849, 0u>
                                                     : kTerminalStockDiagnostic;
        if (!runtime.registerFunction(kC05832StockEntry, callback) ||
            !runtime.registerFunction(kC05849StockEntry, diagnostic) || !runtime.registerFunction(kReturn, &halt))
            return false;

        const uint32_t incoming = input.invalidRange ? PS2_RAM_SIZE - 4u : kIncoming | kUncached;
        const std::array<uint32_t, 7> control{static_cast<uint32_t>(socket), 9u, input.pending, 1u, 0u, incoming, kRing};
        const std::array<uint32_t, 4> ring{8u, 2u, kData + (input.cursor + 6u) % 8u, kData + input.cursor};
        std::memset(ram + kStack - out.stack.size(), kGuard, out.stack.size());
        std::memset(ram + kIncoming, kGuard, out.incoming.size());
        std::memset(ram + kData, kGuard, out.payload.size());
        std::memcpy(ram + kControl, control.data(), sizeof(control));
        std::memcpy(ram + kRing, ring.data(), sizeof(ring));
        ::ga2::store<uint16_t>(kIncoming, input.packetLength);
        std::memcpy(ram + kIncoming + 12u, kPayload.data(), kPayload.size());

        if (fullCallback)
        {
            // Supply synthetic diagnostic text at the locations referenced by the retail callback.
            constexpr uint32_t bases[]{0x4e5808u, 0x5033d8u, 0x4e74a8u, 0x511c48u, 0x504868u};
            const uint32_t base = bases[GA2_DISC];
            std::memcpy(ram + base, "oversize\n", 10u);
            std::memcpy(ram + base + 0x28u, "receive\n", 9u);
            std::memcpy(ram + base + 0x40u, "send\n", 6u);
            std::memcpy(ram + base + 0x58u, "residual\n", 10u);
        }

        R5900Context ctx{};
        for (unsigned reg = 1u; reg < 32u; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], input.event);
        ::ga2::abi::setScalarReg(ctx.r[5], input.count);
        ::ga2::abi::setScalarReg(ctx.r[6], kControl);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = kC05832StockEntry;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        if (fixtureDirectory)
        {
            ::ga2::diff::Config config;
            const bool record = fullCallback ? !input.boundary && input.event == 2 && !input.count && input.packetLength > 12u
                                             : !input.diagnosticReturn;
            if (record)
            {
                config.dir = fixtureDirectory;
                config.recordPerFunction = 1;
            }
            config.atExit = false;
            config.exactCharge = true;
            config.hold = true;
            config.quiet = true;
            std::string error;
            ::ga2::diff::resetResults();
            const char *spec = fullCallback ? "TerminalCallbackProof,TerminalCallbackEmitterProof" : receiveEntry.name;
            const auto installed = ::ga2::native::install(runtime, fullCallback ? callbackTable : receiveTable,
                                                           {.spec = spec, .fibers = true});
            if (installed.installed != (fullCallback ? 2u : 1u) || !::ga2::diff::activate(runtime, config, &error))
            {
                std::fprintf(stderr, "cannot configure ExReceive lockstep: %s\n", error.c_str());
                ::ga2::diff::deactivate();
                ::ga2::native::clearInstalledForTest(runtime);
                return false;
            }
        }
        start = scheduler.eeCycleCount();
        capture = &out;
        scheduler.run();
        capture = nullptr;
        if (!fixtureDirectory)
            return out.halted;
        const auto stats = ::ga2::diff::stats();
        const char *name = fullCallback ? callbackEntry.name : receiveEntry.name;
        const auto stat = std::find_if(stats.begin(), stats.end(), [&](const auto &row) { return row.name == name; });
        const bool passed = ::ga2::diff::mismatches().empty() && stat != stats.end() &&
                            stat->passed == 1u && stat->nativeCharged == 0u;
        if (!passed)
        {
            std::fputs(::ga2::diff::summaryText().c_str(), stderr);
            for (const auto &mismatch : ::ga2::diff::mismatches())
                std::fprintf(stderr, "%s\n", mismatch.text.c_str());
        }
        ::ga2::diff::deactivate();
        ::ga2::native::clearInstalledForTest(runtime);
        ::ga2::g_arena = ram;
        return out.halted && passed;
    }

    bool expected(const Case &input, int32_t socket, const Outcome &out, bool fullCallback = false)
    {
        const bool complete = (input.event == 1 || input.event == 2) && !input.count;
        const unsigned written = complete && input.packetLength > 12u ? input.packetLength - 12u : 0u;
        if (written > kPayload.size() || input.cursor >= 8u)
            return false;
        const uint32_t incoming = input.invalidRange ? PS2_RAM_SIZE - 4u : kIncoming | kUncached;
        const bool clearsBusy = input.event == 3 || input.event == 4;
        const std::array<uint32_t, 7> control{static_cast<uint32_t>(socket), 9u, input.endPending,
                                             clearsBusy ? 0u : 1u, 0u, incoming, kRing};
        const std::array<uint32_t, 4> ring{8u, 2u + written, kData + (input.cursor + 6u) % 8u, kData + (input.cursor + written) % 8u};
        auto payload = out.payload;
        payload.fill(kGuard);
        for (unsigned i = 0u; i < written; ++i)
            payload[(input.cursor + i) % 8u] = kPayload[i];
        auto packet = out.incoming;
        packet.fill(kGuard);
        const uint16_t length = input.packetLength;
        std::memcpy(packet.data(), &length, sizeof(length));
        std::copy(kPayload.begin(), kPayload.end(), packet.begin() + 12u);
        return out.ctx.pc == kReturn && word(out.ctx, 29u) == kStack && !out.ctx.in_delay_slot &&
               out.control == control && out.ring == ring && out.payload == payload && out.incoming == packet &&
               (fullCallback || (out.diagnostics == (input.diagnosticReturn ? 1u : 0u) &&
               (!input.diagnosticReturn || out.diagnostic[2] == kC05832StockEntry + input.diagnosticReturn) &&
               (input.event != 4 || out.diagnostic[1] == 9u)));
    }
    bool checkReceiveFixture(const char *directory)
    {
        unsigned fixtures = 0;
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            if (file.path().extension() != ".ga2fx")
                continue;
            ++fixtures;
            ::ga2::diff::FixtureData fixture;
            std::string error;
            if (!::ga2::diff::readFixture(file.path().string(), fixture, &error))
            {
                std::fprintf(stderr, "%s\n", error.c_str());
                return false;
            }
            if (fixture.function != receiveEntry.name || fixture.address != receiveEntry.address ||
                !fixture.reason.empty() || fixture.effects.size() != 1u)
                return false;
            const auto &effect = fixture.effects.front();
            if (effect.kind != ::ga2::diff::Effect::Syscall || effect.addr != 0x7cu || effect.args.size() != 4u ||
                static_cast<int32_t>(effect.args[0]) != -5 || effect.lo != 0u)
                return false;
            const auto result = ::ga2::diff::checkFixture(fixture);
            if (!result.ok)
            {
                std::fprintf(stderr, "%s\n", result.text.c_str());
                return false;
            }
            fixture.v0 ^= 1u;
            const auto corrupted = ::ga2::diff::checkFixture(fixture);
            if (corrupted.ok || corrupted.text.find("v0") == std::string::npos)
            {
                std::fprintf(stderr, "unexpected ExReceive corrupt control result: %s\n", corrupted.text.c_str());
                return false;
            }
        }
        return fixtures == 1u;
    }

    bool checkCallbackFixture(const char *directory)
    {
        unsigned fixtures = 0;
        for (const auto &file : std::filesystem::directory_iterator(directory))
        {
            if (file.path().extension() != ".ga2fx")
                continue;
            ++fixtures;
            ::ga2::diff::FixtureData fixture;
            std::string error;
            if (!::ga2::diff::readFixture(file.path().string(), fixture, &error))
            {
                std::fprintf(stderr, "%s\n", error.c_str());
                return false;
            }
            if (fixture.function != callbackEntry.name || fixture.address != callbackEntry.address ||
                !fixture.reason.empty() || !fixture.effects.empty() || fixture.calleeSaved.empty())
                return false;
            const auto result = ::ga2::diff::checkFixture(fixture);
            if (!result.ok)
            {
                std::fprintf(stderr, "%s\n", result.text.c_str());
                return false;
            }
            fixture.calleeSaved.front() ^= 1u;
            const auto corrupted = ::ga2::diff::checkFixture(fixture);
            if (corrupted.ok || corrupted.text.find("register r16") == std::string::npos)
            {
                std::fprintf(stderr, "unexpected callback corrupt control result: %s\n", corrupted.text.c_str());
                return false;
            }
        }
        return fixtures == 1u;
    }

    bool checkNativeCallbacks(PS2Runtime &runtime, uint8_t *ram, int32_t socket, const char *directory)
    {
        unsigned direct = 0, exact = 0;
        const auto compare = [&](const auto &inputs) {
            for (const auto &input : inputs)
            {
                Outcome stock{}, native{}, shadow{};
                const bool stockOk = run(runtime, ram, input, socket, false, stock, nullptr, true) &&
                                     expected(input, socket, stock, true);
                const bool nativeOk = run(runtime, ram, input, socket, true, native, nullptr, true) &&
                                      expected(input, socket, native, true);
                const bool equivalent = stockOk && nativeOk && stock.stack == native.stack &&
                                        stock.cycles == native.cycles &&
                                        std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
                const bool locked = run(runtime, ram, input, socket, true, shadow, directory, true) &&
                                    expected(input, socket, shadow, true);
                direct += equivalent;
                exact += locked;
                if (!equivalent || !locked)
                    std::fprintf(stderr, "%s callback %s failed (stock %d, native %d, stack %d, context %d, lockstep %d; cycles %llu/%llu)\n",
                                 GA2_DISC_NAME, input.name, stockOk, nativeOk, stock.stack == native.stack,
                                 std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0, locked,
                                 static_cast<unsigned long long>(stock.cycles),
                                 static_cast<unsigned long long>(native.cycles));
            }
        };
        compare(cases);
        compare(callbackEdges);
        // Both receive events can finish a packet. Exercise every cursor
        // from a short header through a payload filling all six free slots.
        unsigned boundaries = 0;
        for (int32_t event : {1, 2})
            for (uint32_t cursor = 0; cursor < 8; ++cursor)
                for (uint32_t length = 11; length <= 18; ++length)
                {
                    if (event == 2 && cursor == 6 && (length == 12 || length == 16))
                        continue; // Already in cases.
                    const Case packet{"receive boundary", event, 0u, length, length, 0u, 0u, false, cursor, true};
                    const unsigned before = direct + exact;
                    compare(std::array{packet});
                    if (direct + exact != before + 2u)
                        std::fprintf(stderr, "event %d cursor %u length %u\n", event, cursor, length);
                    ++boundaries;
                }
        if (boundaries != 126u)
            return false;
        const unsigned expectedCount = std::size(cases) + std::size(callbackEdges) + boundaries;
        const bool replay = checkCallbackFixture(directory);
        ::ga2::g_arena = ram;
        std::printf("%s native terminal callback: %u/%u stock comparisons; %u exact lockstep; isolated replay and corrupt control: %s\n",
                    GA2_DISC_NAME, direct, expectedCount, exact, replay ? "pass" : "fail");
        return direct == expectedCount && exact == expectedCount && replay;
    }

}
GA2_END_DISC_NS

int main()
{
    using namespace GA2_DISC_NS;
    PS2Runtime runtime;
    if (!runtime.memory().initialize())
        return 1;
    auto *ram = runtime.memory().getRDRAM();
    if (!ram || !runtime.registerFunction(kC05832StockEntry, kTerminalStockCallback))
        return 1;
    ::ga2::g_arena = ram;
    const int32_t socket = deci(runtime, ram, 1u, 0x210u);
    if (socket <= 0)
        return 1;
    unsigned failures = 0;
    for (const auto &input : cases)
    {
        Outcome stock{}, native{};
        const bool stockOk = run(runtime, ram, input, socket, false, stock) && expected(input, socket, stock);
        const bool nativeOk = run(runtime, ram, input, socket, true, native) && expected(input, socket, native);
        const bool sameContext = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
        if (stockOk && nativeOk && sameContext && stock.stack == native.stack &&
            stock.diagnostic == native.diagnostic && stock.cycles == native.cycles)
            continue;
        ++failures;
        std::fprintf(stderr, "%s %s failed (stock %d, native %d, context %d, stack %d; cycles %llu/%llu)\n",
                     GA2_DISC_NAME, input.name, stockOk, nativeOk, sameContext, stock.stack == native.stack,
                     static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
    }
    std::printf("%s terminal receive stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, std::size(cases), failures);
    const char *directory = std::getenv("GA2_TERMINAL_EXRECEIVE_REPLAY_DIR");
    unsigned passed = 0, samples = 0;
    if (directory)
    {
        for (const auto &input : cases)
        {
            if ((input.event != 1 && input.event != 2) || input.count == 0u)
                continue;
            ++samples;
            Outcome checked{};
            passed += run(runtime, ram, input, socket, true, checked, directory) && expected(input, socket, checked);
        }
    }
    if (const char *callbackDirectory = std::getenv("GA2_TERMINAL_NATIVE_CALLBACK_REPLAY_DIR"))
        failures += !checkNativeCallbacks(runtime, ram, socket, callbackDirectory);
    const bool closed = deci(runtime, ram, 2u, socket) == 0;
    if (directory)
    {
        const bool replay = checkReceiveFixture(directory);
        std::printf("%s terminal ExReceive exact lockstep: %u/%u; isolated replay and corrupt control: %s\n",
                    GA2_DISC_NAME, passed, samples, replay ? "pass" : "fail");
        failures += passed != samples || !replay;
    }
    return failures != 0u || !closed;
}
