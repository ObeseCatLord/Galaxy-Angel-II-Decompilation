#include "ga2gen.h"
#include "ps2_runtime.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <array>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

struct StockBinding { uint32_t pc; PS2Runtime::RecompiledFunction body; };
#include "ga2_rpc_packet_stock.inc"

const uint32_t g_ps2RecompiledFunctionTableBase = 0x00100000u;
const uint32_t g_ps2RecompiledFunctionTableSlotCount = 0x00080000u;
const uint32_t g_ps2RecompiledFunctionTableEnd =
    g_ps2RecompiledFunctionTableBase + 4u * g_ps2RecompiledFunctionTableSlotCount;
PS2Runtime::RecompiledFunction g_ps2RecompiledFunctionTable[0x00080000u]{};

GA2_BEGIN_DISC_NS
namespace
{
    constexpr uint32_t kHalt = 0x00100100u;
    constexpr uint32_t kStack = 0x01fc0000u;
    constexpr uint32_t kObject = 0x00120000u;
    constexpr uint32_t kPacketBase = 0x80701000u;
    constexpr uint32_t kIndexedBase = 0x00280000u;
    constexpr size_t kGuestContextSize = offsetof(R5900Context, fcr31) + sizeof(R5900Context::fcr31);

    struct TestCase
    {
        const char *name;
        bool wrapper;
        int64_t argument;
        int32_t ringIndex;
        int32_t count;
        uint32_t wakeAt;
        uint32_t result;
        uint32_t finalIndex;
    };

    constexpr auto kCases = std::to_array<TestCase>({
        {"leaf wrap", false, 0, 11, 4, 0, kPacketBase + 192u, 4},
        {"leaf negative remainder", false, 0, -9, 4, 0, kPacketBase - 64u, 0},
        {"leaf negative divisor", false, 0, 9, -4, 0, kPacketBase + 64u, 2},
        {"leaf signed overflow", false, 0, std::numeric_limits<int32_t>::min(), -1, 0, kPacketBase, 1},
        {"leaf zero divisor", false, 0, -1, 0, 0, kPacketBase - 64u, 0},
        {"first indexed packet", true, 0, 11, 4, 0, kIndexedBase, 11},
        {"last indexed packet", true, 3, 11, 4, 0, kIndexedBase + 192u, 11},
        {"index at capacity", true, 4, 11, 4, 0, kPacketBase + 192u, 4},
        {"negative index", true, -1, 11, 4, 0, kPacketBase + 192u, 4},
        {"full-width out-of-range index", true, 0x100000001ll, 11, 4, 0, kPacketBase + 192u, 4},
        {"callback checkpoint", true, -1, 11, 4, 12, kPacketBase + 192u, 4},
    });

    struct Outcome
    {
        R5900Context registers{};
        std::array<uint64_t, 2> frame{};
        std::array<uint32_t, 12> object{};
        uint64_t cycles{};
        bool halted{};
    };

    Outcome *g_outcome;

    void halt(uint8_t *ram, R5900Context *context, PS2Runtime *runtime)
    {
        auto &out = *g_outcome;
        out.registers = *context;
        std::memcpy(out.frame.data(), ram + kStack - 0x10u, sizeof(out.frame));
        std::memcpy(out.object.data(), ram + kObject, sizeof(out.object));
        out.cycles = runtime->eeScheduler().eeCycleCount();
        out.halted = true;
        runtime->eeScheduler().requestStop();
    }

    bool run(const TestCase &test, bool native, Outcome &out)
    {
        PS2Runtime runtime;
        if (!runtime.memory().initialize()) return false;
        auto *ram = runtime.memory().getRDRAM();
        if (!ram) return false;
        for (const auto &binding : kRpcPacketBindings)
            if (!runtime.registerFunction(binding.pc, binding.body)) return false;
        if (!runtime.registerFunction(kHalt, &halt)) return false;
        if (native && (!runtime.replaceFunction(kRpcPacketBindings[0].pc, &::ga2::abi::callin<&Sce_RpcGetFPacket, 0u>) ||
                       !runtime.replaceFunction(kRpcPacketBindings[1].pc, &::ga2::abi::callin<&Sce_RpcGetFPacket2, 0u>)))
            return false;

        R5900Context initial{};
        for (unsigned reg = 1; reg < 32; ++reg)
            initial.r[reg] = _mm_set_epi64x(0x1234567800000000ull + reg, 0x7654321000000000ull + reg);
        ::ga2::abi::setScalarReg(initial.r[4], 0x8888000000000000ull | kObject);
        ::ga2::abi::setScalarReg(initial.r[5], static_cast<uint64_t>(test.argument));
        ::ga2::abi::setScalarReg(initial.r[29], kStack);
        ::ga2::abi::setScalarReg(initial.r[31], 0xabcd000000000000ull | kHalt);
        initial.pc = kRpcPacketBindings[test.wrapper ? 1 : 0].pc;
        auto &scheduler = runtime.eeScheduler();
        scheduler.reset(ram, initial);
        if (test.wakeAt)
            scheduler.postEventAfterCycles({EeEventType::ExternalWake, 0u, 0u}, test.wakeAt);

        std::array<uint32_t, 12> object;
        object.fill(0x12918312u);
        object[5] = kPacketBase;
        object[6] = static_cast<uint32_t>(test.count);
        object[7] = kIndexedBase;
        object[8] = 4u;
        object[9] = static_cast<uint32_t>(test.ringIndex);
        std::memcpy(ram + kObject, object.data(), sizeof(object));
        std::memset(ram + kStack - 0x10u, 0x25, 0x10u);
        g_outcome = &out;
        scheduler.run();
        g_outcome = nullptr;
        return out.halted;
    }
}

int runRpcPacketStockProof()
{
    unsigned failures = 0;
    for (const auto &test : kCases)
    {
        Outcome stock{}, native{};
        if (run(test, false, stock) && run(test, true, native) &&
            std::memcmp(&stock.registers, &native.registers, kGuestContextSize) == 0 &&
            stock.object == native.object && stock.frame == native.frame &&
            stock.cycles == native.cycles && stock.object[9] == test.finalIndex &&
            _mm_cvtsi128_si32(stock.registers.r[2]) == static_cast<int32_t>(test.result))
            continue;
        std::fprintf(stderr, "%s RPC packets %s: halted=%d/%d result=%08x/%08x cycles=%llu/%llu\n",
                     GA2_DISC_NAME, test.name, stock.halted, native.halted,
                     static_cast<uint32_t>(_mm_cvtsi128_si32(stock.registers.r[2])),
                     static_cast<uint32_t>(_mm_cvtsi128_si32(native.registers.r[2])),
                     static_cast<unsigned long long>(stock.cycles), static_cast<unsigned long long>(native.cycles));
        ++failures;
    }
    std::printf("%s RPC packet allocators: %zu stock comparisons, %u failed\n", GA2_DISC_NAME, kCases.size(), failures);
    return failures != 0;
}
GA2_END_DISC_NS

int main()
{
    return GA2_DISC_NS::runRpcPacketStockProof();
}
