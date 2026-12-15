#include "ga2gen.h"
#include "test_support.h"

#include "ga2/abi.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ps2_memory.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
using namespace ::ga2test;
using ::ga2::gptr;

namespace
{
constexpr uint32_t kBase = 0x00110000u;
constexpr uint32_t kNext = 0x00111000u;
constexpr uint32_t kStack = 0x00120000u;
void put32(uint32_t p, uint32_t v)
{
    std::memcpy(mem(p), &v, sizeof(v));
}
uint32_t get32(uint32_t p)
{
    uint32_t v;
    std::memcpy(&v, mem(p), sizeof(v));
    return v;
}
uint64_t low(__m128i x)
{
    return static_cast<uint64_t>(_mm_cvtsi128_si64(x));
}
void set(R5900Context &c, unsigned r, uint64_t v)
{
    ::ga2::abi::setScalarReg(c.r[r], v);
}
uint64_t initialLow(unsigned r)
{
    return 0xabcdef0000000000ull + r;
}
uint64_t initialHigh(unsigned r)
{
    return 0x1234000000000000ull + r;
}
void checkVector(const R5900Context &c, unsigned r, uint64_t high, uint64_t lowValue)
{
    const __m128i expected = _mm_set_epi64x(static_cast<int64_t>(high), static_cast<int64_t>(lowValue));
    GA2T_CHECK(std::memcmp(&c.r[r], &expected, sizeof(expected)) == 0);
}
R5900Context &entry(uint32_t pc)
{
    auto &c = *::ga2::g_env.ctx;
    c = R5900Context{};
    c.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
    c.vu0_q = 1.0f;
    c.pc = pc;
    c.branch_pc = 0x76543210u;
    for (unsigned r = 1; r < 32u; ++r)
        c.r[r] = _mm_set_epi64x(static_cast<int64_t>(initialHigh(r)), static_cast<int64_t>(initialLow(r)));
    set(c, 29u, kStack);
    set(c, 31u, 0x123450u);
    return c;
}
void checkSaved(const R5900Context &c, bool hasS2 = false)
{
    checkVector(c, 16u, initialHigh(16u), initialLow(16u));
    checkVector(c, 17u, initialHigh(17u), initialLow(17u));
    if (hasS2)
        checkVector(c, 18u, initialHigh(18u), initialLow(18u));
}
void checkReturn(const R5900Context &c, uint32_t entryPc, uint32_t jrOffset, uint32_t frameSize, uint32_t raOffset,
                 bool hasS2 = false)
{
    GA2T_CHECK(c.pc == 0x123450u);
    GA2T_CHECK(c.branch_pc == entryPc + jrOffset);
    GA2T_CHECK(!c.in_delay_slot);
    checkVector(c, 29u, initialHigh(29u), kStack);
    checkVector(c, 31u, initialHigh(31u), 0x123450u);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - frameSize + raOffset) == 0x123450u);
    checkSaved(c, hasS2);
}
void checkTailReturn(const R5900Context &c)
{
    GA2T_CHECK(c.pc == 0x123450u);
    GA2T_CHECK(c.branch_pc == kAddr_C00060 + 0x28u);
    GA2T_CHECK(!c.in_delay_slot);
    checkVector(c, 29u, initialHigh(29u), kStack);
    checkVector(c, 31u, initialHigh(31u), 0x123450u);
    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == 0x123450u);
    checkSaved(c);
}
uint32_t defaultHeap()
{
    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    return heaps[GA2_DISC];
}
void testC00676()
{
    auto &c = entry(kAddr_C00676);
    set(c, 4u, 0u);
    set(c, 5u, 0x1234567800000000ull);
    C00676(gptr<void>(0u), 0x1234567800000000ull);
    checkReturn(c, kAddr_C00676, 0x4cu, 0x20u, 0x10u);
    checkVector(c, 2u, initialHigh(2u), 0u);
    checkVector(c, 4u, initialHigh(4u), 0u);
    GA2T_CHECK(get32(0u) == 0u && get32(4u) == 0u);

    constexpr uint32_t heaps[]{0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
    put32(heaps[GA2_DISC] + 0x14u, 0u);
    put32(heaps[GA2_DISC] + 0x20u, 0u);
    put32(heaps[GA2_DISC] + 0x24u, 0u);
    put32(kBase, 0x87654321u);
    put32(kBase + 4u, kNext);
    entry(kAddr_C00676);
    set(c, 4u, kBase);
    set(c, 5u, 0x1234567800000000ull);
    C00676(gptr<void>(kBase), 0u);
    checkReturn(c, kAddr_C00676, 0x4cu, 0x20u, 0x10u);
    checkVector(c, 4u, initialHigh(4u), kBase);
    GA2T_CHECK(get32(kBase) == 0u && get32(kBase + 4u) == 0u);

    entry(kAddr_C00676);
    set(c, 4u, 0u);
    set(c, 5u, 0xabcdef0000000001ull);
    C00676(gptr<void>(0u), 0xabcdef0000000001ull);
    checkTailReturn(c);
}

void testC00212()
{
    constexpr uint32_t slots[]{0x004e90e8u, 0x00506c68u, 0x004ead68u, 0x005154e8u, 0x005080e8u};
    const uint32_t slot = slots[GA2_DISC];
    put32(slot, 0u);
    put32(slot + 4u, kBase);
    auto &c = entry(kAddr_C00212);
    C00212();
    GA2T_CHECK(low(c.r[2]) == (GA2_DISC == 0 || GA2_DISC == 2 ? 0x004f0000u
                               : GA2_DISC == 1                ? 0x00500000u
                                                              : 0x00510000u));
    GA2T_CHECK(low(c.r[4]) == 0u);
    checkVector(c, 2u, initialHigh(2u), low(c.r[2]));
    checkVector(c, 4u, initialHigh(4u), 0u);
    checkReturn(c, kAddr_C00212, 0x5cu, 0x20u, 0x18u, true);

    entry(kAddr_C00212);
    set(c, 4u, 0u);
    put32(slot, defaultHeap());
    put32(slot + 4u, kBase);
    put32(kBase + 0x88u, kNext);
    put32(kNext + 0x88u, 0u);
    C00212();
    checkReturn(c, kAddr_C00212, 0x5cu, 0x20u, 0x18u, true);
    GA2T_CHECK(get32(slot + 4u) == kBase);
    GA2T_CHECK(get32(kBase + 0x88u) == kNext && get32(kNext + 0x88u) == 0u);
}

void testC00293()
{
    put32(kBase + 0x14u, 0u);
    auto &c = entry(kAddr_C00293);
    set(c, 4u, kBase);
    C00293(gptr<void>(kBase));
    checkReturn(c, kAddr_C00293, 0x40u, 0x10u, 8u);
    GA2T_CHECK(low(c.r[2]) == 0u && low(c.r[5]) == 0u);
    checkVector(c, 2u, initialHigh(2u), 0u);
    checkVector(c, 5u, initialHigh(5u), 0u);

    put32(kBase + 0x14u, kNext);
    entry(kAddr_C00293);
    set(c, 4u, kBase);
    C00293(gptr<void>(kBase));
    checkReturn(c, kAddr_C00293, 0x40u, 0x10u, 8u);
    GA2T_CHECK(get32(kBase + 0x14u) == 0u);
}

void testC00345()
{
    put32(kBase + 0x48u, 0u);
    auto &c = entry(kAddr_C00345);
    set(c, 4u, kBase);
    set(c, 5u, 0x1234567800000000ull);
    C00345(gptr<void>(kBase), 0u);
    checkReturn(c, kAddr_C00345, 0x5cu, 0x20u, 0x10u);
    GA2T_CHECK(low(c.r[4]) == kBase && low(c.r[2]) == 0u);
    GA2T_CHECK(low(c.r[5]) == 0x1234567800000000ull);
    checkVector(c, 2u, initialHigh(2u), 0u);
    checkVector(c, 4u, initialHigh(4u), kBase);
    checkVector(c, 5u, initialHigh(5u), 0x1234567800000000ull);

    put32(kBase + 0x48u, kNext);
    entry(kAddr_C00345);
    set(c, 4u, kBase);
    set(c, 5u, 0x1234567800000001ull);
    C00345(gptr<void>(kBase), 1u);
    checkTailReturn(c);
    GA2T_CHECK(get32(kBase + 0x48u) == 0u);
}

void testC01793()
{
    put32(kBase, 0u);
    auto &c = entry(kAddr_C01793);
    set(c, 4u, kBase);
    set(c, 5u, 0x8000000000000000ull);
    C01793(gptr<void>(kBase), 0u);
    checkReturn(c, kAddr_C01793, 0x5cu, 0x20u, 0x10u);
    GA2T_CHECK(low(c.r[4]) == kBase && low(c.r[2]) == 0u);
    GA2T_CHECK(low(c.r[5]) == 0x8000000000000000ull);
    checkVector(c, 2u, initialHigh(2u), 0u);
    checkVector(c, 4u, initialHigh(4u), kBase);
    checkVector(c, 5u, initialHigh(5u), 0x8000000000000000ull);

    put32(kBase, kNext);
    entry(kAddr_C01793);
    set(c, 4u, kBase);
    set(c, 5u, 0x8000000000000001ull);
    C01793(gptr<void>(kBase), 1u);
    checkTailReturn(c);
    GA2T_CHECK(get32(kBase) == 0u);
}

void testC03367()
{
    for (unsigned off : {0u, 0x14u, 0x28u, 0x3cu, 0x50u})
        put32(kBase + off, 0xdeadbeefu);
    auto &c = entry(kAddr_C03367);
    set(c, 4u, kBase);
    set(c, 5u, 0x1234567800000000ull);
    C03367(gptr<void>(kBase), 0u);
    checkReturn(c, kAddr_C03367, 0x4cu, 0x20u, 0x10u);
    GA2T_CHECK(low(c.r[2]) == UINT64_MAX && low(c.r[4]) == kBase);
    checkVector(c, 2u, initialHigh(2u), UINT64_MAX);
    checkVector(c, 4u, initialHigh(4u), kBase);
    for (unsigned off : {0u, 0x14u, 0x28u, 0x3cu, 0x50u})
        GA2T_CHECK(get32(kBase + off) == 0u);

    for (unsigned off : {0u, 0x14u, 0x28u, 0x3cu, 0x50u})
        put32(kBase + off, 0xdeadbeefu);
    entry(kAddr_C03367);
    set(c, 4u, 0u);
    set(c, 5u, 0x1234567800000001ull);
    C03367(gptr<void>(0u), 1u);
    checkTailReturn(c);
}
}

int runWCallO1()
{
    const int before = counters().failures;
    struct RuntimeEnv
    {
        ::ga2::Env previousEnv = ::ga2::g_env;
        uint8_t *previousArena = ::ga2::g_arena;
        PS2Runtime runtime;
        R5900Context seed{};
        uint8_t *ram = nullptr;
        R5900Context *ctx = nullptr;
        bool ready = false;

        RuntimeEnv()
        {
            ready = runtime.memory().initialize();
            if (!ready)
                return;
            ram = runtime.memory().getRDRAM();
            seed.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
            seed.vu0_q = 1.0f;
            runtime.eeScheduler().reset(ram, seed);
            runtime.eeScheduler().bindMainContextForSyscall(seed, ram);
            ctx = runtime.eeScheduler().currentContext();
            if (!ctx)
            {
                ready = false;
                return;
            }
            ::ga2::g_arena = ram;
            ::ga2::g_env = ::ga2::Env{ram, ctx, &runtime, 0u};
        }

        ~RuntimeEnv()
        {
            ::ga2::g_env = previousEnv;
            ::ga2::g_arena = previousArena;
        }
    } env;
    GA2T_CHECK(env.ready);
    if (!env.ready)
        return counters().failures - before;
    testC00676();
    testC00212();
    testC00293();
    testC00345();
    testC01793();
    testC03367();
    return counters().failures - before;
}
GA2T_REGISTER(runWCallO1);
}
GA2_END_DISC_NS
