#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack622 = 0x01fc0000u;
constexpr uint32_t kSelf622 = 0x009a0000u;
constexpr uint32_t kPath622 = 0x00950000u;
constexpr uint32_t kGame622 = 0x00970000u;
constexpr uint32_t kManager622 = 0x00980000u;
constexpr uint32_t kHeader622 = 0x00950200u, kEntryData622 = 0x00950300u, kData622 = 0x00950400u;
constexpr uint32_t kCallback622 = 0x009b0500u, kOwner622 = 0x009b0700u, kArray622 = 0x009b0900u;
constexpr uint32_t kNode622 = 0x009b1000u;
constexpr uint32_t kItems622 = 0x009c0000u;
constexpr uint32_t kPool622[5] = {0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kGameSlot622[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset622[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kManagerSlot622[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kTable622[5] = {0x002cd5e4u, 0x002e9ae4u, 0x002cf104u, 0x002f7b94u, 0x002eab94u};
constexpr uint32_t kSuffix622[5][5] = {
    {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
    {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
    {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
    {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
    {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kEntry622[5] = {0x001ac118u,0x001bb870u,0x001adbb8u,0x001c12d8u,0x001bc408u};
constexpr unsigned d622 = GA2_DISC;
constexpr uint32_t kCallbacks622[5] = {0x11111111u,0u,0x22222222u,0x33333333u,0u};

constexpr uint32_t kParts622 = 0x009b2000u;
constexpr uint32_t kReserved622[5] = {0x002da2d8u, 0x002f6ae8u, 0x002dbe58u, 0x00304d68u, 0x002f7be8u};

void setup622(Env &e, bool supported)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    stubs().reset();
    std::memset(mem(kSelf622), 0, 0x180u);
    put32(kSelf622 + 0x64u, kItems622);
    put32(kSelf622 + 0x68u, kItems622);
    put32(kSelf622 + 0x6cu, kItems622 + 0x20u);
    put32(kSelf622 + 0x70u, 0xffffffffu);
    put32(kSelf622 + 0x7cu, 1u);
    std::memset(mem(kGame622), 0, 0x600u);
    std::memset(mem(kManager622), 0, 0x100u);
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memcpy(mem(kPath622), supported ? "folder/file.bin" : "fixture.unsupported",
                supported ? 16u : 20u);
    for (unsigned i = 0; i < 5u; ++i)
        std::memcpy(mem(kSuffix622[d622][i]), ".other", 7u);
    if (supported)
        std::memcpy(mem(kSuffix622[d622][0]), ".bin", 5u);

    put32(kData_NamedTables + 4u, kHeader622);
    put32(kData_NamedTables + 8u, kEntryData622);
    put32(kData_NamedTables + 0xcu, kData622);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader622 + 4u, 1u);
    put32(kEntryData622, kHeader622 + 0x80u);
    std::memcpy(mem(kHeader622 + 0x80u), "folder/file.bin", 16u);
    put32(kEntryData622 + 8u, 0xb0u);
    // Reserved records retain their existing part pointers during C00535.
    std::memcpy(mem(kReserved622[d622]), "RESERVE", 8u);
    std::memset(mem(kData622), 0, 0xb0u);
    put32(kData622 + 0x14u, 2u);
    for (uint32_t i = 0; i < 2u; ++i) {
        const uint32_t record = kData622 + 0x18u + i * 0x40u;
        std::memcpy(mem(record), "RESERVE", 8u);
        put32(record + 0x20u, 0xffffffffu);
        put32(record + 0x2cu, i + 1u);
        put32(kArray622 + i * 4u, kParts622 + i * 0x100u);
    }
    std::memset(mem(kParts622), 0, 0x200u);

    put32(kGameSlot622[d622], kGame622);
    put32(kGame622 + kManagerOffset622[d622], kManager622);
    put32(kManager622, kManager622);
    put32(kManager622 + 4u, kManager622);
    put32(kManagerSlot622[d622], kCallback622);
    put32(kCallback622, 0x009b0600u);
    put32(kCallback622 + 4u, stubAddress(0));
    put32(kCallback622 + 8u, stubAddress(1));
    for (unsigned i = 0; i < 5u; ++i)
        put32(kTable622[d622] + i * 4u, kCallbacks622[i]);
    if (supported)
    {
        AxlFixedMemPool_Init(gptr<void>(kPool622[d622]), kNode622, 0x80u, 0x80u);
        stubs().results[0] = {kOwner622, kArray622};
    }
}

void openedCallbackTable622(bool guest, bool supported)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup622(e, supported);
    invoke<&C02738>(e, guest, kEntry622[d622], gptr<void>(kSelf622), gptr<const char>(kPath622));

    const uint32_t object = supported ? kNode622 : 0u;
    GA2T_CHECK(get32(kSelf622 + 0x64u) == kItems622);
    GA2T_CHECK(get32(kSelf622 + 0x68u) == kItems622 + 4u);
    GA2T_CHECK(get32(kSelf622 + 0x6cu) == kItems622 + 0x20u);
    GA2T_CHECK(get32(kItems622) == object);
    GA2T_CHECK(get32(kSelf622 + 0x70u) == 0u);
    if (supported) {
        GA2T_CHECK(get32(kParts622 + 0x78u) == kCallbacks622[0]);
        GA2T_CHECK(get32(kParts622 + 0x7cu) == kSelf622);
        GA2T_CHECK(get32(kParts622 + 0x178u) == 0u);
        GA2T_CHECK(get32(kParts622 + 0x17cu) == 0u);
        GA2T_CHECK(get32(kNode622 + 8u) == 4u);
        GA2T_CHECK((get32(kNode622 + 0x10u) & 0x20000800u) == 0x20000800u);
    }
    for (unsigned i = 0; i < 5u; ++i)
        GA2T_CHECK(get32(kTable622[d622] + i * 4u) == kCallbacks622[i]);
    if (supported) GA2T_CHECK(stubs().seen.size() == 2u);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get64(kStack622 - 0x40u + 0x30u) == pattern(22u));
    GA2T_CHECK(get64(kStack622 - 0x40u + 0x38u) == kReturn);
#else
    GA2T_CHECK(get64(kStack622 - 0x40u + 0x30u) == kReturn);
#endif
    GA2T_CHECK(get(e.ctx, 29u) == kStack622 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
}
}

int runW622C02738()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        openedCallbackTable622(guest, false);
        openedCallbackTable622(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW622C02738);
}
GA2_END_DISC_NS
