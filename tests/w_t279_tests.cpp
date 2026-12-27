// t279: synthetic kernel words in a fresh EE runtime; no host syscall table is touched.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t243.h"
#include "test_support.h"
#include "runtime/ps2_memory.h"

#include <cstdint>
#include <cstdio>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kBase279 = 0x10000u, kSp279 = 0x01ff0000u;
        constexpr uint32_t kHandlerA279 = 0x00123450u, kHandlerB279 = 0x80012340u;
        constexpr uint32_t kIndexA279 = 0x33u, kIndexB279 = 0x34u;

        // Each list contains addresses at which FindAddress sees the corresponding
        // instruction reference. Offsets are taken from the five original listings.
        void case279(unsigned order)
        {
            PS2Runtime runtime;
            const bool initialized = runtime.memory().initialize();
            GA2T_CHECK(initialized);
            if (!initialized) return;
            uint8_t *const ram = runtime.memory().getRDRAM();
            GA2T_CHECK(ram != nullptr);
            if (!ram) return;
            // FindAddress scans KSEG0 and returns the original virtual address.
            // Verify the runtime resolves our physical seed words through that alias
            // before entering a search that has no missing-reference exit.
            const bool aliases = getConstMemPtr(ram, 0x80000000u) == ram &&
                getConstMemPtr(ram, 0x8007fffcu) == ram + 0x7fffcu &&
                getConstMemPtr(ram, 0x80000000u + kBase279 + 0x20cu) == ram + kBase279 + 0x20cu &&
                getConstMemPtr(ram, 0x80000000u + kBase279 + 0x168u) == ram + kBase279 + 0x168u;
            GA2T_CHECK(aliases);
            if (!aliases) return;
            std::memset(ram, 0, PS2_RAM_SIZE);
            const auto put = [ram](uint32_t at, uint32_t value) { std::memcpy(ram + at, &value, 4u); };
            const auto get = [ram](uint32_t at) { uint32_t v; std::memcpy(&v, ram + at, 4u); return v; };
            const uint32_t table = kData_Word_SyscallTable_t243;
            put(table, 0xdeadbeefu);
            put(table + 8u, kIndexA279);
            put(table + 0xcu, kHandlerA279);
            put(table + 0x10u, kIndexB279);
            put(table + 0x14u, kHandlerB279);
            const uint32_t firstTarget = kAddr_FindAddress - 0x40u;
            const uint32_t secondTarget = kAddr_FindAddress - 0x78u;
            // 0: equal on the first pair; 1: advance first then second;
            // 2: advance second. All searches converge at a real common base.
            if (order == 0u)
            {
                put(kBase279 + 0x20cu, firstTarget);
                put(kBase279 + 0x168u, secondTarget);
            }
            else if (order == 1u)
            {
                put(kBase279 + 0x20cu, firstTarget);
                put(kBase279 + 0x22cu, firstTarget);
                put(kBase279 + 0x178u, secondTarget);
                put(kBase279 + 0x188u, secondTarget);
            }
            else
            {
                put(kBase279 + 0x22cu, firstTarget);
                put(kBase279 + 0x168u, secondTarget);
                put(kBase279 + 0x188u, secondTarget);
            }
            R5900Context ctx{};
            ctx.pc = kAddr_InitSystemCallTableAddress;
            for (unsigned i = 0; i < 7u; ++i)
                ::ga2::abi::setScalarReg(ctx.r[16u + i], 0x61000000u + i);
            ::ga2::abi::setScalarReg(ctx.r[29], kSp279);
            ::ga2::abi::setScalarReg(ctx.r[31], 0x00100000u);
            uint8_t *const previousArena = ::ga2::g_arena;
            ::ga2::abi::callin<&InitSystemCallTableAddress, 0u>(ram, &ctx, &runtime);
            ::ga2::g_arena = previousArena;
            GA2T_CHECK(get(kSp279 - 0x10u) == 0x00100000u);
            for (unsigned i = 0; i < 7u; ++i) {
                GA2T_CHECK(get(kSp279 - 0x80u + 0x10u * i) == 0x61000000u + i);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si32(ctx.r[16u + i])) == 0x61000000u + i);
            }
            GA2T_CHECK(get(table) == (0x80000000u | (kBase279 + (order ? 0x20u : 0u))));
            for (const auto &entry : {std::pair<uint32_t, uint32_t>{kIndexA279, kHandlerA279},
                                      std::pair<uint32_t, uint32_t>{kIndexB279, kHandlerB279}})
            {
                uint32_t handler = 0u;
                GA2T_CHECK(runtime.findEeSyscallOverride(entry.first, handler) && handler == entry.second);
                GA2T_CHECK(get(0x11f80u + entry.first * 4u) == entry.second);
            }
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == kSp279);
        }
    }

    int runW279()
    {
        const int before = ::ga2test::counters().failures;
        for (unsigned order = 0u; order < 3u; ++order) case279(order);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW279);
}
GA2_END_DISC_NS
