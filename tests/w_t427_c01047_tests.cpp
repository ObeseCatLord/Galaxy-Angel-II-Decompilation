#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n1.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
// Globals from the initial table load, slot calls and action 1 query on each disc.
constexpr uint32_t tables[]{0x2bceac, 0x2d93ac, 0x2be9ac, 0x2e742c, 0x2da454};
constexpr uint32_t slots[]{0x2b68e0, 0x2d2de0, 0x2b83e0, 0x2e0e60, 0x2d3e60};
constexpr uint32_t managers[]{0x2b6640, 0x2d2b40, 0x2b8140, 0x2e0bc0, 0x2d3bc0};
constexpr uint32_t self = 0xb00000, table = 0xb01000, slot = 0xb02000, holder = 0xb03000;
constexpr uint32_t manager = 0xb04000, handlers = 0xb05000, panel = 0xb06000, vtable = 0xb07000;
constexpr uint32_t firstFlag = slot + (GA2_DISC_IS(EIGOU_1) ? 0xd0 : 0xa8);
void checkCallbackFrame(const Seen &call)
{
    // Only the native bridge adds a callout frame. A guest jalr sets its own return PC.
    const bool bridge = call.ra == 0x10u;
    GA2T_CHECK(call.sp == kStack - 0x30u - (bridge ? kCalloutGap : 0u));
    GA2T_CHECK(call.frame[bridge ? 4u : 2u] == kReturn);
}
void setup(Env &env, uint32_t action, uint32_t flags)
{
    env.prepare();
    put32(tables[GA2_DISC], table);
    put32(slots[GA2_DISC], slot);
    put32(managers[GA2_DISC], holder);
    put32(holder, manager);
    vtableSlot(manager + 0x34, handlers, 0x38, -16, stubAddress(0));
    vtableSlot(manager + 0x34, handlers, 0x28, 12, stubAddress(1));
    for (uint32_t i = 0; i < 2; ++i)
    {
        const uint32_t object = panel + i * 0x100;
        const uint32_t methods = vtable + i * 0x100;
        put32(table + 8 + i * 4, object);
        put32(object + 0xc, action);
        vtableSlot(object + 0x18, methods, 0x18, i ? 8 : -8, stubAddress(2));
        vtableSlot(object + 0x18, methods, 0x30, i ? -4 : 4, stubAddress(3));
    }
    put32(self + 8, flags);
    put32(self + 0x18, floatBitsOf(32.f));
    put32(self + 0x1c, floatBitsOf(96.f));
    put32(self + 0x20, floatBitsOf(16.f));
    put32(self + 0x24, floatBitsOf(-1.f));
    put32(self + 0x28, floatBitsOf(0.375f));
    stubs().peekAddress = self + 0x14;
}
void run(Env &env, bool guest, float dt)
{
    invoke<&C01047>(env, guest, kAddr_C01047, gptr<void>(self), dt);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get64(kStack - 0x10) == kReturn);
    GA2T_CHECK(get32(kStack - 8) == 0x3f000014u);
}
void activation(bool guest, uint32_t action)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env, action, 0x80);
    put32(firstFlag + 0x48, 1);
    run(env, guest, 0.125f);
    GA2T_CHECK(get32(self + 8) == (action ? 0x84u : 0x80u));
    GA2T_CHECK(get32(self + 0x28) == floatBitsOf(action ? 0.f : 0.375f));
    GA2T_CHECK(get32(firstFlag + 0x48) == (action ? 3u : 1u));
    GA2T_CHECK(get32(firstFlag + 0x54) == floatBitsOf(action ? 0.125f : 0.f));
    GA2T_CHECK(stubs().seen.empty());
}
void query(bool guest, uint32_t action, float dt, bool busy, uint64_t answer)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env, action, 4);
    put32(firstFlag + 3 * 0x48, busy);
    stubs().results[0] = {answer};
    put32(self + 0x24, 0);
    put16(kData_CurveTable + 2 * 625, 1024);
    run(env, guest, dt);
    const bool queried = dt >= 0.125f && !busy && action == 1;
    const bool dispatched = queried && answer;
    GA2T_CHECK(get32(self + 0x28) == floatBitsOf(0.375f + dt));
    GA2T_CHECK(get32(self + 0x24) == floatBitsOf(dispatched ? 0.f : dt));
    GA2T_CHECK(stubs().seen.size() == (queried ? 1u : 0u) + (dispatched ? 1u : 2u));
    if (queried && !stubs().seen.empty())
    {
        const auto &q = stubs().seen[0];
        GA2T_CHECK(q.stub == 0 && q.a0 == manager - 16 && q.a1 == 1);
        checkCallbackFrame(q);
    }
    if (dispatched && stubs().seen.size() == 2)
    {
        const auto &d = stubs().seen[1];
        GA2T_CHECK(d.stub == 1 && d.a0 == manager + 12 && d.a1 == 0);
        GA2T_CHECK(get32(self + 0x18) == floatBitsOf(32.f));
    }
}
void slide(bool guest, uint32_t index, int32_t delta, float dt, uint32_t next, float expected)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env, 0, 0);
    put32(self + 0x14, index);
    put32(panel + index * 0x100 + 0x14, delta);
    // Curve 6 at 0.25 returns 1/4, at 1.0 returns 1.
    put16(kData_CurveTable + 2 * 625, 1024);
    put16(kData_CurveTable + 2 * 699, 4096);
    run(env, guest, dt);
    GA2T_CHECK(get32(self + 0x14) == next);
    GA2T_CHECK(get32(self + 0x1c) == floatBitsOf(next ? 640.f : 0.f));
    GA2T_CHECK(get32(self + 0x20) == floatBitsOf(32.f));
    GA2T_CHECK(get32(self + 0x24) == floatBitsOf(dt >= 0.5f ? -1.f : dt));
    GA2T_CHECK(get32(self + 0x18) == floatBitsOf(expected));
    const auto &calls = stubs().seen;
    GA2T_CHECK(calls.size() == 4);
    if (calls.size() != 4)
        return;
    GA2T_CHECK(calls[0].stub == 2 && calls[0].a0 == panel + (index ? 0x108 : -8) && calls[0].a1 == 0);
    GA2T_CHECK(calls[1].stub == 2 && calls[1].a0 == panel + (next ? 0x108 : -8) && calls[1].a1 == 1);
    GA2T_CHECK(calls[0].peek == next && calls[1].peek == next);
    checkCallbackFrame(calls[0]);
    GA2T_CHECK(calls[2].stub == 3 && calls[2].a0 == panel + 4 && calls[2].f12 == floatBitsOf(0.f - expected));
    GA2T_CHECK(calls[3].stub == 3 && calls[3].a0 == panel + 0xfc &&
               calls[3].f12 == floatBitsOf(640.f - expected));
}
} // namespace
int runW427C01047()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        activation(guest, 0);
        activation(guest, 1);
        query(guest, 1, 0.0625f, false, 1);
        query(guest, 1, 0.125f, false, 0);
        query(guest, 1, 0.125f, false, 0x100000000ull);
        query(guest, 2, 0.125f, true, 1);
        query(guest, 3, 0.125f, false, 1);
        slide(guest, 0, 1, 0.125f, 1, 184.f);
        slide(guest, 1, -1, 0.125f, 0, 24.f);
        slide(guest, 0, 2, 0.5f, 0, 0.f);
        slide(guest, 0, 1, 0.75f, 1, 640.f);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW427C01047);
} // namespace tests
GA2_END_DISC_NS
