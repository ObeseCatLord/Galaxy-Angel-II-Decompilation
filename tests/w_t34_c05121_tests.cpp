// Runtime-backed synthetic fixture for C05121's ordered VIF1/GIF transfer and preserved machine state.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ps2_runtime.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kTransferData = 0x002cfc50u;
    constexpr uint32_t kEntry = 0x00247e00u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kTransferData = 0x002ec250u;
    constexpr uint32_t kEntry = 0x00261a00u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kTransferData = 0x002d1750u;
    constexpr uint32_t kEntry = 0x002498b0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kTransferData = 0x002fa350u;
    constexpr uint32_t kEntry = 0x0026e778u;
#else
    constexpr uint32_t kTransferData = 0x002ed310u;
    constexpr uint32_t kEntry = 0x00262a70u;
#endif

    int runC05121RuntimeFixture()
    {
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;

        uint8_t *const rdram = runtime.memory().getRDRAM();
        struct RestoreArena
        {
            uint8_t *saved = ::ga2::g_arena;
            ~RestoreArena() { ::ga2::g_arena = saved; }
        } restoreArena;
        ::ga2::g_arena = rdram;
        R5900Context ctx{};
        runtime.eeScheduler().reset(rdram, ctx);
        runtime.eeScheduler().bindMainContextForSyscall(ctx, rdram);
        R5900Context *const active = runtime.eeScheduler().currentContext();
        GA2T_CHECK(active != nullptr);
        if (!active)
            return counters().failures - before;

        constexpr uint64_t upper = 0x123456789abcdef0ull;
        active->vu0_fbrst = 0xffffffffu;
        active->r[31] = _mm_set_epi64x(upper, 0x00123450u);
        active->pc = kAddr_C05121_sceGsResetPath;
        active->branch_pc = 0x00111110u;
        active->r[7] = _mm_set_epi64x(upper + 7u, 0x77777777u);
        active->r[5] = _mm_set_epi64x(upper + 5u, 0x55555555u);
        active->r[6] = _mm_set_epi64x(upper + 6u, 0x66666666u);
        active->r[3] = _mm_set_epi64x(upper + 3u, 0x33333333u);

        // The VIF command is in the last word of qword one; qword two is the DIRECT payload.
        std::memset(rdram + kTransferData, 0, 32u);
        constexpr uint32_t direct1Qw = (0x50u << 24) | 1u; // DIRECT opcode=0x50, imm=1, num=0
        std::memcpy(rdram + kTransferData + 12u, &direct1Qw, sizeof(direct1Qw));
        uint8_t expectedPayload[16];
        for (uint32_t i = 0; i < 16u; ++i)
        {
            expectedPayload[i] = static_cast<uint8_t>(0x91u + i * 7u);
            rdram[kTransferData + 16u + i] = expectedPayload[i];
        }

        // Establish state that the first VIF1_FBRST write must clear, and observe the order at the real GIF handoff.
        runtime.memory().writeIORegister(0x10003c40u, 0x1234u); // VIF1_CYCLE
        GA2T_CHECK(runtime.memory().vif1_regs.cycle == 0x1234u);
        runtime.memory().writeIORegister(0x10003000u, 0x4u);    // Non-pausing sentinel bit; the callback can drain.
        bool callbackSawOrderedState = false;
        std::vector<std::vector<uint8_t>> captured;
        runtime.memory().setGifPacketCallback([&](const uint8_t *data, uint32_t sizeBytes)
        {
            callbackSawOrderedState = active->pc == kEntry + 0x5cu &&
                                      runtime.memory().readIORegister(0x10003c20u) == 2u &&
                                      runtime.memory().vif1_regs.cycle == 0u &&
                                      runtime.memory().readIORegister(0x10003000u) == 0x4u;
            captured.emplace_back(data, data + sizeBytes);
        });

        ::ga2::abi::callin<&C05121_sceGsResetPath, 0u>(rdram, active, &runtime);

        GA2T_CHECK(active->vu0_fbrst == 0x00000c0cu); // 0x200 is dropped by the actual CTC2 FBRST mask.
        GA2T_CHECK(callbackSawOrderedState);
        GA2T_CHECK(captured.size() == 1u);
        if (captured.size() == 1u)
        {
            GA2T_CHECK(captured[0].size() >= sizeof(expectedPayload));
            if (captured[0].size() >= sizeof(expectedPayload))
                GA2T_CHECK(std::memcmp(captured[0].data(), expectedPayload, sizeof(expectedPayload)) == 0);
        }
        GA2T_CHECK(runtime.memory().readIORegister(0x10003c20u) == 2u);
        GA2T_CHECK(runtime.memory().vif1_regs.cycle == 0u);
        GA2T_CHECK(runtime.memory().readIORegister(0x10003000u) == 1u);

        __m128i expectedFirst;
        __m128i expectedSecond;
        std::memcpy(&expectedFirst, rdram + kTransferData, sizeof(expectedFirst));
        std::memcpy(&expectedSecond, rdram + kTransferData + 16u, sizeof(expectedSecond));
        GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(active->r[4], expectedFirst)) == 0xffff);
        GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(active->r[2], expectedSecond)) == 0xffff);
        GA2T_CHECK(_mm_cvtsi128_si64(active->r[5]) == static_cast<int64_t>(kTransferData));
        GA2T_CHECK(_mm_cvtsi128_si64(active->r[6]) == static_cast<int64_t>(0x10005000u));
        GA2T_CHECK(_mm_cvtsi128_si64(active->r[7]) == 1);
        GA2T_CHECK(_mm_cvtsi128_si64(active->r[3]) == static_cast<int64_t>(0x10003000u));
        GA2T_CHECK(_mm_cvtsi128_si64(active->r[31]) == 0x00123450u);
        GA2T_CHECK(active->pc == 0x00123450u);
        GA2T_CHECK(active->branch_pc == kEntry + 0x60u);
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(active->r[5], 8)) == static_cast<int64_t>(upper + 5u));
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(active->r[6], 8)) == static_cast<int64_t>(upper + 6u));
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(active->r[7], 8)) == static_cast<int64_t>(upper + 7u));
        GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(active->r[3], 8)) == static_cast<int64_t>(upper + 3u));
        return counters().failures - before;
    }
    GA2T_REGISTER(runC05121RuntimeFixture);
} // namespace tests
GA2_END_DISC_NS
