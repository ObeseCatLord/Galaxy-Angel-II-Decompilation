// C02528: resident-resource hit, signed lower-bound update/insertion, and resource miss.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t168.h"
#include "w_t115_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kEntries[]{0x19f058u, 0x1acdb8u, 0x1a0af8u, 0x1b2838u, 0x1ad940u};
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kTree = kSelf + 0x160u;
constexpr uint32_t kHeader = 0x00910000u;
constexpr uint32_t kNode = 0x00911000u;
constexpr uint32_t kResource = 0x00912000u;
constexpr uint32_t kPath = 0x00913000u;
constexpr uint32_t kLongPath = 0x00914000u;
constexpr uint32_t kHeapPool = 0x00a00000u;
constexpr uint32_t kStack = t115test::kStack;

void text(uint32_t p, const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)), s); }

void base(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    seedHeap(kData_Obj_DefaultHeap, kHeapPool, 0x40000u);
    std::memset(mem(kSelf), 0, 0x200u);
    std::memset(mem(kHeader), 0, 0x20u);
    std::memset(mem(kNode), 0, 0x40u);
    std::memset(mem(kResource), 0, 0x40u);
    text(kPath, "fixture/resource.agi");
    text(kNode + 0x34u, "resource");
    ::ga2::store<uint32_t>(kData_NodeList_7fb700, kNode + 0x1cu);
    ::ga2::store<uint32_t>(kNode + 0x1cu, kData_NodeList_7fb700);
    ::ga2::store<uint32_t>(kNode + 0x14u, kResource); // distinct payload to detect accidental dereferencing
    ::ga2::store<uint32_t>(kNode + 0x18u, 7u);
    ::ga2::store<uint32_t>(kTree + 4u, kHeader);
    ::ga2::store<uint32_t>(kTree + 8u, 0u);
    ::ga2::store<uint32_t>(kHeader + 4u, 0u);
    ::ga2::store<uint32_t>(kHeader + 8u, kHeader);
    ::ga2::store<uint32_t>(kHeader + 0xcu, kHeader);
}

void checkFrame(Env &env, uint64_t s0, uint64_t s1, uint64_t s2, uint64_t ra)
{
    const uint32_t frame = kStack - 0x90u;
    GA2T_CHECK(get64(frame + 0x70u) == s0);
    GA2T_CHECK(get64(frame + 0x78u) == s1);
    GA2T_CHECK(get64(frame + 0x80u) == s2);
    GA2T_CHECK(get64(frame + 0x88u) == ra);
    GA2T_CHECK(t115test::get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get(env.ctx, 31u) == ra);
    GA2T_CHECK(get(env.ctx, 16u) == s0 && get(env.ctx, 17u) == s1 && get(env.ctx, 18u) == s2);
    GA2T_CHECK(env.preserved());
}

void residentInsert(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    base(env);
    const uint64_t s0 = pattern(16u), s1 = pattern(17u), s2 = pattern(18u), ra = kReturn;
    // The empty tree has a null root and both extrema point to its header.
    const int32_t key = -7;
    (void)invoke<&C02528>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf), key, gptr<const char>(kPath));
    GA2T_CHECK(get32(kNode + 0x18u) == 8u); // C00191 found the resident texture and added a reference.
    GA2T_CHECK(get32(kTree + 8u) == 1u);
    const uint32_t inserted = get32(kHeader + 4u);
    GA2T_CHECK(inserted != kHeader && inserted != 0u);
    if (inserted != kHeader && inserted != 0u)
    {
        GA2T_CHECK(get32(inserted + 0x10u) == static_cast<uint32_t>(key));
        GA2T_CHECK(get32(inserted + 0x14u) == kNode);
        GA2T_CHECK(get32(kHeader + 8u) == inserted && get32(kHeader + 0xcu) == inserted);
    }
    checkFrame(env, s0, s1, s2, ra);
}

void equalKeyUpdate(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    base(env);
    const uint32_t node = 0x00915000u;
    std::memset(mem(node), 0, 0x20u);
    ::ga2::store<uint32_t>(kTree + 8u, 1u);
    ::ga2::store<uint32_t>(kHeader + 4u, node);
    ::ga2::store<uint32_t>(kHeader + 8u, node);
    ::ga2::store<uint32_t>(kHeader + 0xcu, node);
    ::ga2::store<uint32_t>(node + 4u, kHeader);
    ::ga2::store<uint32_t>(node + 0x10u, 12u);
    ::ga2::store<uint32_t>(node + 0x14u, 0xdeadbeefu);
    const uint64_t s0 = pattern(16u), s1 = pattern(17u), s2 = pattern(18u), ra = kReturn;
    (void)invoke<&C02528>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf), int32_t(12), gptr<const char>(kPath));
    GA2T_CHECK(get32(kTree + 8u) == 1u && get32(kHeader + 4u) == node);
    GA2T_CHECK(get32(node + 0x14u) == kNode);
    GA2T_CHECK(get32(kNode + 0x18u) == 8u);
    checkFrame(env, s0, s1, s2, ra);
}

void lowerBoundInsertBeforeExisting(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    base(env);
    const uint32_t existing = 0x00915000u;
    std::memset(mem(existing), 0, 0x20u);
    ::ga2::store<uint32_t>(kTree + 8u, 1u);
    ::ga2::store<uint32_t>(kHeader + 4u, existing);
    ::ga2::store<uint32_t>(kHeader + 8u, existing);
    ::ga2::store<uint32_t>(kHeader + 0xcu, existing);
    ::ga2::store<uint32_t>(existing, 1u); // black root
    ::ga2::store<uint32_t>(existing + 4u, kHeader);
    ::ga2::store<uint32_t>(existing + 0x10u, 12u);
    ::ga2::store<uint32_t>(existing + 0x14u, 0xdeadbeefu);
    const uint64_t s0 = pattern(16u), s1 = pattern(17u), s2 = pattern(18u), ra = kReturn;

    // The lower bound is the existing +12 node, so signed -7 must insert before it.
    (void)invoke<&C02528>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf), int32_t(-7),
                          gptr<const char>(kPath));
    GA2T_CHECK(get32(kTree + 8u) == 2u);
    const uint32_t inserted = get32(kHeader + 8u);
    GA2T_CHECK(inserted != 0u && inserted != kHeader && inserted != existing);
    if (inserted != 0u && inserted != kHeader && inserted != existing)
    {
        GA2T_CHECK(get32(inserted + 0x10u) == static_cast<uint32_t>(-7));
        GA2T_CHECK(get32(inserted + 0x14u) == kNode);
        GA2T_CHECK(get32(existing + 0x10u) == 12u);
        GA2T_CHECK(get32(existing + 0x14u) == 0xdeadbeefu);
    }
    GA2T_CHECK(get32(kHeader + 0xcu) == existing);
    checkFrame(env, s0, s1, s2, ra);
}

void missingResource(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    base(env);
    std::memset(mem(kLongPath), 'x', 129u);
    mem(kLongPath)[129] = 0;
    ::ga2::store<uint32_t>(kTree + 8u, 0u);
    const uint64_t s0 = pattern(16u), s1 = pattern(17u), s2 = pattern(18u), ra = kReturn;
    (void)invoke<&C02528>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf), int32_t(-1),
                          gptr<const char>(kLongPath));
    GA2T_CHECK(get32(kTree + 8u) == 0u && get32(kHeader + 4u) == 0u);
    GA2T_CHECK(get32(kNode + 0x18u) == 7u);
    checkFrame(env, s0, s1, s2, ra);
}
}

int runW496C02528()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        residentInsert(guest);
        equalKeyUpdate(guest);
        lowerBoundInsertBeforeExisting(guest);
        missingResource(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW496C02528);
#endif
}
GA2_END_DISC_NS
