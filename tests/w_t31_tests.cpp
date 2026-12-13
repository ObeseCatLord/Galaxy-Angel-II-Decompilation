#include "ga2gen.h"

#include "ga2/data_addr_wave_t19.h"
#include "ga2/data_addr_wave_t20.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t4.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        struct CheckpointSnapshot
        {
            uint32_t pc = 0;
            uint32_t branchPc = 0;
            bool inDelaySlot = false;
            uint64_t sp = 0;
            uint64_t s0 = 0;
            uint64_t s1 = 0;
            uint64_t ra = 0;
            uint64_t v0 = 0;
            uint64_t v1 = 0;
            uint64_t a0 = 0;
            uint64_t a1 = 0;
            uint64_t a2 = 0;
            uint64_t a3 = 0;
            uint64_t highSp = 0;
            uint64_t highS0 = 0;
            uint64_t highS1 = 0;
            uint64_t highRa = 0;
            uint64_t highA0 = 0;
            uint64_t highA1 = 0;
            uint64_t highA2 = 0;
            uint64_t highA3 = 0;
            uint32_t f12 = 0;
            uint32_t f20 = 0;
            uint64_t savedS0 = 0;
            uint64_t savedS1 = 0;
            uint64_t savedRa = 0;
            uint32_t savedF20 = 0;
            uint64_t cycles = 0;
        };

        std::vector<CheckpointSnapshot> *gC03414Checkpoints = nullptr;
        uint32_t gC03414FrameSp = 0;

        uint64_t scalarReg(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        uint64_t highReg(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[reg], ctx.r[reg])));
        }

        uint32_t floatBits(float value)
        {
            uint32_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            return bits;
        }

        bool captureC03414Checkpoint(PS2Runtime &runtime, R5900Context *ctx)
        {
            if (gC03414Checkpoints)
            {
                CheckpointSnapshot s;
                s.pc = ctx->pc;
                s.branchPc = ctx->branch_pc;
                s.inDelaySlot = ctx->in_delay_slot;
                s.sp = scalarReg(*ctx, 29);
                s.s0 = scalarReg(*ctx, 16);
                s.s1 = scalarReg(*ctx, 17);
                s.ra = scalarReg(*ctx, 31);
                s.v0 = scalarReg(*ctx, 2);
                s.v1 = scalarReg(*ctx, 3);
                s.a0 = scalarReg(*ctx, 4);
                s.a1 = scalarReg(*ctx, 5);
                s.a2 = scalarReg(*ctx, 6);
                s.a3 = scalarReg(*ctx, 7);
                s.highSp = highReg(*ctx, 29);
                s.highS0 = highReg(*ctx, 16);
                s.highS1 = highReg(*ctx, 17);
                s.highRa = highReg(*ctx, 31);
                s.highA0 = highReg(*ctx, 4);
                s.highA1 = highReg(*ctx, 5);
                s.highA2 = highReg(*ctx, 6);
                s.highA3 = highReg(*ctx, 7);
                s.f12 = floatBits(ctx->f[12]);
                s.f20 = floatBits(ctx->f[20]);
                const uint32_t frame = gC03414FrameSp;
                std::memcpy(&s.savedS0, mem(frame), sizeof(s.savedS0));
                std::memcpy(&s.savedS1, mem(frame + 8u), sizeof(s.savedS1));
                std::memcpy(&s.savedRa, mem(frame + 0x10u), sizeof(s.savedRa));
                std::memcpy(&s.savedF20, mem(frame + 0x18u), sizeof(s.savedF20));
                s.cycles = runtime.eeScheduler().eeCycleCount();
                gC03414Checkpoints->push_back(s);
            }
            return true;
        }
    }

    namespace
    {
    uint32_t read32(uint32_t address)
    {
        uint32_t value;
        std::memcpy(&value, mem(address), sizeof(value));
        return value;
    }
    void write32(uint32_t address, uint32_t value)
    {
        std::memcpy(mem(address), &value, sizeof(value));
    }
    float readFloat(uint32_t address)
    {
        float value;
        std::memcpy(&value, mem(address), sizeof(value));
        return value;
    }
    }

    int runW31EventInitializers()
    {
        installArena();
#define CHECK_EVENT_RESET(fn, addr) \
        do { write32((addr), 0xA5A55A5Au); fn(); GA2T_CHECK(read32(addr) == 0u); } while (0)
        CHECK_EVENT_RESET(Game_RunEventInit_C00991, kData_Word_7eb380);
        CHECK_EVENT_RESET(Game_RunEventInit_C00994, kData_Word_7eb388);
        CHECK_EVENT_RESET(Game_RunEventInit_C01025, kData_Word_7eb390);
        CHECK_EVENT_RESET(Game_RunEventInit_C01098, kData_Word_7eb398);
        CHECK_EVENT_RESET(Game_RunEventInit_C01232, kData_Word_7eb3a0);
        CHECK_EVENT_RESET(Game_RunEventInit_C01266, kData_Word_7eb3b0);
        CHECK_EVENT_RESET(Game_RunEventInit_C01308, kData_Word_7eb3b8);
        CHECK_EVENT_RESET(Game_RunEventInit_C01338, kData_Word_7eb3c0);
        CHECK_EVENT_RESET(Game_RunEventInit_C01389, kData_Word_7eb3c8);
        CHECK_EVENT_RESET(Game_RunEventInit_C01434, kData_Word_7eb3d0);
        CHECK_EVENT_RESET(Game_RunEventInit_C01464, kData_Word_7eb3d8);
        CHECK_EVENT_RESET(Game_RunEventInit_C01471, kData_Word_7eb3e0);
        CHECK_EVENT_RESET(Game_RunEventInit_C01507, kData_Word_7eb3e8);
        CHECK_EVENT_RESET(Game_RunEventInit_C01524, kData_Word_7eb3f0);
        CHECK_EVENT_RESET(Game_RunEventInit_C01543, kData_Word_7eb3f8);
        CHECK_EVENT_RESET(Game_RunEventInit_C02743, kData_Word_7eb7b8);
        CHECK_EVENT_RESET(Game_RunEventInit_C01757, kData_Flag_7eb408);
        CHECK_EVENT_RESET(Game_RunEventInit_C01914, kData_Flag_7eb458);
        CHECK_EVENT_RESET(Game_RunEventInit_C02043, kData_Flag_7eb4e8);
        CHECK_EVENT_RESET(Game_RunEventInit_C03496, kData_Flag_7eb908);
        CHECK_EVENT_RESET(Game_RunEventInit_C03865, kData_Flag_7eb970);
#undef CHECK_EVENT_RESET
        return 0;
    }
    GA2T_REGISTER(runW31EventInitializers);

    int runW31ApplyModeCallOrder()
    {
#if GA2_DISC_IS(EIGOU_1)
        installArena();
        constexpr uint32_t other = 0x00840000u, self = 0x00850000u;
        Game_ReorderApplyMode1B0_C01301(gptr<void>(other), 0, gptr<void>(self));
        GA2T_CHECK(read32(self + 0x1B0u) == 2u);
        write32(self + 0x1B0u, 0xA5A55A5Au);
        Game_ReorderApplyMode1B0_C01301(gptr<void>(other), 0x100000000ll, gptr<void>(self));
        GA2T_CHECK(read32(self + 0x1B0u) == 0xA5A55A5Au);
#endif
        return 0;
    }
    GA2T_REGISTER(runW31ApplyModeCallOrder);

    int runW31CgDisplayEnabled()
    {
        installArena();
        constexpr uint32_t self = 0x00840000u;
        GA2T_CHECK(Game_SetCgDisplayEnabled_C04162(gptr<void>(self), 0) == 0u);
        GA2T_CHECK(read32(self + 0xC0u) == 0u);
        GA2T_CHECK(Game_SetCgDisplayEnabled_C04162(gptr<void>(self), 1) == 0u);
        GA2T_CHECK(read32(self + 0xC0u) == 1u);
        GA2T_CHECK(Game_SetCgDisplayEnabled_C04162(gptr<void>(self), 0x100000000ll) == 1u);
        GA2T_CHECK(read32(self + 0xC0u) == 1u);
        GA2T_CHECK(Game_SetCgDisplayEnabled_C04162(gptr<void>(self), 0) == 0u);
        GA2T_CHECK(read32(self + 0xC0u) == 0u);
        return 0;
    }
    GA2T_REGISTER(runW31CgDisplayEnabled);

    int runW31SlotGapAnimation()
    {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        R5900Context *const previousContext = ::ga2::g_env.ctx;
        uint8_t *const previousRdram = ::ga2::g_env.rdram;
        uint8_t *const previousArena = ::ga2::g_arena;
        installArena();
        R5900Context &ctx = installContext();
        PS2Runtime runtime;
        runtime.eeScheduler().reset(::ga2::g_arena, ctx);
        PS2Runtime *const previousRuntime = ::ga2::g_env.runtime;
        const auto previousCheckpoint = ::ga2::abi::g_checkpointService;
        ::ga2::g_env.runtime = &runtime;
        ::ga2::abi::g_checkpointService = &captureC03414Checkpoint;
        struct RestoreRuntime
        {
            PS2Runtime *runtime;
            ::ga2::abi::CheckpointService checkpoint;
            R5900Context *context;
            uint8_t *rdram;
            uint8_t *arena;
            ~RestoreRuntime()
            {
                ::ga2::g_env.runtime = runtime;
                ::ga2::g_env.ctx = context;
                ::ga2::g_env.rdram = rdram;
                ::ga2::g_arena = arena;
                ::ga2::abi::g_checkpointService = checkpoint;
                gC03414Checkpoints = nullptr;
                gC03414FrameSp = 0u;
            }
        } restoreRuntime{previousRuntime, previousCheckpoint, previousContext, previousRdram, previousArena};
        runtime.eeScheduler().requestStop();
        constexpr uint32_t self = 0x00840000u, table = 0x00850000u, gap = 0x00860000u, target = 0x00870000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t gapOff = 0x68u, idOff = 0x64u, stateOff = 0x60u, elapsedOff = 0x6Cu;
        constexpr uint32_t slotFlagsOff = 0xD0u, slotIdOff = 0xD8u, slotIndexOff = 0xFCu;
#else
        constexpr uint32_t gapOff = 0x64u, idOff = 0x60u, stateOff = 0x5Cu, elapsedOff = 0x68u;
        constexpr uint32_t slotFlagsOff = 0xA8u, slotIdOff = 0xB0u, slotIndexOff = 0xD4u;
#endif
        write32(kData_AdvTextSlotFlags_2b68e0, table);
        write32(kData_Word_2ce400, 1u);
        *mem(kData_Table_2ce130) = 1u;
        write32(self + gapOff, gap); write32(self + idOff, 1u); write32(self + stateOff, 0u);
        write32(self + 0x10u, target); write32(self + elapsedOff, 0x3E800000u); // 0.25f
        write32(table + 0x48u + slotFlagsOff, 1u);
        write32(table + 0x48u + slotIdOff, 1u);
        write32(table + 0x48u + slotIndexOff, 0u);
        write32(gap, 0u); *mem(gap + 2u) = 0xE8u; *mem(gap + 3u) = 0x03u; // end frame 1000, no spans
        write32(target, 0u); write32(target + 0xACu, 0xA5A55A5Au);
        constexpr uint32_t entrySp = 0x001ff000u;
        constexpr uint32_t returnPc = 0x00123456u;
        constexpr uint64_t upperSentinel = 0x1bc0000000000000ull;
        auto prepareContext = [&](float delta)
        {
            for (unsigned r = 1u; r < 32u; ++r)
                ctx.r[r] = _mm_set_epi64x(static_cast<int64_t>(upperSentinel + r), static_cast<int64_t>(0x100u + r));
            ctx.r[4] = _mm_set_epi64x(static_cast<int64_t>(upperSentinel + 4u), static_cast<int64_t>(self));
            ctx.r[16] = _mm_set_epi64x(static_cast<int64_t>(upperSentinel + 16u), 0x16161616u);
            ctx.r[17] = _mm_set_epi64x(static_cast<int64_t>(upperSentinel + 17u), 0x17171717u);
            ctx.r[29] = _mm_set_epi64x(static_cast<int64_t>(upperSentinel + 29u), entrySp);
            ctx.r[31] = _mm_set_epi64x(static_cast<int64_t>(upperSentinel + 31u), returnPc);
            ctx.f[12] = delta;
            ctx.f[20] = -7.5f;
            ctx.pc = kAddr_Game_UpdateSlotGapAnimation_C03414;
            ctx.branch_pc = 0x00111110u;
            ctx.in_delay_slot = false;
            gC03414FrameSp = entrySp - 0x20u;
        };
        std::vector<CheckpointSnapshot> checkpoints;
        gC03414Checkpoints = &checkpoints;
        prepareContext(0.5f);
        const uint64_t successStartCycles = runtime.eeScheduler().eeCycleCount();
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(::ga2::g_arena, &ctx, &runtime);
        GA2T_CHECK(readFloat(self + elapsedOff) == 0.75f);
        GA2T_CHECK(read32(target) == 1u && read32(target + 0xACu) == 0u);
        GA2T_CHECK(checkpoints.size() == 5u);
        if (checkpoints.size() >= 5u)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t entry = 0x001eef70u, tableGlobal = 0x002d2de0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t entry = 0x001f9028u, tableGlobal = 0x002e0e60u;
#else
            constexpr uint32_t entry = 0x001efb50u, tableGlobal = 0x002d3e60u;
#endif
            const uint32_t tableObject = read32(tableGlobal);
            const CheckpointSnapshot &flag = checkpoints[0];
            GA2T_CHECK(flag.pc == kAddr_Common_IsSlotFlagSet && flag.branchPc == entry + 0x38u && !flag.inDelaySlot);
            GA2T_CHECK(flag.sp == entrySp - 0x20u && flag.s0 == self && flag.s1 == tableGlobal);
            GA2T_CHECK(flag.ra == entry + 0x40u && flag.a0 == tableObject && flag.a1 == 1u);
            GA2T_CHECK(flag.v0 == (tableGlobal & 0xffff0000u) && flag.v1 == 0x103u);
            GA2T_CHECK(flag.a2 == 0x106u && flag.a3 == 0x107u);
            GA2T_CHECK(flag.highSp == upperSentinel + 29u && flag.highS0 == upperSentinel + 16u);
            GA2T_CHECK(flag.highS1 == upperSentinel + 17u && flag.highRa == upperSentinel + 31u);
            GA2T_CHECK(flag.highA0 == upperSentinel + 4u && flag.highA1 == upperSentinel + 5u);
            GA2T_CHECK(flag.highA2 == upperSentinel + 6u && flag.highA3 == upperSentinel + 7u);
            GA2T_CHECK(flag.f12 == floatBits(0.5f) && flag.f20 == floatBits(0.5f));
            GA2T_CHECK(flag.savedS0 == 0x16161616u);
            GA2T_CHECK(flag.savedS1 == 0x17171717u && flag.savedRa == returnPc);
            GA2T_CHECK(flag.savedF20 == floatBits(-7.5f));
            GA2T_CHECK(flag.cycles == successStartCycles + 8u);

            const CheckpointSnapshot &classify = checkpoints[1];
            GA2T_CHECK(classify.pc == kAddr_Common_ClassifySlot && classify.branchPc == entry + 0x4cu && !classify.inDelaySlot);
            GA2T_CHECK(classify.sp == entrySp - 0x20u && classify.s0 == self && classify.s1 == tableGlobal);
            GA2T_CHECK(classify.ra == entry + 0x54u && classify.a0 == tableObject && classify.a1 == 1u);
            GA2T_CHECK(classify.f12 == floatBits(0.5f) && classify.f20 == floatBits(0.5f));
            GA2T_CHECK(classify.cycles == successStartCycles + 16u);

            const CheckpointSnapshot &lookup = checkpoints[2];
            GA2T_CHECK(lookup.pc == kAddr_Common_LookupMaskedByte48 &&
                       lookup.branchPc == kAddr_Common_ClassifySlot + 0x5cu);
            GA2T_CHECK(lookup.ra == kAddr_Common_ClassifySlot + 0x64u && lookup.sp == entrySp - 0x30u);
            GA2T_CHECK(lookup.a0 == 0u && lookup.a1 == 1u && lookup.a2 == 0x48u);
            GA2T_CHECK(lookup.cycles == successStartCycles + 24u);

            const CheckpointSnapshot &inGap = checkpoints[3];
            GA2T_CHECK(inGap.pc == kAddr_Common_IsTimeInGap && inGap.branchPc == entry + 0x6cu && !inGap.inDelaySlot);
            GA2T_CHECK(inGap.sp == entrySp - 0x20u && inGap.s0 == self && inGap.s1 == tableGlobal);
            GA2T_CHECK(inGap.ra == entry + 0x74u && inGap.a0 == gap && inGap.f12 == floatBits(0.75f));
            GA2T_CHECK(inGap.f20 == floatBits(0.5f) && readFloat(self + elapsedOff) == 0.75f);
            GA2T_CHECK(inGap.cycles == successStartCycles + 32u);

            const CheckpointSnapshot &bit = checkpoints[4];
            GA2T_CHECK(bit.pc == kAddr_Game_GetBit0OfWord0 &&
                       bit.branchPc == kAddr_Game_SetBit0ClearWordA0 + 0x14u);
            // The caller's tail has already deallocated its frame; the setter then allocates its own 0x20.
            GA2T_CHECK(bit.sp == entrySp - 0x20u && bit.ra == kAddr_Game_SetBit0ClearWordA0 + 0x1cu);
            GA2T_CHECK(bit.a0 == target && bit.a1 == 1u && bit.s0 == target && bit.s1 == 1u);
            GA2T_CHECK(bit.cycles == successStartCycles + 40u);

        }
        GA2T_CHECK(ctx.pc == returnPc && !ctx.in_delay_slot);
        GA2T_CHECK(scalarReg(ctx, 29) == entrySp && scalarReg(ctx, 16) == 0x16161616u && scalarReg(ctx, 17) == 0x17171717u);
        GA2T_CHECK(highReg(ctx, 29) == upperSentinel + 29u && highReg(ctx, 16) == upperSentinel + 16u);
        GA2T_CHECK(highReg(ctx, 17) == upperSentinel + 17u && highReg(ctx, 31) == upperSentinel + 31u);
        GA2T_CHECK(ctx.f[20] == -7.5f && scalarReg(ctx, 31) == returnPc);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == successStartCycles + 40u);

        // A set slot flag but a masked lookup miss classifies as 1 and leaves the update untouched.
        write32(kData_Word_2ce400, 0u);
        write32(self + elapsedOff, 0x3E800000u);
        write32(self + stateOff, 4u); write32(target, 0u);
        checkpoints.clear();
        prepareContext(1.0f);
        const uint64_t mismatchStartCycles = runtime.eeScheduler().eeCycleCount();
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(::ga2::g_arena, &ctx, &runtime);
        GA2T_CHECK(readFloat(self + elapsedOff) == 0.25f && read32(self + stateOff) == 4u && read32(target) == 0u);
        GA2T_CHECK(checkpoints.size() == 3u);
        if (checkpoints.size() >= 3u)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t entry = 0x001eef70u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t entry = 0x001f9028u;
#else
            constexpr uint32_t entry = 0x001efb50u;
#endif
            GA2T_CHECK(checkpoints[0].branchPc == entry + 0x38u && checkpoints[0].cycles == mismatchStartCycles + 8u);
            GA2T_CHECK(checkpoints[1].branchPc == entry + 0x4cu && checkpoints[1].cycles == mismatchStartCycles + 16u);
            GA2T_CHECK(checkpoints[2].pc == kAddr_Common_LookupMaskedByte48 &&
                       checkpoints[2].cycles == mismatchStartCycles + 24u);
            // The shared JR publishes its own branch address while restoring SP.
            GA2T_CHECK(ctx.branch_pc == entry + 0xd0u);
        }
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == mismatchStartCycles + 24u);
        write32(kData_Word_2ce400, 1u);

        // A valid slot with no target still adds elapsed time and returns the gap result, without a C03313 tail.
        write32(self + elapsedOff, 0x3E800000u);
        write32(self + 0x10u, 0u);
        checkpoints.clear();
        prepareContext(0.5f);
        const uint64_t nullTargetStartCycles = runtime.eeScheduler().eeCycleCount();
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(::ga2::g_arena, &ctx, &runtime);
        GA2T_CHECK(readFloat(self + elapsedOff) == 0.75f);
        GA2T_CHECK(checkpoints.size() == 4u);
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == nullTargetStartCycles + 32u);
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_UpdateSlotGapAnimation_C03414 + 0xd0u);

        // An unset slot flag resets the slot fields and clears bit 0 on the target object.
        write32(table + 0x48u + slotFlagsOff, 0u);
        write32(self + stateOff, 3u); write32(self + idOff, 1u); write32(self + gapOff, gap);
        write32(self + 0x10u, target);
        write32(target, 1u); write32(target + 0xACu, 0x12345678u);
        checkpoints.clear();
        prepareContext(1.0f);
        const uint64_t resetStartCycles = runtime.eeScheduler().eeCycleCount();
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(::ga2::g_arena, &ctx, &runtime);
        GA2T_CHECK(read32(self + stateOff) == 0xFFFFFFFFu && read32(self + idOff) == 0u && read32(self + gapOff) == 0u);
        GA2T_CHECK(read32(target) == 0u && read32(target + 0xACu) == 0u);
        GA2T_CHECK(checkpoints.size() == 3u);
        if (checkpoints.size() >= 3u)
        {
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t entry = 0x001eef70u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t entry = 0x001f9028u;
#else
            constexpr uint32_t entry = 0x001efb50u;
#endif
            GA2T_CHECK(checkpoints[0].branchPc == entry + 0x38u && checkpoints[0].cycles == resetStartCycles + 8u);
            GA2T_CHECK(checkpoints[1].pc == kAddr_Game_SetBit0ClearWordA0 && checkpoints[1].branchPc == entry + 0xb8u);
            GA2T_CHECK(checkpoints[1].ra == entry + 0xc0u && checkpoints[1].sp == entrySp - 0x20u);
            GA2T_CHECK(checkpoints[1].a0 == target && checkpoints[1].a1 == 0u && checkpoints[1].v0 == 0xffffffffffffffffull);
            GA2T_CHECK(checkpoints[1].cycles == resetStartCycles + 16u);
            GA2T_CHECK(checkpoints[2].pc == kAddr_Game_GetBit0OfWord0 &&
                       checkpoints[2].branchPc == kAddr_Game_SetBit0ClearWordA0 + 0x14u);
            GA2T_CHECK(checkpoints[2].sp == entrySp - 0x40u && checkpoints[2].a1 == 0u);
            GA2T_CHECK(checkpoints[2].cycles == resetStartCycles + 24u);
        }
        GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == resetStartCycles + 24u);

        // A zero gap pointer is an early no-op.
        write32(self + gapOff, 0u); write32(self + idOff, 1u); write32(self + stateOff, 7u);
        checkpoints.clear();
        prepareContext(2.0f);
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(::ga2::g_arena, &ctx, &runtime);
        GA2T_CHECK(read32(self + stateOff) == 7u && read32(self + idOff) == 1u);
        GA2T_CHECK(checkpoints.empty());
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_UpdateSlotGapAnimation_C03414 + 0xd0u);
        write32(self + gapOff, gap); write32(self + idOff, 0u);
        checkpoints.clear();
        prepareContext(2.0f);
        ::ga2::abi::callin<&Game_UpdateSlotGapAnimation_C03414, 0u>(::ga2::g_arena, &ctx, &runtime);
        GA2T_CHECK(checkpoints.empty());
        GA2T_CHECK(ctx.branch_pc == kAddr_Game_UpdateSlotGapAnimation_C03414 + 0xd0u);
#endif
        return 0;
    }
    GA2T_REGISTER(runW31SlotGapAnimation);
}
GA2_END_DISC_NS
