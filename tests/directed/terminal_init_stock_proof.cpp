#include "ga2gen.h"
#include "ga2/data_addr_wave_t21.h"
#include "ga2/data_addr_wave_t32.h"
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
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kCommand = 0x00900200u;
    constexpr uint32_t kControls[]{0x8305d0u, 0x54e110u, 0x832250u, 0x55c990u, 0x54f590u};
    constexpr uint32_t kUsers[]{0x836708u, 0x554248u, 0x838388u, 0x562ac8u, 0x5556c8u};
    constexpr uint32_t kControl = kControls[GA2_DISC], kUser = kUsers[GA2_DISC], kRing = kData_Obj_8304c0;
    constexpr uint32_t kOutgoing = kControl + 0x30u, kIncoming = kControl + 0x170u;
    constexpr uint32_t kUncached = 0x20000000u;
    constexpr uint8_t kGuard = 0xa5u;

    struct Case
    {
        const char *name;
        uint32_t protocol;
        int32_t result, descriptor;
        bool initialize{}, preopened{}, missingCallback{};
    };

    constexpr Case cases[]{
        {"initialize a real Deci2 terminal", 0x210u, 1, 1, true},
        {"duplicate initialization writes only the error descriptor", 0x210u, 0, -3, true, true},
        {"missing callback rejects initialization", 0x210u, 0, -5, true, false, true},
        {"open uses the low sixteen protocol bits", 0x9e720210u, 1, 1},
        {"unsupported protocol rejects open", 0x211u, -10, -10},
        {"missing callback rejects open", 0x210u, -5, -5, false, false, true},
    };

    enum class Arm { Stock, Native, Lockstep };
    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0xe0> stack{};
        std::array<uint8_t, 0x1c> control{};
        std::array<uint8_t, 0x10> outgoing{}, ring{};
        uint64_t cycles{};
        bool halted{}, callbackRan{};
    };

    Outcome *current{};
    uint64_t start{};

    uint32_t word(const R5900Context &ctx, unsigned r)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[r]));
    }

    uint32_t readWord(const uint8_t *data)
    {
        uint32_t value;
        std::memcpy(&value, data, sizeof(value));
        return value;
    }

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        current->ctx = *ctx;
        current->cycles = runtime->eeScheduler().eeCycleCount() - start;
        std::memcpy(current->stack.data(), ram + kStack - current->stack.size(), current->stack.size());
        std::memcpy(current->control.data(), ram + kControl, current->control.size());
        std::memcpy(current->outgoing.data(), ram + kOutgoing, current->outgoing.size());
        std::memcpy(current->ring.data(), ram + kRing, current->ring.size());
        current->halted = true;
        runtime->eeScheduler().requestStop();
    }

    void unexpectedCallback(uint8_t *, R5900Context *, PS2Runtime *runtime)
    {
        current->callbackRan = true;
        runtime->eeScheduler().requestStop();
    }

    int32_t deciHost(PS2Runtime &runtime, uint8_t *ram, uint32_t command, uint32_t first)
    {
        R5900Context ctx{};
        ::ga2::abi::setScalarReg(ctx.r[4], command);
        ::ga2::abi::setScalarReg(ctx.r[5], kCommand);
        ::ga2::store<uint32_t>(kCommand, first);
        ::ga2::store<uint32_t>(kCommand + 4u, kControl);
        ::ga2::store<uint32_t>(kCommand + 8u, kC05832StockEntry);
        ::ga2::store<uint32_t>(kCommand + 0xcu, kUser | kUncached);
        ps2_syscalls::Deci2Call(ram, &ctx, &runtime);
        return static_cast<int32_t>(word(ctx, 2u));
    }

    const ::ga2::native::Entry initEntry{
        "TerminalInitProof", 5835u, kC05835StockEntry, 0u,
        &::ga2::abi::callin<&Libc_InitTerminal_C05835, 0u>,
        reinterpret_cast<void *>(&Libc_InitTerminal_C05835), "", true};
    const ::ga2::native::Table initTable{GA2_DISC_NAME, "terminal-init-proof.elf", 0u, &initEntry, 1u};
    const ::ga2::native::TableRegistrar initRegistrar(initTable);

    bool run(PS2Runtime &runtime, uint8_t *ram, const Case &input, Arm arm, Outcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        std::memset(ram + kStack - out.stack.size(), kGuard, out.stack.size());
        std::memset(ram + kControl, kGuard, out.control.size());
        std::memset(ram + kOutgoing, kGuard, out.outgoing.size());
        std::memset(ram + kRing, kGuard, out.ring.size());
        for (const auto &binding : kC05801StockBindings)
        {
            auto function = binding.function;
            if (arm == Arm::Native && binding.pc == kC05835StockEntry)
                function = &::ga2::abi::callin<&Libc_InitTerminal_C05835, 0u>;
            if (arm == Arm::Native && binding.pc == kC06032StockEntry)
                function = &::ga2::abi::callin<&Libc_OpenDeciChannel_C06032, 0u>;
            if (!runtime.registerFunction(binding.pc, function))
                return false;
        }
        if (!runtime.registerFunction(kReturn, &halt) ||
            (!input.missingCallback && !runtime.registerFunction(kC05832StockEntry, &unexpectedCallback)))
            return false;

        R5900Context ctx{};
        for (unsigned reg = 1; reg < 32; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], input.protocol);
        ::ga2::abi::setScalarReg(ctx.r[5], kControl);
        ::ga2::abi::setScalarReg(ctx.r[6], kC05832StockEntry);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = input.initialize ? kC05835StockEntry : kC06032StockEntry;
        ctx.branch_pc = 0x123300u;

        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        if (arm == Arm::Lockstep)
        {
            ::ga2::diff::Config config;
            if (const char *directory = std::getenv("GA2_TERMINAL_INIT_REPLAY_DIR"))
            {
                config.dir = directory;
                config.recordPerFunction = 1;
            }
            config.atExit = false;
            config.exactCharge = true;
            config.hold = true;
            config.quiet = true;
            std::string error;
            ::ga2::diff::resetResults();
            const auto installed = ::ga2::native::install(runtime, initTable, {.spec = initEntry.name, .fibers = true});
            if (installed.installed != 1 || !::ga2::diff::activate(runtime, config, &error))
            {
                std::fprintf(stderr, "cannot configure terminal-init lockstep: %s\n", error.c_str());
                ::ga2::diff::deactivate();
                ::ga2::native::clearInstalledForTest(runtime);
                return false;
            }
        }

        const int32_t previous = input.preopened ? deciHost(runtime, ram, 1u, 0x210u) : 0;
        start = scheduler.eeCycleCount();
        current = &out;
        scheduler.run();
        current = nullptr;
        bool lockstep = true;
        if (arm == Arm::Lockstep)
        {
            const auto stats = ::ga2::diff::stats();
            lockstep = ::ga2::diff::mismatches().empty() && stats.size() == 1u &&
                       stats[0].passed == 1u && stats[0].nativeCharged == 0u;
            if (!lockstep)
            {
                std::fputs(::ga2::diff::summaryText().c_str(), stderr);
                for (const auto &mismatch : ::ga2::diff::mismatches())
                    std::fprintf(stderr, "%s\n", mismatch.text.c_str());
            }
            ::ga2::diff::deactivate();
            ::ga2::native::clearInstalledForTest(runtime);
            ::ga2::g_arena = ram;
        }

        const int32_t descriptor = input.initialize ? static_cast<int32_t>(readWord(out.control.data()))
                                                    : static_cast<int32_t>(word(out.ctx, 2u));
        bool closed = previous > 0 ? deciHost(runtime, ram, 2u, previous) == 0 : !input.preopened;
        if (descriptor > 0)
            closed &= deciHost(runtime, ram, 2u, descriptor) == 0;
        // Deci2 never reuses allocated handles. Compare their sign and
        // successful close before normalizing just the handle itself.
        if (descriptor > 0)
        {
            if (input.initialize)
            {
                const uint32_t normalized = 1u;
                std::memcpy(out.control.data(), &normalized, sizeof(normalized));
            }
            else
                ::ga2::abi::setScalarReg(out.ctx.r[2], 1u);
        }
        return out.halted && !out.callbackRan && lockstep && closed;
    }

    bool checkFixtureDirectory(const std::filesystem::path &directory, const char *name,
                               uint32_t address, bool opensTerminal, bool corruptControl)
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
            if (fixture.function != name || fixture.address != address || !fixture.reason.empty())
                return false;
            if (opensTerminal)
            {
                if (fixture.effects.size() != 2u || fixture.effects[0].kind != ::ga2::diff::Effect::Syscall ||
                    fixture.effects[0].addr != 0x64u || fixture.effects[1].kind != ::ga2::diff::Effect::Syscall ||
                    fixture.effects[1].addr != 0x7cu)
                    return false;
            }
            else if (!fixture.effects.empty())
                return false;
            const auto result = ::ga2::diff::checkFixture(fixture);
            if (!result.ok)
            {
                std::fprintf(stderr, "%s\n", result.text.c_str());
                return false;
            }
            if (corruptControl)
            {
                fixture.v0 ^= 1u;
                const auto corrupted = ::ga2::diff::checkFixture(fixture);
                if (corrupted.ok || corrupted.text.find("v0") == std::string::npos)
                {
                    std::fprintf(stderr, "corrupt return fixture had unexpected result: %s\n", corrupted.text.c_str());
                    return false;
                }
            }
        }
        return fixtures == 1u;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        if (static_cast<int32_t>(word(out.ctx, 2u)) != input.result || word(out.ctx, 29u) != kStack ||
            out.ctx.pc != kReturn)
            return false;
        const uint8_t *request = out.stack.data() + out.stack.size() - (input.initialize ? 0x50u : 0x20u);
        if (readWord(request) != (input.protocol & 0xffffu) || readWord(request + 4u) != kControl ||
            readWord(request + 8u) != kC05832StockEntry || readWord(request + 0xcu) != (kUser | kUncached))
            return false;
        const auto untouched = [](const auto &bytes, size_t first = 0) {
            return std::all_of(bytes.begin() + first, bytes.end(), [](uint8_t byte) { return byte == kGuard; });
        };
        if (!input.initialize)
            return untouched(out.control) && untouched(out.outgoing) && untouched(out.ring);
        if (static_cast<int32_t>(readWord(out.control.data())) != input.descriptor)
            return false;
        if (input.result == 0)
            return untouched(out.control, 4u) && untouched(out.outgoing) && untouched(out.ring);
        const std::array<uint32_t, 7> fields{1u, 0u, 0u, 0u, kOutgoing | kUncached, kIncoming | kUncached, kRing};
        const std::array<uint32_t, 4> ring{0x100u, 0u, kRing + 0x10u, kRing + 0x10u};
        return std::memcmp(out.control.data(), fields.data(), out.control.size()) == 0 &&
               std::memcmp(out.ring.data(), ring.data(), out.ring.size()) == 0 &&
               readWord(out.outgoing.data()) == 0x0000a5a5u &&
               readWord(out.outgoing.data() + 4u) == 0x48450210u &&
               readWord(out.outgoing.data() + 8u) == 0u && untouched(out.outgoing, 0xcu);
    }
    constexpr uint32_t kFile = 0x00900300u, kReent = 0x00900400u, kBuffer = 0x00900500u;
    constexpr uint32_t kRingData = kRing + 0x10u;
    constexpr uint32_t kOldOffset = 0x7ffffffeu, kOldErrno = 0x3456789au;
    constexpr uint16_t kOldFlags = 0x1234u;
    constexpr std::array<uint8_t, 8> ringBytes{'b', '\n', 'c', 'd', 'e', 'f', 'g', 'a'};

    struct ReadCase
    {
        const char *name;
        int16_t descriptor;
        int64_t limit;
        uint32_t initialized;
        int32_t result;
        bool missingCallback{};
    };

    constexpr ReadCase originalReads[]{
        {"line ends after wrapping the ring and crossing INT32_MAX", 0, 5, 7, 3},
        {"limit stops before the newline", 0, 2, 1, 2},
        {"zero capacity", 0, 0, 1, 0},
        {"signed negative capacity with zero low word", 0, -0x100000000ll, 1, 0},
        {"negative descriptor", -1, 1, 0, -1},
        {"positive descriptor", 2, 1, 1, -1},
        {"cold descriptor with an empty request", 0, 0, 0, 0},
        {"failed cold open preserves the initialization flag", 0, 0, 0, -1, true},
    };

    constexpr auto readCases = [] {
        constexpr int64_t limits[]{INT64_MIN, -0x100000000ll, INT32_MIN, -1, 0, 1, 2, 3,
                                   INT32_MAX, 0x80000000ll, 0xffffffffll, 0x100000000ll,
                                   0x100000001ll, INT64_MAX};
        std::array<ReadCase, std::size(originalReads) + std::size(limits) + 4 * 2 * 4> cases{};
        auto out = std::copy(std::begin(originalReads), std::end(originalReads), cases.begin());
        for (int64_t limit : limits)
        {
            // The warm ring contains a, b, LF at offsets 7, 0 and 1.
            const int32_t bytes = limit <= 0 ? 0 : limit >= 3 ? 3 : static_cast<int32_t>(limit);
            *out++ = {"warm signed limit", 0, limit, 0x80000000u, bytes};
        }
        constexpr int16_t descriptors[]{INT16_MIN, -2, 1, INT16_MAX};
        constexpr int64_t requests[]{INT64_MIN, 0, 1, INT64_MAX};
        for (int16_t descriptor : descriptors)
            for (uint32_t initialized : {0u, 1u})
                for (int64_t limit : requests)
                    *out++ = {"reject nonterminal descriptor", descriptor, limit, initialized, -1};
        return cases;
    }();

    struct ReadOutcome
    {
        Outcome terminal{};
        std::array<uint8_t, 0x58> file{};
        std::array<uint8_t, 8> buffer{}, payload{}, reent{};
        uint32_t initialized{}, errnoWord{};
    };

    const ::ga2::native::Entry readEntry{
        "TerminalFileReadProof", 5664u, kC05664StockEntry, 0u,
        &::ga2::abi::callin<&Libc_StreamRead_C05664, 0u>,
        reinterpret_cast<void *>(&Libc_StreamRead_C05664), "", true};
    const ::ga2::native::Table readTable{GA2_DISC_NAME, "terminal-file-read-proof.elf", 0u, &readEntry, 1u};
    const ::ga2::native::TableRegistrar readRegistrar(readTable);

    const char *readFixtureCase(const ReadCase &input)
    {
        if (input.result == 3 && input.initialized == 7u)
            return "warm";
        if (!input.initialized && input.descriptor == 0 && !input.missingCallback)
            return "cold";
        return nullptr;
    }

    bool runFileRead(PS2Runtime &runtime, uint8_t *ram, const ReadCase &input, Arm arm, ReadOutcome &out)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        for (const auto &binding : kC05801StockBindings)
        {
            const auto function = arm == Arm::Native && binding.pc == kC05664StockEntry
                ? readEntry.thunk : binding.function;
            if (!runtime.registerFunction(binding.pc, function))
                return false;
        }
        if (!runtime.registerFunction(kReturn, &halt) ||
            (!input.missingCallback && !runtime.registerFunction(kC05832StockEntry, &unexpectedCallback)))
            return false;

        auto &terminal = out.terminal;
        std::memset(ram + kStack - terminal.stack.size(), kGuard, terminal.stack.size());
        std::memset(ram + kControl, kGuard, terminal.control.size());
        std::memset(ram + kOutgoing, kGuard, terminal.outgoing.size());
        std::memset(ram + kRing, kGuard, terminal.ring.size());
        std::memset(ram + kFile, kGuard, out.file.size());
        std::memset(ram + kBuffer, kGuard, out.buffer.size());
        std::memset(ram + kReent, kGuard, out.reent.size());
        std::memcpy(ram + kRingData, ringBytes.data(), ringBytes.size());
        ::ga2::store<uint32_t>(kData_Word_2d251c, input.initialized);
        ::ga2::store<uint32_t>(kData_Word_4e6600, kOldErrno);
        ::ga2::store<uint32_t>(kReent, kOldErrno);
        ::ga2::store<uint16_t>(kFile + 0xcu, kOldFlags);
        ::ga2::store<int16_t>(kFile + 0xeu, input.descriptor);
        ::ga2::store<uint32_t>(kFile + 0x50u, kOldOffset);
        ::ga2::store<uint32_t>(kFile + 0x54u, kReent);
        if (input.initialized)
        {
            ::ga2::store<uint32_t>(kControl + 0x18u, kRing);
            ::ga2::store<uint32_t>(kRing, ringBytes.size());
            ::ga2::store<uint32_t>(kRing + 4u, 5u);
            ::ga2::store<uint32_t>(kRing + 8u, kRingData + 7u);
            ::ga2::store<uint32_t>(kRing + 0xcu, kRingData + 4u);
        }

        R5900Context ctx{};
        for (unsigned reg = 1; reg < 32; ++reg)
            ctx.r[reg] = _mm_set_epi64x(0x4b5a690000000000ll + reg, 0x1020304000000000ll + reg);
        ::ga2::abi::setScalarReg(ctx.r[4], kFile);
        ::ga2::abi::setScalarReg(ctx.r[5], kBuffer);
        ::ga2::abi::setScalarReg(ctx.r[6], input.limit);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = kC05664StockEntry;
        ctx.branch_pc = 0x123300u;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        if (arm == Arm::Lockstep)
        {
            ::ga2::diff::Config config;
            if (const char *root = std::getenv("GA2_TERMINAL_FILE_REPLAY_DIR"))
            {
                if (const char *fixtureCase = readFixtureCase(input))
                {
                    const auto directory = std::filesystem::path(root) / fixtureCase;
                    std::filesystem::create_directories(directory);
                    config.dir = directory.string();
                    config.recordPerFunction = 1;
                }
            }
            config.atExit = false;
            config.exactCharge = true;
            config.hold = true;
            config.quiet = true;
            std::string error;
            ::ga2::diff::resetResults();
            const auto installed = ::ga2::native::install(runtime, readTable, {.spec = readEntry.name, .fibers = true});
            if (installed.installed != 1u || !::ga2::diff::activate(runtime, config, &error))
            {
                std::fprintf(stderr, "cannot configure terminal FILE-read lockstep: %s\n", error.c_str());
                ::ga2::diff::deactivate();
                ::ga2::native::clearInstalledForTest(runtime);
                return false;
            }
        }
        start = scheduler.eeCycleCount();
        current = &terminal;
        scheduler.run();
        current = nullptr;

        bool lockstep = true;
        if (arm == Arm::Lockstep)
        {
            const auto stats = ::ga2::diff::stats();
            lockstep = ::ga2::diff::mismatches().empty() && stats.size() == 1u &&
                       stats[0].passed == 1u && stats[0].nativeCharged == 0u;
            if (!lockstep)
            {
                std::fputs(::ga2::diff::summaryText().c_str(), stderr);
                for (const auto &mismatch : ::ga2::diff::mismatches())
                    std::fprintf(stderr, "%s\n", mismatch.text.c_str());
            }
            ::ga2::diff::deactivate();
            ::ga2::native::clearInstalledForTest(runtime);
            ::ga2::g_arena = ram;
        }

        std::memcpy(out.file.data(), ram + kFile, out.file.size());
        std::memcpy(out.buffer.data(), ram + kBuffer, out.buffer.size());
        std::memcpy(out.reent.data(), ram + kReent, out.reent.size());
        std::memcpy(out.payload.data(), ram + kRingData, out.payload.size());
        out.initialized = ::ga2::load<uint32_t>(kData_Word_2d251c);
        out.errnoWord = ::ga2::load<uint32_t>(kData_Word_4e6600);
        const bool opened = !input.initialized && input.descriptor == 0 && !input.missingCallback;
        if (opened)
        {
            const int32_t handle = static_cast<int32_t>(readWord(terminal.control.data()));
            if (handle <= 0 || deciHost(runtime, ram, 2u, handle) != 0)
                return false;
            const uint32_t normalized = 1u;
            std::memcpy(terminal.control.data(), &normalized, sizeof(normalized));
        }
        return terminal.halted && !terminal.callbackRan && lockstep;
    }

    bool expectedRead(const ReadCase &input, const ReadOutcome &out)
    {
        const auto &ctx = out.terminal.ctx;
        const uint32_t n = std::max(input.result, 0);
        const uint16_t flags = input.result < 0 ? kOldFlags & 0xefffu : kOldFlags;
        std::array<uint8_t, 8> buffer;
        buffer.fill(kGuard);
        for (unsigned i = 0; i < n; ++i)
            buffer[i] = ringBytes[(7u + i) % ringBytes.size()];
        const bool cold = !input.initialized && input.descriptor == 0;
        const bool opened = cold && !input.missingCallback;
        if (input.initialized &&
            (readWord(out.terminal.ring.data() + 4u) != 5u - n ||
             readWord(out.terminal.ring.data() + 8u) != kRingData + (7u + n) % ringBytes.size()))
            return false;
        if (cold)
        {
            const int32_t handle = static_cast<int32_t>(readWord(out.terminal.control.data()));
            if (handle != (opened ? 1 : -5))
                return false;
            if (opened && (readWord(out.terminal.control.data() + 0x18u) != kRing ||
                           readWord(out.terminal.ring.data() + 4u) != 0u))
                return false;
        }
        return static_cast<int32_t>(word(ctx, 2u)) == input.result &&
               ctx.pc == kReturn && word(ctx, 29u) == kStack &&
               readWord(out.file.data() + 0xcu) == ((static_cast<uint32_t>(static_cast<uint16_t>(input.descriptor)) << 16u) | flags) &&
               readWord(out.file.data() + 0x50u) == kOldOffset + n &&
               out.errnoWord == 0u && readWord(out.reent.data()) == kOldErrno &&
               out.initialized == (opened ? 1u : input.initialized) && out.buffer == buffer && out.payload == ringBytes;
    }

    bool equalReads(const ReadOutcome &stock, const ReadOutcome &native)
    {
        const auto &a = stock.terminal;
        const auto &b = native.terminal;
        return a.cycles == b.cycles && a.stack == b.stack && a.control == b.control &&
               a.outgoing == b.outgoing && a.ring == b.ring && std::memcmp(&a.ctx, &b.ctx, sizeof(a.ctx)) == 0 &&
               stock.file == native.file && stock.buffer == native.buffer && stock.payload == native.payload &&
               stock.reent == native.reent && stock.initialized == native.initialized && stock.errnoWord == native.errnoWord;
    }

    bool checkFileReads(PS2Runtime &runtime, uint8_t *ram)
    {
        unsigned failed = 0, lockstep = 0;
        for (const auto &input : readCases)
        {
            ReadOutcome stock{}, native{}, checked{};
            const bool stockOk = runFileRead(runtime, ram, input, Arm::Stock, stock) && expectedRead(input, stock);
            const bool nativeOk = runFileRead(runtime, ram, input, Arm::Native, native) && expectedRead(input, native);
            const bool lockstepOk = runFileRead(runtime, ram, input, Arm::Lockstep, checked) && expectedRead(input, checked);
            lockstep += lockstepOk;
            if (stockOk && nativeOk && equalReads(stock, native) && lockstepOk)
                continue;
            ++failed;
            std::fprintf(stderr, "%s FILE read %s failed (stock %d, native %d, equal %d, lockstep %d; cycles %llu/%llu)\n",
                         GA2_DISC_NAME, input.name, stockOk, nativeOk, equalReads(stock, native), lockstepOk,
                         static_cast<unsigned long long>(stock.terminal.cycles),
                         static_cast<unsigned long long>(native.terminal.cycles));
        }
        std::printf("%s terminal FILE read stock comparisons: %zu, failures: %u; exact lockstep: %u\n",
                    GA2_DISC_NAME, std::size(readCases), failed, lockstep);
        if (const char *root = std::getenv("GA2_TERMINAL_FILE_REPLAY_DIR"))
        {
            const auto directory = std::filesystem::path(root);
            const bool warm = checkFixtureDirectory(directory / "warm", readEntry.name, readEntry.address, false, true);
            const bool cold = checkFixtureDirectory(directory / "cold", readEntry.name, readEntry.address, true, true);
            const unsigned replays = static_cast<unsigned>(warm) + static_cast<unsigned>(cold);
            std::printf("%s terminal FILE read isolated replays and corrupt controls: %u/2\n", GA2_DISC_NAME, replays);
            if (replays != 2u)
                return false;
        }
        return failed == 0u;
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
    if (!ram)
        return 1;
    ::ga2::g_arena = ram;

    unsigned failures = 0;
    for (const auto &input : cases)
    {
        Outcome stock{}, native{};
        if (run(runtime, ram, input, Arm::Stock, stock) && run(runtime, ram, input, Arm::Native, native) &&
            expected(input, stock) && expected(input, native) && stock.cycles == native.cycles &&
            stock.stack == native.stack && stock.control == native.control &&
            stock.outgoing == native.outgoing && stock.ring == native.ring &&
            std::memcmp(&stock.ctx, &native.ctx, sizeof(native.ctx)) == 0)
            continue;
        std::fprintf(stderr, "%s %s failed, returns %d/%d and descriptors %d/%d, cycles %llu/%llu\n", GA2_DISC_NAME,
                     input.name, static_cast<int32_t>(word(stock.ctx, 2u)), static_cast<int32_t>(word(native.ctx, 2u)),
                     static_cast<int32_t>(readWord(stock.control.data())),
                     static_cast<int32_t>(readWord(native.control.data())), static_cast<unsigned long long>(stock.cycles),
                     static_cast<unsigned long long>(native.cycles));
        ++failures;
    }
    Outcome checked{};
    const char *initDirectory = std::getenv("GA2_TERMINAL_INIT_REPLAY_DIR");
    const bool lockstep = run(runtime, ram, cases[0], Arm::Lockstep, checked) && expected(cases[0], checked) &&
                          (!initDirectory || checkFixtureDirectory(initDirectory, initEntry.name, initEntry.address,
                                                                   true, false));
    std::printf("%s terminal initialization stock comparisons: %zu, failures: %u; lockstep and replay: %s\n",
                GA2_DISC_NAME, std::size(cases), failures, lockstep ? "pass" : "fail");
    // The isolated fixture replay finishes with its own scratch arena.
    ::ga2::g_arena = ram;
    const bool fileReads = checkFileReads(runtime, ram);
    return failures || !lockstep || !fileReads;
}
