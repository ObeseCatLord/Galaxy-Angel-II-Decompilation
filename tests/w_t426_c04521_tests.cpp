#include "ga2gen.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

void rewindCase(bool guest, unsigned kind)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
    env.prepare();
    constexpr uint32_t s = 0x910000u, input = 0x920000u, base = 0x930000u;
    constexpr uint32_t current = base + 0x100u, previous = current - 0x40u;
    constexpr uint32_t head = s + 0x34u, node = 0x940000u, data = 0x950000u;
    put32(input, 0x12345678u);
    put32(s, 2u);
    put32(s + 4u, base);
    put32(s + 0x1cu, kind ? current : base);
    put32(s + 0x30u, 7u);
    put32(current, 0x40u);
    put16(current + 0x28u, kind == 1 ? 0xffffu : 3u);
    put32(current + 0x2cu, 0x789u);
    put32(previous + 0x24u, kind == 1 ? 77u : 0u);
    std::memcpy(mem(previous + 4u), "dir/item.bin", 13);
    put32(head, kind == 3 ? node : head);
    put32(head + 4u, kind == 3 ? node : head);
    put32(node, head);
    put32(node + 4u, head);
    put32(node + 8u, data);
    std::memcpy(mem(data + 4u), "item", 5);
    const auto result = invoke<&C04521>(env, guest, kAddr_C04521, gptr<void>(s), gptr<const void>(input));
    GA2T_CHECK(result == (kind == 2 ? 15u : 0u));
    GA2T_CHECK(get32(s + 0x24u) == 0x12345678u);
    GA2T_CHECK(get32(s + 0x30u) == (kind ? 7u : 0u));
    GA2T_CHECK(get32(s + 0x1cu) == (kind ? previous : base));
    if (kind)
    {
        GA2T_CHECK(get32(s + 0xcu) == (kind == 1 ? current + 4u : current - 12u));
        GA2T_CHECK(get32(s + 0x20u) == 0x789u);
        GA2T_CHECK(get32(previous + 0x24u) == (kind == 1 ? 77u : kind == 3 ? data : 0u));
    }
    GA2T_CHECK(env.preserved());
}
}
int runW426C04521()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned kind = 0; kind < 4; ++kind)
            rewindCase(guest, kind);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW426C04521);
}
GA2_END_DISC_NS
