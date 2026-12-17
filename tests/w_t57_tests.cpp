// Art-free synthetic tests for wave t57; expected values are worked out from the instruction listings with models that
// share no code with the natives (callees that the listings call are run directly where their effects are the oracle).
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t57.h"
#include "w_strtod_env.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;
    using namespace t57env;

    // The lui / addiu arithmetic of the C00712 listing against the generated address (zettai, mugen-1, mugen-2, eigou-1, eigou-2).
    int runWT57Addresses()
    {
        const int before = counters().failures;
        constexpr uint32_t word[]{0x2B0000u + 0x68F4u, 0x2D0000u + 0x2DF4u, 0x2C0000u - 0x7C0Cu, 0x2E0000u + 0xE74u, 0x2D0000u + 0x3E74u};
        GA2T_CHECK(kData_Ptr_C00712_Object == word[GA2_DISC]);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57Addresses);

    namespace
    {
        constexpr uint32_t kList33 = 0x00b00000u;
        constexpr uint32_t kOwner33 = kList33;
        constexpr uint32_t kNode33 = kList33 + 0x400u;
        constexpr uint32_t kRegion33 = 0x2000u;
        uint32_t nodeAt33(uint32_t i) { return kNode33 + 0x40u * i; }
        uint8_t pattern33(uint32_t i) { return static_cast<uint8_t>((i * 0x1du + 0x45u) | 1u); }
    }

    // C00033: unlink of a node from the singly linked list of its owner (owner word +0x10, head +0x14, next +0x18; the
    // predecessor update writes +8).
    int runWT57Unlink()
    {
        const int before = counters().failures;
        installArena();
        struct Case
        {
            int nodes;     // nodes in the list of the owner, in order
            int self;      // index of the node to unlink; -1 a node that is not in the list; -2 a null self; -3 a null owner
            bool emptyList; // the owner has no list at all (head 0)
            bool upper = false; // self passed with bit 32 set (a whole register: it never equals a list word)
        };
        std::vector<Case> cases;
        for (int n = 1; n <= 4; ++n)
            for (int k = 0; k < n; ++k)
                cases.push_back({n, k, false});
        cases.push_back({2, -1, false});
        cases.push_back({3, -1, false});
        cases.push_back({0, -1, true});
        cases.push_back({2, -2, false});
        cases.push_back({2, -3, false});
        // upper bits in the register: the walk compares whole registers, so nothing matches and only +0x10 is cleared
        for (int n = 1; n <= 3; ++n)
            for (int k = 0; k < n; ++k)
                cases.push_back({n, k, false, true});
        for (const Case &c : cases)
        {
            for (uint32_t i = 0; i < kRegion33; ++i)
                *mem(kList33 + i) = pattern33(i);
            // the list: node i links to node i + 1 through +0x18, every member names the owner at +0x10; the extra node
            // (index 5) is the one that is not in the list
            const int total = std::max(c.nodes, 0);
            for (int i = 0; i < total; ++i)
            {
                put32(nodeAt33(i) + 0x10u, kOwner33);
                put32(nodeAt33(i) + 0x18u, i + 1 < total ? nodeAt33(i + 1) : 0u);
            }
            put32(nodeAt33(5) + 0x10u, kOwner33);
            put32(nodeAt33(5) + 0x18u, 0x0badf00du);
            put32(kOwner33 + 0x14u, (total > 0 && !c.emptyList) ? nodeAt33(0) : 0u);
            uint32_t self = 0u;
            if (c.self >= 0)
                self = nodeAt33(c.self);
            else if (c.self == -1)
                self = nodeAt33(5);
            else if (c.self == -3)
            {
                self = nodeAt33(5);
                put32(self + 0x10u, 0u);
            }
            const uint64_t argument = static_cast<uint64_t>(self) | (c.upper ? 0x100000000ull : 0ull);
            std::vector<uint8_t> want = snapshot57(kList33, kRegion33);
            auto setWord = [&](uint32_t addr, uint32_t v) { std::memcpy(&want[addr - kList33], &v, 4); };
            auto wordOf = [&](uint32_t addr) {
                uint32_t v;
                std::memcpy(&v, &want[addr - kList33], 4);
                return v;
            };
            // the expected image: only the node at position k of the list changes the list; the node's owner word is
            // cleared on every path that reaches the head of the owner (the null cases change nothing)
            if (c.self >= 0 && c.upper)
                setWord(self + 0x10u, 0u);
            else if (c.self >= 0)
            {
                const uint32_t next = wordOf(self + 0x18u);
                if (c.self == 0)
                    setWord(kOwner33 + 0x14u, next);
                else
                    setWord(nodeAt33(c.self - 1) + 8u, next); // +8, not +0x18
                setWord(self + 0x10u, 0u);
            }
            else if (c.self == -1)
                setWord(self + 0x10u, 0u);
            std::vector<uint8_t> lowWant = snapshot57(0u, 0x40u);
            Common_UnlinkFromOwner_C00033(argument);
            GA2T_CHECK(snapshot57(kList33, kRegion33) == want);
            GA2T_CHECK(snapshot57(0u, 0x40u) == lowWant);
            // the predecessor's +0x18 stays: it still names the unlinked node
            if (c.self > 0 && !c.upper)
                GA2T_CHECK(get32(nodeAt33(c.self - 1) + 0x18u) == self);
        }
        // the head is not in an empty list but a stale owner word: the node still clears +0x10
        for (uint32_t i = 0; i < kRegion33; ++i)
            *mem(kList33 + i) = 0;
        put32(nodeAt33(0) + 0x10u, kOwner33);
        Common_UnlinkFromOwner_C00033(nodeAt33(0));
        GA2T_CHECK(get32(nodeAt33(0) + 0x10u) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57Unlink);

    // C00712: releases the global object through C00714 (flags 3) and clears the word; nothing happens for a null word.
    int runWT57ReleaseGlobal()
    {
        const int before = counters().failures;
        Env57 env;
        // a null word: the heap and the word stay as they are
        env.reseed();
        const std::vector<uint8_t> idle = heapImage57();
        put32(kData_Ptr_C00712_Object, 0u);
        Common_ReleaseGlobalObject_C00712();
        GA2T_CHECK(get32(kData_Ptr_C00712_Object) == 0u);
        GA2T_CHECK(heapImage57() == idle);
        for (uint32_t bytes : {0x40u, 0x100u, 0x1230u})
        {
            env.reseed();
            const uint32_t object = allocate57(bytes).addr;
            GA2T_CHECK(object != 0u);
            put32(kData_Ptr_C00712_Object, object);
            const std::vector<uint8_t> allocated = heapImage57();
            Common_ReleaseGlobalObject_C00712();
            const std::vector<uint8_t> got = heapImage57();
            GA2T_CHECK(get32(kData_Ptr_C00712_Object) == 0u);
            GA2T_CHECK(got != allocated); // the release changed the heap

            // the oracle: the same release made by the callee itself (C00714 with flags 3)
            env.reseed();
            const uint32_t again = allocate57(bytes).addr;
            GA2T_CHECK(again == object);
            C00714(gptr<void>(again), 3u);
            GA2T_CHECK(got == heapImage57());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57ReleaseGlobal);

    namespace
    {
        // The model of C04302 for the table the test seeds: -1 for idx >= 0x30 (whole register, unsigned) or a clear mask bit,
        // else the table byte.
        int32_t lookupModel57(uint64_t idx, const std::array<uint8_t, 0x30> &table, uint64_t mask48)
        {
            if (idx >= 0x30u)
                return -1;
            if (((mask48 >> idx) & 1u) == 0u)
                return -1;
            return table[static_cast<size_t>(idx)];
        }
    }

    // C00661: first of four records (0x48 apart, from +0xd4; +0xfc on eigou-1) whose word looks up to 0, else -1.
    int runWT57FindZeroSlot()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t self = 0x00b10000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t base = 0xfcu, decoy = 0xd4u;
#else
        constexpr uint32_t base = 0xd4u, decoy = 0xfcu;
#endif
        std::array<uint8_t, 0x30> table{};
        for (uint32_t i = 0; i < 0x30u; ++i)
            table[i] = static_cast<uint8_t>(0x10u + i);
        table[5] = 0;
        table[30] = 0;
        table[9] = 0; // the mask bit of 9 is clear below
        for (uint32_t i = 0; i < 0x30u; ++i)
            *mem(kData_Table_2ce130 + i) = table[i];
        // mask bits: everything but 9 and 40 (bit 24 + 16)
        const uint64_t mask48 = 0xffffffffffffull & ~(1ull << 9) & ~(1ull << 40);
        put32(kData_Word_2ce400, static_cast<uint32_t>(mask48 & 0xffffffu));
        put32(kData_Word_2ce404, static_cast<uint32_t>(mask48 >> 24));
        // the kinds of word: zero lookup (idx 5, idx 30), non zero (6), masked off (9, 40), out of range
        const uint32_t kinds[] = {5u, 30u, 6u, 9u, 40u, 0x30u, 0x80000000u, 0xffffffffu, 0x1000u};
        constexpr size_t kindCount = sizeof kinds / sizeof kinds[0];
        std::array<size_t, 4> pick{};
        size_t combos = 1;
        for (int i = 0; i < 4; ++i)
            combos *= kindCount;
        for (size_t n = 0; n < combos; n += 7) // every seventh combination: all four positions see every kind
        {
            size_t rest = n;
            for (int i = 0; i < 4; ++i)
            {
                pick[static_cast<size_t>(i)] = rest % kindCount;
                rest /= kindCount;
            }
            for (int i = 0; i < 4; ++i)
            {
                put32(self + base + 0x48u * static_cast<uint32_t>(i), kinds[pick[static_cast<size_t>(i)]]);
                put32(self + decoy + 0x48u * static_cast<uint32_t>(i), 5u); // a word that would look up to 0 at the other base
            }
            int32_t want = -1;
            for (int i = 0; i < 4; ++i)
                if (lookupModel57(kinds[pick[static_cast<size_t>(i)]], table, mask48) == 0)
                {
                    want = i;
                    break;
                }
            GA2T_CHECK(Common_FindZeroLookupSlot_C00661(gptr<void>(self)) == want);
        }
        // every position alone
        for (int slot = 0; slot < 4; ++slot)
        {
            for (int i = 0; i < 4; ++i)
            {
                put32(self + base + 0x48u * static_cast<uint32_t>(i), i == slot ? 30u : 6u);
                put32(self + decoy + 0x48u * static_cast<uint32_t>(i), 5u);
            }
            GA2T_CHECK(Common_FindZeroLookupSlot_C00661(gptr<void>(self)) == slot);
        }
        for (int i = 0; i < 4; ++i)
            put32(self + base + 0x48u * static_cast<uint32_t>(i), 6u);
        GA2T_CHECK(Common_FindZeroLookupSlot_C00661(gptr<void>(self)) == -1);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57FindZeroSlot);

    // C00177: directory part of a path copied with strncpy.
    int runWT57CopyDirectoryPart()
    {
        const int before = counters().failures;
        installArena();
        constexpr uint32_t dst = 0x00c60000u, path = 0x00c61000u, window = 0x60u;
        const std::string paths[] = {"dir/file.txt", "a\\b\\c.bin", "plain.txt", "/root", "x/y\\z", "x\\y/z", "", "a/", "\\",
                                     "mixed\\dir/name", "no_separators_but_a_long_name_here"};
        const int64_t sizes[] = {1, 2, 3, 4, 5, 6, 8, 13, 0x20, 0x40, 0x100000003ll, 0x100000001ll, 0x7fffffffll,
                                 static_cast<int64_t>(0xffffffff00000005ull), 0, -1, -0x100000000ll};
        for (const std::string &text : paths)
        {
            for (int64_t size : sizes)
            {
                size_t cut = text.rfind('/');
                if (cut == std::string::npos)
                    cut = text.rfind('\\');
                // a strncpy of 2^32 - 1 bytes (a separator with size <= 0 and no room) is not run
                if (cut != std::string::npos && !(static_cast<int64_t>(cut) < size) && static_cast<uint32_t>(size) - 1u > 0x1000u)
                    continue;
                std::memset(mem(dst), 0xee, window);
                putString57(path, text);
                std::vector<uint8_t> want(window, 0xee);
                uint32_t wantResult = 0u;
                if (cut == std::string::npos)
                {
                    if (size > 0)
                        want[0] = 0;
                }
                else
                {
                    wantResult = dst;
                    if (static_cast<int64_t>(cut) < size)
                    {
                        // strncpy(dst, path, cut + 1): the characters through the separator, no terminator
                        for (size_t i = 0; i <= cut; ++i)
                            want[i] = static_cast<uint8_t>(text[i]);
                    }
                    else
                    {
                        // strncpy(dst, path, size - 1) (32 bit): characters then zero padding, and dst[size - 1] = 0
                        const uint32_t n = static_cast<uint32_t>(size) - 1u;
                        for (uint32_t i = 0; i < n; ++i)
                            want[i] = i < text.size() ? static_cast<uint8_t>(text[i]) : 0u;
                        want[static_cast<uint32_t>(size) - 1u] = 0u;
                    }
                }
                const gptr<char> result = Common_CopyDirectoryPart_C00177(gptr<char>(dst), gptr<const char>(path), size);
                GA2T_CHECK(snapshot57(dst, window) == want);
                GA2T_CHECK(result.addr == wantResult);
                GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(path))) == text);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57CopyDirectoryPart);

    namespace
    {
        // The double to float conversion of the program truncates toward zero.
        uint32_t truncBits57(double d)
        {
            float f = static_cast<float>(d);
            if (std::fabs(static_cast<double>(f)) > std::fabs(d))
                f = std::nextafterf(f, 0.0f);
            uint32_t bits;
            std::memcpy(&bits, &f, 4);
            return bits;
        }
    }

    // C00265: comma separated float list; the model parses with the host's strtod and follows the listing's stop rules.
    int runWT57ParseFloatList()
    {
        const int before = counters().failures;
        Env57 env;
        strtodenv::seedTables();
        strtodenv::seedDivisionTables();
        constexpr uint32_t reent = 0x00900000u, pool = 0x00910000u;
        strtodenv::seedFreeLists(reent, pool);
        put32(kData_ReentVar, reent);
        constexpr uint32_t text = 0x00c70000u, out = 0x00c71000u;
        struct Case
        {
            const char *text;
            int64_t count;
            uint64_t high = 0; // upper half of the text register
        };
        const Case cases[] = {
            {"1.5,2.5,3.5", 3},      {"1.5,2.5,3.5", 2},      {"1.5,2.5,3.5", 1},      {"1.5,2.5,3.5", 5},
            {"1.5,2.5,3.5", 0},      {"1.5,2.5,3.5", -1},     {"1.5", 1},              {"1.5", 4},
            {"1.5,", 4},             {"1.5,2,", 4},           {"abc", 3},              {"", 3},
            {"1.5,abc", 3},          {"1.5;2.5", 3},          {"1.5 2.5", 3},          {"-0.25,100,1e3", 3},
            {"0.1,0.2,0.3", 3},      {"-0.1,16777217,1e-3", 3}, {"  7,  8 ,9", 3},    {"1,2,3,4,5,6,7,8", 6},
            {"1,2,3", 0x100000002ll}, {"1,2,3", static_cast<int64_t>(0xffffffff00000005ull)}, {"1,2,3", 0x100000000ll},
            {"3.5,,4", 3},
            // upper bits in the text register: the first "no number" test (end == text) compares whole registers, so it never
            // fires: a text without a number stores 0.0 once (strtod's result) and counts it when no ',' follows
            {"abc", 3, 0x100000000ull},  {"", 2, 0x100000000ull},   {",7", 3, 0x100000000ull}, {"1.5,abc", 3, 0x100000000ull},
            {"2.5", 3, 0x100000000ull},  {"abc", 0, 0x100000000ull}, {"4,5", 1, 0xffffffff00000000ull},
        };
        for (const Case &c : cases)
        {
            putString57(text, c.text);
            for (uint32_t i = 0; i < 0x40u; ++i)
                put32(out + 4u * i, 0xa5a5a5a5u);
            // the model
            std::vector<uint32_t> values;
            int32_t want = 0;
            if (c.count > 0)
            {
                const char *s = c.text;
                int32_t n = 0;
                for (;;)
                {
                    char *e = nullptr;
                    const double d = std::strtod(s, &e);
                    const bool noNumber = e == s;
                    if (noNumber && !(n == 0 && c.high != 0u))
                    {
                        want = n;
                        break;
                    }
                    values.push_back(noNumber ? 0u : truncBits57(d)); // strtod's result for no number is 0.0 (no conversion)
                    if (noNumber)
                        e = const_cast<char *>(s); // the end pointer stays at the text
                    if (*e != ',')
                    {
                        want = n + 1;
                        break;
                    }
                    s = e + 1;
                    ++n;
                    if (*s == 0 || !(static_cast<int64_t>(n) < c.count))
                    {
                        want = n;
                        break;
                    }
                }
            }
            const R5900Context ctxBefore = env.ctx;
            const int32_t got = Common_ParseFloatList_C00265(text | c.high, gptr<float>(out), c.count);
            GA2T_CHECK(got == want);
            for (uint32_t i = 0; i < 0x40u; ++i)
                GA2T_CHECK(get32(out + 4u * i) == (i < values.size() ? values[i] : 0xa5a5a5a5u));
            GA2T_CHECK(get(env.ctx, 29u) == get(ctxBefore, 29u)); // the frame is popped
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT57ParseFloatList);
}
GA2_END_DISC_NS
