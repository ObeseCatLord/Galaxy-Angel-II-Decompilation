#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t205.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf544 = 0x900000u, kOwner544 = 0x960000u, kOwnerName544 = 0x961000u;
constexpr uint32_t kScene544 = 0x910000u, kChild544 = 0x920000u;
constexpr uint32_t kRecord544 = 0x950000u, kWords544 = 0x990000u, kHeap544 = 0xb00000u;
constexpr uint32_t kEntry544[] = {0x001ff590u, 0x00218c30u, 0x00201038u, 0x00225830u, 0x00219ca0u};
constexpr uint32_t kVtable544[] = {0x2d63e8u, 0x2f2c00u, 0x2d7f30u, 0x300e40u, 0x2f3cc0u};
constexpr uint32_t kVfn2Table544[] = {0x2d6440u, 0x2f2c58u, 0x2d7f88u, 0x300e98u, 0x2f3d18u};
constexpr uint32_t kVfn3Table544[] = {0x2d6428u, 0x2f2c40u, 0x2d7f70u, 0x300e80u, 0x2f3d00u};
constexpr uint32_t kSceneSlots544[] = {0x2d3be8u, 0x2f01e8u, 0x2d56e8u, 0x2fe2e8u, 0x2f12a8u};
constexpr uint32_t kNodeLabels544[] = {0x296230u, 0x2b26e8u, 0x297d40u, 0x2c0730u, 0x2b3768u};
constexpr uint32_t kHeapGlobals544[] = {0x2b6420u, 0x2d2920u, 0x2b7f20u, 0x2e09a0u, 0x2d39a0u};
constexpr uint32_t kKeys544[] = {0x2e6160u, 0x3038f0u, 0x2e7e00u, 0x312138u, 0x304d78u};
constexpr uint32_t kKinds544[] = {0x2e61c0u, 0x303950u, 0x2e7e60u, 0x312198u, 0x304dd8u};
constexpr uint32_t kIndexedOffsets544[] = {0x5c54u, 0x7324u, 0x5c5cu, 0x769cu, 0x7328u};
constexpr uint32_t kPool544 = 0xa00000u, kSlots544 = 0xa02000u,
                   kTags544 = 0xa02100u, kFree544 = 0xa02200u;
constexpr uint32_t kVector544 = 0xa10000u;

uint64_t read64(uint32_t at)
{
    uint64_t value;
    std::memcpy(&value, mem(at), sizeof(value));
    return value;
}

void seedHandlePool544()
{
    std::memset(mem(kPool544), 0, 0x4000u);
    put32(kData_Ptr_HandleTables_t105, kPool544);
    put32(kPool544 + 4u, kSlots544); put32(kPool544 + 8u, kSlots544 + 0x10u);
    put32(kPool544 + 0x14u, kTags544); put32(kPool544 + 0x18u, kTags544 + 0x10u);
    put32(kPool544 + 0x20u, kFree544); put32(kPool544 + 0x24u, kFree544);
    put32(kPool544 + 0x28u, kFree544 + 0x10u); put32(kPool544 + 0x2cu, kFree544 + 0x20u);
    for (uint32_t i = 0; i < 4u; ++i) put32(kFree544 + 4u * i, i);
}

void runConstruct544(bool guest)
{
    Env env;
    if (!env.ok) return;
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    t181test::seedHeap(kHeapGlobals544[GA2_DISC], kHeap544, 0x40000u);
    put32(kData_FixedPool_2b6690 + 0xcu, 1u);
    put32(kData_FixedPool_2b6690 + 0x10u, kRecord544 + 0x1000u);
    put32(kRecord544 + 0x1000u, 0u);
    seedHandlePool544();

    const uint32_t key = kKeys544[GA2_DISC];
    auto str = [](uint32_t at, const char *value) { std::memcpy(mem(at), value, std::strlen(value) + 1u); };
    str(key, "index"); str(key + 0x10u, "R%02d"); str(key + 0x20u, "TYPE");
    str(key + 0x28u, "NAME"); str(key + 0x30u, "KEY"); str(key + 0x38u, "MIN"); str(key + 0x40u, "MAX");
    str(kWords544, "WORD"); str(kWords544 + 0x10u, "LIST"); str(kWords544 + 0x20u, "BIT");
    for (uint32_t i = 0; i < 3u; ++i) {
        put32(kKinds544[GA2_DISC] + 8u * i, kWords544 + 0x10u * i);
        put32(kKinds544[GA2_DISC] + 8u * i + 4u, i);
    }
    put32(kData_NamedTables + 4u, kRecord544 + 0x100u);
    put32(kData_NamedTables + 8u, kRecord544 + 0x200u);
    put32(kData_NamedTables + 0xcu, kRecord544);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kRecord544 + 0x104u, 1u);
    // C04086 passes self+0x64 to Common_AllocSortedNode as a circular list
    // sentinel.  Keep the named-table filename in separate storage.
    put32(kOwner544, kOwner544);
    put32(kOwner544 + 4u, kOwner544);
    str(kOwnerName544, "index");
    const char contents[] = "[R00]\nTYPE=WORD\nNAME=Alpha\nKEY=3\nMIN=4\nMAX=9\n";
    std::memcpy(mem(kRecord544), contents, sizeof(contents));
    put32(kRecord544 + 0x200u, kOwnerName544); put32(kRecord544 + 0x204u, 0u);
    put32(kRecord544 + 0x208u, sizeof(contents) - 1u); put32(kRecord544 + 0x20cu, 0u);
    put32(kData_Word_TextFd_t205, 0xffffffffu);
    put32(kSceneSlots544[GA2_DISC], kScene544);
    put32(kScene544 + 0x1cu, kChild544);
    put32(kChild544 + kIndexedOffsets544[GA2_DISC] + 12u, 123u);
    std::memset(mem(kSelf544), 0, 0x100u);
    put32(kSelf544 + 0x58u, kVector544);
    put32(kSelf544 + 0x5cu, kVector544);
    put32(kSelf544 + 0x60u, kVector544);
    put32(kSelf544 + 0x40u, 0u);
    put32(kSelf544 + 0x3cu, 0u);
    put32(kSelf544 + 0x64u, 0x13579bdfu);

    env.prepare();
    const uint32_t initialSp = t115test::get(env.ctx, 29u);
    const uint64_t savedS0 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[16]));
    const uint64_t savedS1 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[17]));
    const uint64_t savedRa = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[31]));
    (void)invoke<&Game_ConstructVarMenu_C04084>(env, guest, kEntry544[GA2_DISC],
                                                 gptr<void>(kSelf544), gptr<void>(kOwner544));
    GA2T_CHECK(t115test::get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get32(kSelf544 + 8u) == kVtable544[GA2_DISC]);
    GA2T_CHECK(get32(kSelf544 + 0x24u) == kVfn2Table544[GA2_DISC]);
    GA2T_CHECK(get32(kSelf544 + 0x2cu) == kVfn3Table544[GA2_DISC]);
    GA2T_CHECK(get32(kSelf544 + 0x48u) == 0u && get32(kSelf544 + 0x60u) == get32(kSelf544 + 0x58u) + 0x20u);
    GA2T_CHECK(get32(kSelf544 + 0x64u) == kOwner544);
    GA2T_CHECK(get32(kOwner544) == kRecord544 + 0x1000u);
    GA2T_CHECK(get32(kOwner544 + 4u) == kRecord544 + 0x1000u);
    GA2T_CHECK(get32(kSelf544 + 0x34u) == 0u && get32(kSelf544 + 0x30u) != 0u);
    GA2T_CHECK(get32(kSlots544 + 12u) == kSelf544);
    GA2T_CHECK(get32(kPool544 + 0x30u + 4u) == kSelf544 + 0x1cu);
    const uint32_t record = get32(kSelf544 + 0x58u);
    const uint32_t node = get32(kSelf544 + 0x68u);
    GA2T_CHECK(node == kRecord544 + 0x1000u);
    if (node != 0u)
        GA2T_CHECK(get32(node) == kOwner544 && get32(node + 4u) == kOwner544 &&
                   get32(node + 0x78u) == kNodeLabels544[GA2_DISC] && get32(node + 0x7cu) == kSelf544);
    GA2T_CHECK(record != 0u && get32(kSelf544 + 0x5cu) == record + 0x20u);
    if (record != 0u) {
        GA2T_CHECK(get32(record + 4u) == 0u);
        GA2T_CHECK(get32(record + 0xcu) == 3u);
        GA2T_CHECK(get32(record + 0x10u) == 123u);
        GA2T_CHECK(get32(record + 0x14u) == 4u && get32(record + 0x18u) == 9u);
    }
    GA2T_CHECK(read64(initialSp - 0x20u) == savedS0);
    GA2T_CHECK(read64(initialSp - 0x18u) == savedS1);
    GA2T_CHECK(read64(initialSp - 0x10u) == savedRa);
}
}

int runW544C04084()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true}) runConstruct544(guest);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW544C04084);
}
GA2_END_DISC_NS
