// Synthetic direct and guest-entry checks for the fixed-string AXO and resource lookups.
#include "ga2gen.h"
#include "w_t181_support.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace t181test;
    using ::ga2::gptr;
    constexpr uint32_t self = 0x00940000u;
    constexpr uint32_t head = 0x00943000u;
    constexpr uint32_t node = 0x00944000u;
    constexpr uint32_t path = 0x00947000u;
    constexpr uint32_t object = 0x00948000u;

    void setupTree(const char *key)
    {
        std::memset(mem(self), 0, 0x100u);
        std::memset(mem(head), 0, 0x100u);
        std::memset(mem(node), 0, 0x100u);
        put32(self + 0xcu, 1u);
        put32(self + 8u, head);
        put32(head + 4u, node);
        put32(head + 8u, node);
        put32(head + 0xcu, node);
        put32(node, 1u);
        put32(node + 4u, head);
        put32(node + 0x58u, object);
        const size_t length = std::strlen(key) < 64u ? std::strlen(key) : 64u;
        std::memcpy(mem(node + 0x10u), key, length);
        *mem(node + 0x51u) = static_cast<uint8_t>(length);
    }

    template<auto Fn>
    void cacheCase(bool guest, const char *key, uint32_t entry)
    {
        Env env;
        if (!env.ok)
            return;
        clearArena();
        env.prepare();
        setupTree(key ? key : "");
        if (key) std::strcpy(reinterpret_cast<char *>(mem(path)), key);
        const uint64_t result = t115test::invoke<Fn>(
            env, guest, entry, gptr<void>(self), static_cast<uint64_t>(key ? path : 0u));
        GA2T_CHECK(result == object);
        GA2T_CHECK(get32(self + 8u) == head);
        GA2T_CHECK(env.preserved());
    }

    void cacheCaseWithUpperAddressBits(bool guest)
    {
        Env env;
        if (!env.ok)
            return;
        clearArena();
        env.prepare();
        setupTree("upper-bits.axo");
        constexpr uint32_t lowPath = path;
        std::strcpy(reinterpret_cast<char *>(mem(lowPath)), "upper-bits.axo");
        // The listing tests the full 64-bit argument before using its low word
        // as a guest pointer; this remains a cache hit and never enters the loader.
        const uint64_t taggedPath = (uint64_t{1} << 32) | lowPath;
        const uint64_t result = t115test::invoke<&Common_LoadAxoByKey_C06161>(
            env, guest, kAddr_Common_LoadAxoByKey_C06161, gptr<void>(self), taggedPath);
        GA2T_CHECK(result == object);
        GA2T_CHECK(get32(self + 8u) == head);
        GA2T_CHECK(env.preserved());
    }
}

int runW427C06161()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        cacheCase<&Common_LoadAxoByKey_C06161>(guest, "cached.axo", kAddr_Common_LoadAxoByKey_C06161);
        cacheCase<&Common_LoadAxoByKey_C06161>(guest, nullptr, kAddr_Common_LoadAxoByKey_C06161);
        cacheCase<&Common_LoadAxoByKey_C06161>(guest, "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefignored", kAddr_Common_LoadAxoByKey_C06161);
        cacheCaseWithUpperAddressBits(guest);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW427C06161);

int runW427C06163()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        cacheCase<&Common_LoadByKey_C06163>(guest, "cached.axo", kAddr_Common_LoadByKey_C06163);
        cacheCase<&Common_LoadByKey_C06163>(guest, nullptr, kAddr_Common_LoadByKey_C06163);
        cacheCase<&Common_LoadByKey_C06163>(guest, "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefignored", kAddr_Common_LoadByKey_C06163);
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW427C06163);

}
GA2_END_DISC_NS
