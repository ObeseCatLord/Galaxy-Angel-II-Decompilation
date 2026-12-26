#include "ga2gen.h"
#include "ga2/vu0.h"
#include "w_t181_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf524 = 0x00ca0000u;
constexpr uint32_t kRowsA524 = 0x00ca2000u;
constexpr uint32_t kRowsB524 = 0x00ca3000u;
constexpr uint32_t kManager524 = 0x00ca4000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry524 = 0x002904f8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry524 = 0x002aca18u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry524 = 0x00292008u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry524 = 0x002baa60u;
#else
constexpr uint32_t kEntry524 = 0x002ada98u;
#endif
constexpr uint32_t kListGlobals524[] = {0x004e6598u,0x00504120u,0x004e8218u,0x005129a0u,0x005055a0u};
constexpr uint32_t kCountGlobals524[] = {0x002ccb20u,0x002e9070u,0x002ce640u,0x002f7120u,0x002ea120u};
constexpr uint32_t kManagerGlobals524[] = {0x002d3d80u,0x002f0380u,0x002d5880u,0x002fe480u,0x002f1440u};
constexpr uint32_t kPendingGlobals524[] = {0x002ccb18u,0x002e9068u,0x002ce638u,0x002f7118u,0x002ea118u};
constexpr uint32_t kBaseTables524[] = {0x002d3f98u,0x002f0598u,0x002d5a98u,0x002fe698u,0x002f1658u};

uint32_t read32(uint32_t address)
{
    uint32_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}
uint64_t read64(uint32_t address)
{
    uint64_t value;
    std::memcpy(&value, mem(address), sizeof(value));
    return value;
}

void seedCamera524(uint32_t self)
{
    std::memset(mem(kRowsA524), 0, 0x100u);
    std::memset(mem(kRowsB524), 0, 0x100u);
    std::memset(mem(kManager524), 0, 0x40u);
    put32(kListGlobals524[GA2_DISC], kRowsA524);
    put32(kListGlobals524[GA2_DISC] + 4u, kRowsB524);
    put32(kRowsA524 + 4u, 0x00ca5000u);
    put32(kRowsA524 + 8u, 0x00ca5038u);
    put32(kRowsB524 + 4u, 0x00ca6000u);
    put32(kRowsB524 + 8u, 0x00ca6014u);
    put32(kCountGlobals524[GA2_DISC], 2u); // decrement to one; avoid global list release
    put32(kPendingGlobals524[GA2_DISC], 0u);
    put32(kPendingGlobals524[GA2_DISC] + 4u, 0u);
    put32(kManagerGlobals524[GA2_DISC], kManager524);
    // C00491/C00492 take their early return when the manager's +8 word is clear.
    put32(self + 0xc8u, 0xdeadbeefu);
    ::ga2::vu0::set(0u, _mm_set_ps(1.f, 0.f, 0.f, 0.f));
}

void runDestructor524(bool guest, uint32_t flags)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    env.prepare();
    t181test::seedDefaultHeap();
    const uint32_t before = t181test::heapUsed();
    const uint32_t self = (flags & 1u) ? C00059(0x200u).addr : kSelf524;
    GA2T_CHECK(self != 0u);
    if (!self) return;
    std::memset(mem(self), 0, 0x200u);
    seedCamera524(self);
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    (void)invoke<&CCameraViewCamera_vfn_1>(env, guest, kEntry524, gptr<void>(self), flags);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(t181test::heapUsed() == before);
    GA2T_CHECK(read32(kRowsA524 + 8u) == 0x00ca5000u);
    GA2T_CHECK(read32(kRowsB524 + 8u) == 0x00ca6000u);
    GA2T_CHECK(read32(kCountGlobals524[GA2_DISC]) == 1u);
    if ((flags & 1u) == 0u)
    {
        GA2T_CHECK(read32(self + 0xc8u) == kBaseTables524[GA2_DISC]);
        GA2T_CHECK(read64(initialSp - 0x20u) == pattern(16u));
        GA2T_CHECK(read64(initialSp - 0x18u) == pattern(17u));
        GA2T_CHECK(read64(initialSp - 0x10u) == kReturn);
        GA2T_CHECK(read32(self + 0xd0u) == 0x3f800000u);
        GA2T_CHECK(read32(self + 0xd4u) == 0u);
        GA2T_CHECK(read32(self + 0xd8u) == 0u);
        GA2T_CHECK(read32(self + 0xdcu) == 0u);
        GA2T_CHECK(read32(self + 0xe0u) == 0u);
        GA2T_CHECK(read32(self + 0xe4u) == 0x3f800000u);
        GA2T_CHECK(read32(self + 0xe8u) == 0u);
        GA2T_CHECK(read32(self + 0xecu) == 0u);
        GA2T_CHECK(read32(self + 0xf0u) == 0u);
        GA2T_CHECK(read32(self + 0xf4u) == 0u);
        GA2T_CHECK(read32(self + 0xf8u) == 0x3f800000u);
        GA2T_CHECK(read32(self + 0xfcu) == 0u);
        GA2T_CHECK(read32(self + 0x100u) == 0u);
        GA2T_CHECK(read32(self + 0x104u) == 0u);
        GA2T_CHECK(read32(self + 0x108u) == 0u);
        GA2T_CHECK(read32(self + 0x10cu) == 0x3f800000u);
    }
}
}

int runW524C06507()
{
    const int before = counters().failures;
    for (bool guest : {false, true})
        for (uint32_t flags : {0u, 1u, 2u, 0xffffffffu})
            runDestructor524(guest, flags);
    return counters().failures - before;
}
GA2T_REGISTER(runW524C06507);
}
GA2_END_DISC_NS
