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
constexpr uint32_t kSelf567 = 0x00980000u;
constexpr uint32_t kOpenGame567 = 0x009a0000u;
constexpr uint32_t kOpenList567 = 0x009a2000u;
constexpr uint32_t kCgVector567 = 0x009a4000u;
constexpr uint32_t kPath567 = 0x00950000u;
constexpr uint32_t kName567 = 0x00950100u;
constexpr uint32_t kHeader567 = 0x00950200u;
constexpr uint32_t kEntryName567 = 0x00950300u;
constexpr uint32_t kData567 = 0x00950400u;
constexpr uint32_t kCallback567 = 0x00950500u;
constexpr uint32_t kNode567 = 0x00951000u;
constexpr uint32_t kOwner567 = 0x00950700u;
constexpr uint32_t kArray567 = 0x00950900u;
constexpr uint32_t kOpenManagerSlots567[5] = {0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kFixedPools567[5] = {0x002b6690u,0x002d2b90u,0x002b8190u,0x002e0c10u,0x002d3c10u};
constexpr uint32_t kOpenGameGlobal567[5] = {0u,0x002e8fbcu,0u,0x002f7070u,0x002ea06cu};
constexpr uint32_t kListOffsets567[5] = {0u,0x460u,0u,0x500u,0x460u};
constexpr uint32_t kTargetOffsets567[5] = {0u,0x9b0u,0u,0xab8u,0x9b0u};
constexpr uint32_t kEntryPc567[5] = {0u,0x18ee60u,0u,0x1944c0u,0x18f9c0u};
constexpr uint32_t kSuffixes567[5][5] = {
 {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
 {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
 {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
 {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
 {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}
};
constexpr uint32_t kStack567 = 0x01fc0000u;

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

void seed567(Env &env, bool supported)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    text(kPath567, supported ? "folder/file.bin" : "folder/file.bad");
    text(kName567, supported ? "folder/file.bin" : "folder/file.bad");
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    put32(kData_NamedTables + 4u, kHeader567);
    put32(kData_NamedTables + 8u, kEntryName567);
    put32(kData_NamedTables + 0x0cu, kData567);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader567 + 4u, 1u);
    put32(kEntryName567, kName567);
    put32(kEntryName567 + 8u, 65u);
    put32(kOpenManagerSlots567[GA2_DISC], kCallback567);
    put32(kCallback567, 0x00950600u);
    put32(kCallback567 + 4u, stubAddress(0));
    put32(kCallback567 + 8u, stubAddress(1));
    AxlFixedMemPool_Init(gptr<void>(kFixedPools567[GA2_DISC]), kNode567, 0x80u, 0x80u);
    stubs().results[0] = {kOwner567, kArray567};
    put32(kOpenList567, kOpenList567); put32(kOpenList567 + 4u, kOpenList567);
    for (unsigned i = 0; i < 5u; ++i) text(kSuffixes567[GA2_DISC][i], ".other");
    if (supported) text(kSuffixes567[GA2_DISC][0], ".bin");
    GA2T_CHECK(kOpenGameGlobal567[GA2_DISC] == kData_GamePtr_2cca6c);
    put32(kData_GamePtr_2cca6c, kOpenGame567);
    put32(kOpenGame567 + kListOffsets567[GA2_DISC], kOpenList567);
    std::memset(mem(kSelf567), 0, 0xb00u);
    const uint32_t target = kSelf567 + kTargetOffsets567[GA2_DISC];
    put32(target + 4u, kCgVector567);
    put32(target + 8u, kCgVector567);
    put32(target + 0x0cu, kCgVector567 + 4u);
    put32(target + 0x10u, 0u);
    put32(target + 0x1cu, 0xffffffffu);
    std::memset(mem(kCgVector567), 0, 0x20u);
}

void run567(bool guest, bool supported)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    seed567(env, supported);
    const uint32_t initialSp = get(env.ctx, 29u);
    const uint64_t savedS0 = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[16]));
    const uint64_t savedRa = static_cast<uint64_t>(_mm_cvtsi128_si64(env.ctx.r[31]));
    const uint32_t target = kSelf567 + kTargetOffsets567[GA2_DISC];
    (void)invoke<&Game_AddOpenGObjToCgList_C02208>(env, guest, kEntryPc567[GA2_DISC], gptr<void>(kSelf567),
                         gptr<const char>(kPath567), 0x25u);
    GA2T_CHECK(get(env.ctx, 29u) == initialSp);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(read64(initialSp - 0x10u) == savedS0);
    GA2T_CHECK(read64(initialSp - 0x08u) == savedRa);
    GA2T_CHECK(read32(target + 8u) == kCgVector567 + 4u);
    GA2T_CHECK(read32(target + 0x1cu) == 0xfffffffeu);
    if (supported)
    {
        GA2T_CHECK(read32(kCgVector567) == kNode567);
        GA2T_CHECK(read32(kNode567 + 0x0cu) == 0x25u + 0xeu);
        GA2T_CHECK((read32(kNode567 + 0x10u) & 0x20000000u) == 0u);
        GA2T_CHECK(read32(kOpenList567) == kNode567);
    }
    else
    {
        GA2T_CHECK(read32(kCgVector567) == 0u);
        GA2T_CHECK(read32(kOpenList567) == kOpenList567);
    }
}
}

int runW567C02208()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        run567(guest, true);
        run567(guest, false);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW567C02208);
}
GA2_END_DISC_NS
#endif
