// Art-free tests of the wave t106 common natives (compiled once per disc): the string slot comparison C05571 and the link chain
// flag applier C06107 (src/common/w_t106_common.cpp). Expected values come from the instruction listings: C05571 is 1 for equal
// slot registers and otherwise whether the two strings are equal; C06107 sets or clears bit 0 of the word +0x3c of every object
// of one link chain.
#include "ga2gen.h"

#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C05571
    int runW106StringSlots()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t kA = 0x00800000u, kB = 0x00800010u, kStr = 0x00801000u;
        const char *const texts[] = {"", "a", "abc", "abd", "ab", "abcd", "SceStdioIobSema", "SceStdioQueSema", "\x80\x81"};
        constexpr unsigned kCount = sizeof(texts) / sizeof(texts[0]);
        const uint64_t uppers[] = {0ull, 0x1234500000000ull, 0xFFFFFFFF00000000ull};
        env.reseed();
        for (unsigned i = 0; i < kCount; ++i)
            for (unsigned j = 0; j < kCount; ++j)
                for (const bool samePointer : {false, true})
                    for (const uint64_t upperA : uppers)
                        for (const uint64_t upperB : uppers)
                        {
                            std::strcpy(reinterpret_cast<char *>(mem(kStr)), texts[i]);
                            std::strcpy(reinterpret_cast<char *>(mem(kStr + 0x100u)), texts[j]);
                            std::strcpy(reinterpret_cast<char *>(mem(kStr + 0x200u)), texts[j]);
                            W32(kA, kStr);
                            W32(kB, samePointer ? kStr : (i == j ? kStr + 0x200u : kStr + 0x100u));
                            const bool equalStrings = std::strcmp(texts[i], samePointer ? texts[i] : texts[j]) == 0;
                            const uint32_t result = Common_StringSlotsEqual_C05571(kA | upperA, kB | upperB);
                            GA2T_CHECK(result == (equalStrings ? 1u : 0u));
                            // the slots are only read
                            GA2T_CHECK(R32(kA) == kStr);
                        }
        // the same slot register: equal without looking at the memory (the pointer word is garbage)
        for (const uint64_t slot : {uint64_t{kA}, uint64_t{0x4321000000000000ull | kA}})
        {
            env.reseed();
            W32(kA, 0xDEAD0000u);
            GA2T_CHECK(Common_StringSlotsEqual_C05571(slot, slot) == 1u);
        }
        // the slot registers differ in their upper bits only: the strings are the same, so 1 (BEQ compares the whole register,
        // the loads use the low word)
        env.reseed();
        std::strcpy(reinterpret_cast<char *>(mem(kStr)), "same");
        W32(kA, kStr);
        GA2T_CHECK(Common_StringSlotsEqual_C05571(kA, kA | 0x100000000ull) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106StringSlots);

    // ------------------------------------------------------------------------------------------------ C06107
    int runW106LinkChainFlag()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t self = 0x00640000u, flagWord = 0x00640800u, objects = 0x00641000u;
        // entry idx of self (+0x30 + 0xc * idx) holds the link (object + 0x1c) of the first object of a chain; object k lies at
        // objects + 0x100 * k, its +0x1c word links to the next object's +0x1c word (0 ends the chain), +0x3c is the flag word.
        // Chains: entry 0 {0}, 1 {1, 2}, 2 {3, 4, 5}, 3 empty, 4 {6}, 5 {7}.
        const uint32_t chains[6][3] = {{0, ~0u, ~0u}, {1, 2, ~0u}, {3, 4, 5}, {~0u, ~0u, ~0u}, {6, ~0u, ~0u}, {7, ~0u, ~0u}};
        const uint32_t flags[] = {0u, 1u, 2u, 0x80000000u, 0xFFFFFFFFu, 0x7FFFFFFFu};
        for (uint32_t idx = 0; idx < 6u; ++idx)
            for (const uint32_t flag : flags)
                for (const uint32_t start : {0xF0F0F0F0u, 0xF0F0F0F1u})
                {
                    env.reseed();
                    W32(flagWord, flag);
                    for (uint32_t k = 0; k < 8u; ++k)
                        W32(objects + 0x100u * k + 0x3Cu, start);
                    for (uint32_t e = 0; e < 6u; ++e)
                    {
                        const uint32_t head = chains[e][0];
                        W32(self + 0x30u + 0xCu * e, head == ~0u ? 0u : objects + 0x100u * head + 0x1Cu);
                        for (uint32_t pos = 0; pos < 3u && chains[e][pos] != ~0u; ++pos)
                        {
                            const uint32_t k = chains[e][pos];
                            const uint32_t next = pos + 1u < 3u ? chains[e][pos + 1u] : ~0u;
                            W32(objects + 0x100u * k + 0x1Cu, next == ~0u ? 0u : objects + 0x100u * next + 0x1Cu);
                        }
                    }
                    Common_ApplyFlagWordToLinkChain_C06107(gptr<void>(self), gptr<void>(flagWord), static_cast<int32_t>(idx));
                    bool seen[8] = {};
                    for (uint32_t pos = 0; pos < 3u && chains[idx][pos] != ~0u; ++pos)
                        seen[chains[idx][pos]] = true;
                    for (uint32_t k = 0; k < 8u; ++k)
                    {
                        const uint32_t expected = !seen[k] ? start : (flag != 0u ? (start | 1u) : (start & ~1u));
                        GA2T_CHECK(R32(objects + 0x100u * k + 0x3Cu) == expected);
                    }
                    GA2T_CHECK(R32(flagWord) == flag);
                }
        // an entry beyond the six chains holds 0: nothing happens
        env.reseed();
        W32(flagWord, 1u);
        W32(objects + 0x3Cu, 0u);
        Common_ApplyFlagWordToLinkChain_C06107(gptr<void>(self), gptr<void>(flagWord), 9);
        GA2T_CHECK(R32(objects + 0x3Cu) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW106LinkChainFlag);
} // namespace tests
GA2_END_DISC_NS
