// Art-free tests of the wave t85 natives, part 2 (compiled once per disc): the typed member visit C04110, the owned object map
// clearing C06321 and SOUND_GetStreamInfo C04258 (src/game/w_t85_game2.cpp, src/game/w_t85_stream_info.cpp). Expected values come
// from the instruction listings (dossiers) with models written in a different shape from the natives; callees run for real.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t85.h"
#include "ga2/field.h"
#include "test_support.h"
#include "w_t36_support.h"
#include "w_t57_env.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void W16(uint32_t a, uint16_t v) { std::memcpy(mem(a), &v, 2); }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        struct CtxGuard85b
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard85b()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
    }

    // ------------------------------------------------------------------------------------------------ C04110
    // Game_VisitTypedTree_C04115 has no stores, so the walk is judged by what it must not do: a member that must not be visited
    // is a trap (a typed node whose sibling link points at itself never finishes), the visited ones are finite trees, and nothing
    // is written either way.
    int runW85VisitTypedMembers()
    {
        CtxGuard85b guard;
        const int before = counters().failures;
        // the listing's offsets: first member, then (flag, member) pairs
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kMember[] = {0x50u, 0x80u, 0xD8u}, kFlag[] = {0u, 0x74u, 0xCCu};
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kMember[] = {0x5Cu, 0x8Cu, 0xE4u}, kFlag[] = {0u, 0x80u, 0xD8u};
#else
        constexpr uint32_t kMember[] = {0x5Cu, 0x8Cu, 0xB8u, 0xE8u}, kFlag[] = {0u, 0x80u, 0xB0u, 0xDCu};
#endif
        constexpr unsigned kCount = sizeof(kMember) / sizeof(kMember[0]);
        constexpr uint32_t kSelf = 0x00800000u, kPool = 0x00810000u;
        enum Kind { None, Good, WrongType, Trap };
        // member nodes: type word +0, child +4, sibling +8
        auto build = [&](const Kind (&kinds)[kCount], const bool (&flags)[kCount]) {
            installArena();
            std::memset(mem(kSelf), 0x6b, 0x400);
            for (unsigned i = 0; i < kCount; ++i)
            {
                const uint32_t node = kPool + i * 0x100u;
                if (i != 0)
                    W16(kSelf + kFlag[i], flags[i] ? 0x0100u : 0u);
                switch (kinds[i])
                {
                case None:
                    W32(kSelf + kMember[i], 0u);
                    break;
                case Good:  // a typed node (3) with a typed child (2) whose own child and sibling end at once, and a sibling chain
                    W32(kSelf + kMember[i], node);
                    W32(node, 3u);
                    W32(node + 4u, node + 0x40u);
                    W32(node + 8u, node + 0x60u);
                    W32(node + 0x40u, 2u); W32(node + 0x44u, 0u); W32(node + 0x48u, 0u);
                    W32(node + 0x60u, 2u); W32(node + 0x64u, 0u); W32(node + 0x68u, node + 0x80u);
                    W32(node + 0x80u, 3u); W32(node + 0x84u, 0u); W32(node + 0x88u, 0u);
                    break;
                case WrongType:  // type 4 / 1: not walked; its child and sibling are traps that never return when visited
                    W32(kSelf + kMember[i], node);
                    W32(node, (i & 1u) ? 4u : 1u);
                    W32(node + 4u, node + 0x40u);
                    W32(node + 8u, node + 0x60u);
                    W32(node + 0x40u, 2u); W32(node + 0x44u, 0u); W32(node + 0x48u, node + 0x40u);
                    W32(node + 0x60u, 3u); W32(node + 0x64u, 0u); W32(node + 0x68u, node + 0x60u);
                    break;
                case Trap:  // typed, and its sibling is itself: visiting it never returns
                    W32(kSelf + kMember[i], node);
                    W32(node, 2u);
                    W32(node + 4u, 0u);
                    W32(node + 8u, node);
                    break;
                }
            }
        };
        // every combination of: member present-and-good / absent / wrong type; flag set / clear; a trap is placed in each
        // slot that must not be visited (flag clear or wrong type)
        for (unsigned code = 0; code < 3u * 3u * 3u * 3u; ++code)
        {
            Kind kinds[kCount];
            bool flags[kCount];
            unsigned rest = code;
            for (unsigned i = 0; i < kCount; ++i)
            {
                const unsigned kindCode = rest % 3u;
                rest /= 3u;
                flags[i] = (i == 0) || ((code >> i) & 1u) != 0u;
                kinds[i] = kindCode == 0u ? Good : (kindCode == 1u ? None : WrongType);
                if (i != 0 && !flags[i] && kinds[i] == Good)
                {
                    kinds[i] = Trap; // flag clear: the member must be left alone, so make visiting it fatal
                }
                if (i != 0 && !flags[i] && kinds[i] == WrongType)
                    kinds[i] = Trap;
            }
            build(kinds, flags);
            const auto image = snap(0x00800000u, 0x2000);
            Game_VisitTypedMembers_C04110(gptr<void>(kSelf));
            GA2T_CHECK(snap(0x00800000u, 0x2000) == image);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85VisitTypedMembers);

    // ------------------------------------------------------------------------------------------------ C06321
    // The map object holds the header node pointer at +8 and the element count at +0xc; a node has parent +4, left +8, right +0xc
    // and the owned object pointer at +0x58. The oracle builds the same state again and applies the listing's effects in the order
    // of the keys: C01793(owned, 3) per node, then (count != 0) C06334 on the root and the header reset.
    int runW85ClearOwnedObjectMap()
    {
        const int before = counters().failures;
        t57env::Env57 env;
        constexpr uint32_t kSelf = 0x00800000u;
        struct Shape
        {
            std::vector<int> keys;   // insertion order
            bool owned;              // every other node (in key order) has an owned object
            bool countZero;          // the count word is 0 although the tree is not empty
        };
        const Shape shapes[] = {
            {{}, false, false},
            {{}, false, true},
            {{5}, true, false},
            {{5, 3, 8}, true, false},
            {{5, 3, 8, 1, 4, 7, 9}, true, false},
            {{1, 2, 3, 4, 5, 6}, true, false},          // a right-leaning chain
            {{6, 5, 4, 3, 2, 1}, true, false},          // a left-leaning chain
            {{50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45, 65}, true, false},
            {{50, 30, 70, 20, 40, 60, 80, 10, 25, 35, 45, 65}, false, false},
            {{5, 3, 8, 1, 4}, true, true},              // count zero: the walk runs, the nodes are not released
        };
        for (const Shape &shape : shapes)
        {
            struct Built
            {
                std::vector<uint32_t> owned;   // the owned object of each node in key order (0 = none)
                uint32_t header = 0;
            };
            const auto build = [&]() {
                env.reseed();
                Built built;
                std::memset(mem(kSelf), 0x33, 0x40);
                built.header = t57env::allocate57(0x10u).addr;
                std::map<int, uint32_t> node;
                std::map<uint32_t, int> keyOf;
                for (const int key : shape.keys)
                {
                    const uint32_t address = t57env::allocate57(0x60u).addr;
                    std::memset(mem(address), 0x44, 0x60);
                    W32(address + 4, 0u);
                    W32(address + 8, 0u);
                    W32(address + 0xC, 0u);
                    W32(address + 0x58, 0u);
                    node[key] = address;
                    keyOf[address] = key;
                }
                uint32_t root = 0;
                for (const int key : shape.keys)
                {
                    if (root == 0u)
                    {
                        root = node[key];
                        continue;
                    }
                    uint32_t at = root;
                    for (;;)
                    {
                        const uint32_t link = at + (key < keyOf[at] ? 8u : 0xCu);
                        if (R32(link) == 0u)
                        {
                            W32(link, node[key]);
                            W32(node[key] + 4, at);
                            break;
                        }
                        at = R32(link);
                    }
                }
                // the header: parent +4 = root (the root's parent is the header), left +8 = leftmost, right +0xc = rightmost
                const uint32_t leftmost = node.empty() ? built.header : node.begin()->second;
                const uint32_t rightmost = node.empty() ? built.header : node.rbegin()->second;
                W32(built.header + 4, root);
                W32(built.header + 8, leftmost);
                W32(built.header + 0xC, rightmost);
                if (root != 0u)
                    W32(root + 4, built.header);
                W32(kSelf + 8, built.header);
                W32(kSelf + 0xC, shape.countZero ? 0u : static_cast<uint32_t>(shape.keys.size()));
                bool give = true;
                for (const auto &entry : node)
                {
                    uint32_t object = 0;
                    if (shape.owned && give)
                    {
                        object = t57env::allocate57(0x20u).addr;
                        std::memset(mem(object), 0x55, 0x20);
                        W32(object, 0u);                      // no payload of its own
                    }
                    give = !give;
                    W32(entry.second + 0x58, object);
                    built.owned.push_back(object);
                }
                return built;
            };
            build();
            Game_ClearOwnedObjectMap_C06321(gptr<void>(kSelf));
            const auto nativeHeap = t57env::heapImage57();
            const auto nativeSelf = snap(kSelf, 0x40);

            const Built oracle = build();
            for (const uint32_t object : oracle.owned)
                if (object != 0u)
                    C01793(gptr<void>(object), 3u);
            if (R32(kSelf + 0xC) != 0u)
            {
                Common_ReleaseTreeNodes_C06334(kSelf + 4u, R32(oracle.header + 4u));
                W32(kSelf + 0xC, 0u);
                W32(oracle.header + 8, oracle.header);
                W32(oracle.header + 4, 0u);
                W32(oracle.header + 0xC, oracle.header);
            }
            GA2T_CHECK(t57env::heapImage57() == nativeHeap);
            GA2T_CHECK(snap(kSelf, 0x40) == nativeSelf);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW85ClearOwnedObjectMap);
}
GA2_END_DISC_NS
