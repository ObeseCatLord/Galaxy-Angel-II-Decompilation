#include "ga2gen.h"
#include "test_support.h"
#include "ga2/abi.h"
#include "ga2/data_addr_wave_t3.h"
#include "ga2/data_addr_n5_c.h"

#include <bit>
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t kBase = 0x00900000u, kInner = 0x00910000u, kDst = 0x00920000u;
        constexpr uint32_t kSp = 0x001fc000u, kRa = 0x001fffc0u;
        uint64_t reg(const R5900Context &c, unsigned n) { return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[n])); }
        void set(R5900Context &c, unsigned n, uint64_t v) { ::ga2::abi::setScalarReg(c.r[n], v); }
        uint32_t read32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void write32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        R5900Context &enter(uint32_t pc)
        {
            auto &c = installContext(); c = R5900Context{}; c.pc = pc; c.branch_pc = 0x12345678u;
            set(c, 29, kSp); set(c, 31, kRa); set(c, 16, 0x8877665544332211ull);
            return c;
        }
        constexpr uint32_t gameRoot()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return GA2_DISC_IS(MUGEN_2) ? 0x002ce58cu : 0x002cca6cu;
#elif GA2_DISC_IS(MUGEN_1)
            return 0x002e8fbcu;
#elif GA2_DISC_IS(EIGOU_1)
            return 0x002f7070u;
#else
            return 0x002ea06cu;
#endif
        }
        constexpr uint32_t childOffset()
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            return 0x80cu;
#elif GA2_DISC_IS(EIGOU_1)
            return 0xeb0u;
#else
            return 0xcc4u;
#endif
        }

        void testC02887()
        {
            installArena();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t global = 0x002b68f4u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global = 0x002d2df4u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t global = 0x002b83f4u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global = 0x002e0e74u;
#else
            constexpr uint32_t global = 0x002d3e74u;
#endif
            write32(global, kDst);
            for (uint32_t off : {0u, 4u, 8u, 0xcu, 0x10u}) write32(kDst + off, 0xdead0000u + off);
            auto &c = enter(kAddr_Game_InitGlobalFade_C02887);
            // The native's u64 return is copied back into guest r2 by the call-in thunk.
            GA2T_CHECK(Game_InitGlobalFade_C02887() == 0u);
            GA2T_CHECK(read32(kDst) == 0u && read32(kDst + 4u) == 0u);
            GA2T_CHECK(read32(kDst + 8u) == 0x80000000u && read32(kDst + 0xcu) == 0x3f000000u);
            GA2T_CHECK(read32(kDst + 0x10u) == 0u);
            GA2T_CHECK(reg(c, 1) == 0x3f000000u && reg(c, 2) == 0u);
            GA2T_CHECK(c.f[0] == 0.5f && uint32_t(reg(c, 29)) == kSp && reg(c, 31) == kRa);
            GA2T_CHECK(c.branch_pc == kAddr_Game_InitGlobalFade_C02887 + 0x20u);
        }

        void testFloatWrappers()
        {
            constexpr uint32_t values[] = {0x00000000u, 0x3f000000u, 0xbf000000u, 0x3e800000u};
            for (uint32_t bits : values)
            {
                installArena();
                write32(kBase, kInner); write32(kInner + 8u, kDst + 0x100u); write32(kDst + 0x104u, bits);
                write32(gameRoot(), kDst + 0x400u); write32(kDst + 0x400u + childOffset(), kDst + 0x800u);
                write32(kDst + 0x890u, 0xdead0000u); write32(kDst + 0x894u, 0xbeef0000u); write32(kDst + 0x898u, 0xcafe0000u);
                auto &c = enter(kAddr_Game_SetChildFloat90StartFromTable_C02870);
                set(c, 4, kBase);
                GA2T_CHECK(Game_SetChildFloat90StartFromTable_C02870(gptr<uint32_t>(kBase)) == 0u);
                GA2T_CHECK(read32(kDst + 0x890u) == bits && read32(kDst + 0x898u) == 1u && read32(kDst + 0x894u) == 0u);
                GA2T_CHECK(std::bit_cast<uint32_t>(c.f[0]) == bits && std::bit_cast<uint32_t>(c.f[12]) == bits);
                GA2T_CHECK(uint32_t(reg(c, 4)) == kDst + 0x860u && reg(c, 2) == 0u);
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && reg(c, 16) == 0x8877665544332211ull);
                GA2T_CHECK(c.branch_pc == kAddr_Game_SetChildFloat90StartFromTable_C02870 + 0x34u);

                installArena();
                write32(kBase, kInner); write32(kInner + 8u, kDst + 0x100u); write32(kDst + 0x104u, bits);
                write32(gameRoot(), kDst + 0x400u); write32(kDst + 0x400u + childOffset(), kDst + 0x800u);
                auto &d = enter(kAddr_Game_SetChildFloat90And94FromTable_C02871);
                set(d, 4, kBase);
                GA2T_CHECK(Game_SetChildFloat90And94FromTable_C02871(gptr<uint32_t>(kBase)) == 0u);
                GA2T_CHECK(read32(kDst + 0x890u) == bits && read32(kDst + 0x898u) == 0u && read32(kDst + 0x894u) == bits);
                GA2T_CHECK(std::bit_cast<uint32_t>(d.f[0]) == bits && std::bit_cast<uint32_t>(d.f[12]) == bits);
                GA2T_CHECK(uint32_t(reg(d, 4)) == kDst + 0x860u && reg(d, 2) == 0u);
                GA2T_CHECK(uint32_t(reg(d, 29)) == kSp && reg(d, 16) == 0x8877665544332211ull);
                GA2T_CHECK(d.branch_pc == kAddr_Game_SetChildFloat90And94FromTable_C02871 + 0x34u);
            }
        }

        void testC02845()
        {
            installArena();
            write32(kBase, kInner); write32(kInner + 8u, kDst + 0x100u); write32(kDst + 0x100u, 0x00f90000u);
            write32(gameRoot(), kDst + 0x400u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t member = 0x44cu;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t member = 0x4f4u;
#else
            constexpr uint32_t member = 0x454u;
#endif
            auto &c = enter(kAddr_Game_StoreIndexedByteInGame_C02845);
            set(c, 4, kBase);
            GA2T_CHECK(Game_StoreIndexedByteInGame_C02845(gptr<void>(kBase)) == 0u);
            GA2T_CHECK(read32(kDst + 0x400u + member) == 0xfffffff9u);
            GA2T_CHECK(reg(c, 2) == 0u && reg(c, 5) == 0xfffffffffffffff9ull);
            GA2T_CHECK(reg(c, 16) == 0x8877665544332211ull && uint32_t(reg(c, 29)) == kSp);
            GA2T_CHECK(c.branch_pc == kAddr_Game_StoreIndexedByteInGame_C02845 + 0x34u);
        }

        void testC02926()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            for (uint32_t flag : {0u, 0x80000000u})
            {
                installArena();
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t maskOff = 0xd90u;
#else
                constexpr uint32_t maskOff = 0xba4u;
#endif
                write32(gameRoot(), kDst + 0x400u); write32(kDst + 0x400u + maskOff, flag);
                write32(kBase, kInner); write32(kInner + 0x10u, 0xdeadbeefu);
                auto &c = enter(kAddr_Game_ClearStreamWhenAnyGameMask_C02926);
                set(c, 4, kBase);
                const uint64_t result = Game_ClearStreamWhenAnyGameMask_C02926(gptr<void>(kBase));
                // The instruction after the call returns one.
                GA2T_CHECK(result == (flag ? 1u : 0u));
                GA2T_CHECK(read32(kInner + 0x10u) == (flag ? 0u : 0xdeadbeefu));
                GA2T_CHECK(uint32_t(reg(c, 4)) == kBase && reg(c, 5) == 0u && reg(c, 2) == result);
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && reg(c, 16) == 0x8877665544332211ull);
                GA2T_CHECK(c.branch_pc == kAddr_Game_ClearStreamWhenAnyGameMask_C02926 + 0x40u);
            }
#endif
        }

        void testC02840()
        {
            constexpr uint32_t listOffset = GA2_DISC_IS(EIGOU_1) ? 0xc6cu :
                (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)) ? 0x660u : 0xb00u;
            for (uint32_t scenario = 0; scenario < 6u; ++scenario)
            {
                installArena();
                constexpr uint32_t gameRootAddr = gameRoot();
                constexpr uint32_t table = kDst + 0x800u;
                constexpr uint32_t game = kDst + 0x400u;
                constexpr uint32_t list = kDst + 0x2000u;
                constexpr uint32_t node0 = kBase + 0x1000u, node1 = kBase + 0x1100u, node2 = kBase + 0x1200u;
                write32(kBase, kInner); write32(kInner + 0x10u, 0xdeadbeefu);
                write32(gameRootAddr, game); write32(game + listOffset, list); write32(list + 0x10u, 0u);
                write32(kData_FindTablePtr, table);
                for (uint32_t j = 0; j < 3u; ++j)
                {
                    write32(table + 0x10u + j * 0x38u + 4u, 0x00550000u + j);
                    write32(table + 0x10u + j * 0x38u + 0xcu, 0x100u + j);
                }
                uint32_t count = 0u;
                if (scenario == 1u) count = 1u;
                if (scenario == 2u || scenario == 3u || scenario == 4u) count = 2u;
                if (scenario == 5u) count = 3u;
                const uint32_t nodes[] = {node0, node1, node2};
                const uint32_t keys0[] = {0x101u, 0x100u, 0x100u, 0x100u, 0x100u, 0x003u};
                const uint32_t keys1[] = {0u, 0x102u, 0x101u, 0x101u, 0x201u, 0x004u};
                const uint32_t keys2[] = {0u, 0u, 0u, 0u, 0u, 0x005u};
                const uint32_t keys[] = {keys0[scenario], keys1[scenario], keys2[scenario]};
                if (count != 0u) write32(list + 0x10u, node0);
                for (uint32_t j = 0; j < count; ++j)
                {
                    write32(nodes[j], j + 1u < count ? nodes[j + 1u] : 0u);
                    write32(nodes[j] + 0x90u, keys[j]);
                }
                if (scenario == 3u) write32(table + 0x14u, 0u); // First match returns zero; second node succeeds.
                if (scenario == 4u) write32(table + 0x14u, 0u); // Matching first entry is false; second misses.
                if (scenario == 5u)
                {
                    write32(table + 0x14u, 0u);
                    write32(table + 0x10u + 2u * 0x38u + 4u, 0u);
                }
                const bool expected = scenario == 1u || scenario == 2u || scenario == 3u;
                auto &c = enter(kAddr_Game_ClearStreamWhenKeyFound_C02840);
                set(c, 4, kBase);
                const uint64_t result = Game_ClearStreamWhenKeyFound_C02840(gptr<void>(kBase));
                GA2T_CHECK(result == (expected ? 1u : 0u));
                GA2T_CHECK(reg(c, 2) == result && uint32_t(reg(c, 4)) == kBase && reg(c, 5) == 0u);
                GA2T_CHECK(read32(kInner + 0x10u) == (expected ? 0u : 0xdeadbeefu));
                GA2T_CHECK(uint32_t(reg(c, 29)) == kSp && reg(c, 31) == kRa);
                GA2T_CHECK(c.branch_pc == kAddr_Game_ClearStreamWhenKeyFound_C02840 + 0x40u);
            }
        }
    }

    int runCallJ5()
    {
        const int before = counters().failures;
        testC02887(); testFloatWrappers(); testC02845(); testC02926(); testC02840();
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallJ5);
}
GA2_END_DISC_NS
