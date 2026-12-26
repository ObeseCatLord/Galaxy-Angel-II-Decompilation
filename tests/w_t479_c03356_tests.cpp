#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t172.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;

#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry479 = 0x001d3d80u;
constexpr uint32_t kCountSlot479 = 0x002cd9c4u;
constexpr uint32_t kTableSlot479 = 0x002cd9c8u;
constexpr uint32_t kFrameworkSlot479 = 0x002d3be4u;
constexpr uint32_t kDefaultHeap479 = 0x002b6420u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry479 = 0x001ebfb0u;
constexpr uint32_t kCountSlot479 = 0x002e9ff4u;
constexpr uint32_t kTableSlot479 = 0x002e9ff8u;
constexpr uint32_t kFrameworkSlot479 = 0x002f01e4u;
constexpr uint32_t kDefaultHeap479 = 0x002d2920u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry479 = 0x001d5820u;
constexpr uint32_t kCountSlot479 = 0x002cf4e4u;
constexpr uint32_t kTableSlot479 = 0x002cf4e8u;
constexpr uint32_t kFrameworkSlot479 = 0x002d56e4u;
constexpr uint32_t kDefaultHeap479 = 0x002b7f20u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry479 = 0x001f5fa0u;
constexpr uint32_t kCountSlot479 = 0x002f80e4u;
constexpr uint32_t kTableSlot479 = 0x002f80e8u;
constexpr uint32_t kFrameworkSlot479 = 0x002fe2e4u;
constexpr uint32_t kDefaultHeap479 = 0x002e09a0u;
#else
constexpr uint32_t kEntry479 = 0x001ecb90u;
constexpr uint32_t kCountSlot479 = 0x002eb0a4u;
constexpr uint32_t kTableSlot479 = 0x002eb0a8u;
constexpr uint32_t kFrameworkSlot479 = 0x002f12a4u;
constexpr uint32_t kDefaultHeap479 = 0x002d39a0u;
#endif
constexpr uint32_t kHeapBlock479 = 0x00900000u;
constexpr uint32_t kTableA479 = 0x00910000u;
constexpr uint32_t kTableB479 = 0x00911000u;
constexpr uint32_t kSource479 = 0x00920000u;
constexpr uint32_t kClump479 = 0x00921000u;
constexpr uint32_t kSourceFrames479 = 0x00922000u;
constexpr uint32_t kFramework479 = 0x00930000u;
constexpr uint32_t kAllocator479 = kFramework479 + 0x2cu;
constexpr uint32_t kClone479 = 0x00940000u;

uint64_t entrySp479(Env &env)
{
    return t115test::get(env.ctx, 29u);
}
void start479(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void checkFrame479(const Env &env, uint64_t entrySp)
{
    const uint32_t frame = static_cast<uint32_t>(entrySp) - 0x20u;
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(get64(frame + 0x00u) == pattern(16u));
    GA2T_CHECK(get64(frame + 0x08u) == pattern(17u));
    GA2T_CHECK(get64(frame + 0x10u) == kReturn);
}
void invalidIndex479(bool guest, int32_t index, uint32_t count)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    start479(env);
    put32(kCountSlot479, count);
    put32(kDefaultHeap479 - 0x18u, 0xabcdef01u);
    const uint64_t entrySp = entrySp479(env);
    const uint64_t result = invoke<&C03356>(env, guest, kEntry479, index);
    GA2T_CHECK(result == 0u);
    GA2T_CHECK(get32(kDefaultHeap479 - 0x18u) == 0xabcdef01u);
    GA2T_CHECK(stubs().seen.empty());
    checkFrame479(env, entrySp);
    GA2T_CHECK(env.preserved());
}
void validClone479(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    start479(env);
    ::t36test::seedHeap(kDefaultHeap479, kHeapBlock479, 0x1000u);

    // Reserve the clone header before copying the first frame.
    put32(kData_Word_AtomicStride_t172, 0x40u);
    put32(kData_Word_ClumpExtra_t172, 0x40u);
    put32(kClump479 + 0x20u, kSourceFrames479 + 0x200u);
    put32(kSourceFrames479 + 0x200u, 0x11223344u);
    constexpr int32_t index = 2;
    put32(kCountSlot479, 4u);
    put32(kTableSlot479, kTableA479);
    // Source base is read after allocation and CAxo construction. The selected record is index*0xa0 + 0x90.
    put32(kTableA479 + static_cast<uint32_t>(index) * 0xa0u + 0x90u, kSource479);
    put32(kSource479 + 4u, kClump479);
    put32(kClump479 + 4u, kSourceFrames479);
    put32(kClump479 + 8u, 1u);
    put32(kClump479 + 0x14u, 0u);
    put32(kClump479 + 0x1cu, 0u);
    put32(kSourceFrames479, 1u);
    put32(kSourceFrames479 + 0x0cu, 0xffffffffu);
    put32(kSourceFrames479 + 0x14u, 0xffffffffu);
    put32(kSourceFrames479 + 0x18u, 0u);
    put32(kSourceFrames479 + 0x1cu, 0xffffffffu);
    put32(kFrameworkSlot479, kFramework479);
    put32(kFramework479 + 0x2cu, kDefaultHeap479);
    put32(kAllocator479 + 4u, stubAddress(0));
    stubs().results[0] = {kClone479};

    const uint64_t entrySp = entrySp479(env);
    const uint64_t result = invoke<&C03356>(env, guest, kEntry479, index);
    const uint32_t object = static_cast<uint32_t>(result);
    GA2T_CHECK(object != 0u);
    GA2T_CHECK(get32(object) == 0u);
    GA2T_CHECK(get32(object + 4u) == kClone479);
    GA2T_CHECK(get32(kClone479 + 4u) == kClone479 + 0x40u);
    GA2T_CHECK(get32(kClone479 + 0x14u) == 0u);
    GA2T_CHECK(get32(kClone479 + 0x100u) == 0x11223344u);
    GA2T_CHECK(get32(object + 8u) != 0u);
    GA2T_CHECK(stubs().seen.size() == 1u);
    if (!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen[0].a0 == kDefaultHeap479);
        GA2T_CHECK(stubs().seen[0].a2 == 0x10u);
    }
    checkFrame479(env, entrySp);
    GA2T_CHECK(env.preserved());
}
}

int runW479C03356()
{
    const int before = ::ga2test::counters().failures;
    const auto savedEnvironment = ::ga2::g_env;
    for (bool guest : {false, true}) {
        invalidIndex479(guest, -1, 4u);
        invalidIndex479(guest, 4, 4u);
        validClone479(guest);
    }
    ::ga2::g_env = savedEnvironment;
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW479C03356);
}
GA2_END_DISC_NS
