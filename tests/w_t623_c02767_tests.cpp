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
constexpr uint32_t kStack623 = 0x01fc0000u;
constexpr uint32_t kSelf623 = 0x009a0000u;
constexpr uint32_t kPath623 = 0x00950000u;
constexpr uint32_t kGame623 = 0x00970000u;
constexpr uint32_t kManager623 = 0x00980000u;
constexpr uint32_t kHeader623 = 0x00950200u, kEntryData623 = 0x00950300u, kData623 = 0x00950400u;
constexpr uint32_t kCallback623 = 0x009b0500u, kOwner623 = 0x009b0700u, kArray623 = 0x009b0900u;
constexpr uint32_t kNode623 = 0x009b1000u;
constexpr uint32_t kItems623 = 0x009c0000u;
constexpr uint32_t kPool623[5] = {0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kGameSlot623[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset623[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kManagerSlot623[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kTable623[5] = {0x002cd600u, 0x002e9af8u, 0x002cf120u, 0x002f7ba8u, 0x002eaba8u};
constexpr uint32_t kSuffix623[5][5] = {
    {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
    {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
    {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
    {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
    {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kEntry623[5] = {0x001bb6b0u,0x001bd1c0u,0x001bd150u,0x001c2ce8u,0x001bdd58u};
constexpr unsigned d623 = GA2_DISC;
constexpr uint32_t kCallbacks623[19] = {0x11111111u,0u,0x22222222u,0x33333333u};

void setup623(Env &e, bool supported)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    stubs().reset();
    std::memset(mem(kSelf623), 0, 0x180u);
    put32(kSelf623 + 0x64u, kItems623);
    put32(kSelf623 + 0x68u, kItems623);
    put32(kSelf623 + 0x6cu, kItems623 + 0x20u);
    put32(kSelf623 + 0x70u, 0xffffffffu);
    put32(kSelf623 + 0x7cu, 1u);
    std::memset(mem(kGame623), 0, 0x600u);
    std::memset(mem(kManager623), 0, 0x100u);
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memcpy(mem(kPath623), supported ? "folder/file.bin" : "fixture.unsupported",
                supported ? 16u : 20u);
    for (unsigned i = 0; i < 5u; ++i)
        std::memcpy(mem(kSuffix623[d623][i]), ".other", 7u);
    if (supported)
        std::memcpy(mem(kSuffix623[d623][0]), ".bin", 5u);

    put32(kData_NamedTables + 4u, kHeader623);
    put32(kData_NamedTables + 8u, kEntryData623);
    put32(kData_NamedTables + 0xcu, kData623);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader623 + 4u, 1u);
    put32(kEntryData623, kHeader623 + 0x80u);
    std::memcpy(mem(kHeader623 + 0x80u), "folder/file.bin", 16u);
    put32(kEntryData623 + 8u, 65u);

    put32(kGameSlot623[d623], kGame623);
    put32(kGame623 + kManagerOffset623[d623], kManager623);
    put32(kManager623, kManager623);
    put32(kManager623 + 4u, kManager623);
    put32(kManagerSlot623[d623], kCallback623);
    put32(kCallback623, 0x009b0600u);
    put32(kCallback623 + 4u, stubAddress(0));
    put32(kCallback623 + 8u, stubAddress(1));
    for (unsigned i = 0; i < 19u; ++i)
        put32(kTable623[d623] + i * 4u, i < 5u ? kCallbacks623[i] : 0u);
    if (supported)
    {
        AxlFixedMemPool_Init(gptr<void>(kPool623[d623]), kNode623, 0x80u, 0x80u);
        stubs().results[0] = {kOwner623, kArray623};
    }
}

void openedCallbackTable623(bool guest, bool supported)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup623(e, supported);
    invoke<&C02767>(e, guest, kEntry623[d623], gptr<void>(kSelf623), gptr<const char>(kPath623));

    const uint32_t object = supported ? kNode623 : 0u;
    GA2T_CHECK(get32(kSelf623 + 0x64u) == kItems623);
    GA2T_CHECK(get32(kSelf623 + 0x68u) == kItems623 + 4u);
    GA2T_CHECK(get32(kSelf623 + 0x6cu) == kItems623 + 0x20u);
    GA2T_CHECK(get32(kItems623) == object);
    GA2T_CHECK(get32(kSelf623 + 0x70u) == 0u);
    if (supported) {
        GA2T_CHECK(get32(kNode623 + 8u) == 4u);
        GA2T_CHECK((get32(kNode623 + 0x10u) & 0x20000800u) == 0x20000800u);
    }
    for (unsigned i = 0; i < 19u; ++i)
        GA2T_CHECK(get32(kTable623[d623] + i * 4u) == (i < 5u ? kCallbacks623[i] : 0u));
    if (supported) GA2T_CHECK(stubs().seen.size() == 2u);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get64(kStack623 - 0x40u + 0x30u) == pattern(22u));
    GA2T_CHECK(get64(kStack623 - 0x40u + 0x38u) == kReturn);
#else
    GA2T_CHECK(get64(kStack623 - 0x40u + 0x30u) == kReturn);
#endif
    GA2T_CHECK(get(e.ctx, 29u) == kStack623 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
}
}

int runW623C02767()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        openedCallbackTable623(guest, false);
        openedCallbackTable623(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW623C02767);
}
GA2_END_DISC_NS
