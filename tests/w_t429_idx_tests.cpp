// Synthetic direct and guest-entry checks for the fixed-string index lookup.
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

    void cacheCase(bool guest, const char *key)
    {
        Env env;
        if (!env.ok)
            return;
        clearArena();
        env.prepare();
        setupTree(key ? key : "");
        if (key) std::strcpy(reinterpret_cast<char *>(mem(path)), key);
        const uint64_t result = t115test::invoke<&Game_LoadIdxLookupByKey_C06323>(
            env, guest, kAddr_Game_LoadIdxLookupByKey_C06323, gptr<void>(self), static_cast<uint64_t>(key ? path : 0u));
        GA2T_CHECK(result == object);
        GA2T_CHECK(get32(self + 8u) == head);
        GA2T_CHECK(env.preserved());
    }
}

int runW429C06323()
{
    const int before = ::ga2test::counters().failures;
    for (bool guest : {false, true})
    {
        cacheCase(guest, "cached.idx");
        cacheCase(guest, "");
        cacheCase(guest, nullptr);
        cacheCase(guest, "0123456789abcdef0123456789abcdef0123456789abcdef0123456789abcdefignored");
    }
    return ::ga2test::counters().failures - before;
}
GA2T_REGISTER(runW429C06323);
}
GA2_END_DISC_NS
