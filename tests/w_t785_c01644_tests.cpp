// Focused C01644 entry test: cached, synthetic IDX inputs keep the run independent
// of game assets while the real task constructors, handle table and default heap run.
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t157_support.h"
#include "ga2gen.h"
#include "game/w_t785_map_scale.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t198.h"
#include "ga2/data_addr_wave_t200.h"

#include "w_t115_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t207.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using namespace t181test;
using ::ga2::gptr;
using ::ga2::load;

constexpr uint32_t kEntry144[5] = {0x0015d638u, 0x00164950u, 0x0015f0d8u, 0x00167108u, 0x001653c8u};
constexpr uint32_t kSelf144 = 0x00a00000u;
constexpr uint32_t kMainIdx144 = t44idx::kReader;
constexpr uint32_t kSubIdx144 = 0x00650000u;
constexpr uint32_t kDrawOwner144 = 0x00680000u, kDrawRoot144 = 0x00680100u, kDrawSentinel144 = 0x00680200u;
constexpr uint32_t kCameraSlots144 = 0x00680400u, kGame144 = 0x00690000u;
constexpr uint32_t kHandlePool144 = 0x00700000u, kHandleSlots144 = 0x00702000u;
constexpr uint32_t kHandleTags144 = 0x00702100u, kHandleFree144 = 0x00702200u;
constexpr uint32_t kLookupFormat144[5] = {0x002deeb0u, 0x002fbc20u, 0x002e0b50u, 0x0030a028u, 0x002fd030u};
constexpr uint32_t kLookupSection144[5] = {0x002deed0u, 0x002fbc40u, 0x002e0b70u, 0x0030a048u, 0x002fd050u};
constexpr uint32_t kLookupKey144[5] = {0x002dff68u, 0x002fd1d0u, 0x002e1c08u, 0x0030b7b0u, 0x002fe600u};
constexpr uint32_t kCacheOwnerOffset144[5] = {0x3f4u, 0x3fcu, 0x3f4u, 0x49cu, 0x3fcu};
constexpr uint32_t kCameraGlobal144[5] = {0x002cca70u, 0x002e8fc0u, 0x002ce590u, 0x002f7074u, 0x002ea070u};
constexpr uint32_t kListGlobal144[5] = {0x002cca6cu, 0x002e8fbcu, 0x002ce58cu, 0x002f7070u, 0x002ea06cu};

std::string guestText144(uint32_t at)
{
    std::string s;
    for (uint32_t i = 0; i != 0x100u; ++i)
    {
        const char c = static_cast<char>(load<uint8_t>(at + i));
        if (!c)
            break;
        s.push_back(c);
    }
    return s;
}

void putText144(uint32_t at, const std::string &s)
{
    std::memcpy(::ga2test::mem(at), s.c_str(), s.size() + 1u);
}

void emptyReader144(uint32_t reader, uint32_t data, uint32_t sections, uint32_t keys)
{
    put32(reader + 0u, 0u);
    put32(reader + 4u, 1u);
    put32(reader + 8u, 0u);
    put32(reader + 12u, data);
    put32(data + 0u, 1u);
    put32(data + 4u, 0x00670000u);
    put32(data + 8u, sections);
    put32(data + 12u, keys);
    put32(data + 16u, 0u);
    put32(data + 20u, 0u);
}

void seed144(bool populated)
{
    using namespace t181test;
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    seedHeap(kData_Heap_t181, 0xc00000u, 0x400000u);
    std::memset(::ga2test::mem(kSelf144), 0, 0x1800u);
    ::ga2::store<uint8_t>(kSelf144 + 0x164u, 3u);
    ::ga2::store<uint8_t>(kSelf144 + 0x165u, 7u);
    ::ga2::store<uint8_t>(kSelf144 + 0x166u, 2u);

    // The primary reader has only the section C01739 needs to resolve. Its key
    // value is a real guest string and the corresponding empty reader is cached.
    const uint32_t disc = GA2_DISC;
    const uint32_t lookupName = kLookupSection144[disc];
    const uint32_t lookupKey = kLookupKey144[disc];
    const std::string subPath = "__c01644_empty_sub.idx";
    putText144(lookupName, "map");
    putText144(lookupKey, "key");
    putText144(kLookupFormat144[disc], "main.idx");
    std::vector<t44idx::Section> sections = {{"map", {{"key", subPath}}}};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    if (populated)
    {
        constexpr uint32_t shift = GA2_DISC_IS(EIGOU_2) ? 0x1430u : 0u;
        putText144(0x2fcc50u + shift, "r%d%d");
        putText144(0x2fca98u + shift, "x");
        putText144(0x2fcaa8u + shift, "y");
        putText144(0x2fcab8u + shift, "z");
        putText144(0x2fcbf8u + shift, "mode");
        putText144(0x2fcc08u + shift, "tx");
        sections.push_back({"r00", {{"x", "4"}, {"y", "-6"}, {"z", "13"}, {"mode", "1"}, {"tx", "18"}}});
        sections.push_back({"r01", {{"x", "7"}}});
        sections.push_back({"r20", {{"x", "-3"}}});
    }
#else
    (void)populated;
#endif
    if (populated)
    {
        constexpr uint32_t viewSections[] = {0x2df150u, 0x2fc1f8u, 0x2e0df0u, 0x30a670u, 0x2fd608u};
        const uint32_t view = viewSections[disc];
        putText144(view, "view");
        putText144(view + 16u, "alpha");
        putText144(view + 32u, "beta");
        putText144(view + 40u, "vx");
        putText144(view + 48u, "vy");
        sections.push_back({"view", {{"alpha", "8"}, {"beta", "35"}, {"vx", "-14"}, {"vy", "23"}}});
    }
    t44idx::buildTable(sections);
    emptyReader144(kSubIdx144, 0x00651000u, 0x00652000u, 0x00653000u);
#if !GA2_FAMILY_IS(A)
    const uint32_t tree = GA2_DISC_IS(MUGEN_1) ? 0x2fcfd0u : (GA2_DISC_IS(EIGOU_1) ? 0x30b578u : 0x2fe400u);
    putText144(tree, "group");
    putText144(0x653000u, "scene");
    put32(0x651010u, 1u);
    put32(0x651014u, 1u);
    put32(0x652000u, t44idx::hashOf("group"));
    put32(0x652004u, tree);
    put32(0x652008u, 0u);
    put32(0x653100u, t44idx::hashOf("group"));
    put32(0x653104u, 0xffffffffu);
    put32(0x653108u, tree);
    put32(0x65310cu, 0x653000u);
    put32(0x65100cu, 0x653100u);
#endif
    const uint32_t owner = kSelf144 + kCacheOwnerOffset144[disc], head = 0x00661000u, node = 0x00661200u,
                   left = 0x00661400u;
    put32(owner + 8, head);
    put32(owner + 12, 2);
    put32(head + 4, node);
    put32(head + 8, left);
    put32(head + 12, node);
    put32(node, 1);
    put32(node + 4, head);
    put32(node + 8, left);
    put32(node + 12, 0);
    put32(node + 0x58, kMainIdx144);
    putText144(node + 16, "main.idx");
    put32(left, 0);
    put32(left + 4, node);
    put32(left + 8, 0);
    put32(left + 12, 0);
    put32(left + 0x58, kSubIdx144);
    putText144(left + 16, subPath);
    constexpr uint32_t fw[] = {0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
    put32(fw[disc], 0xa20000u);
    put32(fw[disc] + 4u, 0xa30000u);
    put32(0xa3001cu, 0xa40000u);
    stubs().reset();
    put32(0xa2002cu, 0xa20000u);
    put32(0xa20030u, stubAddress(0u));
    stubs().results[0] = {0x1100000u, 0x1140000u};
    for (unsigned i = 0; i < 4; ++i)
    {
        put32(kSelf144 + (GA2_FAMILY_IS(A) ? 0x514u : (GA2_DISC_IS(EIGOU_1) ? 0x5c4u : 0x524u)) + 4u * i,
              0xa60000u + 0x100u * i);
        put32(0xa60000u + 0x100u * i, 0xa70000u);
    }
    put16(0xa70010u, 4u);
    put32(0xa70014u, stubAddress(1u));
    // Non-null camera global selects the ordinary no-load path for the optional
    // initial/next camera resource sections. Other sections are intentionally absent.
    put32(kCameraGlobal144[disc], 0x00670000u);
    put32(kListGlobal144[disc], kSelf144);

    // C06824 installs its six cameras through the real draw-list owner. The
    // scheduler is the Env runtime; handle nodes and task objects use the real heap.
    put32(kData_ListOwner_t208, kDrawOwner144);
    put32(kDrawOwner144 + 4u, kDrawRoot144);
    put32(kDrawOwner144 + 0xcu, kCameraSlots144);
    put32(kDrawRoot144 + 0x2cu, kDrawSentinel144);
    put32(kDrawSentinel144, kDrawSentinel144);
    put32(kDrawSentinel144 + 4u, kDrawSentinel144);
    put32(kData_GamePtr_t208, kGame144);
    put32(kData_ObjCounter_t208, 0u);
    put32(kData_Ptr_HandleTables_t105, 0u);
    put32(kHandlePool144 + 4u, kHandleSlots144);
    put32(kHandlePool144 + 8u, kHandleSlots144 + 0x40u);
    put32(kHandlePool144 + 0x14u, kHandleTags144);
    put32(kHandlePool144 + 0x18u, kHandleTags144 + 0x40u);
    put32(kHandlePool144 + 0x20u, kHandleFree144);
    put32(kHandlePool144 + 0x24u, kHandleFree144);
    put32(kHandlePool144 + 0x28u, kHandleFree144 + 0x40u);
    put32(kHandlePool144 + 0x2cu, kHandleFree144 + 0x80u);
    for (uint32_t i = 0; i != 16u; ++i)
        put32(kHandleFree144 + 4u * i, i);
    put32(kData_Ptr_HandleTables_t105, kHandlePool144);
    put32(kData_Word_NoSlotHandle_t175, 0x0badc0deu);
    put32(kData_Ptr_SceneHolder_t195, kDrawOwner144);
    put32(kData_Word_ObjSerial_t195, 0x100u);
    std::memset(::ga2test::mem(kCameraSlots144), 0, 0x100u);
    std::memset(::ga2test::mem(kSelf144), 0, 0x10u);
}

void seedAssets144()
{
    constexpr uint32_t path = 0x9e0000u, node = 0x920000u, header = 0x930000u, data = 0x940000u, second = 0x950000u,
                       pool = 0xa10000u;
    constexpr uint32_t idx[]{0x2deca0u, 0x2fb9b8u, 0x2e0948u, 0x309d68u, 0x2fcdd0u};
    constexpr uint32_t strings[]{0x2bcfa4u, 0x2d94bcu, 0x2beac0u, 0x2e755cu, 0x2da560u};
    constexpr uint32_t hook[]{0x2b64d0u, 0x2d29d0u, 0x2b7fd0u, 0x2e0a50u, 0x2d3a50u};
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    put32(hook[GA2_DISC], 0u);
    put32(kData_Word_TextFd_t205, 0xffffffffu);
    std::memset(mem(kData_NamedTables), 0, 0x140u);
    put32(kData_NamedTables + 4u, header);
    put32(kData_NamedTables + 8u, node);
    put32(kData_NamedTables + 0xcu, data);
    put32(kData_NamedTables + 0x24u, 1u);
    put32(header + 4u, 1u);
    putText144(idx[GA2_DISC], "scene");
    constexpr const char content[] = "[BASE]\nBASEDIR=base\n[PARTS]\n#0=one\n#1=two\n";
    putText144(data, content);
    put32(node, idx[GA2_DISC]);
    put32(node + 4u, 0u);
    put32(node + 8u, sizeof(content) - 1u);
    put32(node + 0xcu, 0u);
    put32(strings[GA2_DISC], path);
    put32(strings[GA2_DISC] + 4u, path + 0x10u);
    put32(strings[GA2_DISC] + 8u, path + 0x20u);
    putText144(path, "BASE");
    putText144(path + 0x10u, "BASEDIR");
    putText144(path + 0x20u, "PARTS");
    put32(kData_NodeList_7fb700, second + 0x1cu);
    put32(second + 0x1cu, second + 0x100u + 0x1cu);
    put32(second + 0x100u + 0x1cu, kData_NodeList_7fb700);
    putText144(second + 0x34u, "one");
    putText144(second + 0x134u, "two");
    put32(second + 0x18u, 4u);
    put32(second + 0x118u, 7u);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690), pool, 0x8000, 0x118);
    put32(kData_Word_FontRefs_t173, 1u);
    constexpr uint32_t menuIdx[] = {0x2dec60u, 0x2fb978u, 0x2e0908u, 0x309d28u, 0x2fcd90u};
    putText144(menuIdx[GA2_DISC], "scene");
    const uint32_t menuKeys = strings[GA2_DISC] - 16u;
    put32(menuKeys, path);
    put32(menuKeys + 4u, path + 0x10u);
    put32(menuKeys + 8u, path + 0x30u);
    putText144(path + 0x30u, "ABSENT");
    put32(menuKeys + 12u, path + 0x20u);
#if GA2_FAMILY_IS(A)
    putText144(GA2_DISC_IS(ZETTAI) ? 0x2dec18u : 0x2e08c0u, "scene");
    put32(GA2_DISC_IS(ZETTAI) ? 0x2bcf80u : 0x2bea9cu, path + 0x20u);
    put32(GA2_DISC_IS(ZETTAI) ? 0x2bcf7cu : 0x2bea98u, path);
#else
    const uint32_t groupKeys = menuKeys - 0x14u;
    put32(groupKeys, path);
    put32(groupKeys + 4u, path + 0x30u);
    put32(groupKeys + 8u, path + 0x20u);
    put32(groupKeys + 12u, path + 0x30u);
#endif
}
void case144(bool guest, bool populated = false)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0] = _mm_set_ps(1.f, 0.f, 0.f, 0.f);
    seed144(populated);
    seedAssets144();
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t send301 = 0x1310000u, records301 = 0x1320000u;
    put32(kData_Word_ScreamIndex_t200, 0);
    put32(kData_Ptr_ScreamSend_t200, send301);
    put32(kData_Ptr_ScreamRecords_t200, records301);
    put32(kData_Word_ScreamFree_t200, 0x800);
    put32(kData_Word_ScreamHold_t200, 1);
    put32(kData_Word_ScreamPending_t200, 0);
    put32(kData_Word_ScreamLoadPending_t190, 0);
    put32(kData_Word_ScreamQuiet_t200, 1);
    std::memset(mem(send301), 0, 0x1200);
    std::memset(mem(records301), 0, 0x400);
    std::memset(mem(kData_Word_SndVoiceOwner_t191), 0, 0x30 * 4);
    std::memset(mem(kData_Buf_SndVoiceState_t191), 0, 0x30);
#endif
    put32(kSelf144 + (GA2_FAMILY_IS(A) ? 0x458u : (GA2_DISC_IS(EIGOU_1) ? 0x500u : 0x460u)), 0xa90000u);
    put32(kSelf144 + 0x65cu, 0xaa0000u);
    put32(kSelf144 + 0x660u, 0xab0000u);
    put32(kSelf144 + 0x828u, 0xac0000u);
    put32(0xa90000u, 0xa90000u);
    put32(0xa90004u, 0xa90000u);

    invoke<&C01644>(env, guest, kEntry144[GA2_DISC], gptr<void>(kSelf144));

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t route[3][9] = {
        {0, 1, 0, 1, 0, 0, 1, 0, 0}, {1, 0, 0, 0, 1, 0, 0, 0, 0}, {0, 1, 0, 1, 0, 0, 1, 1, 0}};
    for (uint32_t matrix = 0; matrix < 3u; ++matrix)
        for (uint32_t i = 0; i < 9u; ++i)
            GA2T_CHECK(get32(kSelf144 + 0x6a8u + matrix * 36u + i * 4u) == route[matrix][i]);
#endif
    if (populated)
    {
        const uint32_t view = get32(kSelf144 + (GA2_FAMILY_IS(A) ? 0x80cu : (GA2_DISC_IS(EIGOU_1) ? 0xeb0u : 0xcc4u)));
        GA2T_CHECK(view != 0u);
        GA2T_CHECK(get32(view + 0x64u) == 8u);
        GA2T_CHECK(get32(view + 0x68u) == 35u);
        GA2T_CHECK(load<float>(view + 0x7cu) == -14.f);
        GA2T_CHECK(load<float>(view + 0x80u) == 23.f);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        GA2T_CHECK(get32(kSelf144 + 0x8f4u) == 3u);
        GA2T_CHECK(get32(kSelf144 + 0x8f8u) == 2u);
        GA2T_CHECK(get32(kSelf144 + 0x8fcu) == 0u);
        GA2T_CHECK(get32(kSelf144 + 0x900u) == 1u);
        GA2T_CHECK(load<float>(kSelf144 + 0x908u) == 4.f);
        GA2T_CHECK(load<float>(kSelf144 + 0x90cu) == -6.f);
        GA2T_CHECK(load<float>(kSelf144 + 0x910u) == 13.f);
        GA2T_CHECK(get32(kSelf144 + 0x918u) == 1u);
        GA2T_CHECK(load<float>(kSelf144 + 0x920u) == 18.f);
        GA2T_CHECK(load<float>(kSelf144 + 0x930u) == 7.f);
        GA2T_CHECK(load<float>(kSelf144 + 0x9f8u) == -3.f);
        GA2T_CHECK(get32(kSelf144 + 0xa74u) < 3u);
#endif
    }
#if GA2_DISC_IS(EIGOU_1)
    for (uint32_t i = 0; i < 9u; ++i)
    {
        GA2T_CHECK(get32(kSelf144 + 0x76cu + i * 4u) == (i & 1u));
        GA2T_CHECK(get32(kSelf144 + 0x790u + i * 4u) == 1u - (i & 1u));
        GA2T_CHECK(get32(kSelf144 + 0x7b4u + i * 4u) == (i & 1u));
    }
#endif
    // The mandatory camera-set task is linked to the scene object before the
    // optional task/items sections. This is observable even for empty IDX input.
    GA2T_CHECK(load<uint32_t>(kData_ListOwner_t208) == kDrawOwner144);
    GA2T_CHECK(load<uint32_t>(kSelf144 + 0x18u) >= 1u);
    for (uint32_t i = 0; i != 6u; ++i)
        GA2T_CHECK(load<uint32_t>(kCameraSlots144 + 4u * i) != 0u);
    GA2T_CHECK(get32(kSelf144 + (GA2_FAMILY_IS(A) ? 0x16cu : 0x170u)) == 2u);
    constexpr uint32_t poolOffset = GA2_FAMILY_IS(A) ? 0x810u : (GA2_DISC_IS(EIGOU_1) ? 0xeb4u : 0xcc8u);
    const uint32_t pool = get32(kSelf144 + poolOffset);
    GA2T_CHECK(pool > 0x10u && pool < 0x1fe0000u);
    if (pool > 0x10u && pool < 0x1fe0000u)
    {
        GA2T_CHECK(get32(kSelf144 + poolOffset + 4u) == pool);
        GA2T_CHECK(get32(pool - 16u) == 0x400u);
        bool linked = true, vectors = true;
        for (uint32_t i = 0; i < 1024u; ++i)
        {
            const uint32_t node = pool + i * 128u;
            linked &= get32(node + 0x74u) == (i == 1023u ? 0u : node + 128u);
            for (uint32_t j = 0; j < 12u; ++j)
                vectors &= get32(node + 4u * j) == (j % 4u == 3u ? 0x3f800000u : 0u);
        }
        GA2T_CHECK(linked);
        GA2T_CHECK(vectors);
    }
    GA2T_CHECK(stubs().seen.size() == 7u);
    if (stubs().seen.size() == 7u)
    {
        for (unsigned j = 0; j < 5; ++j)
        {
            GA2T_CHECK(stubs().seen[j].stub == 1u);
            GA2T_CHECK(stubs().seen[j].a0 == 0xa60004u + 0x100u * (j == 4u ? 3u : j));
        }
        GA2T_CHECK(stubs().seen[5].stub == 0u && stubs().seen[6].stub == 0u);
    }
    GA2T_CHECK(env.preserved());
}
} // namespace

int runW785C01644()
{
    const int before = ::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    // The original divides by 0x447a0000. A candidate beyond the last
    // column must be rejected before consulting its triangle list.
    const float halfWidth = ::ga2::map_effects::gridExtent(64000.f) * 0.5f;
    const float halfDepth = ::ga2::map_effects::gridExtent(48000.f) * 0.5f;
    GA2T_CHECK(halfWidth == 32.f && halfDepth == 24.f);
    GA2T_CHECK(31.f + 1.f <= halfWidth && 31.25f + 1.f > halfWidth);
    GA2T_CHECK(-23.f - 1.f >= -halfDepth && -23.25f - 1.f < -halfDepth);
#endif
    case144(false);
    case144(true);
    case144(false, true);
    case144(true, true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW785C01644);
} // namespace tests
GA2_END_DISC_NS
