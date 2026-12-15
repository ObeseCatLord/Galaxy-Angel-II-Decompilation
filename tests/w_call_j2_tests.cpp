#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/bits.h"
#include "ga2/field.h"
#include "runtime/ps2_memory.h"
#include "runtime/ee_scheduler.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::ga2test;
    using ::ga2::field;
    using ::ga2::gptr;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kChild = 0x00b00000u;
        constexpr uint32_t kTable = 0x00b01000u;
        constexpr uint32_t kOutA = 0x00c00000u;
        constexpr uint32_t kOutB = 0x00c00004u;
        constexpr uint32_t kStack = 0x00f00000u;
        constexpr uint64_t kRa = 0x00101234ull;
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kC00614 = 0x122660u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kC00614 = 0x1226e0u;
#else
        constexpr uint32_t kC00614 = 0x122878u;
#endif

        uint64_t low(const R5900Context &ctx, unsigned n)
        { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[n])); }
        uint64_t high(const R5900Context &ctx, unsigned n)
        { return static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_unpackhi_epi64(ctx.r[n], ctx.r[n]))); }
        void set(R5900Context &ctx, unsigned n, uint64_t v)
        { ::ga2::abi::setScalarReg(ctx.r[n], static_cast<int64_t>(v)); }

        struct Env
        {
            uint8_t *oldArena = ::ga2::g_arena;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime runtime;
            uint8_t *ram = nullptr;
            R5900Context *ctx = nullptr;
            bool ready = false;
            Env()
            {
                ready = runtime.memory().initialize();
                if (!ready) return;
                ram = runtime.memory().getRDRAM();
                R5900Context seed{};
                runtime.eeScheduler().reset(ram, seed);
                runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
                ctx = runtime.eeScheduler().currentContext();
                if (!ctx) { ready = false; return; }
                ::ga2::g_arena = ram;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.runtime = &runtime;
            }
            ~Env()
            {
                ::ga2::g_arena = oldArena;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.runtime = oldRuntime;
            }
        };

        void begin(R5900Context &ctx, uint32_t entry)
        {
            ctx = R5900Context{};
            for (unsigned n = 1; n < 32; ++n)
                set(ctx, n, 0x1122334400000000ull | (0x100u + n));
            set(ctx, 29u, kStack);
            set(ctx, 31u, kRa);
            ctx.pc = entry;
            ctx.branch_pc = 0x00100000u;
            ctx.in_delay_slot = true;
            for (unsigned f = 0; f < 32; ++f)
                ctx.f[f] = static_cast<float>(f) * 0.5f - 7.25f;
            ctx.hi = 0x123456789abcdef0ull;
            ctx.lo = 0xfedcba9876543210ull;
        }

        void checkRet(const R5900Context &ctx, uint32_t entry, uint32_t branchOffset)
        {
            GA2T_CHECK(ctx.pc == kRa);
            GA2T_CHECK(ctx.branch_pc == entry + branchOffset);
            GA2T_CHECK(!ctx.in_delay_slot);
            GA2T_CHECK(low(ctx, 29u) == kStack);
            GA2T_CHECK(low(ctx, 31u) == kRa);
        }
    }

    int runWCallJ2()
    {
        const int before = counters().failures;
        Env env;
        GA2T_CHECK(env.ready);
        if (!env.ready) return counters().failures - before;
        auto &ctx = *env.ctx;

        // Two sequential leaf JALs, direct per-disc Axl object address, full saved s0/ra.
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t object = 0x2cda08u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t object = 0x2ea038u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t object = 0x2cf528u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t object = 0x2f8138u;
#else
        constexpr uint32_t object = 0x2eb0e8u;
#endif
        field<uint32_t>(gptr<void>(object), 0x0cu) = 0x89abcdefu;
        field<uint32_t>(gptr<void>(object), 8u) = 0xfedcba98u;
        begin(ctx, kAddr_Game_ReadAxlWords_C03430);
        const uint64_t s0Hi = high(ctx, 16u);
        Game_ReadAxlWords_C03430();
        checkRet(ctx, kAddr_Game_ReadAxlWords_C03430, 0x2cu);
        GA2T_CHECK(low(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0xfedcba98u))));
        GA2T_CHECK(low(ctx, 16u) == 0x1122334400000110ull && high(ctx, 16u) == s0Hi);
        GA2T_CHECK(low(ctx, 4u) == object);

        // Wrapper call with both valid and rejected indices: typed callee must write zeros on reject.
        field<uint32_t>(gptr<void>(kSelf), 0x10u) = kTable;
        for (uint32_t i = 0; i < 4; ++i)
        {
            const uint32_t row = kTable + (i << 3);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            field<uint32_t>(gptr<void>(row), 0x14u) = 0x1000u + i;
            field<uint32_t>(gptr<void>(row), 0x18u) = 0x2000u + i;
#else
            field<uint32_t>(gptr<void>(row), 0x20u) = 0x1000u + i;
            field<uint32_t>(gptr<void>(row), 0x24u) = 0x2000u + i;
#endif
        }
        for (uint64_t idx : {2ull, 4ull, 0x100000002ull})
        {
            begin(ctx, kAddr_Game_WriteChildPair_C03447);
            set(ctx, 4u, kSelf);
            set(ctx, 5u, idx);
            set(ctx, 6u, kOutA);
            set(ctx, 7u, kOutB);
            field<uint32_t>(gptr<void>(kOutA), 0) = 0xaaaaaaaa;
            field<uint32_t>(gptr<void>(kOutB), 0) = 0xbbbbbbbb;
            Game_WriteChildPair_C03447(gptr<void>(kSelf), idx, gptr<void>(kOutA), gptr<void>(kOutB));
            checkRet(ctx, kAddr_Game_WriteChildPair_C03447, 0x14u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kOutA), 0) == (idx < 4 ? 0x1000u + idx : 0u));
            GA2T_CHECK(field<uint32_t>(gptr<void>(kOutB), 0) == (idx < 4 ? 0x2000u + idx : 0u));
        }

        // Reset wrapper: C03313 sees the parent's JAL link and performs its own timed getter call.
        field<uint32_t>(gptr<void>(kSelf), 0x10u) = kChild;
        field<uint32_t>(gptr<void>(kChild), 0) = 1u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t clearOff = 0xa0u, parentJr = 0x28u;
#else
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t clearOff = 0xacu, parentJr = 0x34u;
#else
        constexpr uint32_t clearOff = 0xacu, parentJr = 0x34u;
#endif
#endif
        field<uint32_t>(gptr<void>(kChild), clearOff) = 0xdeadbeefu;
        begin(ctx, kAddr_Game_ResetLinkedEffect_C03449);
        set(ctx, 4u, kSelf);
        Game_ResetLinkedEffect_C03449(gptr<void>(kSelf));
        checkRet(ctx, kAddr_Game_ResetLinkedEffect_C03449, parentJr);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), 0) == 0u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kChild), clearOff) == 0u);
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x60u) == 0xffffffffu);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x64u) == 0u && field<uint32_t>(gptr<void>(kSelf), 0x68u) == 0u);
#else
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x5cu) == 0xffffffffu);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x60u) == 0u && field<uint32_t>(gptr<void>(kSelf), 0x64u) == 0u);
#endif
        field<uint32_t>(gptr<void>(kSelf), 0x10u) = 0u;
        begin(ctx, kAddr_Game_ResetLinkedEffect_C03449);
        set(ctx, 4u, kSelf);
        Game_ResetLinkedEffect_C03449(gptr<void>(kSelf));
        checkRet(ctx, kAddr_Game_ResetLinkedEffect_C03449, parentJr);
        GA2T_CHECK(low(ctx, 4u) == 0u && low(ctx, 5u) == 0u);

        // Direct J tail transfer restores stack before C00614; null and non-null result paths.
        field<uint32_t>(gptr<void>(kSelf), 4u) = kChild;
        field<uint32_t>(gptr<void>(kSelf), 0x18u) = kTable;
        field<uint32_t>(gptr<void>(kTable), 0x0cu) = 0x80000001u;
        begin(ctx, kAddr_Game_GetLinkedWord0C_C03450);
        set(ctx, 4u, kSelf);
        Game_GetLinkedWord0C_C03450(gptr<void>(kSelf));
        GA2T_CHECK(ctx.pc == kRa && ctx.branch_pc == kC00614 && !ctx.in_delay_slot);
        GA2T_CHECK(low(ctx, 29u) == kStack && low(ctx, 31u) == kRa);
        GA2T_CHECK(low(ctx, 4u) == kChild && low(ctx, 5u) == kTable);
        GA2T_CHECK(low(ctx, 2u) == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(0x80000001u))));
        field<uint32_t>(gptr<void>(kSelf), 0x18u) = 0u;
        begin(ctx, kAddr_Game_GetLinkedWord0C_C03450);
        set(ctx, 4u, kSelf);
        Game_GetLinkedWord0C_C03450(gptr<void>(kSelf));
        GA2T_CHECK(low(ctx, 2u) == 0u && ctx.branch_pc == kC00614);

        // Constant FPRs and stores, then C03274's JR delay-slot store.
        field<uint32_t>(gptr<void>(kSelf), 0x1c08u) = 0xaaaaaaaa;
        field<uint32_t>(gptr<void>(kSelf), 0x1c0cu) = 0xbbbbbbbb;
        begin(ctx, kAddr_Game_InitResCachePair_C03270);
        set(ctx, 4u, kSelf);
        const uint64_t upperF0 = high(ctx, 16u);
        Game_InitResCachePair_C03270(gptr<void>(kSelf));
        checkRet(ctx, kAddr_Game_InitResCachePair_C03270, 0x34u);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c10u) == 0x3e4ccccc);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c18u) == 0x3d872b02);
        GA2T_CHECK(field<uint32_t>(gptr<void>(kSelf), 0x1c08u) == 0u && field<uint32_t>(gptr<void>(kSelf), 0x1c0cu) == 0u);
        GA2T_CHECK(ctx.f[0] == ::ga2::floatFromBits(0x3e4ccccc) && ctx.f[1] == ::ga2::floatFromBits(0x3d872b02));
        GA2T_CHECK(low(ctx, 1u) == 0x3d872b02u && low(ctx, 2u) == kSelf && high(ctx, 16u) == upperF0);
        GA2T_CHECK(ctx.hi == 0x123456789abcdef0ull && ctx.lo == 0xfedcba9876543210ull);
        GA2T_CHECK(ctx.f[2] == -6.25f && ctx.f[31] == 8.25f);
        return counters().failures - before;
    }

    GA2T_REGISTER(runWCallJ2);
}
GA2_END_DISC_NS
