#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t314.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kAddr_C01406[] = {0x001550b0u,0x00158fc8u,0x001559a8u,0x0015af90u,0x00159e38u};
constexpr uint32_t kTestMat[] = {0x002de948u,0x002fb4a8u,0x002e04f8u,0x00309898u,0x002fc8c8u};
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kHeap = 0x00b00000u;
constexpr uint32_t kHeader = 0x00930000u, kEntry = 0x00920000u, kData = 0x00940000u;
constexpr uint32_t kPrefix[] = {0x2d9670u,0x2f5e80u,0x2db1f0u,0x304100u,0x2f6f80u};

void seedReaderFixture()
{
    seedHeap(kData_Obj_DefaultHeap, kHeap, 0x40000u);
    std::memcpy(mem(kData_Path01407), "a", 2u);
    std::memcpy(mem(kPrefix[GA2_DISC]), "tag:", 5u);
    std::memset(mem(kData_NamedTables), 0, 0x140u);
    put32(kData_NamedTables + 4u, kHeader);
    put32(kData_NamedTables + 8u, kEntry);
    put32(kData_NamedTables + 0xcu, kData);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader + 4u, 1u);
    put32(kEntry, kData_Path01407); put32(kEntry + 4u, 0u);
    put32(kEntry + 8u, 8u); put32(kEntry + 0xcu, 0u);
    std::memcpy(mem(kData), "[S]\nK=V\n", 8u);
}

void initCase(bool guest)
{
    Env env;
    if (!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    seedReaderFixture();
    std::memset(mem(kSelf), 0xa5, 0x80u);
    put32(kSelf, 0u);
    put32(kSelf + 4u, 0x11223344u);
    put32(kSelf + 0x14u, 0x55667788u);
    put32(kSelf + 0x18u, 0x99aabbccu);
    put32(kSelf + 0x1cu, 0xddeeff00u);
    put32(kSelf + 0x20u, 0x12345678u);
    put32(kSelf + 0x24u, 0u);
    const uint64_t savedSp = ::t115test::get(env.ctx, 29u);
    const uint64_t result = invoke<&Game_InitSaveLoadToPostEffect_C01406>(env, guest, kAddr_C01406[GA2_DISC], gptr<void>(kSelf));
    GA2T_CHECK(::t115test::get(env.ctx, 29u) == savedSp);
    GA2T_CHECK(result == 1u);
    GA2T_CHECK(get32(kSelf) != 0u);
    GA2T_CHECK(get32(kSelf + 4u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x14u) == 0xffffffffu);
    GA2T_CHECK(get32(kSelf + 0x18u) == 0u && get32(kSelf + 0x1cu) == 0u && get32(kSelf + 0x20u) == 0u);
    GA2T_CHECK(get32(kSelf + 0x24u) == 1u);
    for (uint32_t i = 0; i < 10u; ++i)
        GA2T_CHECK(*mem(kSelf + 0x28u + i) == *mem(kTestMat[GA2_DISC] + i));
    GA2T_CHECK(env.preserved());
}

}

int runW480C01406()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) {
        initCase(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW480C01406);
}
GA2_END_DISC_NS
