// Memory effects for the three standalone descending-clear leaves.
#include "ga2gen.h"
#include "test_support.h"
#include "ga2/abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u;

        void put32(uint32_t address, uint32_t value)
        {
            std::memcpy(mem(address), &value, sizeof(value));
        }

        uint32_t get32(uint32_t address)
        {
            uint32_t value;
            std::memcpy(&value, mem(address), sizeof(value));
            return value;
        }

        uint64_t reg64(const R5900Context &ctx, unsigned reg)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg]));
        }

        void set64(R5900Context &ctx, unsigned reg, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[reg], value);
        }

        uint64_t sx32(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void putFloat(uint32_t address, float value)
        {
            uint32_t bits;
            std::memcpy(&bits, &value, sizeof(bits));
            put32(address, bits);
        }

        R5900Context &enter(uint32_t pc)
        {
            R5900Context &ctx = installContext();
            ctx = R5900Context{};
            ctx.pc = pc;
            ctx.in_delay_slot = true;
            set64(ctx, 31u, 0x001fffc0u);
            return ctx;
        }

        void testC01744()
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t offset = 0x7a0u, initial = 0x21u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t offset = 0xe44u, initial = 0x26u;
#else
            constexpr uint32_t offset = 0xc58u, initial = 0x26u;
#endif
            const uint32_t start = kSelf + offset;
            put32(start + 4u, 0xdeadbeefu);
            for (uint32_t i = 0; i <= initial; ++i)
                put32(start - i * 4u, 0x12340000u + i);
            Game_ClearMapAttributeRecords_C01744(gptr<void>(kSelf));
            for (uint32_t i = 0; i <= initial; ++i)
                GA2T_CHECK(get32(start - i * 4u) == 0u);
            GA2T_CHECK(get32(start + 4u) == 0xdeadbeefu);
        }

        void testC01748()
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t offset = 0x7b0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t offset = 0xe54u;
#else
            constexpr uint32_t offset = 0xc68u;
#endif
            const uint32_t start = kSelf + offset;
            put32(start + 4u, 0xdeadbeefu);
            for (uint32_t i = 0; i < 4u; ++i)
                put32(start - i * 4u, 0x56780000u + i);
            Game_ClearMapAttributeTail_C01748(gptr<void>(kSelf));
            for (uint32_t i = 0; i < 4u; ++i)
                GA2T_CHECK(get32(start - i * 4u) == 0u);
            GA2T_CHECK(get32(start + 4u) == 0xdeadbeefu);
        }

        void testC03368()
        {
            installArena();
            ::ga2::g_env.ctx = nullptr;
            const uint32_t start = kSelf + 0x50u;
            put32(start + 4u, 0xdeadbeefu);
            for (uint32_t i = 0; i < 5u; ++i)
                put32(start - i * 0x14u, 0x9abc0000u + i);
            Game_ClearAdveffectRecords_C03368(gptr<void>(kSelf));
            for (uint32_t i = 0; i < 5u; ++i)
                GA2T_CHECK(get32(start - i * 0x14u) == 0u);
            GA2T_CHECK(get32(start + 4u) == 0xdeadbeefu);
        }

        void testC04482()
        {
            installArena();
            constexpr uint32_t object = 0x00150000u;
            constexpr uint64_t value = 0xfedcba9876543210ull;
            put32(object + 0x0cu, 0u);
            put32(object + 0x1cu, 0xdeadbeefu);
            R5900Context &ctx = enter(kAddr_Common_AsnSetMemory_C04482);
            set64(ctx, 4u, object);
            set64(ctx, 5u, value);
            GA2T_CHECK(Common_AsnSetMemory_C04482(::ga2::gptr<void>(object), value) == value);
            GA2T_CHECK(get32(object + 0x0cu) == 2u && get32(object + 0x1cu) == 0x76543210u);
            GA2T_CHECK(reg64(ctx, 3u) == 0u && reg64(ctx, 6u) == 2u && reg64(ctx, 2u) == value);
            GA2T_CHECK(ctx.branch_pc == kAddr_Common_AsnSetMemory_C04482 + 0x0cu);
            GA2T_CHECK(ctx.pc == 0x001fffc0u && !ctx.in_delay_slot);

            put32(object + 0x0cu, 2u);
            put32(object + 0x1cu, 0xabcdef01u);
            R5900Context &already = enter(kAddr_Common_AsnSetMemory_C04482);
            set64(already, 4u, object);
            set64(already, 5u, value);
            GA2T_CHECK(Common_AsnSetMemory_C04482(::ga2::gptr<void>(object), value) == UINT64_MAX);
            GA2T_CHECK(get32(object + 0x0cu) == 2u && get32(object + 0x1cu) == 0xabcdef01u);
            GA2T_CHECK(reg64(already, 3u) == 2u && reg64(already, 6u) == 2u && reg64(already, 2u) == UINT64_MAX);
            GA2T_CHECK(already.branch_pc == kAddr_Common_AsnSetMemory_C04482 + 0x0cu);
        }

        void testC04759()
        {
            installArena();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t base = 0x007fbaf0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t base = 0x00519630u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t base = 0x007fd770u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t base = 0x00527eb0u;
#else
            constexpr uint32_t base = 0x0051aab0u;
#endif
            constexpr uint32_t address = base + 0x1d90u;
            put32(address, 0x80000123u);
            R5900Context &ctx = enter(kAddr_Axl_SetPathUtilFlag_C04759);
            ctx.branch_pc = 0xabcdef01u;
            Axl_SetPathUtilFlag_C04759();
            GA2T_CHECK(get32(address) == 0x80000523u);
            GA2T_CHECK(reg64(ctx, 3u) == sx32(base));
            GA2T_CHECK(reg64(ctx, 2u) == sx32(0x80000523u));
            GA2T_CHECK(ctx.branch_pc == 0xabcdef01u && ctx.pc == 0x001fffc0u && !ctx.in_delay_slot);
        }

        void testC04988()
        {
            installArena();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t base = 0x002cf8c0u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t base = 0x002ebec0u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t base = 0x002d13c0u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t base = 0x002f9fc0u;
#else
            constexpr uint32_t base = 0x002ecf80u;
#endif
            put32(base + 4u, 0u);
            put32(base + 8u, 0u);
            R5900Context &ctx = enter(kAddr_Axl_InitSkinClump_C04988);
            set64(ctx, 4u, 0x87654321u);
            GA2T_CHECK(Axl_InitSkinClump_C04988(0x87654321u) == 0u);
            GA2T_CHECK(get32(base + 4u) == 0x87654321u && get32(base + 8u) == 1u);
            GA2T_CHECK(reg64(ctx, 3u) == sx32(base) && reg64(ctx, 5u) == 1u && reg64(ctx, 2u) == 0u);
            GA2T_CHECK(ctx.branch_pc == kAddr_Axl_InitSkinClump_C04988 + 0x14u);
            GA2T_CHECK(ctx.pc == 0x001fffc0u && !ctx.in_delay_slot);
        }

        void testC02353()
        {
            installArena();
            constexpr uint32_t root = 0x00160000u, table = 0x00161000u, record = 0x00162000u;
            constexpr uint32_t matrix = 0x00163000u, output = 0x00164000u;
            put32(root + 4u, table);
            put32(table, record);
            put32(record + 8u, matrix);
            put32(record + 0x8cu, 1u);
            putFloat(matrix + 0x90u, 1.f); putFloat(matrix + 0x94u, 0.f); putFloat(matrix + 0x98u, 0.f); putFloat(matrix + 0x9cu, 0.f);
            putFloat(matrix + 0xa0u, 0.f); putFloat(matrix + 0xa4u, 1.f); putFloat(matrix + 0xa8u, 0.f); putFloat(matrix + 0xacu, 0.f);
            putFloat(matrix + 0xb0u, 0.f); putFloat(matrix + 0xb4u, 0.f); putFloat(matrix + 0xb8u, 1.f); putFloat(matrix + 0xbcu, 0.f);
            putFloat(matrix + 0xc0u, 0.f); putFloat(matrix + 0xc4u, 0.f); putFloat(matrix + 0xc8u, 0.f); putFloat(matrix + 0xccu, 1.f);
            putFloat(record + 0xd0u, 2.f); putFloat(record + 0xd4u, 3.f); putFloat(record + 0xd8u, 4.f); putFloat(record + 0xdcu, 1.f);
            R5900Context &ctx = enter(kAddr_Game_TransformCollisionToRescache_C02353);
            set64(ctx, 4u, root); set64(ctx, 5u, output); set64(ctx, 6u, 0u);
            GA2T_CHECK(Game_TransformCollisionToRescache_C02353(::ga2::gptr<void>(root), ::ga2::gptr<void>(output), 0) == 0u);
            GA2T_CHECK(get32(output) == 0x40000000u && get32(output + 4u) == 0x40400000u);
            GA2T_CHECK(get32(output + 8u) == 0x40800000u && get32(output + 12u) == 0x3f800000u);
            GA2T_CHECK(reg64(ctx, 2u) == 0u && reg64(ctx, 3u) == sx32(record + 0xd0u));
            GA2T_CHECK(reg64(ctx, 7u) == sx32(record));
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(ctx.branch_pc == 0x00190634u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(ctx.branch_pc == 0x0019dcfcu);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(ctx.branch_pc == 0x001920d4u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(ctx.branch_pc == 0x001a319cu);
#else
            GA2T_CHECK(ctx.branch_pc == 0x0019e884u);
#endif
            GA2T_CHECK(ctx.pc == 0x001fffc0u && !ctx.in_delay_slot);

            R5900Context &empty = enter(kAddr_Game_TransformCollisionToRescache_C02353);
            set64(empty, 4u, root); set64(empty, 5u, output); set64(empty, 6u, UINT64_MAX);
            GA2T_CHECK(Game_TransformCollisionToRescache_C02353(::ga2::gptr<void>(root), ::ga2::gptr<void>(output), -1) == UINT64_MAX);
            GA2T_CHECK(reg64(empty, 2u) == UINT64_MAX && empty.pc == 0x001fffc0u);
#if GA2_DISC_IS(ZETTAI)
            GA2T_CHECK(empty.branch_pc == 0x00190648u);
#elif GA2_DISC_IS(MUGEN_1)
            GA2T_CHECK(empty.branch_pc == 0x0019dd10u);
#elif GA2_DISC_IS(MUGEN_2)
            GA2T_CHECK(empty.branch_pc == 0x001920e8u);
#elif GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(empty.branch_pc == 0x001a31b0u);
#else
            GA2T_CHECK(empty.branch_pc == 0x0019e898u);
#endif
        }
    }

    int runCallG5()
    {
        const int before = counters().failures;
        testC01744();
        testC01748();
        testC03368();
        testC04482();
        testC04759();
        testC04988();
        testC02353();
        return counters().failures - before;
    }
    GA2T_REGISTER(runCallG5);
}
GA2_END_DISC_NS
