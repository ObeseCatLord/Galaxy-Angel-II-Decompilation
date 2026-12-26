#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t1.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>
#include <initializer_list>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf564 = 0x00980000u;
constexpr uint32_t kOpenGame564 = 0x009a0000u;
constexpr uint32_t kOpenList564 = 0x009a2000u;
constexpr uint32_t kCgVector564 = 0x009a4000u;
constexpr uint32_t kPath564 = 0x00950000u;
constexpr uint32_t kName564 = 0x00950100u;
constexpr uint32_t kHeader564 = 0x00950200u;
constexpr uint32_t kEntryName564 = 0x00950300u;
constexpr uint32_t kData564 = 0x00950400u;
constexpr uint32_t kCallback564 = 0x00950500u;
constexpr uint32_t kNode564 = 0x00951000u;
constexpr uint32_t kOwner564 = 0x00950700u;
constexpr uint32_t kArray564 = 0x00950900u;
constexpr uint32_t kOpenManagerSlots564[5] = {0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kFixedPools564[5] = {0x002b6690u,0x002d2b90u,0x002b8190u,0x002e0c10u,0x002d3c10u};
constexpr uint32_t kOpenGameGlobal564[5] = {0u,0x002e8fbcu,0u,0x002f7070u,0x002ea06cu};
constexpr uint32_t kListOffsets564[5] = {0u,0x460u,0u,0x500u,0x460u};
constexpr uint32_t kTargetOffsets564[5] = {0u,0x890u,0u,0x998u,0x890u};
constexpr uint32_t kEntryPc564[5] = {0u,0x18ec98u,0u,0x1942f8u,0x18f7f8u};
constexpr uint32_t kSuffixes564[5][5] = {
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}
};
constexpr uint32_t kStack564 = 0x01fc0000u;

uint64_t read64(uint32_t at)
{
    uint64_t value;
    std::memcpy(&value, mem(at), sizeof(value));
    return value;
}
uint32_t read32(uint32_t at)
{
    uint32_t value;
    std::memcpy(&value, mem(at), sizeof(value));
    return value;
}
void text(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }

void seed564(Env &env, bool supported)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    text(kPath564, supported ? "folder/file.bin" : "folder/file.bad");
    text(kName564, supported ? "folder/file.bin" : "folder/file.bad");
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    put32(kData_NamedTables + 4u, kHeader564);
    put32(kData_NamedTables + 8u, kEntryName564);
    put32(kData_NamedTables + 0x0cu, kData564);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader564 + 4u, 1u);
    put32(kEntryName564, kName564);
    put32(kEntryName564 + 8u, 65u);
    put32(kOpenManagerSlots564[GA2_DISC], kCallback564);
    put32(kCallback564, 0x00950600u);
    put32(kCallback564 + 4u, stubAddress(0));
    put32(kCallback564 + 8u, stubAddress(1));
    AxlFixedMemPool_Init(gptr<void>(kFixedPools564[GA2_DISC]), kNode564, 0x80u, 0x80u);
    stubs().results[0] = {kOwner564, kArray564};
    put32(kOpenList564, kOpenList564); put32(kOpenList564 + 4u, kOpenList564);
    for (unsigned i = 0; i < 5u; ++i) text(kSuffixes564[GA2_DISC][i], ".other");
    if (supported) text(kSuffixes564[GA2_DISC][0], ".bin");
    GA2T_CHECK(kOpenGameGlobal564[GA2_DISC] == kData_GamePtr_2cca6c);
    put32(kData_GamePtr_2cca6c, kOpenGame564);
    put32(kOpenGame564 + kListOffsets564[GA2_DISC], kOpenList564);
    std::memset(mem(kSelf564), 0, 0xb00u);
    const uint32_t target = kSelf564 + kTargetOffsets564[GA2_DISC];
    put32(target + 4u, kCgVector564);
    put32(target + 8u, kCgVector564);
    put32(target + 0x0cu, kCgVector564 + 4u);
    put32(target + 0x10u, 0u);
    put32(target + 0x1cu, 0xffffffffu);
    std::memset(mem(kCgVector564), 0, 0x20u);
}

void run564(bool guest, bool supported)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    seed564(env, supported);
    const uint32_t initialSp = get(env.ctx, 29u);
    const uint64_t savedS0 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[16]));
    const uint64_t savedRa = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[31]));
    const uint32_t target = kSelf564 + kTargetOffsets564[GA2_DISC];
    (void)invoke<&Game_AddOpenGObjToCgList_C02203>(env, guest, kEntryPc564[GA2_DISC], gptr<void>(kSelf564),
                         gptr<const char>(kPath564), 0x25u);
    GA2T_CHECK(get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(read64(initialSp - 0x10u) == savedS0);
    GA2T_CHECK(read64(initialSp - 0x08u) == savedRa);
    GA2T_CHECK(read32(target + 8u) == kCgVector564 + 4u);
    GA2T_CHECK(read32(target + 0x1cu) == 0xfffffffeu);
    if (supported)
    {
        GA2T_CHECK(read32(kCgVector564) == kNode564);
        GA2T_CHECK(read32(kNode564 + 0x0cu) == 0x25u + 0xcu);
        GA2T_CHECK((read32(kNode564 + 0x10u) & 0x20000000u) == 0u);
        GA2T_CHECK(read32(kOpenList564) == kNode564);
    }
    else
    {
        GA2T_CHECK(read32(kCgVector564) == 0u);
        GA2T_CHECK(read32(kOpenList564) == kOpenList564);
    }
}
}

int runW564C02203()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        run564(guest, true);
        run564(guest, false);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW564C02203);
}
GA2_END_DISC_NS
#endif
