#include "ga2gen.h"
#include "ga2/data_addr_wave_t36.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"

#include <cstring>

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kStack644 = 0x01fc0000u;
constexpr uint32_t kSelf644 = 0x009a0000u;
constexpr uint32_t kPath644 = 0x00950000u;
constexpr uint32_t kGame644 = 0x00970000u;
constexpr uint32_t kManager644 = 0x00980000u;
constexpr uint32_t kHeader644 = 0x00950200u, kEntryData644 = 0x00950300u, kData644 = 0x00950400u;
constexpr uint32_t kCallback644 = 0x009b0500u, kOwner644 = 0x009b0700u, kArray644 = 0x009b0900u;
constexpr uint32_t kNode644 = 0x009b1000u;
constexpr uint32_t kItems644 = 0x009c0000u;
constexpr uint32_t kSection644 = 0x009d0000u;
constexpr uint32_t kScene644 = 0x009e0000u;
constexpr uint32_t kSceneData644 = 0x009f0000u;
constexpr uint32_t kIndexSlot644[5] = {0u,0x005092e4u,0u,0x00517b6cu,0x0050a764u};
constexpr uint32_t kSceneSlot644[5] = {0u,0x002f01e8u,0u,0x002fe2e8u,0x002f12a8u};
constexpr uint32_t kFirstOff644[5] = {0u,0x9d96u,0u,0xaeaau,0x9d9au};
constexpr uint32_t kSecondOff644[5] = {0u,0x9d94u,0u,0xaea8u,0x9d98u};
constexpr uint32_t kModeOff644[5] = {0u,0x9d9cu,0u,0xaeb0u,0x9da0u};
constexpr uint32_t kPool644[5] = {0x002b6690u, 0x002d2b90u, 0x002b8190u, 0x002e0c10u, 0x002d3c10u};
constexpr uint32_t kGameSlot644[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};
constexpr uint32_t kManagerOffset644[5] = {0x458u, 0x460u, 0x458u, 0x500u, 0x460u};
constexpr uint32_t kManagerSlot644[5] = {0x002b6688u, 0x002d2b88u, 0x002b8188u, 0x002e0c08u, 0x002d3c08u};
constexpr uint32_t kTable644[5] = {0x002cd5e4u, 0x002e9ae4u, 0x002cf104u, 0x002f7b94u, 0x002eab94u};
constexpr uint32_t kSuffix644[5][5] = {
    {0x002da3a8u,0x002da3b0u,0x002da2e0u,0x002da300u,0x002da308u},
    {0x002f6bb8u,0x002f6bc0u,0x002f6af0u,0x002f6b10u,0x002f6b18u},
    {0x002dbf28u,0x002dbf30u,0x002dbe60u,0x002dbe80u,0x002dbe88u},
    {0x00304e38u,0x00304e40u,0x00304d70u,0x00304d90u,0x00304d98u},
    {0x002f7cb8u,0x002f7cc0u,0x002f7bf0u,0x002f7c10u,0x002f7c18u}};
constexpr uint32_t kEntry644[5] = {0u,0x001bd828u,0u,0x001c3350u,0x001be3c0u};
constexpr unsigned d644 = GA2_DISC;
constexpr uint32_t kCallbacks644[5] = {0x11111111u,0u,0x22222222u,0x33333333u,0u};

void setup644(Env &e, bool supported)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    seedHeap(kData_Heap_Default,0xc00000u,0x40000u);
    stubs().reset();
    std::memset(mem(kSelf644), 0, 0x180u);
    put32(kSelf644 + 0x64u, kItems644);
    put32(kSelf644 + 0x68u, kItems644);
    put32(kSelf644 + 0x6cu, kItems644 + 0x20u);
    put32(kSelf644 + 0x70u, 0xffffffffu);
    put32(kSelf644 + 0x7cu, 1u);
    std::memset(mem(kGame644), 0, 0x600u);
    std::memset(mem(kScene644), 0, 0x40u);
    std::memset(mem(kSceneData644), 0, 0xb000u);
    std::memcpy(mem(kSection644), "variant", 8u);
    std::memset(mem(kManager644), 0, 0x100u);
    std::memset(mem(kData_NamedTables), 0, 8u * 0x28u);
    std::memcpy(mem(kPath644), supported ? "folder/file.bin" : "fixture.unsupported",
                supported ? 16u : 20u);
    for (unsigned i = 0; i < 5u; ++i)
        std::memcpy(mem(kSuffix644[d644][i]), ".other", 7u);
    if (supported)
        std::memcpy(mem(kSuffix644[d644][0]), ".bin", 5u);

    put32(kData_NamedTables + 4u, kHeader644);
    put32(kData_NamedTables + 8u, kEntryData644);
    put32(kData_NamedTables + 0xcu, kData644);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(kHeader644 + 4u, 1u);
    put32(kEntryData644, kHeader644 + 0x80u);
    std::memcpy(mem(kHeader644 + 0x80u), "folder/file.bin", 16u);
    put32(kEntryData644 + 8u, 65u);

    put32(kGameSlot644[d644], kGame644);
    put32(kGame644 + kManagerOffset644[d644], kManager644);
    put32(kIndexSlot644[d644], 0u);
    put32(kSceneSlot644[d644], kScene644);
    put32(kScene644 + 0x1cu, kSceneData644);
    put16(kSceneData644 + kFirstOff644[d644], 12u);
    put16(kSceneData644 + kSecondOff644[d644], 34u);
    put32(kSceneData644 + kModeOff644[d644], 1u);
    put32(kManager644, kManager644);
    put32(kManager644 + 4u, kManager644);
    put32(kManagerSlot644[d644], kCallback644);
    put32(kCallback644, 0x009b0600u);
    put32(kCallback644 + 4u, stubAddress(0));
    put32(kCallback644 + 8u, stubAddress(1));
    for (unsigned i = 0; i < 7u; ++i)
        put32(kTable644[d644] + i * 4u, i < 5u ? kCallbacks644[i] : 0u);
    if (supported)
    {
        AxlFixedMemPool_Init(gptr<void>(kPool644[d644]), kNode644, 0x80u, 0x80u);
        stubs().results[0] = {kOwner644, kArray644};
    }
}

void openedCallbackTable644(bool guest, bool supported)
{
    Env e;
    GA2T_CHECK(e.ok);
    if (!e.ok) return;
    setup644(e, supported);
    invoke<&C02776>(e, guest, kEntry644[d644], gptr<void>(kSelf644), gptr<const char>(kPath644), gptr<const char>(kSection644));

    const uint32_t object = supported ? kNode644 : 0u;
    GA2T_CHECK(get32(kSelf644 + 0x84u) == 0u);
    GA2T_CHECK(get32(kSceneSlot644[d644]) == kScene644);
    GA2T_CHECK(get32(kIndexSlot644[d644]) != 0u);
    GA2T_CHECK(get32(kSelf644 + 0x64u) == kItems644);
    GA2T_CHECK(get32(kSelf644 + 0x68u) == kItems644 + 4u);
    GA2T_CHECK(get32(kSelf644 + 0x6cu) == kItems644 + 0x20u);
    GA2T_CHECK(get32(kItems644) == object);
    GA2T_CHECK(get32(kSelf644 + 0x70u) == 0u);
    if (supported) {
        GA2T_CHECK(get32(kNode644 + 8u) == 4u);
        GA2T_CHECK((get32(kNode644 + 0x10u) & 0x20000800u) == 0x20000800u);
    }
    for (unsigned i = 0; i < 7u; ++i)
        GA2T_CHECK(get32(kTable644[d644] + i * 4u) == (i < 5u ? kCallbacks644[i] : 0u));
    if (supported) GA2T_CHECK(stubs().seen.size() == 2u);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x100u) == pattern(16u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x108u) == pattern(17u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x110u) == pattern(18u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x118u) == pattern(19u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x120u) == pattern(20u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x128u) == pattern(21u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x130u) == pattern(22u));
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x138u) == kReturn);
#else
    GA2T_CHECK(get64(kStack644 - 0x140u + 0x138u) == kReturn);
#endif
    GA2T_CHECK(get(e.ctx, 29u) == kStack644 && get(e.ctx, 31u) == kReturn);
    GA2T_CHECK(e.preserved());
}
}

int runW644C02776()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        openedCallbackTable644(guest, false);
        openedCallbackTable644(guest, true);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW644C02776);
}
GA2_END_DISC_NS
#endif
