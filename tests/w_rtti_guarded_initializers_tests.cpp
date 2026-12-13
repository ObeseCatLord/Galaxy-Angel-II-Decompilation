#include "ga2gen.h"

#include "test_support.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        constexpr uint32_t kEntrySp = 0x00180000u;
        constexpr uint32_t kReturnPc = 0x00123450u;
        constexpr int64_t kV0HighLane = 0x76543210fedcba98ll;

        struct Addresses
        {
            uint32_t own;
            uint32_t parent;
            uint32_t parentName;
            uint32_t ownName;
            uint32_t userVtable;
            uint32_t siVtable;
            uint32_t entry;
        };

#if GA2_DISC_IS(ZETTAI)
        constexpr Addresses kDeviceController{0x008379a0u, 0x004e64c0u, 0x002d9c58u, 0x002d9c68u,
                                               0x002d66e0u, 0x002d66b0u, 0x00280728u};
        constexpr Addresses kSoundControl{0x00838a90u, 0x004e6540u, 0x002dbe88u, 0x002dbea8u,
                                          0x002d66e0u, 0x002d66b0u, 0x00284788u};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr Addresses kDeviceController{0x005554e0u, 0x00504040u, 0x002f6468u, 0x002f6478u,
                                               0x002f2ef8u, 0x002f2ec8u, 0x0029c288u};
        constexpr Addresses kSoundControl{0x005565d0u, 0x005040c0u, 0x002f8698u, 0x002f86b8u,
                                          0x002f2ef8u, 0x002f2ec8u, 0x002a0520u};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr Addresses kDeviceController{0x00839620u, 0x004e8140u, 0x002db7d8u, 0x002db7e8u,
                                               0x002d8228u, 0x002d81f8u, 0x002821e8u};
        constexpr Addresses kSoundControl{0x0083a710u, 0x004e81c0u, 0x002dda08u, 0x002dda28u,
                                          0x002d8228u, 0x002d81f8u, 0x00286248u};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr Addresses kDeviceController{0x00563d60u, 0x005128c0u, 0x003046e8u, 0x003046f8u,
                                               0x00301138u, 0x00301108u, 0x002a9008u};
        constexpr Addresses kSoundControl{0x00564e50u, 0x00512940u, 0x00306918u, 0x00306938u,
                                          0x00301138u, 0x00301108u, 0x002ad2a0u};
#else
        constexpr Addresses kDeviceController{0x00556960u, 0x005054c0u, 0x002f7568u, 0x002f7578u,
                                               0x002f3fb8u, 0x002f3f88u, 0x0029d308u};
        constexpr Addresses kSoundControl{0x00557a50u, 0x00505540u, 0x002f9798u, 0x002f97b8u,
                                          0x002f3fb8u, 0x002f3f88u, 0x002a15a0u};
#endif

        struct Checkpoint
        {
            uint32_t pc;
            uint32_t branchPc;
            uint64_t regs[32];
            int64_t upper[32];
            uint64_t stack[4];
        };
        std::vector<Checkpoint> g_checkpoints;

        bool captureCheckpoint(PS2Runtime &, R5900Context *ctx)
        {
            Checkpoint checkpoint{};
            checkpoint.pc = ctx->pc;
            checkpoint.branchPc = ctx->branch_pc;
            for (unsigned i = 0; i < 32; ++i)
            {
                checkpoint.regs[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[i]));
                checkpoint.upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx->r[i], 8));
            }
            const uint32_t sp = static_cast<uint32_t>(checkpoint.regs[29]);
            for (unsigned i = 0; i < 4; ++i)
                checkpoint.stack[i] = ::ga2::load<uint64_t>(sp + i * 8u);
            g_checkpoints.push_back(checkpoint);
            return true;
        }

        uint64_t sext(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void writeWord(uint32_t address, uint32_t value)
        {
            ::ga2::store<uint32_t>(address, value);
        }

        void seedContext(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned i = 0; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(static_cast<int64_t>(0xabc0000000000000ull | (uint64_t(i) << 32) | i),
                                          static_cast<int64_t>(0x1234000000000000ull | (uint64_t(i) << 32) | (i + 1u)));
            ctx.r[2] = _mm_set_epi64x(kV0HighLane, 0x1122334455667788ll);
            ::ga2::abi::setScalarReg(ctx.r[29], kEntrySp);
            ::ga2::abi::setScalarReg(ctx.r[31], kReturnPc);
            ctx.pc = 0x00100000u;
        }

        struct RunResult
        {
            uint32_t calls;
            uint32_t lastV0AtCall;
            uint32_t expectedCycles;
        };

        template <auto Fn>
        RunResult runCase(const Addresses &a, uint32_t ownGuard, uint32_t parentGuard, uint32_t stackSeed)
        {
            ::ga2test::installArena();
            std::memset(::ga2test::mem(a.own), 0xa5, 16);
            std::memset(::ga2test::mem(a.parent), 0x5a, 16);
            writeWord(a.own, ownGuard);
            writeWord(a.parent, parentGuard);
            std::memset(::ga2test::mem(kEntrySp - 0x40u), static_cast<int>(stackSeed & 0xffu), 0x40);

            R5900Context ctx{};
            seedContext(ctx);
            std::array<uint64_t, 32> before{};
            std::array<int64_t, 32> upper{};
            for (unsigned i = 0; i < 32; ++i)
            {
                before[i] = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
                upper[i] = _mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8));
            }
            const uint32_t baseBefore[4] = {
                ::ga2::load<uint32_t>(a.parent), ::ga2::load<uint32_t>(a.parent + 4u),
                ::ga2::load<uint32_t>(a.parent + 8u), ::ga2::load<uint32_t>(a.parent + 12u)};
            const uint32_t ownBefore[4] = {
                ::ga2::load<uint32_t>(a.own), ::ga2::load<uint32_t>(a.own + 4u),
                ::ga2::load<uint32_t>(a.own + 8u), ::ga2::load<uint32_t>(a.own + 12u)};

            g_checkpoints.clear();
            const auto oldService = ::ga2::abi::g_checkpointService;
            ::ga2::abi::g_checkpointService = &captureCheckpoint;
            PS2Runtime runtime;
            runtime.eeScheduler().postEvent({EeEventType::ExternalWake, 0u, 0u});
            const uint64_t cyclesBefore = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<Fn, 0u>(::ga2::g_arena, &ctx, &runtime);
            const uint64_t cyclesAfter = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::g_checkpointService = oldService;

            const bool topAlreadyInitialized = ownGuard != 0u;
            const bool baseAlreadyInitialized = parentGuard != 0u;
            const uint32_t expectedCalls = topAlreadyInitialized ? 0u : (baseAlreadyInitialized ? 1u : 2u);
            const uint32_t expectedCycles = expectedCalls * 8u;
            GA2T_CHECK(g_checkpoints.size() == expectedCalls);
            GA2T_CHECK(cyclesAfter - cyclesBefore == expectedCycles);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[2])) == sext(a.own));
            GA2T_CHECK(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[2], 8)) == kV0HighLane);
            GA2T_CHECK(ctx.pc == kReturnPc);
            GA2T_CHECK(ctx.branch_pc == a.entry + 0x6cu && !ctx.in_delay_slot);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[29])) == kEntrySp);
            GA2T_CHECK(static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[31])) == kReturnPc);

            for (unsigned i = 0; i < 32; ++i)
            {
                const uint64_t got = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[i]));
                const int64_t gotUpper = _mm_cvtsi128_si64(_mm_srli_si128(ctx.r[i], 8));
                uint64_t expected = before[i];
                if (!topAlreadyInitialized && i == 4)
                    expected = sext(a.own);
                if (!topAlreadyInitialized && i == 5)
                    expected = sext(a.ownName);
                if (!topAlreadyInitialized && i == 6)
                    expected = sext(a.parent);
                if (i == 2)
                    expected = sext(a.own);
                GA2T_CHECK(got == expected);
                GA2T_CHECK(gotUpper == upper[i]);
            }

            if (topAlreadyInitialized)
            {
                for (unsigned i = 0; i < 4; ++i)
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(a.parent + i * 4u) == baseBefore[i]);
                    GA2T_CHECK(::ga2::load<uint32_t>(a.own + i * 4u) == ownBefore[i]);
                }
            }
            else
            {
                GA2T_CHECK(::ga2::load<uint32_t>(a.own) == a.ownName);
                GA2T_CHECK(::ga2::load<uint32_t>(a.own + 4u) == a.siVtable);
                GA2T_CHECK(::ga2::load<uint32_t>(a.own + 8u) == a.parent);
                GA2T_CHECK(::ga2::load<uint32_t>(a.own + 12u) == ownBefore[3]);
                if (baseAlreadyInitialized)
                {
                    for (unsigned i = 0; i < 4; ++i)
                        GA2T_CHECK(::ga2::load<uint32_t>(a.parent + i * 4u) == baseBefore[i]);
                }
                else
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(a.parent) == a.parentName);
                    GA2T_CHECK(::ga2::load<uint32_t>(a.parent + 4u) == a.userVtable);
                    GA2T_CHECK(::ga2::load<uint32_t>(a.parent + 8u) == baseBefore[2]);
                    GA2T_CHECK(::ga2::load<uint32_t>(a.parent + 12u) == baseBefore[3]);
                }
            }

            const uint32_t callerFrame = kEntrySp - 0x20u;
            GA2T_CHECK(::ga2::load<uint64_t>(callerFrame) == before[16]);
            GA2T_CHECK(::ga2::load<uint64_t>(callerFrame + 8u) == before[17]);
            GA2T_CHECK(::ga2::load<uint64_t>(callerFrame + 0x10u) == before[18]);
            GA2T_CHECK(::ga2::load<uint64_t>(callerFrame + 0x18u) == before[31]);

            if (expectedCalls > 0u)
            {
                const uint32_t firstCallV0 = baseAlreadyInitialized ? parentGuard : 0u;
                GA2T_CHECK(g_checkpoints[0].pc == (baseAlreadyInitialized ? kAddr_Abi_SiTypeInfoInitialize : kAddr___user_type_info___user_type_info));
                GA2T_CHECK(g_checkpoints[0].regs[2] == sext(firstCallV0));
                GA2T_CHECK(g_checkpoints[0].regs[3] == before[3]);
                GA2T_CHECK(g_checkpoints[0].regs[7] == before[7]);
                GA2T_CHECK(g_checkpoints[0].regs[29] == sext(callerFrame));
                GA2T_CHECK(g_checkpoints[0].branchPc == a.entry + (baseAlreadyInitialized ? 0x50u : 0x3cu));
                GA2T_CHECK(g_checkpoints[0].regs[31] == sext(a.entry + (baseAlreadyInitialized ? 0x58u : 0x44u)));
                GA2T_CHECK(g_checkpoints[0].stack[0] == before[16]);
                GA2T_CHECK(g_checkpoints[0].stack[1] == before[17]);
                GA2T_CHECK(g_checkpoints[0].stack[2] == before[18]);
                GA2T_CHECK(g_checkpoints[0].stack[3] == before[31]);
                for (unsigned i = 0; i < 32; ++i)
                {
                    uint64_t expected = before[i];
                    if (i == 2)
                        expected = sext(firstCallV0);
                    if (i == 4)
                        expected = sext(baseAlreadyInitialized ? a.own : a.parent);
                    if (i == 5)
                        expected = sext(baseAlreadyInitialized ? a.ownName : a.parentName);
                    if (i == 6 && baseAlreadyInitialized)
                        expected = sext(a.parent);
                    if (i == 16)
                        expected = sext(a.parent);
                    if (i == 17)
                        expected = sext(a.own);
                    if (i == 18)
                        expected = sext((a.own + 0x8000u) & 0xffff0000u);
                    if (i == 29)
                        expected = sext(callerFrame);
                    if (i == 31)
                        expected = sext(a.entry + (baseAlreadyInitialized ? 0x58u : 0x44u));
                    GA2T_CHECK(g_checkpoints[0].regs[i] == expected);
                    GA2T_CHECK(g_checkpoints[0].upper[i] == upper[i]);
                }
                if (baseAlreadyInitialized)
                {
                    GA2T_CHECK(g_checkpoints[0].regs[4] == sext(a.own));
                    GA2T_CHECK(g_checkpoints[0].regs[5] == sext(a.ownName));
                    GA2T_CHECK(g_checkpoints[0].regs[6] == sext(a.parent));
                }
                else
                {
                    GA2T_CHECK(g_checkpoints[0].regs[4] == sext(a.parent));
                    GA2T_CHECK(g_checkpoints[0].regs[5] == sext(a.parentName));
                    GA2T_CHECK(g_checkpoints[0].regs[6] == before[6]);
                }
            }
            if (expectedCalls == 2u)
            {
                GA2T_CHECK(g_checkpoints[1].pc == kAddr_Abi_SiTypeInfoInitialize);
                GA2T_CHECK(g_checkpoints[1].regs[2] == sext(a.userVtable));
                GA2T_CHECK(g_checkpoints[1].regs[3] == before[3]);
                GA2T_CHECK(g_checkpoints[1].regs[4] == sext(a.own));
                GA2T_CHECK(g_checkpoints[1].regs[5] == sext(a.ownName));
                GA2T_CHECK(g_checkpoints[1].regs[6] == sext(a.parent));
                GA2T_CHECK(g_checkpoints[1].regs[7] == before[7]);
                GA2T_CHECK(g_checkpoints[1].regs[29] == sext(callerFrame));
                GA2T_CHECK(g_checkpoints[1].branchPc == a.entry + 0x50u);
                GA2T_CHECK(g_checkpoints[1].regs[31] == sext(a.entry + 0x58u));
                GA2T_CHECK(g_checkpoints[1].stack[0] == before[16]);
                GA2T_CHECK(g_checkpoints[1].stack[1] == before[17]);
                GA2T_CHECK(g_checkpoints[1].stack[2] == before[18]);
                GA2T_CHECK(g_checkpoints[1].stack[3] == before[31]);
                for (unsigned i = 0; i < 32; ++i)
                {
                    uint64_t expected = before[i];
                    if (i == 2)
                        expected = sext(a.userVtable);
                    if (i == 4)
                        expected = sext(a.own);
                    if (i == 5)
                        expected = sext(a.ownName);
                    if (i == 6)
                        expected = sext(a.parent);
                    if (i == 16)
                        expected = sext(a.parent);
                    if (i == 17)
                        expected = sext(a.own);
                    if (i == 18)
                        expected = sext((a.own + 0x8000u) & 0xffff0000u);
                    if (i == 29)
                        expected = sext(callerFrame);
                    if (i == 31)
                        expected = sext(a.entry + 0x58u);
                    GA2T_CHECK(g_checkpoints[1].regs[i] == expected);
                    GA2T_CHECK(g_checkpoints[1].upper[i] == upper[i]);
                }
            }
            return {expectedCalls, expectedCalls ? static_cast<uint32_t>(g_checkpoints.back().regs[2]) : 0u,
                    expectedCycles};
        }

        template <auto Fn>
        void testOneCluster(const Addresses &a)
        {
            // The first-word guard alone controls each initialization decision.
            runCase<Fn>(a, 0u, 0u, 0xc1u);
            runCase<Fn>(a, 0u, 0x87654321u, 0xc2u);
            runCase<Fn>(a, 0xdeadbeefu, 0u, 0xc3u);
        }
    }

    int runWRttiGuardedInitializers()
    {
        const int before = ::ga2test::counters().failures;
        testOneCluster<&Common_DeviceControllerTypeInfo>(kDeviceController);
        testOneCluster<&Common_SpaceSoundSourceControlImpTypeInfo>(kSoundControl);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runWRttiGuardedInitializers);
}
GA2_END_DISC_NS
