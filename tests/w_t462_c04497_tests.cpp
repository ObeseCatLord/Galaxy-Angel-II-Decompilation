#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace ::t115test;
using ::ga2::gptr;

constexpr uint32_t kEntry[]{0x220038u, 0x239a30u, 0x221ae8u, 0x246730u, 0x23aaa0u};
constexpr uint32_t kSelf = 0x00900000u;
constexpr uint32_t kInput = 0x00910000u;
constexpr uint32_t kStream = 0x00930000u;
constexpr uint32_t kNode = 0x00940000u;
constexpr uint32_t kNodeData = 0x00941000u;

uint32_t gReloadSelf = 0u;
unsigned gValueCallbackCount = 0u;
unsigned gBitCallbackCount = 0u;

void reloadCallbacks(unsigned stub, R5900Context *)
{
    if (stub == 0u && gValueCallbackCount++ == 0u)
        put32(gReloadSelf + 0x84u, stubAddress(2u));
    if (stub == 1u && gBitCallbackCount++ == 0u)
        put32(gReloadSelf + 0x8cu, stubAddress(3u));
}

void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(kSelf), 0, 0x80u);
    std::memset(mem(kInput), 0, 0x80u);
    std::memset(mem(kStream), 0, 0x80u);

    put32(kSelf + 4u, kStream);
    put32(kSelf + 8u, 4u); // input payload length is six, so the third diagnostic branch is taken.
    put32(kSelf + 0x28u, 0xfffffff9u);
    put32(kSelf + 0x6cu, 0x00010003u); // same low halfword, different full word: diagnostic A13.
    put32(kSelf + 0x70u, 34u);
    put32(kSelf + 0x84u, stubAddress(0u));
    put32(kSelf + 0x8cu, stubAddress(1u));

    put32(kInput, 0u); // C04498 processes one record and returns after a successful key match.
    put16(kInput + 4u, 0u);
    put16(kInput + 6u, 0u);
    put16(kInput + 8u, 3u);
    put16(kInput + 0xau, 34u);
    put32(kInput + 0xcu, 6u);
    put32(kInput + 0x10u, 0x20u);
    put32(kInput + 0x14u, 0x81234567u);
    put32(kInput + 0x18u, 0x00000089u);
    put32(kInput + 0x1cu, 0xfedcba98u);
    put32(kInput + 0x20u, 0x80000001u);
    put32(kInput + 0x24u, 0x00000002u);
    std::memcpy(mem(kInput + 0x28u), "payload", 6u);

    // C04498 walks one 0x20-byte row back to its end and resolves the row key through this node.
    put32(kStream, 0u);
    put32(kStream + 0x20u, 0x20u);
    std::memcpy(mem(kStream + 0x24u), "/entry.bin", 11u);
    put32(kStream + 0x44u, 0u);
    put32(kSelf + 0x34u, kNode);
    put32(kNode, kSelf + 0x34u);
    put32(kNode + 8u, kNodeData);
    std::memcpy(mem(kNodeData + 4u), "entry", 6u);

    gReloadSelf = kSelf;
    gValueCallbackCount = 0u;
    gBitCallbackCount = 0u;
    stubs().effect = &reloadCallbacks;
}

void assertSavedFrame(const Seen &seen)
{
    GA2T_CHECK(seen.sp + (seen.ra == 0x10u ? kCalloutGap : 0u) == kStack - 0x40u);
    for (unsigned i = 0; i < 6u; ++i)
        GA2T_CHECK(get64(kStack - 0x40u + 8u * i) == pattern(16u + i));
    GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
}

void valuesBitsCopyAndResolve(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    const int32_t result = static_cast<int32_t>(invoke<&C04497>(env, guest, kEntry[GA2_DISC],
        gptr<void>(kSelf), gptr<void>(kInput)));
    GA2T_CHECK(result == 1);

    const auto &seen = stubs().seen;
    GA2T_CHECK(seen.size() == 37u);
    if (seen.size() == 37u)
    {
        constexpr uint32_t values[]{0x81234567u, 0x00000089u, 0xfedcba98u};
        constexpr unsigned valueStubs[]{0u, 2u, 2u};
        for (unsigned i = 0; i < 3u; ++i)
        {
            const Seen &call = seen[i];
            GA2T_CHECK(call.stub == valueStubs[i]);
            GA2T_CHECK(call.a0 == kSelf && call.a1 == i);
            GA2T_CHECK(call.a2 == static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(values[i]))));
            GA2T_CHECK(call.a3 == 0xfffffffffffffff9ull);
            assertSavedFrame(call);
        }

        for (unsigned i = 0; i < 34u; ++i)
        {
            const Seen &call = seen[3u + i];
            const uint32_t word = i < 32u ? 0x80000001u : 0x00000002u;
            const uint32_t mask = word & (1u << (i & 31u));
            GA2T_CHECK(call.stub == (i == 0u ? 1u : 3u));
            GA2T_CHECK(call.a0 == kSelf && call.a1 == i && call.a2 == (mask == 0x80000000u ? 0xffffffff80000000ull : mask));
            GA2T_CHECK(call.a3 == 0xfffffffffffffff9ull);
            assertSavedFrame(call);
        }
    }

    uint8_t copied[6]{};
    std::memcpy(copied, mem(kStream), sizeof(copied));
    GA2T_CHECK(std::memcmp(copied, "payloa", sizeof(copied)) == 0);
    GA2T_CHECK(get32(kStream + 0x20u + 0x24u) == kNodeData);
    GA2T_CHECK(env.preserved());
}

void emptyLoopsAndZeroLengthCopy(bool guest)
{
    Env env;
    if (!env.ok) return;
    setup(env);
    put16(kInput + 8u, 0u);
    put16(kInput + 0xau, 0u);
    put32(kSelf + 0x6cu, 0u);
    put32(kSelf + 0x70u, 0u);
    put32(kInput + 0xcu, 0u);
    // Keep the final C04498 row valid with the input's zero length.
    put32(kSelf + 8u, 0u);
    const int32_t result = static_cast<int32_t>(invoke<&C04497>(env, guest, kEntry[GA2_DISC],
        gptr<void>(kSelf), gptr<void>(kInput)));
    GA2T_CHECK(result == 1);
    GA2T_CHECK(stubs().seen.empty());
    GA2T_CHECK(env.preserved());
}
}

int runW462C04497()
{
    const int before = ::ga2test::counters().failures;
    valuesBitsCopyAndResolve(false);
    valuesBitsCopyAndResolve(true);
    emptyLoopsAndZeroLengthCopy(false);
    emptyLoopsAndZeroLengthCopy(true);
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW462C04497);
}
GA2_END_DISC_NS
