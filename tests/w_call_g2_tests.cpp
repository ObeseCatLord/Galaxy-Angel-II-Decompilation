#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "ps2_runtime.h"
#include "test_support.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::field;
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u;
        constexpr uint32_t kRoot = 0x00b00000u;
        constexpr uint32_t kManager = 0x00b01000u;
        constexpr uint32_t kObject = 0x00c00000u;
        constexpr uint32_t kDesc = 0x00c00100u;
        constexpr uint32_t kParts = 0x00c00200u;
        constexpr uint32_t kPart0 = 0x00c00300u;
        constexpr uint32_t kPart1 = 0x00c00400u;
        constexpr uint32_t kStack = 0x00f00000u;
        constexpr uint64_t kReturn = 0x00101200u;

        uint64_t low(const R5900Context &ctx, unsigned index)
        {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[index]));
        }

        void setReg(R5900Context &ctx, unsigned index, uint64_t value)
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

            ~RuntimeEnv()
            {
                ::ga2::g_arena = oldArena;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.runtime = oldRuntime;
            }
        };

        void initParts(uint32_t count = 2u)
        {
            field<uint32_t>(gptr<void>(kObject), 8u) = 4u;
            field<uint32_t>(gptr<void>(kObject), 0x10u) = 2u;
            field<uint32_t>(gptr<void>(kObject), 0x28u) = kDesc;
            field<uint32_t>(gptr<void>(kObject), 0x2cu) = kParts;
            field<uint32_t>(gptr<void>(kObject), 0x30u) = 0xdeadbeefu;
            field<uint32_t>(gptr<void>(kObject), 0x34u) = 0xcafebabeu;
            field<uint32_t>(gptr<void>(kDesc), 0x14u) = count;
            ::ga2::store<uint32_t>(kParts, kPart0);
            ::ga2::store<uint32_t>(kParts + 4u, kPart1);
            field<uint32_t>(gptr<void>(kPart0), 0x10u) = 0x42u;
            field<uint32_t>(gptr<void>(kPart1), 0x10u) = 0x84u;
        }

        void beginDirect(RuntimeEnv &env, uint32_t entry, uint32_t self, uint64_t selector)
        {
            *env.ctx = R5900Context{};
            for (unsigned r = 1u; r < 32u; ++r)
                setReg(*env.ctx, r, 0x1234000000000000ull + r);
            setReg(*env.ctx, 4u, self);
            setReg(*env.ctx, 5u, selector);
            setReg(*env.ctx, 29u, kStack);
            setReg(*env.ctx, 31u, kReturn);
            env.ctx->pc = entry;
            env.ctx->branch_pc = 0x00101000u;
            env.ctx->in_delay_slot = true;
        }

        void initObject(uint32_t kind, uint32_t flags)
        {
            auto object = gptr<void>(kObject);
            field<uint32_t>(object, 8) = kind;
            field<uint32_t>(object, 0x10) = flags;
            field<uint32_t>(object, 0x38) = 0x7a123456u;
            field<uint32_t>(object, 0x70) = 0xfeedbeefu;
            field<uint32_t>(object, 0x74) = 0xdeadbeefu;
        }

        void checkConfigWindow(int32_t (*fn)(gptr<void>, int64_t))
        {
            installArena();
            auto self = gptr<void>(kSelf);
            field<uint32_t>(self, 0x20) = kManager;
            field<uint32_t>(self, 0x24) = kObject;

            initObject(0u, 0x20000002u);
            GA2T_CHECK(fn(self, 0) == 1);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10) == 2u);

            initObject(2u, 0x00000002u);
            GA2T_CHECK(fn(self, static_cast<int64_t>(0x100000000ull)) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10) == 0x20000001u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x38) == 0x00123456u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x70) == 0u);
            GA2T_CHECK(field<float>(gptr<void>(kObject), 0x74) == 0.0f);

            initObject(0u, 0x20000000u);
            GA2T_CHECK(fn(self, -1) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10) == 0x20000001u);
        }

        void checkSavedCg()
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            installArena();
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t globalRoot = 0x002e8fbcu, managerOffset = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t globalRoot = 0x002f7070u, managerOffset = 0x500u;
#else
            constexpr uint32_t globalRoot = 0x002ea06cu, managerOffset = 0x460u;
#endif
            field<uint32_t>(gptr<void>(globalRoot), 0) = kRoot;
            field<uint32_t>(gptr<void>(kRoot), managerOffset) = kManager;
            auto self = gptr<void>(kSelf);
            field<uint32_t>(self, 0x160) = kObject;
            field<uint32_t>(self, 0x168) = 0;
            field<uint32_t>(self, 0x16c) = 0xaabbccddu;
            initObject(0u, 0u);
            GA2T_CHECK(Game_ApplySavedCg_C01889(self, 0x1122334455667788ull) == 0);
            GA2T_CHECK(field<uint32_t>(self, 0x16c) == 0xaabbccddu);

            field<uint32_t>(self, 0x168) = 1u;
            GA2T_CHECK(Game_ApplySavedCg_C01889(self, 0x1122334455667788ull) == 0);
            GA2T_CHECK(field<uint32_t>(self, 0x16c) == 0x55667788u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10) == 0x20000001u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x38) == 0x00123456u);
#endif
        }

        void checkEigouOnly()
        {
#if GA2_DISC_IS(EIGOU_1)
            installArena();
            auto self = gptr<void>(kSelf);
            field<uint32_t>(self, 0) = kManager;
            field<uint32_t>(self, 4) = kObject;
            field<uint32_t>(self, 8) = 0xabcdef01u;
            field<uint32_t>(self, 0xc) = 0xdeadbeefu;
            initObject(0u, 0x20000000u);
            GA2T_CHECK(Game_StartCgAndResetTimer_C03739(self) == 0);
            GA2T_CHECK(field<uint32_t>(self, 8) == 0u);
            GA2T_CHECK(field<uint32_t>(self, 0xc) == 0x42c80000u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10) == 0x20000002u);

            field<uint32_t>(self, 4) = 0;
            GA2T_CHECK(Game_StartCgAndResetTimer_C03739(self) == -1);
#endif
        }

        void checkStartAt48()
        {
            installArena();
            auto self = gptr<void>(kSelf);
            field<uint32_t>(self, 0x48) = kManager;
            field<uint32_t>(self, 0x4c) = kObject;
            field<uint32_t>(self, 0x50) = 0xabcdef01u;
            initObject(0u, 0u);
            GA2T_CHECK(Game_StartCgAt48_C04075(self) == 0);
            GA2T_CHECK(field<uint32_t>(self, 0x50) == 1u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10) == 0x20000001u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x38) == 0x00123456u);

            field<uint32_t>(self, 0x4c) = 0;
            GA2T_CHECK(Game_StartCgAt48_C04075(self) == -1);
            GA2T_CHECK(field<uint32_t>(self, 0x50) == 1u);
        }

        void checkLiveGraphicsPaths()
        {
            RuntimeEnv env;
            GA2T_CHECK(env.ready);
            if (!env.ready) return;

            // Kind 4 clears the timers and enables both parts before returning.
            auto self = gptr<void>(kSelf);
            field<uint32_t>(self, 0x20u) = kManager;
            field<uint32_t>(self, 0x24u) = kObject;
            initParts();
            beginDirect(env, kAddr_Game_ConfigWin0Vfn5_C01055, kSelf, 1u);
            GA2T_CHECK(Game_ConfigWin0Vfn5_C01055(self, 1) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10u) == 0x20000f01u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x30u) == 0u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x34u) == 0u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kPart0), 0x10u) == 0x20000042u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kPart1), 0x10u) == 0x20000084u);
            GA2T_CHECK(env.ctx->pc == kReturn && env.ctx->branch_pc == kAddr_Cg_Start + 0xdcu);
            GA2T_CHECK(!env.ctx->in_delay_slot && low(*env.ctx, 6u) == 2u);
            GA2T_CHECK(low(*env.ctx, 3u) == kPart1 && low(*env.ctx, 4u) == 0u);

            // C00554 flag-off kind 4 follows its second split loop at +0xd0.
            initParts();
            beginDirect(env, kAddr_Game_ConfigWin0Vfn5_C01055, kSelf, 0u);
            GA2T_CHECK(Game_ConfigWin0Vfn5_C01055(self, 0) == 1);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10u) == 0u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kPart0), 0x10u) == 0x42u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kPart1), 0x10u) == 0x84u);
            GA2T_CHECK(env.ctx->pc == kReturn && env.ctx->branch_pc == kAddr_Game_ConfigWin0Vfn5_C01055 + 0x44u);
            GA2T_CHECK(low(*env.ctx, 2u) == 1u && low(*env.ctx, 3u) == kPart1);
            GA2T_CHECK(low(*env.ctx, 4u) == 0u && low(*env.ctx, 6u) == 2u && low(*env.ctx, 7u) == 2u);
            GA2T_CHECK(low(*env.ctx, 8u) == 0xffffffffdfffffffull);

            // Unsupported kind 3 returns zero on C00555's later common JR path.
            initObject(3u, 2u);
            beginDirect(env, kAddr_Game_ConfigWin0Vfn5_C01055, kSelf, 1u);
            GA2T_CHECK(Game_ConfigWin0Vfn5_C01055(self, 1) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10u) == 0x20000001u);
            GA2T_CHECK(env.ctx->pc == kReturn && env.ctx->branch_pc == kAddr_Cg_Start + 0x80u);
            GA2T_CHECK(low(*env.ctx, 2u) == 0u && low(*env.ctx, 3u) == 0x20000001u);
            GA2T_CHECK(low(*env.ctx, 4u) == 0xfffffffffffffffdull && low(*env.ctx, 6u) == 3u);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
            // C01889 calls C00554 and C00555 with this same kind-4 part list.
            initParts();
#if GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t rootAddress = 0x002e8fbcu, managerOffset = 0x460u;
#elif GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t rootAddress = 0x002f7070u, managerOffset = 0x500u;
#else
            constexpr uint32_t rootAddress = 0x002ea06cu, managerOffset = 0x460u;
#endif
            field<uint32_t>(gptr<void>(rootAddress), 0u) = kRoot;
            field<uint32_t>(gptr<void>(kRoot), managerOffset) = kManager;
            field<uint32_t>(self, 0x160u) = kObject;
            field<uint32_t>(self, 0x168u) = 1u;
            field<uint32_t>(self, 0x16cu) = 0u;
            beginDirect(env, kAddr_Game_ApplySavedCg_C01889, kSelf, 0x12345678u);
            GA2T_CHECK(Game_ApplySavedCg_C01889(self, 0x12345678u) == 0);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kPart0), 0x10u) == 0x20000042u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kPart1), 0x10u) == 0x20000084u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x10u) == 0x20000f01u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x30u) == 0u);
            GA2T_CHECK(field<uint32_t>(gptr<void>(kObject), 0x34u) == 0u);
            GA2T_CHECK(env.ctx->pc == kReturn && env.ctx->branch_pc == kAddr_Game_ApplySavedCg_C01889 + 0x74u);
            GA2T_CHECK(low(*env.ctx, 2u) == 0u && low(*env.ctx, 3u) == kPart1);
            GA2T_CHECK(low(*env.ctx, 4u) == 0u && low(*env.ctx, 6u) == 2u);
#endif
        }
    }

    int runWCallG2()
    {
        const int before = counters().failures;
        checkConfigWindow(&Game_ConfigWin0Vfn5_C01055);
        checkConfigWindow(&Game_ConfigWin1Vfn5_C01069);
        checkConfigWindow(&Game_ConfigWin2Vfn5_C01077);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
        checkConfigWindow(&Game_ConfigWin3Vfn5_C01087);
#endif
        checkSavedCg();
        checkEigouOnly();
        checkStartAt48();
        checkLiveGraphicsPaths();
        return counters().failures - before;
    }
    GA2T_REGISTER(runWCallG2);
}
GA2_END_DISC_NS
