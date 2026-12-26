#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
using ::ga2::gptr;
constexpr uint32_t kOwner542 = 0x940000u;
constexpr uint32_t kHead542 = 0x943000u;
constexpr uint32_t kNode542 = 0x944000u;
constexpr uint32_t kPath542 = 0x947000u;
constexpr uint32_t kEntry542[] = {0x00289cd8u, 0x002a5f38u, 0x0028b7e8u, 0x002b3cc8u, 0x002a6fb8u};
constexpr uint32_t kOffset542[] = {0x430u, 0x438u, 0x430u, 0x4d8u, 0x438u};
constexpr uint32_t kNamedHeader542 = 0x908000u;
constexpr uint32_t kNamedEntry542 = 0x909000u;
constexpr uint32_t kFileData542 = 0x90a000u;
constexpr uint32_t kRecord542 = 0x90b000u;
constexpr uint32_t kFramework542 = 0x90c000u;
constexpr uint32_t kFrameworkSlots542[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kManagerSlots542[] = {0x2b64d8u, 0x2d29d8u, 0x2b7fd8u, 0x2e0a58u, 0x2d3a58u};

void seedLookup542(unsigned mode)
{
    std::memset(mem(kOwner542), 0, 0x700u);
    const uint32_t map = kOwner542 + kOffset542[GA2_DISC];
    std::memset(mem(map), 0, 0x80u);
    std::memset(mem(kHead542), 0, 0x100u);
    std::memset(mem(kNode542), 0, 0x100u);
    std::strcpy(reinterpret_cast<char *>(mem(kPath542)), "model");
    put32(map + 8u, kHead542);
    put32(kHead542 + 4u, mode ? kNode542 : 0u);
    put32(kHead542 + 8u, mode ? kNode542 : kHead542);
    put32(kHead542 + 0xcu, mode ? kNode542 : kHead542);
    if (mode)
    {
        put32(map + 0xcu, 1u);
        put32(kNode542, 1u);
        put32(kNode542 + 4u, kHead542);
        std::strcpy(reinterpret_cast<char *>(mem(kNode542 + 0x10u)), "model");
        *mem(kNode542 + 0x51u) = 5u;
        put32(kNode542 + 0x58u, 0x00123456u);
    }
}

void seedMissResources542()
{
    seedDefaultHeap();
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memset(mem(kNamedHeader542), 0, 0x3000u);
    t157test::seedStdio();
    put32(kData_PathTableBase, 0u);
    put32(kData_FcacheEnabled_4e90e8, 0u);
    put32(kManagerSlots542[GA2_DISC], 0u);
    put32(kData_Word_TextFd_t205, 0xffffffffu);
    put32(kData_Hook_PathLoad_t216, 0u);
    put32(kData_Ptr_FileStream_t237, 0u);
    put32(kData_GlobalObjectPtr, 0u);
    put32(kData_Flag1CC, 0xffffffffu);
    put32(kData_Flag1D0, 0xffffffffu);
    put32(kData_List_FreeLoads_t216, 1u);
    put32(kData_List_FreeLoads_t216 + 4u, kRecord542);
    put32(kData_List_FreeLoads_t216 + 8u, kRecord542);
    put32(kData_List_DoneLoads_t216, 0u);
    put32(kFrameworkSlots542[GA2_DISC], kFramework542);
    const char filename[] = "model";
    std::strcpy(reinterpret_cast<char *>(mem(kNamedEntry542 + 0x100u)), filename);
    put32(kData_NamedTables + 4u, kNamedHeader542);
    put32(kData_NamedTables + 8u, kNamedEntry542);
    put32(kData_NamedTables + 12u, kFileData542);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kNamedHeader542 + 4u, 1u);
    put32(kNamedEntry542, kNamedEntry542 + 0x100u);
    put32(kNamedEntry542 + 8u, 0x20u);
    // Empty END chunk is sufficient for the real collision loader.
    put32(kFileData542, 0x20444e45u);
    put32(kFileData542 + 4u, 0x10u);
    put32(kFileData542 + 0x14u, 0x50u);
}

void runLookup542(bool guest, unsigned mode)
{
    Env env;
    if (!env.ok) return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    seedLookup542(mode);
    if (mode == 0u) seedMissResources542();
    env.prepare();
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    const uint32_t got = static_cast<uint32_t>(invoke<&Game_GetEmbeddedModelCol_C06351>(
        env, guest, kEntry542[GA2_DISC], gptr<void>(kOwner542), gptr<const char>(kPath542)));
    if (mode == 1u)
        GA2T_CHECK(got == 0x00123456u);
    else
        GA2T_CHECK(got != 0u && got != 0x00123456u);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
}
}

int runW542C06351()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
        for (unsigned mode : {0u, 1u})
            runLookup542(guest, mode);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW542C06351);
}
GA2_END_DISC_NS
