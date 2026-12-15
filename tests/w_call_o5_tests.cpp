#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/data_addr_wave_t19.h"
#include "ga2/field.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"
#include "ps2_runtime.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
constexpr uint32_t self = 0x00910000u;
constexpr uint32_t object = 0x00930000u;
constexpr uint32_t stack = 0x01fc0000u;
constexpr uint64_t ra = 0x1234567800123450ull;

struct RuntimeEnv
{
    uint8_t *oldArena = ::ga2::g_arena;
    const ::ga2::Env oldEnv = ::ga2::g_env;
    PS2Runtime runtime;
    uint8_t *ram = nullptr;
    R5900Context *ctx = nullptr;
    bool ready = false;

    RuntimeEnv()
    {
        if (!runtime.memory().initialize())
            return;
        ram = runtime.memory().getRDRAM();
        ready = reset();
    }
    ~RuntimeEnv()
    {
        ::ga2::g_arena = oldArena;
        ::ga2::g_env = oldEnv;
    }
    bool reset()
    {
        if (!ram)
            return false;
        std::memset(ram, 0, PS2_RAM_SIZE);
        R5900Context seed{};
        seed.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f); // VF0.w = 1, as on a live EE context.
        seed.vu0_q = 1.0f;
        runtime.eeScheduler().reset(ram, seed);
        runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
        ctx = runtime.eeScheduler().currentContext();
        if (!ctx)
            return false;
        ::ga2::g_arena = ram;
        ::ga2::g_env.rdram = ram;
        ::ga2::g_env.ctx = ctx;
        ::ga2::g_env.runtime = &runtime;
        return true;
    }
};

uint64_t get(const R5900Context &c, unsigned r)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(c.r[r]));
}
void set(R5900Context &c, unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(c.r[r], static_cast<int64_t>(v));
}
void enter(RuntimeEnv &env, uint32_t pc, uint32_t a0 = self)
{
    R5900Context &c = *env.ctx;
    c = R5900Context{};
    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    c.vu0_q = 1.0f;
    c.pc = pc;
    c.branch_pc = 0xfeed1234u;
    c.in_delay_slot = true;
    set(c, 4u, a0);
    set(c, 29u, stack);
    set(c, 31u, ra);
    set(c, 16u, 0x1122334455667788ull);
    set(c, 17u, 0x8877665544332211ull);
    set(c, 18u, 0xabcdef0187654321ull);
}
void checkReturn(const R5900Context &c, uint32_t entry, uint32_t jr)
{
    GA2T_CHECK(c.pc == static_cast<uint32_t>(ra) && c.branch_pc == entry + jr && !c.in_delay_slot);
    GA2T_CHECK(get(c, 29u) == stack && get(c, 31u) == ra);
    GA2T_CHECK(get(c, 16u) == 0x1122334455667788ull);
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
#if GA2_DISC_IS(MUGEN_2)
constexpr uint32_t singleton = 0x2d6310u;
#else
constexpr uint32_t singleton = 0x2d4810u;
#endif
#else
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t singleton = 0x2f0e64u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t singleton = 0x2feff4u;
#else
constexpr uint32_t singleton = 0x2f1f24u;
#endif
#endif
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t allocDebug = 0x2b6408u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t allocDebug = 0x2d2908u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t allocDebug = 0x2b7f08u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t allocDebug = 0x2e0988u;
#else
constexpr uint32_t allocDebug = 0x2d3988u;
#endif
void seedHeap()
{
    const uint32_t heap = allocDebug + 0x18u, base = 0x00910000u, freeHeader = base + 0x310u;
    const uint32_t freePayload = freeHeader + 0x10u, freeSize = 0x200000u;
    ::ga2::store<uint32_t>(heap - 0xa0u, 0u);
    ::ga2::store<uint32_t>(heap + 0x20u, base + 0x200u);
    ::ga2::store<uint32_t>(heap + 0x24u, 0x2b0u);
    ::ga2::store<uint32_t>(heap + 0x28u, freePayload);
    ::ga2::store<uint32_t>(heap + 0x2cu, 1u);
    ::ga2::store<uint32_t>(heap + 0x30u, 0x100u);
    ::ga2::store<uint32_t>(heap + 0x34u, 0x110u);
    ::ga2::store<uint32_t>(heap + 0x38u, 1u);
    ::ga2::store<uint32_t>(heap + 0x3cu, freeSize);
    ::ga2::store<uint32_t>(heap + 0x40u, freeSize + 16u);
    ::ga2::store<uint32_t>(heap + 0x44u, freeSize);
    ::ga2::store<uint32_t>(heap + 0x48u, 1u);
    ::ga2::store<uint32_t>(allocDebug, 0xffffffffu);
    ::ga2::store<uint32_t>(allocDebug + 4u, 0u);
    ::ga2::store<uint32_t>(allocDebug + 8u, 0u);
    const auto block = [](uint32_t address, uint32_t previous, uint32_t size, uint32_t type) {
        ::ga2::store<uint32_t>(address, previous);
        ::ga2::store<uint32_t>(address + 4u, size);
        ::ga2::store<uint32_t>(address + 8u, type);
        ::ga2::store<uint32_t>(address + 12u, size);
    };
    block(base + 0x200u, 0u, 0x100u, 2u);
    block(freeHeader, 0x100u, freeSize, 3u);
    block(freeHeader + freeSize + 16u, freeSize, 0u, 1u);
    ::ga2::store<uint32_t>(freePayload, 0u);
    ::ga2::store<uint32_t>(freePayload + 4u, 0u);
    ::ga2::store<uint32_t>(freePayload + 8u, 0u);
    ::ga2::store<uint32_t>(freePayload + 12u, freeSize);
}

void testRuntimeAlias(RuntimeEnv &env)
{
    GA2T_CHECK(env.ram != nullptr && ::ga2::g_env.rdram == env.ram && ::ga2::g_env.runtime == &env.runtime);
    ::ga2::store<uint32_t>(0x80910000u, 0xaabbccddu);
    GA2T_CHECK(::ga2::load<uint32_t>(0x00910000u) == 0xaabbccddu);
    GA2T_CHECK(_mm_cvtss_f32(_mm_shuffle_ps(env.ctx->vu0_vf[0], env.ctx->vu0_vf[0], _MM_SHUFFLE(3, 3, 3, 3))) == 1.0f);
}

void testSingletonBits(RuntimeEnv &env)
{
    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(singleton, object);
    ::ga2::store<uint32_t>(object + 4u, 0x80000001u);
    enter(env, kAddr_Game_C03802);
    GA2T_CHECK(Game_C03802() == 3);
    GA2T_CHECK(get(*env.ctx, 2u) == 3u);
    GA2T_CHECK(::ga2::load<uint32_t>(object + 4u) == 0x80000005u);
    checkReturn(*env.ctx, kAddr_Game_C03802, 0x54u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ra);

    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(singleton, object);
    ::ga2::store<uint32_t>(object + 4u, 0x7ffffe01u);
    enter(env, kAddr_Game_C03803);
    GA2T_CHECK(Game_C03803() == 3);
    GA2T_CHECK(get(*env.ctx, 2u) == 3u);
    GA2T_CHECK(::ga2::load<uint32_t>(object + 4u) == 0x7fffff01u);
    checkReturn(*env.ctx, kAddr_Game_C03803, 0x54u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ra);

    GA2T_CHECK(env.reset());
    seedHeap();
    ::ga2::store<uint32_t>(singleton, 0u);
    enter(env, kAddr_Game_C03802);
    (void)Game_C03802();
    const uint32_t created = ::ga2::load<uint32_t>(singleton);
    GA2T_CHECK(created != 0u && ::ga2::load<uint32_t>(created + 4u) == 4u);
    GA2T_CHECK(::ga2::load<uint32_t>(created) == kData_Vtbl_2d6308);
    for (uint32_t off = 0x28u; off <= 0x64u; off += 4u)
        GA2T_CHECK(::ga2::load<uint32_t>(created + off) == 0u);
    GA2T_CHECK(::ga2::load<uint32_t>(created + 0x74u) == 0xffffffffu);
    GA2T_CHECK(::ga2::load<uint32_t>(created + 0x68u) == 0u && ::ga2::load<uint32_t>(created + 0x78u) == 0u &&
               ::ga2::load<uint32_t>(created + 0x7cu) == 0u);
    GA2T_CHECK(get(*env.ctx, 2u) == 3u);
    checkReturn(*env.ctx, kAddr_Game_C03802, 0x54u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ra);

    GA2T_CHECK(env.reset());
    seedHeap();
    ::ga2::store<uint32_t>(singleton, 0u);
    enter(env, kAddr_Game_C03803);
    (void)Game_C03803();
    const uint32_t createdHighBit = ::ga2::load<uint32_t>(singleton);
    GA2T_CHECK(createdHighBit != 0u && ::ga2::load<uint32_t>(createdHighBit + 4u) == 0x100u);
    GA2T_CHECK(::ga2::load<uint32_t>(createdHighBit) == kData_Vtbl_2d6308);
    GA2T_CHECK(get(*env.ctx, 2u) == 3u);
    checkReturn(*env.ctx, kAddr_Game_C03803, 0x54u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 0x10u) == ra);
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
#if GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entryC03807 = 0x00207218u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t entryC03807 = 0x00213458u;
#else
constexpr uint32_t entryC03807 = 0x00207e80u;
#endif
void testSingletonInputWord(RuntimeEnv &env)
{
    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(singleton, object);
    ::ga2::store<uint32_t>(0x00950000u, 0xdeadbeefu);
    enter(env, entryC03807);
    set(*env.ctx, 8u, 0x0000000000950000ull);
    GA2T_CHECK(Game_C03807(1u, 2u, 3u, 4u, ::ga2::gptr<uint32_t>(0x00950000u)) == 3u);
    GA2T_CHECK(get(*env.ctx, 2u) == 3u && get(*env.ctx, 3u) == 0xffffffffdeadbeefull);
    GA2T_CHECK(::ga2::load<uint32_t>(object + 0x7cu) == 0xdeadbeefu);
    checkReturn(*env.ctx, entryC03807, 0x5cu);
    GA2T_CHECK(get(*env.ctx, 17u) == 0x8877665544332211ull);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 8u) == ra);

    GA2T_CHECK(env.reset());
    seedHeap();
    ::ga2::store<uint32_t>(singleton, 0u);
    ::ga2::store<uint32_t>(0x00950000u, 0x10203040u);
    enter(env, entryC03807);
    set(*env.ctx, 8u, 0x00950000u);
    GA2T_CHECK(Game_C03807(1u, 2u, 3u, 4u, ::ga2::gptr<uint32_t>(0x00950000u)) == 3u);
    const uint32_t created = ::ga2::load<uint32_t>(singleton);
    GA2T_CHECK(created != 0u && ::ga2::load<uint32_t>(created + 0x7cu) == 0x10203040u);
    GA2T_CHECK(get(*env.ctx, 2u) == 3u && get(*env.ctx, 3u) == 0x10203040u);
    GA2T_CHECK(get(*env.ctx, 17u) == 0x8877665544332211ull);
    checkReturn(*env.ctx, entryC03807, 0x5cu);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 8u) == ra);
}
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void testRangeCopy(RuntimeEnv &env)
{
    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(self + 0x168u, 10u);
    ::ga2::store<float>(self + 0x6a0u, 1.25f);
    ::ga2::store<float>(self + 0x6a4u, -2.5f);
    enter(env, kAddr_Game_C06920, self);
    set(*env.ctx, 5u, 0x00950000u);
    set(*env.ctx, 6u, 0x00951000u);
    Game_C06920(::ga2::gptr<void>(self), ::ga2::gptr<float>(0x00950000u), ::ga2::gptr<float>(0x00951000u));
    GA2T_CHECK(::ga2::load<float>(0x00950000u) == 1.25f);
    GA2T_CHECK(::ga2::load<float>(0x00951000u) == -2.5f);
    GA2T_CHECK(get(*env.ctx, 2u) == 0u && get(*env.ctx, 3u) == 1u && get(*env.ctx, 4u) == 10u);
    checkReturn(*env.ctx, kAddr_Game_C06920, 0x50u);
    GA2T_CHECK(get(*env.ctx, 17u) == 0x8877665544332211ull && get(*env.ctx, 18u) == 0xabcdef0187654321ull);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 8u) == ra);

    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(self + 0x168u, 9u);
    enter(env, kAddr_Game_C06920, self);
    set(*env.ctx, 5u, 0x00950000u);
    set(*env.ctx, 6u, 0x00951000u);
    ::ga2::store<float>(0x00950000u, 9.0f);
    ::ga2::store<float>(0x00951000u, 8.0f);
    Game_C06920(::ga2::gptr<void>(self), ::ga2::gptr<float>(0x00950000u), ::ga2::gptr<float>(0x00951000u));
    GA2T_CHECK(::ga2::load<float>(0x00950000u) == 9.0f && ::ga2::load<float>(0x00951000u) == 8.0f);
    GA2T_CHECK(get(*env.ctx, 2u) == 0xfffffffffffffff5ull && get(*env.ctx, 3u) == 0u &&
               get(*env.ctx, 4u) == 0xffffffffffffffffull);
    checkReturn(*env.ctx, kAddr_Game_C06920, 0x50u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 8u) == ra);

    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(self + 0x168u, 50u);
    enter(env, kAddr_Game_C06920, self);
    set(*env.ctx, 5u, 0x00950000u);
    set(*env.ctx, 6u, 0x00951000u);
    Game_C06920(::ga2::gptr<void>(self), ::ga2::gptr<float>(0x00950000u), ::ga2::gptr<float>(0x00951000u));
    GA2T_CHECK(get(*env.ctx, 2u) == 56u && get(*env.ctx, 3u) == 50u && get(*env.ctx, 4u) == 50u);
    checkReturn(*env.ctx, kAddr_Game_C06920, 0x50u);

    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(self + 0x168u, 70u);
    enter(env, kAddr_Game_C06920, self);
    set(*env.ctx, 5u, 0x00950000u);
    set(*env.ctx, 6u, 0x00951000u);
    Game_C06920(::ga2::gptr<void>(self), ::ga2::gptr<float>(0x00950000u), ::ga2::gptr<float>(0x00951000u));
    GA2T_CHECK(get(*env.ctx, 2u) == 76u && get(*env.ctx, 3u) == 1u && get(*env.ctx, 4u) == 0xffffffffffffffffull);
    checkReturn(*env.ctx, kAddr_Game_C06920, 0x50u);
}
#endif
void testCopyTableComparisons(RuntimeEnv &env)
{
    GA2T_CHECK(env.reset());
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t a = 0x2cdc5cu, b = 0x7edd00u, c = 0x2ce084u, d = 0x2ce11cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t a = 0x2ea25cu, b = 0x50b840u, c = 0x2ea684u, d = 0x2ea71cu;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t a = 0x2cf75cu, b = 0x7ef980u, c = 0x2cfb84u, d = 0x2cfc1cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t a = 0x2f835cu, b = 0x51a0c0u, c = 0x2f8784u, d = 0x2f881cu;
#else
    constexpr uint32_t a = 0x2eb31cu, b = 0x50ccc0u, c = 0x2eb744u, d = 0x2eb7dcu;
#endif
    ::ga2::store<uint32_t>(a, 0x12345678u);
    ::ga2::store<uint32_t>(b, 0x12345678u);
    ::ga2::store<uint32_t>(c, 0xabcdef01u);
    ::ga2::store<uint32_t>(d, 0xabcdef01u);
    enter(env, kAddr_Game_C04371);
    GA2T_CHECK(Game_C04371(::ga2::gptr<void>(self)) == 0);
    GA2T_CHECK(get(*env.ctx, 2u) == 0u && get(*env.ctx, 5u) == 0xffffffffabcdef01ull &&
               get(*env.ctx, 6u) == 0x12345678u);
    GA2T_CHECK(::ga2::load<uint32_t>(self + 0xa8u) == 0x12345678u);
    GA2T_CHECK(::ga2::load<uint32_t>(self + 0xacu) == 0xabcdef01u);
    checkReturn(*env.ctx, kAddr_Game_C04371, 0x58u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 8u) == ra);

    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(a, 0x12345678u);
    ::ga2::store<uint32_t>(b, 0x87654321u);
    ::ga2::store<uint32_t>(c, 0xabcdef01u);
    ::ga2::store<uint32_t>(d, 0xabcdef01u);
    enter(env, kAddr_Game_C04371);
    GA2T_CHECK(Game_C04371(::ga2::gptr<void>(self)) == -1);
    GA2T_CHECK(get(*env.ctx, 2u) == 0xffffffffffffffffull && get(*env.ctx, 3u) == 0xffffffff87654321ull);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    GA2T_CHECK(get(*env.ctx, 4u) == 0x007f0000u);
#elif GA2_DISC_IS(MUGEN_1)
    GA2T_CHECK(get(*env.ctx, 4u) == 0x00510000u);
#elif GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get(*env.ctx, 4u) == 0x00520000u);
#else
    GA2T_CHECK(get(*env.ctx, 4u) == 0x00510000u);
#endif
    checkReturn(*env.ctx, kAddr_Game_C04371, 0x58u);

    GA2T_CHECK(env.reset());
    ::ga2::store<uint32_t>(a, 0x12345678u);
    ::ga2::store<uint32_t>(b, 0x12345678u);
    ::ga2::store<uint32_t>(c, 0xabcdef01u);
    ::ga2::store<uint32_t>(d, 0x76543210u);
    enter(env, kAddr_Game_C04371);
    GA2T_CHECK(Game_C04371(::ga2::gptr<void>(self)) == -1);
    GA2T_CHECK(get(*env.ctx, 2u) == 0xffffffffffffffffull && get(*env.ctx, 5u) == 0xffffffffabcdef01ull);
    checkReturn(*env.ctx, kAddr_Game_C04371, 0x58u);
}
void testLinkedAllocationStores(RuntimeEnv &env)
{
    GA2T_CHECK(env.reset());
    seedHeap();
    enter(env, kAddr_Game_C04018, self);
    Game_C04018(::ga2::gptr<void>(self));
    const uint32_t node = ::ga2::load<uint32_t>(self + 4u);
    const uint32_t vector = ::ga2::load<uint32_t>(self + 8u);
    GA2T_CHECK(::ga2::load<uint32_t>(self + 0x10u) == 0u);
    GA2T_CHECK(node != 0u && vector != 0u);
    GA2T_CHECK(get(*env.ctx, 5u) ==
#if GA2_DISC_IS(MUGEN_2)
               0x001fdef8u
#elif GA2_DISC_IS(EIGOU_1)
               0x00222378u
#elif GA2_DISC_IS(ZETTAI)
               0x001fc450u
#elif GA2_DISC_IS(MUGEN_1)
               0x00215a00u
#else
               0x00216760u
#endif
    );
    GA2T_CHECK(::ga2::load<uint32_t>(node + 0x3cu) ==
#if GA2_DISC_IS(ZETTAI)
               0x001fc450u
#elif GA2_DISC_IS(MUGEN_1)
               0x00215a00u
#elif GA2_DISC_IS(MUGEN_2)
               0x001fdef8u
#elif GA2_DISC_IS(EIGOU_1)
               0x00222378u
#else
               0x00216760u
#endif
    );
    GA2T_CHECK(::ga2::load<uint32_t>(node + 0x40u) == self);
    GA2T_CHECK(get(*env.ctx, 2u) == node + 0x10u && get(*env.ctx, 3u) == 0x20u);
    checkReturn(*env.ctx, kAddr_Game_C04018, 0x58u);
    GA2T_CHECK(::ga2::load<uint64_t>(stack - 8u) == ra);

    // Exercise the typed/context-free path with a valid allocator arena too.
    GA2T_CHECK(env.reset());
    seedHeap();
    enter(env, 0xdeadbeefu, self);
    Game_C04018(::ga2::gptr<void>(self));
    const uint32_t plainNode = ::ga2::load<uint32_t>(self + 4u);
    const uint32_t plainVector = ::ga2::load<uint32_t>(self + 8u);
    GA2T_CHECK(plainNode != 0u && plainVector != 0u);
    GA2T_CHECK(::ga2::load<uint32_t>(plainNode + 0x3cu) ==
#if GA2_DISC_IS(ZETTAI)
               0x001fc450u
#elif GA2_DISC_IS(MUGEN_1)
               0x00215a00u
#elif GA2_DISC_IS(MUGEN_2)
               0x001fdef8u
#elif GA2_DISC_IS(EIGOU_1)
               0x00222378u
#else
               0x00216760u
#endif
    );
    GA2T_CHECK(::ga2::load<uint32_t>(plainNode + 0x40u) == self);
}
}

int runCallO5Tests()
{
    const int before = ::ga2test::counters().failures;
    RuntimeEnv env;
    if (!env.ready)
    {
        GA2T_CHECK(false);
        return ::ga2test::counters().failures - before;
    }
    testRuntimeAlias(env);
    testSingletonBits(env);
    testCopyTableComparisons(env);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    testSingletonInputWord(env);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    testRangeCopy(env);
#endif
    testLinkedAllocationStores(env);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runCallO5Tests);
}
GA2_END_DISC_NS
