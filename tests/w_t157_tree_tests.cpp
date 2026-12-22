// t157: art-free tests of the counting release (C04487), the SIF command sender (C05856) and the CTaskGroup unique insert
// and erase by key (C06110, C06111). Trees are checked against std::set / std::multiset and the red-black invariants.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "w_t115_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <set>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t57env;

    namespace
    {
        constexpr uint32_t kRecs = 0x00c60000u;
        constexpr uint32_t kTree = kRecs, kHead = kRecs + 0x40u, kOut = kRecs + 0x80u, kKey = kRecs + 0x90u, kSlot = kRecs + 0xa0u;

        void emptyTree()
        {
            std::memset(mem(kRecs), 0, 0x100u);
            put32(kTree + 4u, kHead);
            put32(kHead + 8u, kHead);
            put32(kHead + 0xcu, kHead);
        }
        void inorder(uint32_t node, std::vector<uint32_t> &keys)
        {
            if (node == 0u)
                return;
            inorder(get32(node + 8u), keys);
            keys.push_back(get32(node + 0x10u));
            inorder(get32(node + 0xcu), keys);
        }
        // black height, or -1 when a parent link or a red-black rule is broken
        int height(uint32_t node, uint32_t parent)
        {
            if (node == 0u)
                return 0;
            if (get32(node + 4u) != parent)
                return -1;
            const uint32_t l = get32(node + 8u), r = get32(node + 0xcu);
            if (get32(node) == 0u && ((l && get32(l) == 0u) || (r && get32(r) == 0u)))
                return -1;
            const int a = height(l, node), b = height(r, node);
            return a < 0 || a != b ? -1 : a + static_cast<int>(get32(node));
        }
        template <class Set>
        bool matches(const Set &model)
        {
            std::vector<uint32_t> keys;
            const uint32_t root = get32(kHead + 4u);
            inorder(root, keys);
            return keys == std::vector<uint32_t>(model.begin(), model.end()) && height(root, kHead) >= 0 &&
                   get32(kTree + 8u) == model.size();
        }
        uint64_t insertUnique(uint32_t key)
        {
            put32(kKey, key);
            return Game_InsertUniqueTaskGroupKey_C06110(kOut, gptr<void>(kTree), gptr<const uint32_t>(kKey));
        }
        void insertEqual(uint32_t key)
        {
            uint32_t parent = kHead, node = get32(kHead + 4u);
            while (node)
            {
                parent = node;
                node = key < get32(node + 0x10u) ? get32(node + 8u) : get32(node + 0xcu);
            }
            put32(kKey, key);
            (void)Game_InsertTaskGroupTreeNode_C06114(
                kSlot, gptr<void>(kTree), 0u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(parent))),
                gptr<const uint32_t>(kKey));
        }
        uint32_t keyNumber(uint32_t i) { return (i * 0x9e3779b1u) >> 7; }
    }

    int runW157InsertUnique()
    {
        const int before = counters().failures;
        const int orders[]{0, 1, 2};
        for (const int order : orders)
        {
            Env57 env;
            emptyTree();
            std::set<uint32_t> model;
            for (uint32_t i = 0; i < 90u; ++i)
            {
                // ascending, descending, scattered (with repeats and keys above 0x80000000)
                const uint32_t key = order == 0   ? 0x7fffffe0u + (i / 2u)
                                     : order == 1 ? 0x80000020u - (i / 2u)
                                                  : (keyNumber(i % 37u) << 8);
                const bool fresh = model.insert(key).second;
                put32(kOut, 0xdeadbeefu);
                put32(kOut + 4u, 0xdeadbeefu);
                const uint64_t got = insertUnique(key);
                GA2T_CHECK(got == kOut);
                GA2T_CHECK(get32(kOut + 4u) == (fresh ? 1u : 0u));
                GA2T_CHECK(get32(get32(kOut) + 0x10u) == key);
                GA2T_CHECK(matches(model));
                // a repeat of every key present so far is refused and names the node that holds it
                for (const uint32_t present : model)
                {
                    insertUnique(present);
                    GA2T_CHECK(get32(kOut + 4u) == 0u && get32(get32(kOut) + 0x10u) == present);
                }
                GA2T_CHECK(matches(model));
            }
        }
        // a red root (never made by the tree itself) takes the header arm of the decrement: the predecessor is root->right
        {
            Env57 env;
            emptyTree();
            insertUnique(50u);
            insertUnique(40u);
            insertUnique(60u);
            const uint32_t root = get32(kHead + 4u), right = get32(root + 0xcu);
            put32(root, 0u);
            put32(right + 0x10u, 100u);
            put32(root + 8u, 0u); // the descent stops at the root going left; it is not the leftmost
            insertUnique(45u);    // root->right's key (100) is not below 45: refused, naming it
            GA2T_CHECK(get32(kOut) == right && get32(kOut + 4u) == 0u);
        }
        // guest entry: registers in, v0 = a0 whole, frame popped
        {
            Env57 env;
            emptyTree();
            put32(kKey, 7u);
            auto &ctx = env.ctx;
            ::t36test::set(ctx, 4u, 0x7000000000000000ull + kOut);
            ::t36test::set(ctx, 5u, kTree);
            ::t36test::set(ctx, 6u, kKey);
            ctx.pc = kAddr_Game_InsertUniqueTaskGroupKey_C06110;
            ::ga2::abi::callin<&Game_InsertUniqueTaskGroupKey_C06110, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
            GA2T_CHECK(::t36test::get(ctx, 2u) == 0x7000000000000000ull + kOut);
            GA2T_CHECK(::t36test::get(ctx, 29u) == kStack57 && ctx.pc == 0x12345678u);
            GA2T_CHECK(get32(kOut + 4u) == 1u && get32(kTree + 8u) == 1u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157InsertUnique);

    int runW157EraseKey()
    {
        const int before = counters().failures;
        for (uint32_t shape = 0; shape < 6u; ++shape)
        {
            Env57 env;
            emptyTree();
            std::multiset<uint32_t> model;
            const uint32_t n = shape == 0u ? 0u : shape == 1u ? 1u : shape == 2u ? 2u : 60u;
            for (uint32_t i = 0; i < n; ++i)
            {
                const uint32_t key = shape == 3u ? i : shape == 4u ? 100u - i : (keyNumber(i % 11u) << 8) | 1u;
                model.insert(key);
                insertEqual(key);
            }
            GA2T_CHECK(matches(model));
            // absent keys below, between and above, then every present key, largest and smallest alternating
            std::vector<uint32_t> victims{0u, 2u, 0xffffffffu};
            std::set<uint32_t> distinct(model.begin(), model.end());
            std::vector<uint32_t> present(distinct.begin(), distinct.end());
            for (size_t lo = 0, hi = present.size(); lo < hi;)
            {
                victims.push_back(present[--hi]);
                if (lo < hi)
                    victims.push_back(present[lo++]);
            }
            for (const uint32_t key : victims)
            {
                const int32_t expected = static_cast<int32_t>(model.erase(key));
                put32(kKey, key);
                const int32_t got = Game_EraseTaskGroupKey_C06111(gptr<void>(kTree), gptr<const uint32_t>(kKey));
                GA2T_CHECK(got == expected);
                GA2T_CHECK(matches(model));
                GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
            }
            GA2T_CHECK(model.empty());
        }
        {
            Env57 env;
            emptyTree();
            for (const uint32_t key : {5u, 5u, 5u})
                insertEqual(key);
            put32(kKey, 5u);
            auto &ctx = env.ctx;
            ::t36test::set(ctx, 4u, kTree);
            ::t36test::set(ctx, 5u, kKey);
            ctx.pc = kAddr_Game_EraseTaskGroupKey_C06111;
            ::ga2::abi::callin<&Game_EraseTaskGroupKey_C06111, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
            GA2T_CHECK(::t36test::get(ctx, 2u) == 3u);
            GA2T_CHECK(::t36test::get(ctx, 29u) == kStack57 && ctx.pc == 0x12345678u);
            GA2T_CHECK(matches(std::multiset<uint32_t>{}));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157EraseKey);

    int runW157AsnFree()
    {
        const int before = counters().failures;
        constexpr uint32_t file[]{0x2e9338u, 0x306ad8u, 0x2eafd8u, 0x315348u, 0x307f68u};
        for (const uint32_t count : {0u, 41u, 0x7fffffffu, 0xffffffffu})
        {
            Env57 env;
            // kData_Heap_Default is the heap the listing names
            GA2T_CHECK(kData_Heap_Default_t157 == kData_Heap_Default);
            const gptr<void> block = allocate57(0x40u);
            const std::vector<uint8_t> start = heapImage57();
            // reference: the listing's one callee call
            (void)C00024(gptr<void>(kData_Heap_Default), block, file[GA2_DISC], 0x3du);
            const std::vector<uint8_t> expected = heapImage57();
            GA2T_CHECK(expected != start);
            std::memcpy(mem(kData_Heap_Default - 0x100u), start.data(), 0x300u);
            std::memcpy(mem(kBlock57), start.data() + 0x300u, kBlockSize57 + 0x40u);
            put32(kData_Word_AsnFreeCount_t157, count);
            const int32_t got = Asn_FreeBlock_C04487(block);
            GA2T_CHECK(static_cast<uint32_t>(got) == count + 1u);
            GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == count + 1u);
            GA2T_CHECK(heapImage57() == expected);
            GA2T_CHECK(::t36test::get(env.ctx, 29u) == kStack57);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157AsnFree);

    namespace
    {
        constexpr uint32_t kPacket = 0x00920000u, kNoFunction = 0x00180000u, kData = 0x00abcdefu;
        constexpr uint32_t kSp = 0x01fc0000u;
        struct SifCase
        {
            uint64_t mode, size;
            int64_t length;
        };
    }

    int runW157SifSendCmd()
    {
        const int before = counters().failures;
        const SifCase cases[]{{0u, 0x10u, 0},
                              {1u, 0x70u, 0},
                              {4u, 0x20u, -1},
                              {5u, 0x10u, INT64_MIN},
                              {0u, 0x100000020ull, 0x100},
                              {1u, 0x30u, 0x12345678},
                              {4u, 0x40u, 8},
                              {5u, 0x40u, 0x100000000ll},
                              {0u, 0x0fu, 8},
                              {0u, 0x71u, 8},
                              {0u, 0u, 8},
                              {1u, 0xffffffffull, 8}};
        for (const bool guest : {false, true})
            for (const SifCase &c : cases)
            {
                ::t115test::Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                const ::ga2::Env saved = ::ga2::g_env;
                auto &scheduler = env.scope.runtime.eeScheduler();
                scheduler.bindMainContextForSyscall(env.ctx, ::ga2::g_arena);
                R5900Context *const active = scheduler.currentContext();
                GA2T_CHECK(active != nullptr);
                if (!active)
                    break;
                R5900Context &ctx = *active;
                ::ga2::g_env.ctx = &ctx;
                ::ga2::g_env.rdram = ::ga2::g_arena;
                ::ga2::g_env.runtime = &env.scope.runtime;
                // an override naming no function: the kernel answers -1 and does nothing else
                for (const int number : {119, -119})
                    env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, static_cast<uint32_t>(number), kNoFunction);
                put32(kData_Word_SifCmdData_t157, kData);
                std::memset(mem(kPacket), 0xee, 0x80u);
                put32(kPacket, 0xaabbcc55u);
                std::memset(mem(kSp - 0x80u), 0x77, 0x80u);
                ::t36test::set(ctx, 29u, kSp);
                ::t36test::set(ctx, 31u, 0x00108000u);
                ::t36test::set(ctx, 3u, 0x999u);
                const uint64_t command = 0x1234567880000002ull;
                constexpr uint32_t src = 0x00a10000u, dest = 0x80001000u;
                uint64_t got;
                if (guest)
                {
                    const uint64_t args[]{command, c.mode, kPacket, c.size, src, dest, static_cast<uint64_t>(c.length)};
                    for (unsigned i = 0; i < 7u; ++i)
                        ::t36test::set(ctx, 4u + i, args[i]);
                    ctx.pc = kAddr_Sce_SifSendCmd_C05856;
                    ::ga2::abi::callin<&Sce_SifSendCmd_C05856, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    got = ::t36test::get(ctx, 2u);
                    GA2T_CHECK(ctx.pc == 0x00108000u);
                }
                else
                {
                    ctx.pc = 0x00104000u;
                    got = static_cast<uint64_t>(static_cast<int64_t>(Sce_SifSendCmd_C05856(
                        command, c.mode, gptr<void>(kPacket), c.size, gptr<void>(src), gptr<void>(dest), c.length)));
                    GA2T_CHECK(ctx.pc == 0x00104000u);
                }
                const uint32_t size = static_cast<uint32_t>(c.size);
                const bool accepted = size >= 0x10u && size <= 0x70u;
                const uint32_t frame = kSp - 0x80u;
                if (!accepted)
                {
                    GA2T_CHECK(got == 0u);
                    GA2T_CHECK(get32(kPacket) == 0xaabbcc55u && get32(kPacket + 8u) == 0xeeeeeeeeu);
                    GA2T_CHECK(::t36test::get(ctx, 3u) == 0x999u);
                }
                else
                {
                    const uint32_t length = static_cast<uint32_t>(c.length);
                    const bool extra = c.length > 0;
                    GA2T_CHECK(got == ~0ull);
                    GA2T_CHECK(::t36test::get(ctx, 3u) == static_cast<uint64_t>((c.mode & 1u) ? -119ll : 119ll));
                    GA2T_CHECK(::t36test::get(ctx, 4u) == frame);
                    GA2T_CHECK(::t36test::get(ctx, 5u) == (extra ? 2u : 1u));
                    GA2T_CHECK(get32(kPacket) == (((extra ? length << 8 : 0u) & 0xffffff00u) | size));
                    GA2T_CHECK(get32(kPacket + 4u) == (extra ? dest : 0u));
                    GA2T_CHECK(get32(kPacket + 8u) == 0x80000002u);
                    GA2T_CHECK(get32(kPacket + 0xcu) == 0xeeeeeeeeu);
                    uint32_t entry = frame;
                    if (extra)
                    {
                        GA2T_CHECK(get32(entry) == src && get32(entry + 4u) == dest);
                        GA2T_CHECK(get32(entry + 8u) == length && get32(entry + 0xcu) == 0u);
                        entry += 0x10u;
                    }
                    GA2T_CHECK(get32(entry) == kPacket && get32(entry + 4u) == kData);
                    GA2T_CHECK(get32(entry + 8u) == size && get32(entry + 0xcu) == 0x44u);
                }
                GA2T_CHECK(::t36test::get(ctx, 29u) == kSp);
                for (const int number : {119, -119})
                    env.scope.runtime.setEeSyscallOverride(::ga2::g_arena, static_cast<uint32_t>(number), 0u);
                ::ga2::g_env = saved;
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW157SifSendCmd);
}
GA2_END_DISC_NS
