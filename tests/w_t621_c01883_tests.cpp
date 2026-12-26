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
constexpr uint32_t kStack621 = 0x01fc0000u;
constexpr uint32_t kSelf621 = 0x00960000u;
constexpr uint32_t kPath621 = 0x00950000u;
constexpr uint32_t kGame621 = 0x00970000u;
constexpr uint32_t kManager621 = 0x00980000u;
constexpr uint32_t kHeader621 = 0x00950200u, kEntryData621 = 0x00950300u, kData621 = 0x00950400u;
constexpr uint32_t kCallback621 = 0x00950500u, kOwner621 = 0x00950700u, kArray621 = 0x00950900u;
constexpr uint32_t kNode621 = 0x00951000u;
constexpr uint32_t kPool621[5] = {0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kGameSlot621[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset621[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kManagerSlot621[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kTable621[5] = {0x002ccfb0u, 0x002e9530u, 0x002cead0u, 0x002f75e0u, 0x002ea5e0u};
constexpr uint32_t kSuffix621[5][5] = {
    {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
    {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
    {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
    {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
    {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kEntry621[5] = {0x0016ca30u,0x00177270u,0x0016e4d0u,0x0017af38u,0x00177d90u};
constexpr unsigned d621 = GA2_DISC;
constexpr uint32_t kCallbacks621[5] = {0x11111111u,0u,0x22222222u,0x33333333u,0u};

void setup621(Env &e, bool supported)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    stubs().reset();
    std::memset(mem(kSelf621), 0, 0x180u);
    std::memset(mem(kGame621), 0, 0x600u);
    std::memset(mem(kManager621), 0, 0x100u);
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memcpy(mem(kPath621), supported ? "folder/file.bin" : "fixture.unsupported",
                supported ? 16u : 20u);
    for (unsigned i = 0; i < 5u; ++i)
        std::memcpy(mem(kSuffix621[d621][i]), ".other", 7u);
    if (supported)
        std::memcpy(mem(kSuffix621[d621][0]), ".bin", 5u);

    put32(kData_NamedTables + 4u, kHeader621);
    put32(kData_NamedTables + 8u, kEntryData621);
    put32(kData_NamedTables + 0xcu, kData621);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader621 + 4u, 1u);
    put32(kEntryData621, kHeader621 + 0x80u);
    std::memcpy(mem(kHeader621 + 0x80u), "folder/file.bin", 16u);
    put32(kEntryData621 + 8u, 65u);

    put32(kGameSlot621[d621], kGame621);
    put32(kGame621 + kManagerOffset621[d621], kManager621);
    put32(kManager621, kManager621);
    put32(kManager621 + 4u, kManager621);
    put32(kManagerSlot621[d621], kCallback621);
    put32(kCallback621, 0x00950600u);
    put32(kCallback621 + 4u, stubAddress(0));
    put32(kCallback621 + 8u, stubAddress(1));
    for (unsigned i = 0; i < 5u; ++i)
        put32(kTable621[d621] + i * 4u, kCallbacks621[i]);
    if (supported)
    {
        AxlFixedMemPool_Init(gptr<void>(kPool621[d621]), kNode621, 0x80u, 0x80u);
        stubs().results[0] = {kOwner621, kArray621};
    }
}

void openedCallbackTable621(bool guest, bool supported)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup621(e, supported);
    invoke<&C01883>(e, guest, kEntry621[d621], gptr<void>(kSelf621), gptr<const char>(kPath621));

    const uint32_t object = supported ? kNode621 : 0u;
    GA2T_CHECK(get32(kSelf621 + 0x160u) == object);
    if (supported) GA2T_CHECK(get32(kNode621 + 8u) == 4u);
    for (unsigned i = 0; i < 5u; ++i)
        GA2T_CHECK(get32(kTable621[d621] + i * 4u) == kCallbacks621[i]);
    if (supported) GA2T_CHECK(stubs().seen.size() == 2u);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get64(kStack621 - 0x30u + 0x20u) == pattern(20u));
    GA2T_CHECK(get64(kStack621 - 0x30u + 0x28u) == kReturn);
#else
    GA2T_CHECK(get64(kStack621 - 0x30u + 0x20u) == kReturn);
#endif
    GA2T_CHECK(get(e.ctx, 29u) == kStack621 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
}
}

int runW621C01883()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        openedCallbackTable621(guest, false);
        openedCallbackTable621(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW621C01883);
}
GA2_END_DISC_NS
