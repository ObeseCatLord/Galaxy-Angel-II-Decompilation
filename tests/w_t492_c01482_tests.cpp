#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t36.h"

#include "ga2/data_addr.h"
#include "ga2/types/CIdxRead.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

#include <cstdint>
#include <cstring>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kReader = 0x00b00000u, kData = 0x00b00100u, kSection = 0x00b00200u;
constexpr uint32_t kKeys = 0x00b00300u, kStrings = 0x00b00500u, kPool = 0x00a00000u;
constexpr uint32_t kPoolBytes = 0x10000u, kNode = 0x00b10000u, kPath = 0x00b11000u;
constexpr uint32_t kSectionName = 0x00b12000u, kKeyName = 0x00b12020u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kEntry = 0x001575a8u, kFormat = 0x002dec08u, kKeyGlobal = 0x002bcf90u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kEntry = 0x0015d640u, kFormat = 0x002fb928u, kKeyGlobal = 0x002d94a8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kEntry = 0x00159040u, kFormat = 0x002e08b0u, kKeyGlobal = 0x002beaacu;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kEntry = 0x0015f6a0u, kFormat = 0x00309cd8u, kKeyGlobal = 0x002e7548u;
#else
constexpr uint32_t kEntry = 0x0015e070u, kFormat = 0x002fcd40u, kKeyGlobal = 0x002da54cu;
#endif

uint32_t hashText(const char *s)
{
    uint32_t h = 0u;
    while (*s != '\0') h = h * 0x25u + static_cast<uint8_t>(*s++);
    return h;
}
void text(uint32_t at, const char *s) { std::memcpy(mem(at), s, std::strlen(s) + 1u); }
void reset(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t44idx::setupLibc();
    t157test::seedStdio();
    seedHeap(kData_Heap_Default, kPool, kPoolBytes);
    text(kFormat, "CHAR%02d_%02d");
    text(kSectionName, "CHAR03_07");
    text(kKeyName, "RESOURCE");
    put32(kKeyGlobal, kKeyName);
    put32(kReader + 4u, 1u);
    put32(kReader + 0xcu, kData);
    put32(kData + 8u, kSection);
    put32(kData + 0xcu, kKeys);
    put32(kData + 0x10u, 1u);
    put32(kSection, hashText("CHAR03_07"));
    put32(kSection + 4u, kSectionName);
    put32(kSection + 8u, 0u);
    put32(kNode + 0x18u, 10u);
    put32(kData_NodeList_7fb700, kNode + 0x1cu);
    put32(kNode + 0x1cu, kData_NodeList_7fb700);
    put32(kNode + 0x20u, kNode + 0x1cu);
    text(kNode + 0x34u, "resource");
    text(kPath, "folder/resource.agi");
    stubs().reset();
}
void indexedKey(uint32_t i, int32_t id, uint32_t value)
{
    const uint32_t key = kKeys + 0x14u * i;
    put32(key, i == 4u ? hashText("RESOURCE") : 0u);
    put32(key + 4u, static_cast<uint32_t>(id));
    put32(key + 8u, i == 4u ? kKeyName : 0u);
    put32(key + 0xcu, value);
    put32(key + 0x10u, value == 0u ? 0u : 19u);
}
void validateSectionFixture()
{
    // Prove the seeded reader accepts the exact section name expected from CHAR%02d_%02d.
    GA2T_CHECK(CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(kReader), gptr<const char>(kSectionName)) == 1);
    // Leave the entry in the original loaded-but-not-selected state for C01482.
    put32(kReader + 4u, 1u);
    put32(kReader + 8u, 0u);
}
void checkSavedFrame(const Env &env, uint32_t entrySp)
{
    GA2T_CHECK(t115test::get(env.ctx, 29u) == entrySp);
    GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(entrySp - 0x50u)), "CHAR03_07") == 0);
    GA2T_CHECK(get64(entrySp - 0x50u + 0x48u) == kReturn);
}
uint64_t call(Env &env, bool guest)
{
    return invoke<&C01482>(env, guest, kEntry, gptr<::ga2::types::CIdxRead>(kReader),
        0x1234u, 3u, 7u, pattern(8u), pattern(9u), pattern(10u), pattern(11u),
        floatOf(0x3f80000cu), floatOf(0x3f80000du), floatOf(0x3f80000eu), floatOf(0x3f80000fu),
        floatOf(0x3f800010u), floatOf(0x3f800011u), floatOf(0x3f800012u), floatOf(0x3f800013u));
}
void missingSection(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env);
    put32(kReader + 4u, 0u);
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    const uint64_t result = call(env, guest);
    GA2T_CHECK(static_cast<uint32_t>(result) == 0u);
    GA2T_CHECK(get32(kNode + 0x18u) == 10u);
    checkSavedFrame(env, entrySp);
    GA2T_CHECK(env.preserved());
}
void emptyValues(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env);
    validateSectionFixture();
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    // These variants unconditionally split each path. Supply a valid string
    // whose basename exceeds the 128-byte buffer, so all five loads fail.
    std::memset(mem(kPath), 'x', 128u);
    mem(kPath)[128] = 0;
    put32(kData + 0x14u, 5u);
    for (uint32_t i = 0; i < 4u; ++i) indexedKey(i, static_cast<int32_t>(i), kPath);
    indexedKey(4u, -1, kPath);
    for (uint32_t i = 0; i < 5u; ++i) put32(kKeys + 0x14u * i + 0x10u, 128u);
#else
    put32(kData + 0x14u, 0u);
#endif
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    const uint32_t result = static_cast<uint32_t>(call(env, guest));
    GA2T_CHECK(result != 0u);
    for (uint32_t off = 0; off < 0x14u; off += 4u) GA2T_CHECK(get32(result + off) == 0u);
    GA2T_CHECK(get32(kReader + 8u) == 0u);
    checkSavedFrame(env, entrySp);
    GA2T_CHECK(env.preserved());
}
void loadedResources(bool guest)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok) return;
    reset(env);
    validateSectionFixture();
    put32(kData + 0x14u, 5u);
    for (uint32_t i = 0; i < 4u; ++i) indexedKey(i, static_cast<int32_t>(i), kPath);
    indexedKey(4u, -1, kPath);
    const uint32_t entrySp = static_cast<uint32_t>(t115test::get(env.ctx, 29u));
    const uint32_t result = static_cast<uint32_t>(call(env, guest));
    GA2T_CHECK(result != 0u);
    for (uint32_t off = 0; off < 0x14u; off += 4u) GA2T_CHECK(get32(result + off) == kNode);
    GA2T_CHECK(get32(kNode + 0x18u) == 15u);
    GA2T_CHECK(get32(kReader + 8u) == 0u);
    checkSavedFrame(env, entrySp);
    GA2T_CHECK(env.preserved());
}
}

int runW492C01482()
{
    const int before = counters().failures;
    missingSection(false);
    missingSection(true);
    emptyValues(false);
    emptyValues(true);
    loadedResources(false);
    loadedResources(true);
    return counters().failures - before;
}
GA2T_REGISTER(runW492C01482);
}
GA2_END_DISC_NS
#endif
