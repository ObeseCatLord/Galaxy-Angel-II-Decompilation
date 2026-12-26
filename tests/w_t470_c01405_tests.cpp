#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t314.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kFramework[5] = {0x002d3be4u, 0x002f01e4u, 0x002d56e4u, 0x002fe2e4u, 0x002f12a4u};
constexpr uint32_t kPath = kData_Path01407;
constexpr uint32_t kMaterialName = kPath - 0x10u;
constexpr uint32_t kHeader = 0x00901000u, kEntry = 0x00901100u, kData = 0x00901200u;
constexpr uint32_t kFrameworkObject = 0x00c10000u;
constexpr uint32_t kPoolBlock = 0x00c00000u;

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    seedHeap(kData_Heap_t173, kPoolBlock, 0x4000u);

    std::memset(mem(kMaterialName), 0, 0x10u);
    std::memcpy(mem(kMaterialName), "test_mat", 8u);
    std::memset(mem(kPath), 0, 16u);
    std::memcpy(mem(kPath), "fixture.txt", 11u);

    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    put32(kData_NamedTables + 4u, kHeader);
    put32(kData_NamedTables + 8u, kEntry);
    put32(kData_NamedTables + 0xcu, kData);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader + 4u, 1u);
    put32(kEntry, kPath);
    put32(kEntry + 4u, 0u);
    put32(kEntry + 8u, 12u);
    put32(kEntry + 0xcu, 0u);
    std::memcpy(mem(kData), "alpha\r\nbeta\n", 12u);

    ::ga2::store<int32_t>(kData_Word_FontRefs_t173, 1);
    put32(kFramework[GA2_DISC], kFrameworkObject);
    put32(kFrameworkObject + 0x1cu, 0xdeadbeefu);
}

void oneEntry(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    setup(env);
    (void)invoke<&CScene_MatTest_vfn_1>(env, guest, kAddr_CScene_MatTest_vfn_1, gptr<void>(kSelf));

    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get64(kStack - 0x30u) == pattern(16u));
    GA2T_CHECK(get64(kStack - 0x28u) == pattern(17u));
    GA2T_CHECK(get64(kStack - 0x20u) == pattern(18u));
    GA2T_CHECK(get64(kStack - 0x18u) == pattern(19u));
    GA2T_CHECK(get64(kStack - 0x10u) == pattern(20u));
    GA2T_CHECK(get64(kStack - 0x08u) == kReturn);

    const uint32_t reader = get32(kSelf + 8u);
    GA2T_CHECK(reader != 0u && get32(kSelf + 0xcu) == 0xdeadbeefu);
    GA2T_CHECK(get32(kFrameworkObject + 0x1cu) == 1u);
    GA2T_CHECK(get32(kData_Word_FontRefs_t173) == 2u);
    if (reader != 0u) {
        const uint32_t stream = reader + 8u;
        const uint32_t data = get32(stream);
        const uint32_t lines = get32(stream + 4u);
        GA2T_CHECK(get32(stream + 8u) == 2u);
        GA2T_CHECK(data != 0u && lines != 0u);
        if (data != 0u && lines != 0u) {
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(data)), "alpha") == 0);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(data + 7u)), "beta") == 0);
            GA2T_CHECK(get32(lines) == data && get32(lines + 4u) == data + 7u);
        }
        const uint32_t node = get32(reader);
        GA2T_CHECK(node != 0u);
        if (node != 0u) {
            GA2T_CHECK(get32(node) == node && get32(node + 4u) == node);
            // The allocated list node is exactly 8 bytes; reader state lives on reader, not on node.
            GA2T_CHECK(get32(reader) == node && get32(reader + 4u) == 0u);
            GA2T_CHECK(get32(reader + 0x14u) == 0xffffffffu);
            GA2T_CHECK(get32(reader + 0x18u) == 0u && get32(reader + 0x1cu) == 0u);
            GA2T_CHECK(get32(reader + 0x20u) == 0u && get32(reader + 0x24u) == 1u);
            GA2T_CHECK(std::memcmp(mem(reader + 0x28u), mem(kMaterialName), 10u) == 0);
        }
    }
}
}

int runW470C01405()
{
    const int before = ::ga2test::counters().failures;
    oneEntry(false);
    oneEntry(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW470C01405);
}
GA2_END_DISC_NS
