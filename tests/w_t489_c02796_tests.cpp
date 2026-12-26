#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kFramework = 0x00910000u;
constexpr uint32_t kChildren = 0x00920000u;
constexpr uint32_t kObject = 0x00921000u;
constexpr uint32_t kVtable = 0x00922000u;
constexpr uint32_t kKeys = 0x00923000u;
constexpr uint32_t kScript = 0x00924000u;
constexpr uint32_t kBytes = 0x00925000u;
constexpr uint32_t kGame = 0x00930000u;
constexpr uint32_t kTextOwner = 0x00931000u;
constexpr uint32_t kText = 0x00932000u;
constexpr uint32_t kFrameworkSlots[]{0x2d3be4u, 0x2f01e4u, 0x2d56e4u, 0x2fe2e4u, 0x2f12a4u};
constexpr uint32_t kGameSlots[]{0x2cca6cu, 0x2e8fbcu, 0x2ce58cu, 0x2f7070u, 0x2ea06cu};
constexpr uint32_t kEntries[]{0x1bc3c0u, 0x1be6c8u, 0x1bde60u, 0x1c41f0u, 0x1bf260u};
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t kTextOwnerOffset = 0xce0u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kTextOwnerOffset = 0xeccu;
#else
constexpr uint32_t kTextOwnerOffset = 0x828u;
#endif
constexpr uint32_t kGameIndexOffset = 0x71cu;

void setup(Env &env, int8_t scriptByte, bool accepted, bool textPredicate)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    std::memset(mem(kFramework), 0, 0x80u);
    std::memset(mem(kChildren), 0, 0x80u);
    std::memset(mem(kObject), 0, 0x80u);
    std::memset(mem(kTextOwner), 0, 0x200u);
    std::memset(mem(kText), 0, 0x100u);

    put32(kFrameworkSlots[GA2_DISC], kFramework);
    put32(kFramework + 0x24u, kChildren);
    put32(kChildren, kObject);
    put32(kObject, kVtable);
    put32(kObject + 8u, kBytes + 0x100u); // a child is not the script receiver
    *mem(kBytes + 0x102u) = 0u;
    put16(kVtable + 0x10u, 0u);
    put32(kVtable + 0x14u, stubAddress(0));
    put32(kChildren + 0x40u, 0u);
    put32(kChildren + 0x4cu, 1u);
    put32(kChildren + 0x48u, kKeys);
    *mem(kBytes + 2u) = static_cast<uint8_t>(scriptByte);
    put32(kKeys + 4u * static_cast<uint32_t>(scriptByte), 0x12345678u);

    put32(kGameSlots[GA2_DISC], kGame);
    put32(kGame + kTextOwnerOffset, kTextOwner);
    put32(kTextOwner + 0x164u, kText);
    put32(kText + 0x1c08u, 1u);
    put32(kText + 0x1c10u, 0x3f400000u);
    // C01895 returns one only when Game_LastEntryHighByteIs80 returns zero.
    put32(kText + 4u, textPredicate ? 0u : 0x80000000u);
    if (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        put32(kGame + kGameIndexOffset + 4u * static_cast<uint32_t>(scriptByte), 1u);

    // C00361 visits the virtual slot at vtable+0x10; the scripted result controls acceptance.
    stubs().results[0] = {accepted ? 1u : 0u};
    put32(kScript + 8u, kBytes);
    put32(kScript + 0x10u, 0xfeedbeefu);
    put32(kSelf, kScript);
}

void one(bool guest, bool frameworkChild, bool accepted, bool textPredicate)
{
    Env env;
    GA2T_CHECK(env.ok);
    if (!env.ok)
        return;
    setup(env, 3, accepted, textPredicate);
    if (!frameworkChild)
        put32(kFramework + 0x24u, 0u);

    const uint64_t s0 = pattern(16u), s1 = pattern(17u), s2 = pattern(18u);
    const uint64_t ra = kReturn;
    const uint64_t result = invoke<&C02796>(env, guest, kEntries[GA2_DISC], gptr<void>(kSelf));
    const bool handled = frameworkChild && (!accepted || textPredicate);
    GA2T_CHECK(result == (handled ? 1u : 0u));
    GA2T_CHECK(get(env.ctx, 29u) == kStack);
    GA2T_CHECK(get(env.ctx, 16u) == s0 && get(env.ctx, 17u) == s1 && get(env.ctx, 18u) == s2);
    GA2T_CHECK(env.preserved());

    const uint32_t frame = kStack - 0x20u;
    GA2T_CHECK(get64(frame) == s0);
    GA2T_CHECK(get64(frame + 8u) == s1);
    GA2T_CHECK(get64(frame + 0x10u) == s2);
    GA2T_CHECK(get64(frame + 0x18u) == (guest ? kReturn : ra));

    const uint32_t expectedCalls = frameworkChild ? 1u : 0u;
    GA2T_CHECK(stubs().seen.size() == expectedCalls);
    if (frameworkChild && stubs().seen.size() == 1u)
    {
        const auto &call = stubs().seen[0];
        GA2T_CHECK(call.a0 == kObject && call.a1 == 0x12345678u);
        GA2T_CHECK(call.stub == 0u);
    }
    const bool reset = frameworkChild && accepted && textPredicate;
    GA2T_CHECK(get32(kScript + 0x10u) == (handled ? 0u : 0xfeedbeefu));
    GA2T_CHECK(get32(kText + 0x1c0cu) == (reset ? 1u : 0u));
    GA2T_CHECK(get32(kText + 0x1000u) == (reset ? get32(kText + 0x1c10u) : 0u));
    GA2T_CHECK(get32(kText + 4u) == (reset ? 0x80000000u : (textPredicate ? 0u : 0x80000000u)));
}
}

int runW489C02796()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        one(guest, false, false, false); // missing element array
        one(guest, true, false, false);  // dispatch miss clears the stream
        one(guest, true, false, true);   // missing key bypasses even a resettable text owner
        one(guest, true, true, false);   // dispatch accepted; C01895 rejects text reset
        one(guest, true, true, true);    // accepted dispatch and text reset
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW489C02796);
}
#endif
GA2_END_DISC_NS
