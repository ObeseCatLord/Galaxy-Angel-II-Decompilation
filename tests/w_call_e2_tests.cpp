#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::field;
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kChild = 0x00b00000u;
        constexpr uint32_t kHolder = 0x00b01000u;
        constexpr uint32_t kTarget = 0x00c00000u;
        constexpr uint32_t kStack = 0x00f00000u;
        constexpr uint64_t kRa = 0x00101200ull;

        uint64_t low(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        void set(R5900Context &ctx, unsigned index, uint64_t value)
        {
            ::ga2::abi::setScalarReg(ctx.r[index], static_cast<int64_t>(value));
        }

        struct RuntimeEnv
        {
            uint8_t *oldArena = ::ga2::g_arena;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime runtime;
            uint8_t *ram = nullptr;
            R5900Context *ctx = nullptr;
            bool ready = false;

            RuntimeEnv()
            {
                ready = runtime.memory().initialize();
                if (!ready)
                    return;
                ram = runtime.memory().getRDRAM();
                R5900Context seed{};
                runtime.eeScheduler().reset(ram, seed);
                runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
                ctx = runtime.eeScheduler().currentContext();
                if (!ctx)
                {
                    ready = false;
                    return;
                }
                ::ga2::g_arena = ram;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.runtime = &runtime;
            }

            ~RuntimeEnv()
            {
                ::ga2::g_arena = oldArena;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.runtime = oldRuntime;
            }
        };

        void begin(R5900Context &ctx, uint32_t entry, uint32_t childOffset, uint32_t child,
                   uint64_t a1 = 0u, uint64_t a2 = 0u)
        {
            ctx = R5900Context{};
            ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            ctx.vu0_q = 1.0f;
            for (unsigned r = 1; r < 32; ++r)
                set(ctx, r, 0x11220000u + r);
            set(ctx, 4u, kSelf);
            set(ctx, 5u, a1);
            set(ctx, 6u, a2);
            set(ctx, 29u, kStack);
            set(ctx, 31u, kRa);
            ctx.pc = entry;
            ctx.branch_pc = 0x00101000u;
            ctx.in_delay_slot = true;
            field<uint32_t>(gptr<void>(kSelf), childOffset) = child;
            std::memset(mem(kChild), 0xa5, 0x240u);
        }

        void checkReturn(const R5900Context &ctx, uint32_t entry)
        {
            GA2T_CHECK(ctx.pc == kRa);
            GA2T_CHECK(ctx.branch_pc == entry + 0x20u);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(low(ctx, 29u) == kStack);
            GA2T_CHECK(low(ctx, 31u) == kRa);
            GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kRa);
        }
    }

    int runWCallE2()
    {
        const int before = counters().failures;
        RuntimeEnv env;
        GA2T_CHECK(env.ready);
        if (!env.ready)
            return counters().failures - before;
        auto &ctx = *env.ctx;

        // Null link takes the BEQZ path and still executes the JR stack restore.
        begin(ctx, kAddr_Game_C02966, 4u, 0u);
        Game_C02966(gptr<void>(kSelf));
        checkReturn(ctx, kAddr_Game_C02966);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);

        begin(ctx, kAddr_Game_C02966, 4u, kChild);
        Game_C02966(gptr<void>(kSelf));
        checkReturn(ctx, kAddr_Game_C02966);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x78u) == 1u);
        GA2T_CHECK(low(ctx, 2u) == 1u && low(ctx, 4u) == kChild);

        begin(ctx, kAddr_Game_C02967, 4u, 0u);
        Game_C02967(gptr<void>(kSelf));
        checkReturn(ctx, kAddr_Game_C02967);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x78u) == 0xa5a5a5a5u);

        begin(ctx, kAddr_Game_C02967, 4u, kChild);
        Game_C02967(gptr<void>(kSelf));
        checkReturn(ctx, kAddr_Game_C02967);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x78u) == 0u);
        GA2T_CHECK(low(ctx, 4u) == kChild);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        begin(ctx, kAddr_Game_C01778, 4u, 0u);
        Game_C01778(gptr<void>(kSelf));
        checkReturn(ctx, kAddr_Game_C01778);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x50u) == 0xa5a5a5a5u);

        begin(ctx, kAddr_Game_C01778, 4u, kChild);
        field<uint32_t>(gptr<void>(kChild), 0x50u) = 0xdeadbeefu;
        field<uint32_t>(gptr<void>(kChild), 0x64u) = 0xdeadbeefu;
        field<uint32_t>(gptr<void>(kChild), 0x68u) = 0xdeadbeefu;
        field<uint32_t>(gptr<void>(kChild), 0x70u) = 0xdeadbeefu;
        field<uint32_t>(gptr<void>(kHolder), 4u) = kTarget;
        field<uint32_t>(gptr<void>(kTarget), 0x40u) = 0xcafef00du;
        field<uint32_t>(gptr<void>(kData_ObjPtr_2b6640), 0u) = kHolder;
        Game_C01778(gptr<void>(kSelf));
        GA2T_CHECK(ctx.f[0] == 1.0f);
        checkReturn(ctx, kAddr_Game_C01778);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x50u) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x64u) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x68u) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0x70u) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0xf8u) == 0xcafef00du);
#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        begin(ctx, kAddr_Game_C03437, 0x10u, 0u, 1u);
        Game_C03437(gptr<void>(kSelf), 1);
        checkReturn(ctx, kAddr_Game_C03437);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 0xa5a5a5a5u);

        begin(ctx, kAddr_Game_C03437, 0x10u, kChild, 1u);
        field<uint32_t>(gptr<void>(kChild), 0u) = 0x20u;
        field<uint32_t>(gptr<void>(kChild), 0xacu) = 0xabcdef01u;
        Game_C03437(gptr<void>(kSelf), 1);
        checkReturn(ctx, kAddr_Game_C03437);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 0x21u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0xacu) == 0u);

        begin(ctx, kAddr_Game_C03438, 0x10u, 0u, 1u, 1u);
        Game_C03438(gptr<void>(kSelf), 1, 1);
        checkReturn(ctx, kAddr_Game_C03438);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);

        begin(ctx, kAddr_Game_C03438, 0x10u, kChild, 1u, 1u);
        field<uint32_t>(gptr<void>(kChild), 0u) = 0u;
        Game_C03438(gptr<void>(kSelf), 1, 1);
        checkReturn(ctx, kAddr_Game_C03438);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 2u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0xa4u) == 0x3dccccccu);

        begin(ctx, kAddr_Game_C03440, 0x10u, 0u, 1u, 1u);
        Game_C03440(gptr<void>(kSelf), 1, 1);
        checkReturn(ctx, kAddr_Game_C03440);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);

        begin(ctx, kAddr_Game_C03440, 0x10u, kChild, 1u, 1u);
        field<uint32_t>(gptr<void>(kChild), 0u) = 0u;
        Game_C03440(gptr<void>(kSelf), 1, 1);
        checkReturn(ctx, kAddr_Game_C03440);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 0x10u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0xa4u) == 0x3d088888u);

        begin(ctx, kAddr_Game_C03442, 0x10u, 0u, 0u);
        Game_C03442(gptr<void>(kSelf), 0u);
        checkReturn(ctx, kAddr_Game_C03442);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);

        begin(ctx, kAddr_Game_C03442, 0x10u, kChild, 0u);
        field<uint32_t>(gptr<void>(kChild), 0u) = 0xffffffffu;
        Game_C03442(gptr<void>(kSelf), 0u);
        checkReturn(ctx, kAddr_Game_C03442);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 0xfffffffbu);
        GA2T_CHECK(low(ctx, 3u) == 0xfffffffffffffffbull);
#endif

#if GA2_DISC_IS(EIGOU_1)
        begin(ctx, kAddr_Game_C03444, 0x10u, 0u, 0u);
        Game_C03444(gptr<void>(kSelf), 0);
        checkReturn(ctx, kAddr_Game_C03444);
        GA2T_CHECK(low(ctx, 2u) == 0u && low(ctx, 4u) == 0u);

        begin(ctx, kAddr_Game_C03444, 0x10u, kChild, 0u);
        field<uint32_t>(gptr<void>(kChild), 0u) = 0xffffffffu;
        Game_C03444(gptr<void>(kSelf), 0);
        checkReturn(ctx, kAddr_Game_C03444);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0u) == 0xffffffdfu);
#endif

        return counters().failures - before;
    }
    GA2T_REGISTER(runWCallE2);
}
GA2_END_DISC_NS
