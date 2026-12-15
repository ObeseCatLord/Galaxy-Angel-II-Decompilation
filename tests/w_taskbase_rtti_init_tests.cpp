#include "ga2gen.h"

#include "ga2/data_addr_wave_t22.h"
#include "ga2/data_addr_wave_t32.h"
#include "runtime/ga2_abi.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
::ga2::gptr<void> __tf9CTaskBase_C06090();

namespace tests
{
    using namespace ::ga2test;

    namespace
    {
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kEntry = 0x0027e310u, kRoot = 0x00837970u, kHierarchy = 0x00837980u;
        constexpr uint32_t kParent = 0x004e64a0u, kUser = 0x004e6498u;
        constexpr uint32_t kHierarchyName = 0x002d8530u, kHierarchyBaseName = 0x002d8548u;
        constexpr uint32_t kParentName = 0x002d8570u, kUserTypeName = 0x002d8550u, kRootName = 0x002d8598u, kRootBaseName = 0x002d85a8u;
        constexpr uint32_t kVtableClass = 0x002d6680u, kVtableUser = 0x002d66e0u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kEntry = 0x00299e70u, kRoot = 0x005554b0u, kHierarchy = 0x005554c0u;
        constexpr uint32_t kParent = 0x00504020u, kUser = 0x00504018u;
        constexpr uint32_t kHierarchyName = 0x002f4d40u, kHierarchyBaseName = 0x002f4d58u;
        constexpr uint32_t kParentName = 0x002f4d80u, kUserTypeName = 0x002f4d60u, kRootName = 0x002f4da8u, kRootBaseName = 0x002f4db8u;
        constexpr uint32_t kVtableClass = 0x002f2e98u, kVtableUser = 0x002f2ef8u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kEntry = 0x0027fdd0u, kRoot = 0x008395f0u, kHierarchy = 0x00839600u;
        constexpr uint32_t kParent = 0x004e8120u, kUser = 0x004e8118u;
        constexpr uint32_t kHierarchyName = 0x002da0b8u, kHierarchyBaseName = 0x002da0d0u;
        constexpr uint32_t kParentName = 0x002da0f8u, kUserTypeName = 0x002da0d8u, kRootName = 0x002da120u, kRootBaseName = 0x002da130u;
        constexpr uint32_t kVtableClass = 0x002d81c8u, kVtableUser = 0x002d8228u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kEntry = 0x002a6bf0u, kRoot = 0x00563d30u, kHierarchy = 0x00563d40u;
        constexpr uint32_t kParent = 0x005128a0u, kUser = 0x00512898u;
        constexpr uint32_t kHierarchyName = 0x00302fc0u, kHierarchyBaseName = 0x00302fd8u;
        constexpr uint32_t kParentName = 0x00303000u, kUserTypeName = 0x00302fe0u, kRootName = 0x00303028u, kRootBaseName = 0x00303038u;
        constexpr uint32_t kVtableClass = 0x003010d8u, kVtableUser = 0x00301138u;
#else
        constexpr uint32_t kEntry = 0x0029aef0u, kRoot = 0x00556930u, kHierarchy = 0x00556940u;
        constexpr uint32_t kParent = 0x005054a0u, kUser = 0x00505498u;
        constexpr uint32_t kHierarchyName = 0x002f5e40u, kHierarchyBaseName = 0x002f5e58u;
        constexpr uint32_t kParentName = 0x002f5e80u, kUserTypeName = 0x002f5e60u, kRootName = 0x002f5ea8u, kRootBaseName = 0x002f5eb8u;
        constexpr uint32_t kVtableClass = 0x002f3f58u, kVtableUser = 0x002f3fb8u;
#endif
        constexpr uint32_t kStack = 0x001f0000u, kReturn = 0x00100200u, kCanary = 0xcafebabeu;
        constexpr uint64_t kS0 = 0x1122334455667788ull, kS1 = 0x2233445566778899ull;
        constexpr uint64_t kS2 = 0x33445566778899aaull, kRa = kReturn;
        constexpr uint32_t kNestedObject = kData_TypeInfo_C06104;

        uint64_t reg64(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        uint64_t upper64(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[index], 8)));
        }

        void prepare(R5900Context &ctx)
        {
            ctx = R5900Context{};
            for (unsigned i = 1; i < 32; ++i)
                ctx.r[i] = _mm_set_epi64x(0x1234567800000000ll | (int64_t(i) << 16),
                                          0x8765432100000000ll | (int64_t(i) << 16));
            ctx.pc = kEntry;
            ctx.r[16] = _mm_set_epi64x(0x9988776655443322ll, static_cast<int64_t>(kS0));
            ctx.r[17] = _mm_set_epi64x(0x8877665544332211ll, static_cast<int64_t>(kS1));
            ctx.r[18] = _mm_set_epi64x(0x7766554433221100ll, static_cast<int64_t>(kS2));
            ctx.r[29] = _mm_set_epi64x(0xdeadbeef00000000ll, kStack);
            ctx.r[31] = _mm_set_epi64x(0x66554433221100ffll, kRa);
        }

        void setGuard(uint32_t address, bool warm)
        {
            ::ga2::store<uint32_t>(address, warm ? 0x80000001u : 0u);
            ::ga2::store<uint32_t>(address + 4u, kCanary);
            ::ga2::store<uint32_t>(address + 8u, kCanary ^ 0x11111111u);
            ::ga2::store<uint32_t>(address + 12u, kCanary ^ 0x22222222u);
        }

        void setGuard8(uint32_t address, bool warm)
        {
            ::ga2::store<uint32_t>(address, warm ? 0x80000001u : 0u);
            ::ga2::store<uint32_t>(address + 4u, kCanary);
        }

        void runCase(PS2Runtime &runtime, bool rootWarm, bool parentWarm, bool userWarm,
                     bool hierarchyWarm, bool nestedWarm)
        {
            R5900Context ctx{};
            prepare(ctx);
            setGuard(kRoot, rootWarm);
            setGuard8(kParent, parentWarm);
            setGuard8(kUser, userWarm);
            setGuard(kHierarchy, hierarchyWarm);
            setGuard8(kNestedObject, nestedWarm);
            runtime.eeScheduler().reset(::ga2::g_arena, ctx);
            const uint64_t before = runtime.eeScheduler().eeCycleCount();
            ::ga2::abi::callin<&__tf9CTaskBase_C06090, 0u>(::ga2::g_arena, &ctx, &runtime);

            const uint64_t userCtorCount = (!parentWarm) + (!userWarm);
            const uint64_t hierarchyPath = hierarchyWarm ? 0u : 1u + (!nestedWarm) + 1u;
            const uint64_t expectedCycles = rootWarm ? 0u : 8u * (userCtorCount + hierarchyPath + 1u);
            GA2T_CHECK(runtime.eeScheduler().eeCycleCount() - before == expectedCycles);
            GA2T_CHECK(ctx.pc == kReturn && ctx.branch_pc == kEntry + 0xccu && !ctx.in_delay_slot);
            GA2T_CHECK(reg64(ctx, 2) == kRoot && reg64(ctx, 29) == kStack && reg64(ctx, 31) == kRa);
            GA2T_CHECK(reg64(ctx, 16) == kS0 && reg64(ctx, 17) == kS1 && reg64(ctx, 18) == kS2);
            GA2T_CHECK(upper64(ctx, 29) == 0xdeadbeef00000000ull);
            GA2T_CHECK(upper64(ctx, 16) == 0x9988776655443322ull);
            GA2T_CHECK(upper64(ctx, 17) == 0x8877665544332211ull);
            GA2T_CHECK(upper64(ctx, 18) == 0x7766554433221100ull);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == kS0);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == kS1);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kS2);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 8u) == kRa);

            if (!rootWarm)
            {
                GA2T_CHECK(reg64(ctx, 4) == kRoot && reg64(ctx, 5) == kRootName);
                GA2T_CHECK(reg64(ctx, 6) == kRootBaseName && reg64(ctx, 7) == 3u);
                GA2T_CHECK(upper64(ctx, 4) == 0x1234567800040000ull);
                GA2T_CHECK(upper64(ctx, 5) == 0x1234567800050000ull);
                GA2T_CHECK(upper64(ctx, 6) == 0x1234567800060000ull);
                GA2T_CHECK(upper64(ctx, 7) == 0x1234567800070000ull);
                if (!parentWarm)
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(kParent) == kParentName);
                    GA2T_CHECK(::ga2::load<uint32_t>(kParent + 4u) == kVtableUser);
                }
                if (!userWarm)
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(kUser) == kUserTypeName);
                    GA2T_CHECK(::ga2::load<uint32_t>(kUser + 4u) == kVtableUser);
                }
                GA2T_CHECK(::ga2::load<uint32_t>(kRoot) == kRootName);
                GA2T_CHECK(::ga2::load<uint32_t>(kRoot + 4u) == kVtableClass);
                GA2T_CHECK(::ga2::load<uint32_t>(kRoot + 8u) == kRootBaseName);
                GA2T_CHECK(::ga2::load<uint32_t>(kRoot + 12u) == 3u);
                if (!hierarchyWarm)
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(kHierarchy) == kHierarchyName);
                    GA2T_CHECK(::ga2::load<uint32_t>(kHierarchy + 4u) == kVtableClass);
                    GA2T_CHECK(::ga2::load<uint32_t>(kHierarchy + 8u) == kHierarchyBaseName);
                    GA2T_CHECK(::ga2::load<uint32_t>(kHierarchy + 12u) == 1u);
                }
                if (!hierarchyWarm && !nestedWarm)
                {
                    GA2T_CHECK(::ga2::load<uint32_t>(kNestedObject) == kData_Name_C06104);
                    GA2T_CHECK(::ga2::load<uint32_t>(kNestedObject + 4u) == kVtableUser);
                }
            }
        }
    }

    int runTaskBaseRttiInit()
    {
        installArena();
        const int before = counters().failures;
        PS2Runtime runtime;
        for (unsigned bits = 0; bits < 16; ++bits)
            runCase(runtime, false, bits & 1u, bits & 2u, bits & 4u, bits & 8u);
        runCase(runtime, true, false, false, false, false);
        return counters().failures - before;
    }
    GA2T_REGISTER(runTaskBaseRttiInit);
}
GA2_END_DISC_NS
