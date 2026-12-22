#include "ga2gen.h"

#include "test_support.h"

#include <cstdint>
#include <cstdio>
#include <utility>

GA2_BEGIN_DISC_NS

namespace tests
{
    namespace
    {
        using Thunk = void (*)(uint8_t *, R5900Context *, PS2Runtime *);
        using Invoke = uint64_t (*)(const uint64_t *);

        struct Leaf
        {
            const char *cluster;
            Thunk entry;
            Invoke call;
            uint32_t address;
            int32_t number; // decoded from the discs' ELF words (addiu v1, zero, N), not from the natives
            unsigned args;
        };

        template <class R, class... A, size_t... I>
        uint64_t apply(R (*function)(A...), const uint64_t *values, std::index_sequence<I...>)
        {
            return static_cast<uint64_t>(function(values[I]...));
        }

        template <class R, class... A>
        uint64_t apply(R (*function)(A...), const uint64_t *values)
        {
            return apply(function, values, std::index_sequence_for<A...>{});
        }

        template <auto Function>
        uint64_t invoke(const uint64_t *values)
        {
            return apply(Function, values);
        }

        constexpr uint32_t kNoFunction = 0x00180000u;
        constexpr uint32_t kHandler = 0x00180100u;
        constexpr uint32_t kReturn = 0x00108000u;
        constexpr int64_t kUpper = 0x14567890abcdef01ll;
        constexpr uint32_t kSp = 0x01ff0000u;

        void unusedHandler(uint8_t *, R5900Context *, PS2Runtime *) {}

        uint64_t low(const __m128i &value) { return static_cast<uint64_t>(_mm_cvtsi128_si64(value)); }
        int64_t high(const __m128i &value) { return _mm_cvtsi128_si64(_mm_srli_si128(value, 8)); }

        void seed(R5900Context &ctx, uint32_t pc)
        {
            ctx.pc = pc;
            ctx.r[2] = _mm_set_epi64x(kUpper, -77);
            ctx.r[3] = _mm_set_epi64x(kUpper, -88);
            for (unsigned reg = 4; reg <= 7; ++reg)
                ctx.r[reg] = _mm_set_epi64x(kUpper + reg, static_cast<int64_t>(0xa5a5000000000000ull + reg));
            ctx.r[29] = _mm_set_epi64x(kUpper, kSp);
            ctx.r[31] = _mm_set_epi64x(kUpper, kReturn);
        }
    }

    int runW152KernelLeaves()
    {
        const int before = ::ga2test::counters().failures;
        const int checksBefore = ::ga2test::counters().checks;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return ::ga2test::counters().failures - before;
        uint8_t *const rdram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();

        const Leaf leaves[] = {
        {"C05735", &::ga2::abi::callin<&AddIntcHandler, 0u>, &invoke<&AddIntcHandler>, kAddr_AddIntcHandler, 16, 3},
        {"C05736", &::ga2::abi::callin<&AddIntcHandler2, 0u>, &invoke<&AddIntcHandler2>, kAddr_AddIntcHandler2, 16, 4},
        {"C05737", &::ga2::abi::callin<&RemoveIntcHandler, 0u>, &invoke<&RemoveIntcHandler>, kAddr_RemoveIntcHandler, 17, 2},
        {"C05738", &::ga2::abi::callin<&AddDmacHandler, 0u>, &invoke<&AddDmacHandler>, kAddr_AddDmacHandler, 18, 3},
        {"C05739", &::ga2::abi::callin<&AddDmacHandler2, 0u>, &invoke<&AddDmacHandler2>, kAddr_AddDmacHandler2, 18, 4},
        {"C05740", &::ga2::abi::callin<&RemoveDmacHandler, 0u>, &invoke<&RemoveDmacHandler>, kAddr_RemoveDmacHandler, 19, 2},
        {"C05741", &::ga2::abi::callin<&_EnableIntc, 0u>, &invoke<&_EnableIntc>, kAddr__EnableIntc, 20, 1},
        {"C05742", &::ga2::abi::callin<&_DisableIntc, 0u>, &invoke<&_DisableIntc>, kAddr__DisableIntc, 21, 1},
        {"C05743", &::ga2::abi::callin<&_EnableDmac, 0u>, &invoke<&_EnableDmac>, kAddr__EnableDmac, 22, 1},
        {"C05744", &::ga2::abi::callin<&_DisableDmac, 0u>, &invoke<&_DisableDmac>, kAddr__DisableDmac, 23, 1},
        {"C05745", &::ga2::abi::callin<&_iEnableIntc, 0u>, &invoke<&_iEnableIntc>, kAddr__iEnableIntc, -26, 1},
        {"C05746", &::ga2::abi::callin<&_iDisableIntc, 0u>, &invoke<&_iDisableIntc>, kAddr__iDisableIntc, -27, 1},
        {"C05747", &::ga2::abi::callin<&_iEnableDmac, 0u>, &invoke<&_iEnableDmac>, kAddr__iEnableDmac, -28, 1},
        {"C05748", &::ga2::abi::callin<&_iDisableDmac, 0u>, &invoke<&_iDisableDmac>, kAddr__iDisableDmac, -29, 1},
#if GA2_DISC_IS(MUGEN_1)
        {"C07334", &::ga2::abi::callin<&DisableIntcHandler, 0u>, &invoke<&DisableIntcHandler>, kAddr_DisableIntcHandler, 93, 1},
#endif
        {"C05749", &::ga2::abi::callin<&CreateThread, 0u>, &invoke<&CreateThread>, kAddr_CreateThread, 32, 1},
        {"C05750", &::ga2::abi::callin<&DeleteThread, 0u>, &invoke<&DeleteThread>, kAddr_DeleteThread, 33, 1},
#if !GA2_DISC_IS(EIGOU_2)
        {"C05754", &::ga2::abi::callin<&TerminateThread_C05754, 0u>, &invoke<&TerminateThread_C05754>, kAddr_TerminateThread_C05754, 37, 1},
#endif
#if GA2_DISC_IS(EIGOU_2)
        {"C07392", &::ga2::abi::callin<&TerminateThread_C07392, 0u>, &invoke<&TerminateThread_C07392>, kAddr_TerminateThread_C07392, 37, 1},
#endif
#if GA2_DISC_IS(EIGOU_2)
        {"C07393", &::ga2::abi::callin<&iTerminateThread, 0u>, &invoke<&iTerminateThread>, kAddr_iTerminateThread, -38, 1},
#endif
        {"C05757", &::ga2::abi::callin<&iReleaseWaitThread, 0u>, &invoke<&iReleaseWaitThread>, kAddr_iReleaseWaitThread, -46, 1},
        {"C05759", &::ga2::abi::callin<&ReferThreadStatus, 0u>, &invoke<&ReferThreadStatus>, kAddr_ReferThreadStatus, 48, 2},
        {"C05762", &::ga2::abi::callin<&_iWakeupThread, 0u>, &invoke<&_iWakeupThread>, kAddr__iWakeupThread, -52, 1},
#if GA2_DISC_IS(EIGOU_1)
        {"C05763", &::ga2::abi::callin<&iCancelWakeupThread, 0u>, &invoke<&iCancelWakeupThread>, kAddr_iCancelWakeupThread, -54, 1},
#endif
#if !GA2_DISC_IS(EIGOU_2)
        {"C05772", &::ga2::abi::callin<&PollSema_C05772, 0u>, &invoke<&PollSema_C05772>, kAddr_PollSema_C05772, 69, 1},
#endif
#if GA2_DISC_IS(EIGOU_2)
        {"C07394", &::ga2::abi::callin<&PollSema_C07394, 0u>, &invoke<&PollSema_C07394>, kAddr_PollSema_C07394, 69, 1},
#endif
#if GA2_DISC_IS(EIGOU_2)
        {"C07395", &::ga2::abi::callin<&iPollSema, 0u>, &invoke<&iPollSema>, kAddr_iPollSema, -70, 1},
#endif
        {"C05773", &::ga2::abi::callin<&SetOsdConfigParam, 0u>, &invoke<&SetOsdConfigParam>, kAddr_SetOsdConfigParam, 74, 1},
        {"C05774", &::ga2::abi::callin<&GetOsdConfigParam, 0u>, &invoke<&GetOsdConfigParam>, kAddr_GetOsdConfigParam, 75, 1},
        {"C05790", &::ga2::abi::callin<&Deci2Call, 0u>, &invoke<&Deci2Call>, kAddr_Deci2Call, 124, 2},
        {"C05729", &::ga2::abi::callin<&SetGsCrt, 0u>, &invoke<&SetGsCrt>, kAddr_SetGsCrt, 2, 3},
        {"C05731", &::ga2::abi::callin<&_LoadExecPS2, 0u>, &invoke<&_LoadExecPS2>, kAddr__LoadExecPS2, 6, 3},
        {"C05732", &::ga2::abi::callin<&ExecPS2, 0u>, &invoke<&ExecPS2>, kAddr_ExecPS2, 7, 4},
        {"C05733", &::ga2::abi::callin<&SetVTLBRefillHandler, 0u>, &invoke<&SetVTLBRefillHandler>, kAddr_SetVTLBRefillHandler, 13, 2},
        {"C05734", &::ga2::abi::callin<&Sce_Syscall0E_C05734, 0u>, &invoke<&Sce_Syscall0E_C05734>, kAddr_Sce_Syscall0E_C05734, 14, 2},
#if !GA2_DISC_IS(MUGEN_1)
        {"C05775", &::ga2::abi::callin<&Sce_Syscall4E_C05775, 0u>, &invoke<&Sce_Syscall4E_C05775>, kAddr_Sce_Syscall4E_C05775, 78, 4},
#endif
#if GA2_DISC_IS(MUGEN_1)
        {"C07333", &::ga2::abi::callin<&Sce_Syscall4E_C07333, 0u>, &invoke<&Sce_Syscall4E_C07333>, kAddr_Sce_Syscall4E_C07333, 78, 4},
#endif
#if GA2_DISC_IS(MUGEN_1)
        {"C07336", &::ga2::abi::callin<&Sce_Syscall6C_C07336, 0u>, &invoke<&Sce_Syscall6C_C07336>, kAddr_Sce_Syscall6C_C07336, 108, 4},
#endif
        {"C05789", &::ga2::abi::callin<&_ExecOSD, 0u>, &invoke<&_ExecOSD>, kAddr__ExecOSD, 123, 2},
        {"C05791", &::ga2::abi::callin<&GetMemorySize, 0u>, &invoke<&GetMemorySize>, kAddr_GetMemorySize, 127, 0},
        {"C05792", &::ga2::abi::callin<&_InitTLB, 0u>, &invoke<&_InitTLB>, kAddr__InitTLB, 130, 0},
        {"C05776", &::ga2::abi::callin<&FlushCache, 0u>, &invoke<&FlushCache>, kAddr_FlushCache, 100, 1},
        {"C05777", &::ga2::abi::callin<&iFlushCache, 0u>, &invoke<&iFlushCache>, kAddr_iFlushCache, -104, 1},
#if !GA2_DISC_IS(MUGEN_1)
        {"C05778", &::ga2::abi::callin<&sceSifStopDma_C05778, 0u>, &invoke<&sceSifStopDma_C05778>, kAddr_sceSifStopDma_C05778, 107, 0},
#endif
#if GA2_DISC_IS(MUGEN_1)
        {"C07335", &::ga2::abi::callin<&sceSifStopDma_C07335, 0u>, &invoke<&sceSifStopDma_C07335>, kAddr_sceSifStopDma_C07335, 107, 0},
#endif
        {"C05779", &::ga2::abi::callin<&GsGetIMR, 0u>, &invoke<&GsGetIMR>, kAddr_GsGetIMR, 112, 0},
        {"C05780", &::ga2::abi::callin<&GsPutIMR, 0u>, &invoke<&GsPutIMR>, kAddr_GsPutIMR, 113, 1},
        {"C05781", &::ga2::abi::callin<&SetVSyncFlag, 0u>, &invoke<&SetVSyncFlag>, kAddr_SetVSyncFlag, 115, 2},
        {"C05782", &::ga2::abi::callin<&sceSifDmaStat, 0u>, &invoke<&sceSifDmaStat>, kAddr_sceSifDmaStat, 118, 1},
        {"C05783", &::ga2::abi::callin<&sceSifSetDma, 0u>, &invoke<&sceSifSetDma>, kAddr_sceSifSetDma, 119, 2},
        {"C05784", &::ga2::abi::callin<&isceSifSetDma, 0u>, &invoke<&isceSifSetDma>, kAddr_isceSifSetDma, -119, 2},
        {"C05785", &::ga2::abi::callin<&sceSifSetDChain, 0u>, &invoke<&sceSifSetDChain>, kAddr_sceSifSetDChain, 120, 0},
        {"C05786", &::ga2::abi::callin<&isceSifSetDChain, 0u>, &invoke<&isceSifSetDChain>, kAddr_isceSifSetDChain, -120, 0},
        {"C05787", &::ga2::abi::callin<&sceSifSetReg, 0u>, &invoke<&sceSifSetReg>, kAddr_sceSifSetReg, 121, 2},
        {"C05788", &::ga2::abi::callin<&sceSifGetReg, 0u>, &invoke<&sceSifGetReg>, kAddr_sceSifGetReg, 122, 1},
        {"C05962", &::ga2::abi::callin<&Sce_Copy_C05962, 0u>, &invoke<&Sce_Copy_C05962>, kAddr_Sce_Copy_C05962, 90, 3},
        {"C05971", &::ga2::abi::callin<&Sce_Copy_C05971, 0u>, &invoke<&Sce_Copy_C05971>, kAddr_Sce_Copy_C05971, 90, 3},
        {"C05976", &::ga2::abi::callin<&Sce_Copy_C05976, 0u>, &invoke<&Sce_Copy_C05976>, kAddr_Sce_Copy_C05976, 90, 3},
        {"C05985", &::ga2::abi::callin<&Sce_Copy_C05985, 0u>, &invoke<&Sce_Copy_C05985>, kAddr_Sce_Copy_C05985, 90, 3},
        {"C06044", &::ga2::abi::callin<&Sce_Copy_C06044, 0u>, &invoke<&Sce_Copy_C06044>, kAddr_Sce_Copy_C06044, 90, 3},
        {"C05973", &::ga2::abi::callin<&GetEntryAddress_C05973, 0u>, &invoke<&GetEntryAddress_C05973>, kAddr_GetEntryAddress_C05973, 91, 1},
        {"C05987", &::ga2::abi::callin<&GetEntryAddress_C05987, 0u>, &invoke<&GetEntryAddress_C05987>, kAddr_GetEntryAddress_C05987, 91, 1},
        {"C06046", &::ga2::abi::callin<&GetEntryAddress_C06046, 0u>, &invoke<&GetEntryAddress_C06046>, kAddr_GetEntryAddress_C06046, 91, 1},
        {"C05970", &::ga2::abi::callin<&SetSyscall_C05970, 0u>, &invoke<&SetSyscall_C05970>, kAddr_SetSyscall_C05970, 116, 2},
        {"C05978", &::ga2::abi::callin<&SetSyscall_C05978, 0u>, &invoke<&SetSyscall_C05978>, kAddr_SetSyscall_C05978, 116, 2},
        {"C05984", &::ga2::abi::callin<&SetSyscall_C05984, 0u>, &invoke<&SetSyscall_C05984>, kAddr_SetSyscall_C05984, 116, 2},
        {"C06047", &::ga2::abi::callin<&SetSyscall_C06047, 0u>, &invoke<&SetSyscall_C06047>, kAddr_SetSyscall_C06047, 116, 2},
        };
        constexpr unsigned kOnThisDisc =
            GA2_DISC_IS(ZETTAI) ? 58u :
            GA2_DISC_IS(MUGEN_1) ? 60u :
            GA2_DISC_IS(MUGEN_2) ? 58u :
            GA2_DISC_IS(EIGOU_1) ? 59u :
            GA2_DISC_IS(EIGOU_2) ? 60u : 0u;
        GA2T_CHECK(sizeof(leaves) / sizeof(leaves[0]) == kOnThisDisc);

        const auto previousHandler = runtime.hasFunction(kHandler) ? runtime.lookupFunction(kHandler) : nullptr;
        runtime.registerFunction(kHandler, &unusedHandler);
        const ::ga2::Env savedEnv = ::ga2::g_env;

        for (const Leaf &leaf : leaves)
        {
            const int failuresBefore = ::ga2test::counters().failures;
            const uint32_t number = static_cast<uint32_t>(leaf.number);
            const uint64_t extended = static_cast<uint64_t>(static_cast<int64_t>(leaf.number));
            R5900Context initial{};
            scheduler.reset(rdram, initial);
            scheduler.bindMainContextForSyscall(initial, rdram);
            R5900Context *const active = scheduler.currentContext();
            GA2T_CHECK(active != nullptr);
            if (!active)
                break;
            R5900Context &ctx = *active;

            // The kernel's override table is keyed by the call number: with a handler that names no function it
            // answers -1 exactly when it received this number, and does nothing else.
            runtime.setEeSyscallOverride(rdram, number, kNoFunction);

            // Guest entry: the registers reach the kernel as the guest left them.
            seed(ctx, leaf.address);
            leaf.entry(rdram, &ctx, &runtime);
            GA2T_CHECK(low(ctx.r[2]) == ~0ull);
            GA2T_CHECK(low(ctx.r[3]) == extended);
            GA2T_CHECK(high(ctx.r[3]) == kUpper);
            for (unsigned reg = 4; reg <= 7; ++reg)
            {
                GA2T_CHECK(low(ctx.r[reg]) == 0xa5a5000000000000ull + reg);
                GA2T_CHECK(high(ctx.r[reg]) == kUpper + reg);
            }
            GA2T_CHECK(ctx.pc == kReturn);
            GA2T_CHECK(low(ctx.r[31]) == kReturn);
            GA2T_CHECK(low(ctx.r[29]) == kSp);

            // C++ call: each typed argument lands whole in its register, the others stay.
            const uint64_t values[4] = {0x8123456789abcdefull, 0xfedcba9876543210ull, 0x00000001ffffffffull,
                                        0x7fffffff80000000ull};
            seed(ctx, 0x00104000u);
            ::ga2::g_env.ctx = &ctx;
            ::ga2::g_env.rdram = rdram;
            ::ga2::g_env.runtime = &runtime;
            const uint64_t result = leaf.call(values);
            ::ga2::g_env = savedEnv;
            GA2T_CHECK(result == ~0ull);
            GA2T_CHECK(low(ctx.r[3]) == extended);
            for (unsigned i = 0; i < 4; ++i)
                GA2T_CHECK(low(ctx.r[4 + i]) == (i < leaf.args ? values[i] : 0xa5a5000000000000ull + 4 + i));
            GA2T_CHECK(ctx.pc == 0x00104000u);
            GA2T_CHECK(low(ctx.r[31]) == kReturn);
            GA2T_CHECK(low(ctx.r[29]) == kSp);

            // With a real handler function the kernel leaves at once, so the state it received is still visible:
            // the number in v1 and the leaf's `jr ra` as the continuation.
            runtime.setEeSyscallOverride(rdram, number, kHandler);
            seed(ctx, leaf.address);
            bool transferred = false;
            try
            {
                leaf.entry(rdram, &ctx, &runtime);
            }
            catch (const EeDispatcherTransfer &)
            {
                transferred = true;
            }
            ::ga2::g_env = savedEnv;
            GA2T_CHECK(transferred);
            GA2T_CHECK(ctx.pc == leaf.address + 8u);
            GA2T_CHECK(low(ctx.r[3]) == extended);
            runtime.setEeSyscallOverride(rdram, number, 0u);

            if (::ga2test::counters().failures != failuresBefore)
                std::fprintf(stderr, "runW152KernelLeaves: failing cluster %s\n", leaf.cluster);
        }

        ::ga2::g_env = savedEnv;
        if (previousHandler)
            runtime.registerFunction(kHandler, previousHandler);
        R5900Context last{};
        scheduler.reset(rdram, last);
        std::printf("[t152] runW152KernelLeaves %s: %d checks\n", GA2_DISC_NAME, ::ga2test::counters().checks - checksBefore);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW152KernelLeaves);

    // The port's own handlers, without overrides: what they return is what the caller gets.
    int runW152KernelResults()
    {
        const int before = ::ga2test::counters().failures;
        const int checksBefore = ::ga2test::counters().checks;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return ::ga2test::counters().failures - before;
        uint8_t *const rdram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();
        R5900Context initial{};
        scheduler.reset(rdram, initial);
        scheduler.bindMainContextForSyscall(initial, rdram);
        R5900Context *const active = scheduler.currentContext();
        GA2T_CHECK(active != nullptr);
        if (!active)
            return ::ga2test::counters().failures - before;
        R5900Context &ctx = *active;
        ctx.r[29] = _mm_cvtsi64_si128(kSp);
        const ::ga2::Env savedEnv = ::ga2::g_env;
        ::ga2::g_env.ctx = &ctx;
        ::ga2::g_env.rdram = rdram;
        ::ga2::g_env.runtime = &runtime;

        // GsPutIMR / GsGetIMR keep all 64 bits.
        GsPutIMR(0x1122334455667788ull);
        GA2T_CHECK(GsGetIMR() == 0x1122334455667788ull);
        GA2T_CHECK(GsPutIMR(0xff00ull) == 0x1122334455667788ull);
        GA2T_CHECK(GsGetIMR() == 0xff00ull);

        // A SIF register holding bit 31 comes back sign-extended in v0.
        sceSifSetReg(0x80000009u, 0x80000001u);
        GA2T_CHECK(sceSifGetReg(0x80000009u) == static_cast<int32_t>(0x80000001u));
        GA2T_CHECK(low(ctx.r[2]) == 0xffffffff80000001ull);

        // Polling takes one count, then fails without blocking.
        const int sema = scheduler.createSemaphore(1, 1, 0u, 0u);
        GA2T_CHECK(sema > 0);
#if GA2_DISC_IS(EIGOU_2)
        const auto poll = &PollSema_C07394;
#else
        const auto poll = &PollSema_C05772;
#endif
        GA2T_CHECK(poll(static_cast<uint64_t>(sema)) == sema);
        GA2T_CHECK(scheduler.semaphore(sema)->count == 0);
        GA2T_CHECK(poll(static_cast<uint64_t>(sema)) < 0);
        GA2T_CHECK(scheduler.semaphore(sema)->count == 0);

        ::ga2::g_env = savedEnv;
        std::printf("[t152] runW152KernelResults %s: %d checks\n", GA2_DISC_NAME, ::ga2test::counters().checks - checksBefore);
        return ::ga2test::counters().failures - before;
    }
    GA2T_REGISTER(runW152KernelResults);
}

GA2_END_DISC_NS
