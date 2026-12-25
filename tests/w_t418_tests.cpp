// Enter the two dispatch targets directly, with the same live inputs as their parent routines.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t6.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

void range418(Env &env)
{
    constexpr uint32_t self = 0x900000, rows = 0x910000, row = rows + 0x20;
    struct Case { uint32_t cursor; int64_t delta; int32_t sum, stored, result; uint32_t branch; };
    const Case cases[] = {
        {0, -4, -4, 7, 7, 0x28}, {0, -3, -3, -3, 0, 0x20},
        {5, 2, 7, 7, 0, 0x20}, {7, 1, 8, -3, 1, 0x3c},
        {0xffffffffu, 2, 1, 1, 0, 0x20}, {0x7fffffffu, 1, INT32_MIN, 7, 7, 0x28}
    };
    for (const auto &c : cases)
    {
        env.prepare();
        set(env.ctx, 2, c.cursor);
        put32(self + 0x50, 1);
        put32(row + 0x10, 0x77777777);
        put32(row + 0x14, -3);
        put32(row + 0x18, 7);
        auto result = invoke<&C04090>(env, true, kAddr_C04090, gptr<void>(self), c.delta,
                                     gptr<void>(row), gptr<void>(rows));
        GA2T_CHECK(result == static_cast<uint64_t>(c.result));
        GA2T_CHECK(get32(row + 0x10) == static_cast<uint32_t>(c.stored));
        GA2T_CHECK(get(env.ctx, 3) == static_cast<uint64_t>(c.sum));
        GA2T_CHECK(get(env.ctx, 4) == row && get(env.ctx, 5) == static_cast<uint64_t>(-3));
        GA2T_CHECK(env.ctx.branch_pc == kAddr_C04090 + c.branch && env.ctx.pc == kReturn);
        GA2T_CHECK(env.preserved());
    }
    // The cursor destination overlaps the selector. The new selector chooses row one.
    env.prepare();
    set(env.ctx, 2, 0);
    put32(self + 0x50, 0);
    put32(rows + 0x10, 99);
    put32(row + 0x10, -9);
    put32(row + 0x14, -7);
    put32(row + 0x18, -2);
    auto r = invoke<&C04090>(env, true, kAddr_C04090, gptr<void>(self), int64_t{1},
                              gptr<void>(self + 0x40), gptr<void>(rows));
    GA2T_CHECK(r == static_cast<uint64_t>(-2) && get32(self + 0x50) == 1);
    GA2T_CHECK(get32(rows + 0x10) == 99 && get32(row + 0x10) == static_cast<uint32_t>(-2));
}

void texture418(Env &env)
{
    constexpr uint32_t table = kData_Table_2ea480 + 0x40;
    for (unsigned i = 0; i < 32; ++i)
        mem(table)[i] = static_cast<uint8_t>(255 - i * 7);
    for (uint64_t w : {1, 16, 17, 32, 33, 48, 49, 64})
        for (uint64_t h = 1; h <= 64; ++h)
        {
            env.prepare();
            const uint64_t index = (h - 1) / 8 * 4 + (w - 1) / 16;
            const auto n = invoke<&C04682>(env, true, kAddr_C04682, uint64_t{2}, w, h);
            GA2T_CHECK(n == 256 - index * 7 && get(env.ctx, 3) == index);
            GA2T_CHECK(env.ctx.branch_pc == kAddr_C04682 + 0x1dc && env.ctx.pc == kReturn);
        }
    struct Size { uint64_t w, h, columns, count; };
    const Size sizes[] = {{65, 1, 2, 2}, {64, 65, 1, 2}, {129, 256, 3, 12},
                          {0x100000001ull, 1, 1, 1}, {1, 0x100000001ull, 1, 1},
                          {0xffffffffu, 65, 0, 0}, {0x400000, 0x400000, 65536, 0x100000000ull},
                          {0x400000, 0x200000, 65536, 0x80000000u}};
    for (auto c : sizes)
    {
        env.prepare();
        const auto n = invoke<&C04682>(env, true, kAddr_C04682, uint64_t{2}, c.w, c.h);
        GA2T_CHECK(n == static_cast<uint64_t>(static_cast<int32_t>(c.count)));
        GA2T_CHECK(get(env.ctx, 3) == c.columns && env.ctx.lo == n && env.ctx.hi == c.count / 0x100000000ull);
        GA2T_CHECK(env.ctx.branch_pc == kAddr_C04682 + 0x194 && env.ctx.pc == kReturn);
        GA2T_CHECK(env.preserved());
    }
}
}
int runW418Entries()
{
    const int before = ::ga2test::counters().failures;
    ::t115test::Env env;
    GA2T_CHECK(env.ok);
    if (env.ok)
    {
        range418(env);
        texture418(env);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW418Entries);
}
GA2_END_DISC_NS
