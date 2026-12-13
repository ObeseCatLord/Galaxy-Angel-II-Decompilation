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
    constexpr uint32_t kStack = 0x001ff000u, kReturn = 0x002b0000u, kArgs = 0x00900200u;
    constexpr uint32_t kPacket = 0x00900300u, kOpt = 0x00900400u, kUser = 0x00900500u;
    constexpr uint32_t kProtocol = 0x0210u, kCallbackGp = 0x00207080u;
    constexpr uint8_t kGuard = 0xa5u;
    constexpr std::array<uint8_t, 16> kPayload{16u, 0u, 0u, 0u, 0x10u, 2u, 'E', 'H', 0u, 0u, 0u, 0u,
                                                't', 't', 'y', '\n'};
    constexpr int32_t kInvalidSocket = -2, kInvalidAddress = -5, kWouldBlock = -7, kNoRoute = -10;

    constexpr uint32_t kControls[]{0x8305d0u, 0x54e110u, 0x832250u, 0x55c990u, 0x54f590u};
    constexpr uint32_t kControl = kControls[GA2_DISC], kOutgoing = kControl + 0x30u;
    constexpr uint32_t kText = 0x00900600u, kFile = 0x00900800u, kReent = 0x00900900u;
    constexpr uint32_t kInitialOffset = 0x12345678u, kOldError = 0x3456789au;
    constexpr uint32_t kEie = 0x10000u;
    enum class Operation { Request, Poll, Write, File };
    enum class Session { Invalid, Idle, Pending, Cold, MissingCallback };
    struct Case
    {
        const char *name;
        Operation operation;
        Session session;
        uint32_t destination;
        int32_t result;
        bool invalidPacket{};
        uint32_t count{}, busy{};
        int32_t lfIndex{-1};
        uint32_t payloadLength{};
        bool interrupts{};
        int16_t descriptor{1};
        uint16_t flags{0x1204u};
        bool stockCallback{};
    };

    constexpr Case cases[]{
        {"request narrows destination to low byte", Operation::Request, Session::Idle, 0x12345648u, 0},
        {"request sign-extends destination into syscall frame", Operation::Request, Session::Idle, 0x12345680u, kNoRoute},
        {"request for closed socket", Operation::Request, Session::Invalid, 'H', kInvalidSocket},
        {"request while a packet is pending", Operation::Request, Session::Pending, 'H', kWouldBlock},
        {"poll for closed socket", Operation::Poll, Session::Invalid, 0u, kInvalidSocket},
        {"poll with no pending request", Operation::Poll, Session::Idle, 0u, 0},
        {"poll services WRITE and WRITE_DONE", Operation::Poll, Session::Pending, 0u, 0},
        {"poll resumes without WRITE_DONE after a rejected payload", Operation::Poll, Session::Pending, 0u, kInvalidAddress, true},
    };

    constexpr Case writeCases[]{
        {"busy descriptor leaves the packet untouched", Operation::Write, Session::Idle, 'H', -1, false, 3u, 7u, 1, 0u, true},
        {"closed socket clears the busy word", Operation::Write, Session::Invalid, 'H', -1, false, 3u, 0u, 1, 4u, true},
        {"wrong destination leaves interrupts disabled", Operation::Write, Session::Idle, 'X', -1, false, 3u, 0u, 1, 4u},
        {"empty send emits only the fixed header", Operation::Write, Session::Idle, 'H', 0, false, 0u, 0u},
        {"line feed expands, interrupts restored", Operation::Write, Session::Idle, 'H', 3, false, 3u, 0u, 1, 4u, true},
        {"unsigned input byte survives", Operation::Write, Session::Idle, 'H', 1, false, 1u, 0u, -1, 1u},
        {"exactly full packet before remaining input", Operation::Write, Session::Idle, 'H', 256, false, 257u, 0u, -1, 256u, true},
        {"CR fits and the following LF does not", Operation::Write, Session::Idle, 'H', 255, false, 257u, 0u, 255, 256u, true},
        {"the CR/LF pair fills the last two slots", Operation::Write, Session::Idle, 'H', 255, false, 257u, 0u, 254, 256u},
    };

    constexpr Case fileCases[]{
        {"stdout advances through the terminal writer", Operation::File, Session::Idle, 'H', 3, false, 3u, 0u, 1, 4u, true},
        {"append attempts seek before writing stderr", Operation::File, Session::Idle, 'H', 3, false, 3u, 0u, 1, 4u, false, 2, 0x1304u},
        {"negative FILE descriptor", Operation::File, Session::Idle, 'H', -1, false, 3u, 0u, 1, 0u, true, -1},
        {"stdin descriptor rejected for writing", Operation::File, Session::Idle, 'H', -1, false, 3u, 0u, 1, 0u, false, 0},
        {"failure after an append seek", Operation::File, Session::Invalid, 'H', -1, false, 3u, 0u, 1, 4u, true, 2, 0x1304u},
        {"cold stdout opens and sends", Operation::File, Session::Cold, 'H', 3, false, 3u, 0u, 1, 4u, true},
        {"cold stdout leaves the cache clear on open failure", Operation::File, Session::MissingCallback, 'H', -1, false, 3u, 0u, 1, 0u, true},
    };

    constexpr Case callbackCases[]{
        {"stdout with retail callback", Operation::File, Session::Idle, 'H', 3, false, 3u, 0u, 1, 4u, true, 1, 0x1204u, true},
        {"append stderr with retail callback", Operation::File, Session::Idle, 'H', 3, false, 3u, 0u, 1, 4u, false, 2, 0x1304u, true},
        {"cold stdout with retail callback", Operation::File, Session::Cold, 'H', 0, false, 0u, 0u, -1, 0u, true, 1, 0x1204u, true},
        {"full packet with retail callback", Operation::File, Session::Idle, 'H', 255, false, 257u, 0u, 254, 256u, true, 1, 0x1204u, true},
    };

    bool packsPacket(const Case &input)
    {
        return !input.busy && (input.operation != Operation::File ||
            ((input.descriptor == 1 || input.descriptor == 2) && input.session != Session::MissingCallback));
    }

    struct Outcome
    {
        R5900Context ctx{};
        std::array<uint8_t, 0x120> frame{};
        std::array<uint8_t, 0x58> file{};
        uint32_t errnoWord{}, reent{}, initialized{};
        std::array<uint8_t, 0x14> control{};
        std::array<uint8_t, 0x114> packet{};
        std::array<uint32_t, 3> events{};
        uint64_t cycles{};
        unsigned eventCount{};
        int32_t sendResult{};
        bool callbackArgsOk{true}, halted{};
    };

    struct Capture
    {
        const Case &input;
        Outcome &out;
        int32_t socket;
        uint64_t start;
    };

    Capture *capture{};

    uint32_t reg(const R5900Context &ctx, unsigned index)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[index]));
    }

    int32_t deci(PS2Runtime *runtime, uint8_t *ram, uint32_t command, int32_t arg,
                 uint32_t second = 0u, uint32_t third = 0u, uint32_t fourth = 0u)
    {
        const std::array<uint32_t, 4> args{static_cast<uint32_t>(arg), second, third, fourth};
        std::memcpy(ram + kArgs, args.data(), sizeof(args));
        R5900Context ctx{};
        ::ga2::abi::setScalarReg(ctx.r[4], command);
        ::ga2::abi::setScalarReg(ctx.r[5], kArgs);
        ::ga2::abi::setScalarReg(ctx.r[28], kCallbackGp);
        ps2_syscalls::Deci2Call(ram, &ctx, runtime);
        return static_cast<int32_t>(reg(ctx, 2u));
    }

    void deciCallback(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &state = *capture;
        auto &out = state.out;
        const uint32_t event = reg(*ctx, 4u);
        const bool cold = state.input.session == Session::Cold;
        out.callbackArgsOk &= reg(*ctx, 5u) == 0u && reg(*ctx, 6u) == (cold ? kControl : kOpt) &&
                              reg(*ctx, 7u) == 0u && reg(*ctx, 28u) == (cold ? 28u : kCallbackGp);
        if (out.eventCount < out.events.size())
            out.events[out.eventCount] = event;
        ++out.eventCount;
        const bool writer = state.input.operation == Operation::Write || state.input.operation == Operation::File;
        if (event == 3u)
        {
            const uint32_t packet = writer ? ::ga2::load<uint32_t>(kControl + 0x10u)
                                           : state.input.invalidPacket ? PS2_RAM_SIZE - 4u : kPacket;
            const uint32_t length = writer ? ::ga2::load<uint32_t>(kControl + 4u) : kPayload.size();
            if (writer)
                out.callbackArgsOk &= ::ga2::load<uint32_t>(kControl + 0xcu) == 1u &&
                                      (ctx->cop0_status & kEie) == 0u;
            const int32_t socket = cold ? ::ga2::load<int32_t>(kControl) : state.socket;
            out.sendResult = deci(runtime, ram, static_cast<uint32_t>(-6), socket, packet, length);
        }
        if (event == 4u && writer)
            ::ga2::store<uint32_t>(kControl + 0xcu, 0u);
        ctx->pc = 0u;
    }

    void halt(uint8_t *ram, R5900Context *ctx, PS2Runtime *runtime)
    {
        auto &out = capture->out;
        out.ctx = *ctx;
        out.cycles = runtime->eeScheduler().eeCycleCount() - capture->start;
        std::memcpy(out.frame.data(), ram + kStack - out.frame.size(), out.frame.size());
        std::memcpy(out.control.data(), ram + kControl, out.control.size());
        std::memcpy(out.packet.data(), ram + kOutgoing, out.packet.size());
        std::memcpy(out.file.data(), ram + kFile, out.file.size());
        out.errnoWord = ::ga2::load<uint32_t>(kData_Word_4e6600);
        out.reent = ::ga2::load<uint32_t>(kReent);
        out.initialized = ::ga2::load<uint32_t>(kData_Word_2d251c);
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    const ::ga2::native::Entry exSendEntry{
        "TerminalExSendProof", 6039u, kC06039StockEntry, 0u,
        &::ga2::abi::callin<&Libc_DeciExSend_C06039, 0u>,
        reinterpret_cast<void *>(&Libc_DeciExSend_C06039), "", true};
    const ::ga2::native::Table exSendTable{GA2_DISC_NAME, "terminal-exsend-proof.elf", 0u, &exSendEntry, 1u};
    const ::ga2::native::TableRegistrar exSendRegistrar(exSendTable);

    bool run(PS2Runtime &runtime, uint8_t *ram, const Case &input, bool native, Outcome &out, const char *fixtureDirectory = nullptr)
    {
        std::fill_n(g_ps2RecompiledFunctionTable, g_ps2RecompiledFunctionTableSlotCount, nullptr);
        for (const auto &binding : kC05801StockBindings)
        {
            auto function = binding.function;
            if (native && binding.pc == kC06034StockEntry)
                function = &::ga2::abi::callin<&Libc_RequestDeciSend_C06034, 0u>;
            if (native && binding.pc == kC05833StockEntry)
                function = &::ga2::abi::callin<&Libc_WriteTerminal_C05833, 0u>;
            if (native && binding.pc == kC05665StockEntry)
                function = &::ga2::abi::callin<&Libc_StreamWrite_C05665, 0u>;
            if (native && binding.pc == kC06035StockEntry)
                function = &::ga2::abi::callin<&Libc_PollDeciSend_C06035, 0u>;
            if (native && !fixtureDirectory && binding.pc == kC06039StockEntry)
                function = exSendEntry.thunk;
            if (!runtime.registerFunction(binding.pc, function))
                return false;
        }
        const auto callback = input.stockCallback
            ? (native && !fixtureDirectory ? &::ga2::abi::callin<&Libc_TerminalDeciCallback_C05832, 0u>
                                           : kTerminalStockCallback)
            : &deciCallback;
        if (!runtime.registerFunction(kReturn, &halt) ||
            (input.session != Session::MissingCallback && !runtime.registerFunction(kC05832StockEntry, callback)))
            return false;
        std::memset(ram + kStack - out.frame.size(), kGuard, out.frame.size());
        std::memcpy(ram + kPacket, kPayload.data(), kPayload.size());

        R5900Context ctx{};
        for (unsigned i = 1; i < 32; ++i)
            ctx.r[i] = _mm_set_epi64x(0x4b5a690000000000ll + i, 0x1020304000000000ll + i);
        ::ga2::abi::setScalarReg(ctx.r[5], input.destination);
        ::ga2::abi::setScalarReg(ctx.r[29], kStack);
        ::ga2::abi::setScalarReg(ctx.r[31], kReturn);
        ctx.pc = input.operation == Operation::File ? kC05665StockEntry
                 : input.operation == Operation::Write ? kC05833StockEntry
                 : input.operation == Operation::Request ? kC06034StockEntry : kC06035StockEntry;
        if (input.interrupts)
            ctx.cop0_status |= kEie;
        else
            ctx.cop0_status &= ~kEie;
        ctx.branch_pc = 0x00102300u;
        const bool live = input.session == Session::Idle || input.session == Session::Pending;
        const uint32_t callbackOpt = input.stockCallback ? kControl : kOpt;
        const int32_t socket = live ? deci(&runtime, ram, 1u, kProtocol, callbackOpt, kC05832StockEntry, kUser) : -1;
        if (live && socket <= 0)
            return false;
        const bool setup = input.session != Session::Pending || deci(&runtime, ram, 3u, socket, 'H') == 0;
        if (input.operation == Operation::Write || input.operation == Operation::File)
        {
            ::ga2::store<int32_t>(kControl, socket);
            ::ga2::store<uint32_t>(kControl + 4u, 0xa5a5a5a5u);
            ::ga2::store<uint32_t>(kControl + 8u, 0xa5a5a5a5u);
            ::ga2::store<uint32_t>(kControl + 0xcu, input.busy);
            ::ga2::store<uint32_t>(kControl + 0x10u, 0xa5a5a5a5u);
            std::memset(ram + kOutgoing, kGuard, out.packet.size());
            std::memcpy(ram + kOutgoing, kPayload.data(), 12u);
            ::ga2::store<uint8_t>(kOutgoing + 7u, input.destination);
            std::memset(ram + kText, 'x', input.count);
            if (input.count == 1u)
                ::ga2::store<uint8_t>(kText, 0x80u);
            if (input.lfIndex >= 0)
                ::ga2::store<uint8_t>(kText + input.lfIndex, '\n');
            ::ga2::abi::setScalarReg(ctx.r[4], kText);
            ::ga2::abi::setScalarReg(ctx.r[5], input.count);
        }
        if (input.operation == Operation::File)
        {
            std::memset(ram + kFile, kGuard, out.file.size());
            ::ga2::store<uint16_t>(kFile + 0xcu, input.flags);
            ::ga2::store<int16_t>(kFile + 0xeu, input.descriptor);
            ::ga2::store<uint32_t>(kFile + 0x50u, kInitialOffset);
            ::ga2::store<uint32_t>(kFile + 0x54u, kReent);
            ::ga2::store<uint32_t>(kReent, kOldError);
            ::ga2::store<uint32_t>(kData_Word_4e6600, kOldError);
            const bool cold = input.session == Session::Cold || input.session == Session::MissingCallback;
            ::ga2::store<uint32_t>(kData_Word_2d251c, cold ? 0u : 7u);
            ::ga2::abi::setScalarReg(ctx.r[4], kFile);
            ::ga2::abi::setScalarReg(ctx.r[5], kText);
            ::ga2::abi::setScalarReg(ctx.r[6], input.count);
        }
        else if (input.operation != Operation::Write)
            ::ga2::abi::setScalarReg(ctx.r[4], static_cast<int64_t>(socket));
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, ctx);
        scheduler.bindMainContextForSyscall(ctx, ram);
        if (fixtureDirectory)
        {
            ::ga2::diff::Config config;
            if (input.session == Session::Cold)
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
            const auto installed = ::ga2::native::install(runtime, exSendTable, {.spec = exSendEntry.name, .fibers = true});
            if (installed.installed != 1u || !::ga2::diff::activate(runtime, config, &error))
            {
                std::fprintf(stderr, "cannot configure ExSend lockstep: %s\n", error.c_str());
                ::ga2::diff::deactivate();
                ::ga2::native::clearInstalledForTest(runtime);
                if (live)
                    deci(&runtime, ram, 2u, socket);
                return false;
            }
        }
        Capture state{input, out, socket, scheduler.eeCycleCount()};
        capture = &state;
        if (setup)
            scheduler.run();
        capture = nullptr;

        bool exSendPassed = true;
        if (fixtureDirectory)
        {
            const auto stats = ::ga2::diff::stats();
            exSendPassed = ::ga2::diff::mismatches().empty() && stats.size() == 1u &&
                           stats[0].passed == 1u && stats[0].nativeCharged == 0u;
            if (!exSendPassed)
            {
                std::fputs(::ga2::diff::summaryText().c_str(), stderr);
                for (const auto &mismatch : ::ga2::diff::mismatches())
                    std::fprintf(stderr, "%s\n", mismatch.text.c_str());
            }
            ::ga2::diff::deactivate();
            ::ga2::native::clearInstalledForTest(runtime);
            ::ga2::g_arena = ram;
        }

        // Descriptors are monotonically allocated. Validate the exact syscall
        // word, then normalize that field alone for the two arms' RAM comparison.
        int32_t savedSocket;
        const bool writer = input.operation == Operation::Write || input.operation == Operation::File;
        const bool cold = input.session == Session::Cold;
        const int32_t expectedSocket = input.session == Session::MissingCallback ? -5 : socket;
        int32_t handle = socket;
        const int32_t normalized = live || cold ? 1 : expectedSocket;
        if (writer)
        {
            std::memcpy(&savedSocket, out.control.data(), sizeof(savedSocket));
            if (cold)
                handle = savedSocket;
            std::memcpy(out.control.data(), &normalized, sizeof(normalized));
            if (packsPacket(input))
            {
                const size_t index = input.operation == Operation::File ? 0u : 0x80u;
                int32_t argumentSocket;
                std::memcpy(&argumentSocket, out.frame.data() + index, sizeof(argumentSocket));
                if (argumentSocket != handle)
                    savedSocket = 0;
                std::memcpy(out.frame.data() + index, &normalized, sizeof(normalized));
            }
        }
        else
        {
            auto *frame = out.frame.data() + 0x100u;
            std::memcpy(&savedSocket, frame, sizeof(savedSocket));
            std::memcpy(frame, &normalized, sizeof(normalized));
        }
        const bool closed = !(live || cold) || (handle > 0 && deci(&runtime, ram, 2u, handle) == 0);
        return setup && out.halted && savedSocket == (cold ? handle : expectedSocket) && closed && exSendPassed;
    }

    bool expected(const Case &input, const Outcome &out)
    {
        const bool request = input.operation == Operation::Request;
        const bool writes = !request && input.session == Session::Pending;
        const unsigned events = !writes ? 0u : input.invalidPacket ? 1u : 2u;
        auto frame = out.frame;
        frame.fill(kGuard);
        const int32_t normalized = input.session == Session::Invalid ? -1 : 1;
        const int32_t dest = static_cast<int8_t>(input.destination);
        const uint64_t savedReturn = kReturn;
        std::memcpy(frame.data() + 0x100u, &normalized, sizeof(normalized));
        if (request)
            std::memcpy(frame.data() + 0x104u, &dest, sizeof(dest));
        std::memcpy(frame.data() + 0x110u, &savedReturn, sizeof(savedReturn));
        return static_cast<int32_t>(reg(out.ctx, 2u)) == input.result && out.ctx.pc == kReturn &&
               out.ctx.branch_pc == (request ? kC06034StockEntry + 0x28u : kC06035StockEntry + 0x1cu) &&
               reg(out.ctx, 29u) == kStack && !out.ctx.in_delay_slot && out.frame == frame &&
               out.callbackArgsOk && out.eventCount == events && (!events || out.events[0] == 3u) &&
               (events != 2u || out.events[1] == 4u) &&
               (!writes || out.sendResult == (input.invalidPacket ? kInvalidAddress : static_cast<int32_t>(kPayload.size())));
    }
    bool expectedWrite(const Case &input, const Outcome &out)
    {
        const bool send = input.result >= 0;
        const bool packed = packsPacket(input);
        const bool cold = input.session == Session::Cold;
        const uint32_t length = input.payloadLength + 12u;
        const uint32_t expectedSocket = input.session == Session::Invalid ? 0xffffffffu
            : input.session == Session::MissingCallback ? 0xfffffffbu : 1u;
        const uint32_t expectedLength = input.stockCallback ? 0u : length;
        const uint32_t expectedTail = (kOutgoing | 0x20000000u) + (input.stockCallback ? length : 0u);
        const std::array<uint32_t, 5> control{
            expectedSocket, packed ? expectedLength : 0xa5a5a5a5u,
            cold ? 0u : 0xa5a5a5a5u, input.busy, packed ? expectedTail : 0xa5a5a5a5u};
        auto packet = out.packet;
        packet.fill(kGuard);
        std::copy_n(kPayload.begin(), 12u, packet.begin());
        packet[7] = input.destination;
        if (packed)
        {
            const uint16_t size = length;
            std::memcpy(packet.data(), &size, sizeof(size));
            std::fill_n(packet.begin() + 12u, input.payloadLength, 'x');
            if (input.count == 1u)
                packet[12] = 0x80u;
            if (input.lfIndex >= 0 && static_cast<uint32_t>(input.lfIndex) < input.payloadLength)
            {
                packet[12u + input.lfIndex] = '\r';
                if (static_cast<uint32_t>(input.lfIndex + 1) < input.payloadLength)
                    packet[13u + input.lfIndex] = '\n';
            }
        }
        if (input.operation == Operation::File)
        {
            auto expectedFile = out.file;
            expectedFile.fill(kGuard);
            const uint16_t flags = input.flags & 0xefffu;
            std::memcpy(expectedFile.data() + 0xcu, &flags, sizeof(flags));
            std::memcpy(expectedFile.data() + 0xeu, &input.descriptor, sizeof(input.descriptor));
            std::memcpy(expectedFile.data() + 0x50u, &kInitialOffset, sizeof(kInitialOffset));
            std::memcpy(expectedFile.data() + 0x54u, &kReent, sizeof(kReent));
            const uint32_t initialized = cold ? 1u : input.session == Session::MissingCallback ? 0u : 7u;
            if (out.file != expectedFile || out.errnoWord != 0u || out.reent != kOldError ||
                out.initialized != initialized)
                return false;
        }
        const uint32_t returnSite = input.operation == Operation::File ? kC05665StockEntry + 0x78u
                                                                      : kC05833StockEntry + 0x16cu;
        return static_cast<int32_t>(reg(out.ctx, 2u)) == input.result && out.ctx.pc == kReturn &&
               out.ctx.branch_pc == returnSite && reg(out.ctx, 29u) == kStack &&
               !out.ctx.in_delay_slot && ((out.ctx.cop0_status & kEie) != 0u) == input.interrupts &&
               std::memcmp(out.control.data(), control.data(), out.control.size()) == 0 && out.packet == packet &&
               (input.stockCallback || (out.callbackArgsOk && out.eventCount == (send ? 2u : 0u) &&
               (!send || (out.events[0] == 3u && out.events[1] == 4u && out.sendResult == static_cast<int32_t>(length)))));
    }

    bool checkExSendFixture(const char *directory)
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
            if (fixture.function != exSendEntry.name || fixture.address != exSendEntry.address ||
                !fixture.reason.empty() || fixture.effects.size() != 1u)
                return false;
            const auto &effect = fixture.effects.front();
            if (effect.kind != ::ga2::diff::Effect::Syscall || effect.addr != 0x7cu || effect.args.size() != 4u ||
                static_cast<int32_t>(effect.args[0]) != -6 || effect.lo != 12u)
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
                std::fprintf(stderr, "unexpected ExSend corrupt control result: %s\n", corrupted.text.c_str());
                return false;
            }
        }
        return fixtures == 1u;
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
        const bool stockOk = run(runtime, ram, input, false, stock) && expected(input, stock);
        const bool nativeOk = run(runtime, ram, input, true, native) && expected(input, native);
        const bool sameContext = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
        if (stockOk && nativeOk && sameContext && stock.cycles == native.cycles)
            continue;
        ++failures;
        std::fprintf(stderr,
                     "%s %s failed (stock %d, native %d, context %d; v0 %d/%d; events %u/%u; cycles %llu/%llu)\n",
                     GA2_DISC_NAME, input.name, stockOk, nativeOk, sameContext,
                     static_cast<int32_t>(reg(stock.ctx, 2u)), static_cast<int32_t>(reg(native.ctx, 2u)),
                     stock.eventCount, native.eventCount, static_cast<unsigned long long>(stock.cycles),
                     static_cast<unsigned long long>(native.cycles));
    }
    std::printf("%s terminal Deci2 send stock comparisons: %zu, failures: %u\n", GA2_DISC_NAME, std::size(cases), failures);
    const auto compareWrites = [&](const auto &cases, const char *label) {
        unsigned writeFailures = 0;
        for (const auto &input : cases)
        {
            Outcome stock{}, native{};
            const bool stockOk = run(runtime, ram, input, false, stock) && expectedWrite(input, stock);
            const bool nativeOk = run(runtime, ram, input, true, native) && expectedWrite(input, native);
            const bool sameContext = std::memcmp(&stock.ctx, &native.ctx, sizeof(stock.ctx)) == 0;
            if (stockOk && nativeOk && sameContext && stock.frame == native.frame && stock.cycles == native.cycles)
                continue;
            ++writeFailures;
            std::fprintf(stderr,
                         "%s %s failed (stock %d, native %d, context %d, frame %d; v0 %d/%d; events %u/%u; cycles %llu/%llu)\n",
                         GA2_DISC_NAME, input.name, stockOk, nativeOk, sameContext, stock.frame == native.frame,
                         static_cast<int32_t>(reg(stock.ctx, 2u)), static_cast<int32_t>(reg(native.ctx, 2u)),
                         stock.eventCount, native.eventCount, static_cast<unsigned long long>(stock.cycles),
                         static_cast<unsigned long long>(native.cycles));
        }
        std::printf("%s %s stock comparisons: %zu, failures: %u\n",
                    GA2_DISC_NAME, label, std::size(cases), writeFailures);
        return writeFailures;
    };
    failures += compareWrites(writeCases, "terminal packet");
    failures += compareWrites(fileCases, "terminal FILE write");
    failures += compareWrites(callbackCases, "retail terminal callback");
    if (const char *directory = std::getenv("GA2_TERMINAL_EXSEND_REPLAY_DIR"))
    {
        unsigned passed = 0;
        for (const auto &input : callbackCases)
        {
            Outcome out{};
            passed += run(runtime, ram, input, true, out, directory) && expectedWrite(input, out);
        }
        const bool replay = checkExSendFixture(directory);
        std::printf("%s terminal ExSend exact lockstep: %u/%zu; isolated replay and corrupt control: %s\n",
                    GA2_DISC_NAME, passed, std::size(callbackCases), replay ? "pass" : "fail");
        failures += passed != std::size(callbackCases) || !replay;
    }
    return failures != 0u;
}
