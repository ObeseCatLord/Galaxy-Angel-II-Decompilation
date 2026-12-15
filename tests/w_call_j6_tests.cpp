#include "ga2gen.h"

#include "ga2/data_addr_wave_t29.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kRoot = 0x00900000u;
        constexpr uint32_t kSelf = 0x00910000u;
        constexpr uint32_t kRecord = 0x00a00000u;
        constexpr uint32_t kObject = 0x00b00000u;
        constexpr uint32_t kStack = 0x001f0000u;
        constexpr uint32_t kReturn = 0x00102000u;

        constexpr uint32_t kRecordOffset =
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            0x828u;
#elif GA2_DISC_IS(EIGOU_1)
            0xeccu;
#else
            0xce0u;
#endif

        void put32(uint32_t addr, uint32_t value)
        {
            std::memcpy(mem(addr), &value, sizeof(value));
        }

        uint32_t get32(uint32_t addr)
        {
            uint32_t value;
            std::memcpy(&value, mem(addr), sizeof(value));
            return value;
        }

        uint64_t low(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        void set(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[reg], value);
        }

        void enter(R5900Context &ctx, uint32_t entry)
        {
            ctx = R5900Context{};
            ctx.pc = entry;
            ctx.branch_pc = 0xabcdef00u;
            ctx.in_delay_slot = true;
            set(ctx, 29u, kStack);
            set(ctx, 31u, kReturn);
            set(ctx, 16u, 0x8877665544332211ull);
        }

        void prepareRuntime(R5900Context &ctx, PS2Runtime &runtime, uint32_t entry)
        {
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            runtime.eeScheduler().bindMainContextForSyscall(ctx, ::ga2::g_arena);
            ::ga2::g_env.runtime = &runtime;
            enter(ctx, entry);
        }

        void testC02890()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t holderOffset = 0x660u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t holderOffset = 0xc6cu;
#else
            constexpr uint32_t holderOffset = 0xb00u;
#endif
            installArena();
            auto &ctx = installContext();
            PS2Runtime runtime;
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            ::ga2::g_env.runtime = &runtime;
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
            put32(kRoot + kRecordOffset, kRecord);
            put32(kRoot + holderOffset, kObject);
            put32(kRecord + 0x168u, 0xdeadbeefu);
            put32(kObject + 0x184u, 0xfacecafeu);
            enter(ctx, kAddr_Game_C02890);
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_C02890() == 0u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == 8u);
            GA2T_CHECK(get32(kRecord + 0x168u) == 1u);
            GA2T_CHECK(get32(kObject + 0x184u) == 1u);
            GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 3u) == kObject);
            GA2T_CHECK(low(ctx, 4u) == kRoot && low(ctx, 5u) == 1u);
            GA2T_CHECK(low(ctx, 16u) == 0x8877665544332211ull);
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C02890 + 0x3cu);
            GA2T_CHECK(!ctx.in_delay_slot);
            ::ga2::g_env.runtime = nullptr;
        }

        void setupComposite(uint32_t object, uint32_t desc, uint32_t parts,
                           uint32_t partA, uint32_t partB)
        {
            put32(object + 8u, 4u);
            put32(object + 0x10u, 0xffffffffu);
            put32(object + 0x28u, desc);
            put32(object + 0x2cu, parts);
            put32(desc + 0x14u, 2u);
            put32(parts, partA);
            put32(parts + 4u, partB);
            put32(partA + 0x10u, 0xffffffffu);
            put32(partB + 0x10u, 0xffffffffu);
        }

        void testC02891()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t holderOffset = 0x660u;
            constexpr uint64_t dispatchCycles = 24u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t holderOffset = 0xc6cu;
            constexpr uint64_t dispatchCycles = 16u;
#else
            constexpr uint32_t holderOffset = 0xb00u;
            constexpr uint64_t dispatchCycles = 16u;
#endif
            installArena();
            auto &ctx = installContext();
            PS2Runtime runtime;
            prepareRuntime(ctx, runtime, kAddr_Game_C02891);
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
            put32(kRoot + kRecordOffset, kRecord);
            put32(kRoot + holderOffset, kObject);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kRoot + 0x458u, 0x00c00000u);
#else
            put32(kRoot + (holderOffset == 0xc6cu ? 0x500u : 0x460u), 0x00c00000u);
#endif
            put32(kRecord + 0x168u, 0xfeedbeefu);
            put32(kObject + 8u, 3u);
            put32(kObject + 0x10u, 0xffffffffu);
            put32(kRecord + 0x160u, kObject);
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_C02891() == 0u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == dispatchCycles);
            GA2T_CHECK(get32(kRecord + 0x168u) == 0u && get32(kObject + 0x10u) == 0xdfffffffu);
            GA2T_CHECK(get32(kObject + 0x184u) == 0u);
            GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 3u) == kObject);
            GA2T_CHECK(low(ctx, 4u) == kRoot && low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C02891 + 0x38u);

            installArena();
            prepareRuntime(ctx, runtime, kAddr_Game_C02891);
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
            put32(kRoot + kRecordOffset, kRecord);
            put32(kRoot + holderOffset, kObject);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kRoot + 0x458u, 0x00c00000u);
#else
            put32(kRoot + (holderOffset == 0xc6cu ? 0x500u : 0x460u), 0x00c00000u);
#endif
            put32(kRecord + 0x160u, kObject);
            setupComposite(kObject, 0x00c10000u, 0x00c11000u, 0x00c12000u, 0x00c12100u);
            const uint64_t compositeBefore = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_C02891() == 0u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - compositeBefore == dispatchCycles + 32u);
            GA2T_CHECK(get32(kObject + 0x10u) == 0xdffffff8u);
            GA2T_CHECK(get32(0x00c12010u) == 0xdfffffffu && get32(0x00c12110u) == 0xdfffffffu);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C02891 + 0x38u);
            ::ga2::g_env.runtime = nullptr;
        }

        void testC02954()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint64_t dispatchCycles = 16u;
#else
            constexpr uint64_t dispatchCycles = 8u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t finalOffset = 0x38u;
#else
            constexpr uint32_t finalOffset = 0x24u;
#endif
            installArena();
            auto &ctx = installContext();
            PS2Runtime runtime;
            prepareRuntime(ctx, runtime, kAddr_Game_C02954);
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kRoot + 0x458u, 0x00c00000u);
#else
            put32(kRoot + (GA2_DISC_IS(EIGOU_1) ? 0x500u : 0x460u), 0x00c00000u);
#endif
            put32(kSelf + 0x60u, kObject);
            put32(kObject + 8u, 3u);
            put32(kObject + 0x10u, 0xffffffffu);
            set(ctx, 4u, kSelf);
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            Game_C02954(gptr<void>(kSelf));
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == dispatchCycles);
            GA2T_CHECK(get32(kObject + 0x10u) == 0xdfffffffu && low(ctx, 2u) == 1u);
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C02954 + finalOffset);

            installArena();
            prepareRuntime(ctx, runtime, kAddr_Game_C02954);
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            put32(kRoot + 0x458u, 0x00c00000u);
#else
            put32(kRoot + (GA2_DISC_IS(EIGOU_1) ? 0x500u : 0x460u), 0x00c00000u);
#endif
            put32(kSelf + 0x60u, kObject);
            setupComposite(kObject, 0x00c10000u, 0x00c11000u, 0x00c12000u, 0x00c12100u);
            set(ctx, 4u, kSelf);
            const uint64_t compositeBefore = runtime.eeScheduler().eeCycleCount();
            Game_C02954(gptr<void>(kSelf));
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - compositeBefore == dispatchCycles + 32u);
            GA2T_CHECK(get32(kObject + 0x10u) == 0xdffffff8u);
            GA2T_CHECK(get32(0x00c12010u) == 0xdfffffffu && get32(0x00c12110u) == 0xdfffffffu);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_C02954 + finalOffset && ctx.pc == kReturn);
            ::ga2::g_env.runtime = nullptr;
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testC06837()
        {
            installArena();
            auto &ctx = installContext();
            PS2Runtime runtime;
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            ::ga2::g_env.runtime = &runtime;
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
            put32(kRoot + 0x458u, 0x00c00000u);
            put32(kSelf + 0x160u, 0u);
            enter(ctx, kAddr_Game_C06837);
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_C06837(gptr<void>(kSelf)) == 0u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == 8u);
            GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0x00c00000u);
            GA2T_CHECK(low(ctx, 16u) == 0x8877665544332211ull);
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Cg_TestVisible);

            put32(kSelf + 0x160u, kObject);
            put32(kObject + 0x10u, 0xa1234567u);
            enter(ctx, kAddr_Game_C06837);
            const uint64_t visibleBefore = runtime.eeScheduler().eeCycleCount();
            GA2T_CHECK(Game_C06837(gptr<void>(kSelf)) == 1u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - visibleBefore == 8u);
            GA2T_CHECK(low(ctx, 2u) == 1u && low(ctx, 3u) == 0x20000000u);
            GA2T_CHECK(low(ctx, 4u) == 0x00c00000u && low(ctx, 5u) == kObject);
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Cg_TestVisible);
            ::ga2::g_env.runtime = nullptr;
        }

        void testC06836()
        {
            installArena();
            auto &ctx = installContext();
            PS2Runtime runtime;
            prepareRuntime(ctx, runtime, kAddr_Game_C06836);
            put32(kData_GameObjectPtr_C02874_2cca6c, kRoot);
            put32(kRoot + 0x458u, 0x00c00000u);
            put32(kSelf + 0x16cu, 2u);
            set(ctx, 4u, kSelf); set(ctx, 5u, 1u); set(ctx, 6u, 0u);
            const uint64_t skipBefore = runtime.eeScheduler().eeCycleCount();
            Game_C06836(gptr<void>(kSelf), 1, 0);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() == skipBefore);
            GA2T_CHECK(low(ctx, 2u) == 0x002d0000u && low(ctx, 16u) == 0x8877665544332211ull);
            GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kReturn);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C06836 + 0x44u);

            put32(kSelf + 0x16cu, 1u);
            put32(kSelf + 0x160u, kObject);
            put32(kObject + 8u, 3u); put32(kObject + 0x10u, 0xffffffffu);
            prepareRuntime(ctx, runtime, kAddr_Game_C06836);
            set(ctx, 4u, kSelf); set(ctx, 5u, 1u); set(ctx, 6u, 0u);
            const uint64_t callBefore = runtime.eeScheduler().eeCycleCount();
            Game_C06836(gptr<void>(kSelf), 1, 0);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - callBefore == 16u);
            GA2T_CHECK(get32(kObject + 0x10u) == 0xdfffffffu && low(ctx, 2u) == 1u);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C06836 + 0x44u);

            put32(kSelf + 0x160u, kObject);
            setupComposite(kObject, 0x00c10000u, 0x00c11000u, 0x00c12000u, 0x00c12100u);
            prepareRuntime(ctx, runtime, kAddr_Game_C06836);
            set(ctx, 4u, kSelf); set(ctx, 5u, 99u); set(ctx, 6u, 1u); // nonzero gate forces the call
            const uint64_t compositeBefore = runtime.eeScheduler().eeCycleCount();
            Game_C06836(gptr<void>(kSelf), 99, 1);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - compositeBefore == 48u);
            GA2T_CHECK(get32(kObject + 0x10u) == 0xdffffff8u);
            GA2T_CHECK(get32(0x00c12010u) == 0xdfffffffu && get32(0x00c12110u) == 0xdfffffffu);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kAddr_Game_C06836 + 0x44u);
            ::ga2::g_env.runtime = nullptr;
        }
#endif
    }

    int runCallJ6()
    {
        const int before = counters().failures;
        testC02890();
        testC02891();
        testC02954();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testC06836();
        testC06837();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallJ6);
}
GA2_END_DISC_NS
