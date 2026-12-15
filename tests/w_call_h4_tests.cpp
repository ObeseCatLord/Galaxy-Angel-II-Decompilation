#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"

#include "test_support.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::gptr;

    namespace
    {
        struct RuntimelessScope
        {
            PS2Runtime *previous = ::ga2::g_env.runtime;
            RuntimelessScope() { ::ga2::g_env.runtime = nullptr; }
            ~RuntimelessScope() { ::ga2::g_env.runtime = previous; }
        };

        constexpr uint32_t self = 0x00900000u;
        constexpr uint32_t src = 0x00a00000u;
        constexpr uint32_t grid = 0x00a10000u;
        constexpr uint32_t manager = 0x00b00000u;
        constexpr uint32_t blend = 0x00c00000u;
        constexpr uint32_t stack = 0x01fe0000u;
        constexpr uint32_t ra = 0x00100300u;

        void put32(uint32_t address, uint32_t value)
        {
            ::ga2::store<uint32_t>(address, value);
        }

        uint64_t reg(const R5900Context &ctx, unsigned r)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[r]));
        }

        void set(R5900Context &ctx, unsigned r, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[r], static_cast<int64_t>(value));
        }

        uint64_t sx(uint32_t value)
        {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        }

        void enter(R5900Context &ctx, uint32_t pc)
        {
            ctx.pc = pc;
            ctx.branch_pc = 0x1fffc0u;
            ctx.in_delay_slot = true;
        }

        void testSpatialCellTail()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t gridOffset = 0x510u;
            constexpr uint32_t tableOffset = 0x24u;
#else
            constexpr uint32_t gridOffset = GA2_DISC_IS(EIGOU_1) ? 0x5c0u : 0x520u;
            constexpr uint32_t tableOffset = 0x2cu;
#endif
            constexpr uint32_t columns = 0x00a20000u;
            constexpr uint32_t column = 0x00a21000u;
            put32(self + gridOffset, grid);
            put32(grid + 4u, 16u);
            put32(grid + 8u, 16u);
            put32(grid + tableOffset, columns);
            put32(columns + 4u, column);
            put32(column + 4u, 0x87654321u);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = 0.0f;
            ctx.f[13] = 0.0f;
            enter(ctx, kAddr_Game_GetMapAttributeCell_C01702);
            const int32_t result = Game_GetMapAttributeCell_C01702(gptr<void>(self), 3.0f, -4.0f);
            GA2T_CHECK(result == static_cast<int32_t>(0x87654321u));
            GA2T_CHECK(reg(ctx, 2u) == sx(0x87654321u));
            GA2T_CHECK(ctx.pc == ra && ctx.branch_pc == kAddr_Game_GetSpatialCellValue_C01773 + 0xccu);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == ra && !ctx.in_delay_slot);

            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            ctx.f[12] = -100000.0f;
            ctx.f[13] = 0.0f;
            enter(ctx, kAddr_Game_GetMapAttributeCell_C01702);
            GA2T_CHECK(Game_GetMapAttributeCell_C01702(gptr<void>(self), 0.0f, 0.0f) == 0);
            GA2T_CHECK(reg(ctx, 2u) == 0u && ctx.pc == ra);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_GetSpatialCellValue_C01773 + 0xacu);
        }

        void testModelCopyCall()
        {
            auto &ctx = installContext();
            put32(self + 4u, src);
            put32(manager + 4u, manager);
            for (uint32_t off = 0; off < 0x10u; off += 4u)
                put32(src + 0x70u + off, 0x3f000001u + off);
            for (uint32_t off : {0x64u, 0x68u, 0xd0u})
                put32(src + off, 0xa5000000u + off);
            for (uint32_t off = 0; off < 0x10u; off += 4u)
                put32(src + 0x80u + off, 0xbf000001u + off);
            ctx = R5900Context{};
            set(ctx, 4u, manager);
            set(ctx, 5u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_CopyMapAttributeModel_C01781);
            Game_CopyMapAttributeModel_C01781(gptr<void>(manager), gptr<const void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(manager + 0x70u) == 0x3f000001u);
            GA2T_CHECK(::ga2::load<uint32_t>(manager + 0xd0u) == 0xa50000d0u);
            GA2T_CHECK(::ga2::load<uint32_t>(manager + 0x8cu) == 0xbf00000du);
            GA2T_CHECK(reg(ctx, 2u) == sx(0xa50000d0u));
            GA2T_CHECK(reg(ctx, 3u) == sx(src + 0x70u) && reg(ctx, 6u) == sx(src + 0x80u));
            GA2T_CHECK(reg(ctx, 29u) == stack && ctx.pc == ra);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_CopyMapAttributeModel_C01781 + 0x18u);
        }

        void testCurrentRecordStore()
        {
            auto &ctx = installContext();
            constexpr uint32_t entries = 0x00a30000u;
            constexpr uint32_t records = 0x00a31000u;
            constexpr uint32_t entry = 0x00a32000u;
            constexpr uint32_t record = 0x00a33000u;
            put32(self + 4u, manager);
            put32(manager + 0x44u, entries);
            put32(manager + 0x24u, records);
            put32(manager + 0x50u, 1u);
            put32(entries + 4u, entry);
            put32(entry, 0u);
            put32(records, record);
            put32(record + 4u, 0xdeadbeefu);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 16u, 0x1122334455667788ull);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_SaveCurrentRecordWord4_C01785);
            Game_SaveCurrentRecordWord4_C01785(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x1cu) == 0xdeadbeefu);
            GA2T_CHECK(reg(ctx, 2u) == sx(0xdeadbeefu));
            GA2T_CHECK(reg(ctx, 3u) == entries + 4u && reg(ctx, 4u) == entry);
            GA2T_CHECK(reg(ctx, 5u) == record && reg(ctx, 6u) == sx(0xdeadbeefu));
            GA2T_CHECK(reg(ctx, 16u) == 0x1122334455667788ull);
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == ra && ctx.pc == ra);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_SaveCurrentRecordWord4_C01785 + 0x24u);

            put32(records, 0u);
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_SaveCurrentRecordWord4_C01785);
            Game_SaveCurrentRecordWord4_C01785(gptr<void>(self));
            GA2T_CHECK(::ga2::load<uint32_t>(self + 0x1cu) == 0u && reg(ctx, 2u) == 0u);
            GA2T_CHECK(reg(ctx, 5u) == 0u && reg(ctx, 6u) == 0u);
            GA2T_CHECK(reg(ctx, 29u) == stack && ctx.pc == ra);
        }

        void testSingleWordCall()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t offset = 0x650u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t offset = 0x790u;
#else
            constexpr uint32_t offset = 0x6b0u;
#endif
            ctx = R5900Context{};
            set(ctx, 4u, self);
            set(ctx, 5u, 0x89abcdefu);
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_SetModelColumnWord_C02137);
            Game_SetModelColumnWord_C02137(gptr<void>(self), 0x12345678u);
            GA2T_CHECK(::ga2::load<uint32_t>(self + offset + 0x60u) == 0x89abcdefu);
            GA2T_CHECK(reg(ctx, 4u) == sx(self + offset) && reg(ctx, 5u) == 0x89abcdefu);
            GA2T_CHECK(reg(ctx, 29u) == stack && ctx.pc == ra);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_SetModelColumnWord_C02137 + 0x14u);
        }

        void testSceneBlend()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t blendAddress = 0x2b68f4u;
            constexpr uint32_t valueOffset = 0x40u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t blendAddress = 0x2d2df4u;
            constexpr uint32_t valueOffset = 0x40u;
#elif GA2_DISC_IS(MUGEN_2)
            constexpr uint32_t blendAddress = 0x2b83f4u;
            constexpr uint32_t valueOffset = 0x40u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t blendAddress = 0x2e0e74u;
            constexpr uint32_t valueOffset = 0x4cu;
#else
            constexpr uint32_t blendAddress = 0x2d3e74u;
            constexpr uint32_t valueOffset = 0x3cu;
#endif
            put32(blendAddress, blend);
            constexpr uint32_t oldModes[] = {0u, 1u, 2u, 7u};
            constexpr float oldWeights[] = {0.0f, 0.25f, 0.75f, 0.0f};
            for (unsigned i = 0; i < 4u; ++i) {
                put32(blend, oldModes[i]);
                put32(blend + 4u, 0u);
                put32(blend + 0x0cu, std::bit_cast<uint32_t>(1.0f));
                put32(blend + 0x10u, std::bit_cast<uint32_t>(0.75f));
                put32(self, 0x21u);
                ctx = R5900Context{};
                set(ctx, 4u, self);
                set(ctx, 5u, 0x76543210u);
                set(ctx, 29u, stack);
                set(ctx, 31u, ra);
                enter(ctx, kAddr_Game_SetSceneBlend_C01226);
                Game_SetSceneBlend_C01226(gptr<void>(self), 0x11111111u);
                const float want = oldWeights[i] * 0.5f;
                GA2T_CHECK(::ga2::load<uint32_t>(self + valueOffset) == 0x76543210u);
                GA2T_CHECK(::ga2::load<uint32_t>(self) == 0x31u);
                GA2T_CHECK(::ga2::load<uint32_t>(blend) == 2u && ::ga2::load<uint32_t>(blend + 4u) == 1u);
                GA2T_CHECK(::ga2::load<uint32_t>(blend + 8u) == 0x80000000u);
                GA2T_CHECK(::ga2::load<uint32_t>(blend + 0x0cu) == std::bit_cast<uint32_t>(0.5f));
                GA2T_CHECK(::ga2::load<uint32_t>(blend + 0x10u) == std::bit_cast<uint32_t>(want));
                GA2T_CHECK(reg(ctx, 2u) == 1u && reg(ctx, 3u) == sx(oldModes[i]));
                GA2T_CHECK(reg(ctx, 5u) == sx(2u) && reg(ctx, 6u) == sx(0x80000000u) && reg(ctx, 7u) == 0u);
                GA2T_CHECK(reg(ctx, 1u) == sx(oldModes[i] == 1u ? 0x3f800000u : 0x3f000000u));
                GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == ra && ctx.pc == ra);
                GA2T_CHECK(ctx.branch_pc == kAddr_Game_SetSceneBlend_C01226 + 0x30u);
                GA2T_CHECK(ctx.f[0] == want && ctx.f[1] == 0.75f && ctx.f[2] == oldWeights[i]);
                GA2T_CHECK(ctx.f[12] == 0.5f && (ctx.fcr31 & 0x800000u) == 0u);
            }
        }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        void testTutorialBlend()
        {
            auto &ctx = installContext();
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t global = 0x2d2df4u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t global = 0x2e0e74u;
#else
            constexpr uint32_t global = 0x2d3e74u;
#endif
            put32(global, blend);
            put32(blend, 2u);
            put32(blend + 0x0cu, std::bit_cast<uint32_t>(1.0f));
            put32(blend + 0x10u, std::bit_cast<uint32_t>(0.75f));
            ctx = R5900Context{};
            set(ctx, 29u, stack);
            set(ctx, 31u, ra);
            enter(ctx, kAddr_Game_StartTutorialBlend_C01458);
            Game_StartTutorialBlend_C01458();
            GA2T_CHECK(::ga2::load<uint32_t>(blend) == 1u && ::ga2::load<uint32_t>(blend + 4u) == 1u);
            GA2T_CHECK(::ga2::load<uint32_t>(blend + 8u) == 0x80000000u);
            GA2T_CHECK(::ga2::load<uint32_t>(blend + 0x0cu) == std::bit_cast<uint32_t>(0.5f));
            GA2T_CHECK(::ga2::load<uint32_t>(blend + 0x10u) == 0u);
            GA2T_CHECK(reg(ctx, 2u) == 1u && reg(ctx, 5u) == sx(1u));
            GA2T_CHECK(reg(ctx, 6u) == sx(0x80000000u) && reg(ctx, 7u) == sx(1u));
            GA2T_CHECK(reg(ctx, 29u) == stack && reg(ctx, 31u) == ra && ctx.pc == ra);
            GA2T_CHECK(ctx.branch_pc == kAddr_Game_StartTutorialBlend_C01458 + 0x20u);
            GA2T_CHECK(ctx.f[2] == 0.0f && ctx.f[12] == 0.5f);
        }
#endif
    }

    int runCallH4Tests()
    {
        RuntimelessScope runtimeless;
        installArena();
        testSpatialCellTail();
        testModelCopyCall();
        testCurrentRecordStore();
        testSingleWordCall();
        testSceneBlend();
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        testTutorialBlend();
#endif
        return counters().failures;
    }
    GA2T_REGISTER(runCallH4Tests);
}
GA2_END_DISC_NS
