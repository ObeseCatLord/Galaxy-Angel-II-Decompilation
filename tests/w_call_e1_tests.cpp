// Synthetic tests for the direct tail-call wrappers in the E1 slice.
#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kParent = 0x00a00000u;
        constexpr uint32_t kObject = 0x00a01000u;
        constexpr uint32_t kOther = 0x00a02000u;
        constexpr uint32_t kEntries = 0x00a03000u;
        constexpr uint32_t kRecord = 0x00a04000u;

        void put32(uint32_t addr, uint32_t value) { std::memcpy(mem(addr), &value, sizeof(value)); }
        uint32_t get32(uint32_t addr) { uint32_t value; std::memcpy(&value, mem(addr), sizeof(value)); return value; }
        void putFloat(uint32_t addr, float value) { std::memcpy(mem(addr), &value, sizeof(value)); }
        uint64_t low64(__m128i value) { return static_cast<uint64_t>(_mm_cvtsi128_si64(value)); }
        void setReg(R5900Context &ctx, unsigned reg, uint64_t value) { ::ga2::abi::setScalarReg(ctx.r[reg], value); }

        R5900Context &entryContext(uint32_t entry)
        {
            auto &ctx = installContext();
            setReg(ctx, 29u, 0x01fc0000u);
            setReg(ctx, 31u, 0x00123450u);
            ctx.pc = entry;
            return ctx;
        }

        void testWord18()
        {
            put32(kParent + 4u, kObject);
            put32(kObject + 0x18u, 0x87654321u);
            auto &ctx = entryContext(kAddr_Game_CallWord18_C04022);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Game_CallWord18_C04022(gptr<void>(kParent)) == 0x87654321u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetWord18);
            GA2T_CHECK(low64(ctx.r[2]) == 0xffffffff87654321ull);
            GA2T_CHECK(ctx.pc == 0x00123450u);
            GA2T_CHECK(low64(ctx.r[29]) == 0x01fc0000u);
        }

        void testListNextOrNull()
        {
            put32(kParent + 4u, kObject);
            const uint32_t slot = kOther;
            put32(slot, kObject + 0x10u);
            auto &ctx = entryContext(kAddr_Common_CallListNextOrNull_C04025);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Common_CallListNextOrNull_C04025(gptr<void>(kParent), gptr<gptr<void>>(slot)).addr == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_ListNextOrNull + 0x0cu);
            GA2T_CHECK(low64(ctx.r[2]) == 0u);
            GA2T_CHECK(low64(ctx.r[4]) == 0u);
            put32(slot, kRecord);
            ctx.pc = kAddr_Common_CallListNextOrNull_C04025;
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Common_CallListNextOrNull_C04025(gptr<void>(kParent), gptr<gptr<void>>(slot)).addr == kRecord);
            GA2T_CHECK(low64(ctx.r[2]) == kRecord);
            GA2T_CHECK(low64(ctx.r[4]) == (static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kRecord))) ^
                                                   static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(kObject + 0x10u)))));
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_ListNextOrNull + 0x0cu);
        }

        void testXorWrapper()
        {
            put32(kParent + 4u, 0x20u);
            put32(kOther + 4u, 0x30u);
            auto &ctx = entryContext(kAddr_Unknown_CallXorWordOffset_C04026);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Unknown_CallXorWordOffset_C04026(gptr<void>(kParent), gptr<void>(kOther)) == 0);
            GA2T_CHECK(low64(ctx.r[2]) == 0u && low64(ctx.r[4]) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Unknown_XorWordOffset_C04534 + 0x0cu);
            ctx.pc = kAddr_Unknown_CallXorWordOffset_C04026;
            setReg(ctx, 4u, kParent);
            put32(kOther + 4u, 0x31u);
            GA2T_CHECK(Unknown_CallXorWordOffset_C04026(gptr<void>(kParent), gptr<void>(kOther)) == 0x31);
            GA2T_CHECK(low64(ctx.r[2]) == 0x31u);
            GA2T_CHECK(low64(ctx.r[4]) == (0x31u ^ 0x30u));
            GA2T_CHECK(ctx.branch_pc == kAddr_Unknown_XorWordOffset_C04534 + 0x0cu);
        }

        void testParticleVfn()
        {
            put32(kParent + 0x20u, kObject);
            putFloat(kObject + 0x24u, -1.0f);
            auto &ctx = entryContext(kAddr_AdvMode_CParticleEffect_vfn_5_C03514);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(AdvMode_CParticleEffect_vfn_5_C03514(gptr<void>(kParent)) == 1u);
            GA2T_CHECK(ctx.branch_pc == kAddr_C03527 + 0x0cu);
            GA2T_CHECK(ctx.pc == 0x00123450u);
            GA2T_CHECK(low64(ctx.r[2]) == 1u);
        }

        void testLodVfn6()
        {
            put32(kParent + 4u, kObject);
            put32(kObject + 0x50u, 0u);
            put32(kObject + 0x44u, kEntries);
            put32(kEntries, kRecord);
            put32(kRecord + 8u, 0x89abcdefu);
            auto &ctx = entryContext(kAddr_CLODModel_vfn_6_C06385);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(CLODModel_vfn_6_C06385(gptr<void>(kParent)) == static_cast<int32_t>(0x89abcdefu));
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_C00406 + 0x14u);
            GA2T_CHECK(low64(ctx.r[2]) == 0xffffffff89abcdefull);
            GA2T_CHECK(ctx.pc == 0x00123450u);
        }

        void testLodVfn7()
        {
            put32(kParent + 4u, kObject);
            put32(kObject + 0x100u, 1u);
            auto &ctx = entryContext(kAddr_CLODModel_vfn_7_C06386);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(CLODModel_vfn_7_C06386(gptr<void>(kParent)) == 1u);
            put32(kObject + 0x100u, 0u);
            ctx.pc = kAddr_CLODModel_vfn_7_C06386;
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(CLODModel_vfn_7_C06386(gptr<void>(kParent)) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_IsWord100One_C00407 + 8u);
            GA2T_CHECK(low64(ctx.r[2]) == 0u && ctx.pc == 0x00123450u);
        }

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        void testBit1Wrapper()
        {
            put32(kParent + 0x10u, kObject);
            put32(kObject, 2u);
            auto &ctx = entryContext(kAddr_Game_CallGetBit1OfWord0_C07205);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Game_CallGetBit1OfWord0_C07205(gptr<void>(kParent)) == 1u);
            put32(kObject, 4u);
            ctx.pc = kAddr_Game_CallGetBit1OfWord0_C07205;
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Game_CallGetBit1OfWord0_C07205(gptr<void>(kParent)) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetBit1OfWord0 + 8u);
            GA2T_CHECK(low64(ctx.r[2]) == 0u && ctx.pc == 0x00123450u);
        }
#endif

        void testGridWrapper()
        {
            constexpr uint32_t self = 0x00c00000u, columns = 0x00c01000u, cells = 0x00c02000u;
            constexpr uint32_t heads = 0x00c10000u, nodes = 0x00c20000u, payload = 0x00c40000u;
            constexpr uint32_t pointA = 0x00c50000u, pointB = 0x00c50020u, out = 0x00c50040u;
#if GA2_FAMILY_IS(A)
            constexpr uint32_t colOff = 0x14u;
#else
            constexpr uint32_t colOff = 0x1cu;
#endif
            installArena();
            put32(kParent + 0x510u, 0u);
            put32(kParent + 0x520u, 0u);
            put32(kParent + 0x5c0u, 0u);
            put32(kParent + (GA2_DISC_IS(EIGOU_1) ? 0x5c0u : (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x520u : 0x510u)), self);
            put32(self + 4u, 16u); put32(self + 8u, 24u);
            put32(self + 0x0cu, 16u); put32(self + 0x10u, 24u);
            put32(self + colOff, columns);
            for (uint32_t x = 0; x < 32; ++x)
            {
                put32(columns + x * 4u, cells + x * 0x200u);
                for (uint32_t y = 0; y < 32; ++y)
                {
                    const uint32_t head = heads + (x * 32u + y) * 0x10u;
                    const uint32_t cell = cells + x * 0x200u + y * 8u;
                    put32(cell + 4u, head);
                    put32(head, head);
                }
            }
            const uint32_t hitHead = heads + (2u * 32u + 2u) * 0x10u;
            const uint32_t hitNode = nodes + (2u * 32u + 2u) * 0x100u;
            const uint32_t hitCell = cells + 2u * 0x200u + 2u * 8u;
            put32(hitCell + 4u, hitHead);
            put32(hitHead, hitNode); put32(hitNode, hitHead); put32(hitNode + 8u, payload);
            putFloat(payload, 0); putFloat(payload + 8u, 0); putFloat(payload + 0x10u, 100);
            putFloat(payload + 0x18u, 0); putFloat(payload + 0x20u, 0); putFloat(payload + 0x28u, 100);
            put32(payload + 0x3cu, 7u);
            putFloat(pointA, 10000); putFloat(pointA + 4u, 11); putFloat(pointA + 8u, 10000); putFloat(pointA + 12u, 12);
            putFloat(pointB, 18000); putFloat(pointB + 4u, 21); putFloat(pointB + 8u, 18000); putFloat(pointB + 12u, 22);
            putFloat(out, -1); putFloat(out + 4u, -2); putFloat(out + 8u, -3); putFloat(out + 12u, -4);

            auto &ctx = entryContext(kAddr_Game_CallResolveGridTransition_C01700);
            setReg(ctx, 4u, kParent); setReg(ctx, 5u, out); setReg(ctx, 6u, pointA); setReg(ctx, 7u, pointB);
            GA2T_CHECK(Game_CallResolveGridTransition_C01700(gptr<void>(kParent), gptr<float>(out),
                      gptr<float>(pointA), gptr<float>(pointB)) == 0u);
            uint32_t got; std::memcpy(&got, mem(out), sizeof(got));
            GA2T_CHECK(got == 0x468ca000u);
        }

        void testSelectedRecordVisibility()
        {
#if GA2_FAMILY_IS(C)
            constexpr uint32_t childOff = 0x1b0u, indexOff = 0x254u, tableOff = 0x158u;
#elif GA2_DISC_IS(EIGOU_2)
            constexpr uint32_t childOff = 0x1e8u, indexOff = 0x1f4u, tableOff = 0x128u;
#elif GA2_FAMILY_IS(B)
            constexpr uint32_t childOff = 0x1e4u, indexOff = 0x1f4u, tableOff = 0x128u;
#else
            constexpr uint32_t childOff = 0x148u, indexOff = 0x1f0u, tableOff = 0x124u;
#endif
            constexpr uint32_t child = 0x00a05000u, manager = 0x00a06000u;
            constexpr uint32_t record = 0x00a07000u, index = 3u;
            const uint32_t entry = kAddr_Game_CallSelectedRecordVisibility_C01377;

            put32(kParent + childOff, child);
            put32(child + indexOff, index);
            put32(child + 0x48u, manager);
            put32(child + tableOff + index * 4u, 0u);
            auto &ctx = entryContext(entry);
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Game_CallSelectedRecordVisibility_C01377(gptr<void>(kParent)) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_TestVisibleOfSelectedRecord + 0x3cu);
            GA2T_CHECK(low64(ctx.r[2]) == 0u && low64(ctx.r[3]) == child + index * 4u);
            GA2T_CHECK(low64(ctx.r[4]) == 0u && low64(ctx.r[5]) == 0u);
            GA2T_CHECK(low64(ctx.r[6]) == child && low64(ctx.r[29]) == 0x01fc0000u);
            GA2T_CHECK(ctx.pc == 0x00123450u);

            put32(child + tableOff + index * 4u, record);
            put32(record + 0x10u, 0x20000000u);
            ctx.pc = entry;
            setReg(ctx, 4u, kParent);
            GA2T_CHECK(Game_CallSelectedRecordVisibility_C01377(gptr<void>(kParent)) == 1u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Cg_TestVisible);
            GA2T_CHECK(low64(ctx.r[2]) == 1u && low64(ctx.r[3]) == 0x20000000u);
            GA2T_CHECK(low64(ctx.r[4]) == manager && low64(ctx.r[5]) == record);
            GA2T_CHECK(low64(ctx.r[6]) == child && ctx.pc == 0x00123450u);
        }
    }

    int runWCallE1Tests()
    {
        installArena();
        const int before = counters().failures;
        testWord18(); testListNextOrNull(); testXorWrapper(); testParticleVfn();
        testLodVfn6(); testLodVfn7(); testGridWrapper(); testSelectedRecordVisibility();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        testBit1Wrapper();
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runWCallE1Tests);
}
GA2_END_DISC_NS
