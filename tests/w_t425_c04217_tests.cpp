#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t90.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void textureSlot(bool guest, bool invalid)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t s = 0x900000u, path = 0x910000u, node = 0x920000u;
    constexpr uint32_t poolNodes = 0x00a00000u, releasedNode = 0x00940000u;
    constexpr uint32_t old = s + (GA2_FAMILY_IS(A) ? 0x88u : 0x90u);
    constexpr uint32_t timer = s + (GA2_FAMILY_IS(A) ? 0x9cu : 0xacu);
    put32(kData_Word_2cd9a8_t90, 0x930000u);
    // C04219 sends a nonzero old-slot node through C00195 into this free-node pool.
    put32(poolNodes + 0x10u, 0u);
    put32(kData_Obj_NodePool_C00038 + 8u, poolNodes);
    put32(kData_Obj_NodePool_C00038 + 0xcu, 0u);
    put32(kData_Obj_NodePool_C00038 + 0x10u, 0u);
    put32(kData_Obj_NodePool_C00038 + 0x14u, 0u);
    put32(old, invalid ? 0u : releasedNode);
    put32(kData_NodeList_7fb700, node + 0x1cu);
    put32(node + 0x1cu, kData_NodeList_7fb700);
    put32(node + 0x18u, 4u);
    std::memcpy(mem(node + 0x34u), "ship", 5);
    if (invalid) std::memset(mem(path), 'x', 0x90u);
    else std::memcpy(mem(path), "dir/ship.agi", 13);
    for (uint32_t a = s + 0x74u; a < old; a += 4u)
        put32(a, a - s);
    put32(timer, 7u);
    invoke<&Game_ReplaceCachedTexture_C04217>(env, guest, kAddr_Game_ReplaceCachedTexture_C04217,
        gptr<void>(s), gptr<const char>(path), uint64_t(0), 77u, 1.f, 2.f, 3.f, 0.75f, 4.f, 5.f);
    for (uint32_t a = old; a < timer; a += 4u)
        GA2T_CHECK(get32(a) == 0x74u + a - old);
    GA2T_CHECK(get32(kData_Obj_NodePool_C00038 + 0x10u) == (invalid ? 0u : 1u));
    GA2T_CHECK(get32(kData_Obj_NodePool_C00038 + 0xcu) == (invalid ? 0u : poolNodes));
    GA2T_CHECK(get32(kData_Obj_NodePool_C00038 + 8u) == (invalid ? poolNodes : 0u));
    if (!invalid) GA2T_CHECK(get32(poolNodes + 8u) == releasedNode);
    GA2T_CHECK(get32(s + 0x74u) == (invalid ? 0u : node));
    GA2T_CHECK(get32(node + 0x18u) == (invalid ? 4u : 5u));
    GA2T_CHECK(get32(s + 0x78u) == floatBitsOf(1.f));
    GA2T_CHECK(get32(s + 0x7cu) == floatBitsOf(2.f));
    GA2T_CHECK(get32(s + 0x80u) == floatBitsOf(3.f));
    GA2T_CHECK(get32(s + 0x84u) == 0x80808080u);
#if !GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(s + 0x88u) == floatBitsOf(4.f));
    GA2T_CHECK(get32(s + 0x8cu) == floatBitsOf(5.f));
#endif
    GA2T_CHECK(get32(timer) == 0u && get32(timer + 4u) == floatBitsOf(1.5f));
    GA2T_CHECK(get32(timer + 8u) == 77u);
    GA2T_CHECK(env.preserved());
}
}
int runW425C04217()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        textureSlot(guest, false);
        textureSlot(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW425C04217);
}
GA2_END_DISC_NS
