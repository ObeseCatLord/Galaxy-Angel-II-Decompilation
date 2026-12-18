// Art-free tests of the wave t105 natives (compiled once per disc): the handle table users C00093, C00120..C00123, C00127 and C00128
// (src/common/w_t105_handle_tables.cpp) and the game routines C01307, C02875, C03665 and C03988 (src/game/w_t105_game.cpp).
// The table object is built by hand (slots, generation words, nodes as in tests/n4_c_tests.cpp); expected values are derived from the
// listings (dossiers) and the documented effects of the callees (Cg_SetBit30 sets or clears bit 30 of the word +0x10; the strlen
// callee Game_StrlenAtD3 reads the string at +0xD3 (+0xD7 mugen-1 / eigou-2, +0xFF eigou-1); Common_ObjectOfLink reads the link word at
// +0x30 + 12 * index, object = link - 0x1C; Game_GetWord_C02271 is the word +0x68, Game_SetWord_C02267 stores +0x64). The lazy creation
// path (the pointer variables still zero) runs the real allocator on a freshly seeded heap and is compared byte for byte with the
// listing's calls in the listing's order. The per-disc numbers below are the listings' constants, not the sources under test.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t105.h"
#include "w_t36_support.h"

#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t36test;

    namespace
    {
        constexpr uint32_t L105(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Ptr_HandleTables_t105 == L105(0x2B, 0x64C0) && kData_Ptr_InterfaceMgr_t105 == L105(0x2D, 0x481C) &&
                      kData_Ptr_RmbInfoWinMgr_t105 == L105(0x2D, 0x4810) && kData_Words_RmbInfoWinOrder_t105 == L105(0x2E, 0x5238));
        constexpr uint32_t kBias = 0x41u, kStrOff = 0xD3u, kMgrSize = 0x84u, kIfSize = 0x48u;
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Ptr_HandleTables_t105 == L105(0x2D, 0x29C0) && kData_Ptr_InterfaceMgr_t105 == L105(0x2F, 0xE60) &&
                      kData_Ptr_RmbInfoWinMgr_t105 == L105(0x2F, 0xE64) && kData_Words_RmbInfoWinOrder_t105 == L105(0x30, 0x2908));
        constexpr uint32_t kBias = 0x4Du, kStrOff = 0xD7u, kMgrSize = 0x88u, kIfSize = 0x48u;
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Ptr_HandleTables_t105 == L105(0x2B, 0x7FC0) && kData_Ptr_InterfaceMgr_t105 == L105(0x2D, 0x631C) &&
                      kData_Ptr_RmbInfoWinMgr_t105 == L105(0x2D, 0x6310) && kData_Words_RmbInfoWinOrder_t105 == L105(0x2E, 0x6ED8));
        constexpr uint32_t kBias = 0x41u, kStrOff = 0xD3u, kMgrSize = 0x84u, kIfSize = 0x48u;
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Ptr_HandleTables_t105 == L105(0x2E, 0xA40) && kData_Ptr_InterfaceMgr_t105 == L105(0x30, -0x1010) &&
                      kData_Ptr_RmbInfoWinMgr_t105 == L105(0x30, -0x100C) && kData_Words_RmbInfoWinOrder_t105 == L105(0x31, 0x1088));
        constexpr uint32_t kBias = 0x81u, kStrOff = 0xFFu, kMgrSize = 0x88u, kIfSize = 0x4Cu;
#else
        static_assert(kData_Ptr_HandleTables_t105 == L105(0x2D, 0x3A40) && kData_Ptr_InterfaceMgr_t105 == L105(0x2F, 0x1F20) &&
                      kData_Ptr_RmbInfoWinMgr_t105 == L105(0x2F, 0x1F24) && kData_Words_RmbInfoWinOrder_t105 == L105(0x30, 0x3D38));
        constexpr uint32_t kBias = 0x4Du, kStrOff = 0xD7u, kMgrSize = 0x88u, kIfSize = 0x48u;
#endif
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kAngelOff = 0x1B0u, kAngelValue = 7u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kAngelOff = 0x1A0u, kAngelValue = 5u;
#else
        constexpr uint32_t kAngelOff = 0x178u, kAngelValue = 5u;
#endif

        // memory plan (all below the pool and above the program's low data)
        constexpr uint32_t kRegion = 0x00800000u, kRegionSize = 0x00100000u;
        constexpr uint32_t kTab = 0x00800000u, kSlots = 0x00802000u, kGens = 0x00803000u, kSelf = 0x00804000u, kOut = 0x00805000u;
        constexpr uint32_t kMgr = 0x00806000u, kInner = 0x00807000u, kBlock = 0x00807100u, kOwner = 0x00850000u, kHeader = 0x00840000u;
        constexpr uint32_t kTreeNodes = 0x00841000u, kNodes = 0x00810000u, kObjs = 0x00820000u;
        constexpr uint32_t kPool = 0x00a00000u, kPoolSize = 0x40000u, kStack = 0x01fc0000u;

        uint32_t nodeAt(uint32_t k) { return kNodes + 0x100u * k; }
        uint32_t objAt(uint32_t k) { return kObjs + 0x100u * k; }
        uint32_t handleOf(uint32_t k) { return ((5u + k) << 16) | k; }
        uint64_t sext(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct Env105
        {
            R5900Context *old = ::ga2::g_env.ctx;
            R5900Context &ctx;
            RuntimeScope scope;
            static R5900Context &boot()
            {
                installArena();
                return installContext();
            }
            Env105() : ctx(boot()), scope(ctx) { reseed(); }
            ~Env105() { ::ga2::g_env.ctx = old; }
            void reseed()
            {
                installArena();
                seedHeap(kData_Heap_C00077, kPool, kPoolSize);
                ctx = R5900Context{};
                ctx.vu0_vf[0] = _mm_set_ps(1.0f, 0.0f, 0.0f, 0.0f);
                ctx.vu0_q = 1.0f;
                set(ctx, 29u, kStack);
                set(ctx, 31u, 0x12345678u);
                ctx.pc = 0u;
                ::ga2::g_env.ctx = &ctx;
                put32(kData_Words_RaNames_C00077, 0x00D74A8u);
                put32(kData_Words_RaNames_C00077 + 4, 0x00D74B8u);
                put32(kData_Words_RaNames_C00077 + 8, 0x00D74C8u);
            }
        };

        std::vector<uint8_t> region() { return std::vector<uint8_t>(mem(kRegion), mem(kRegion) + kRegionSize); }
        void restoreRegion(const std::vector<uint8_t> &s) { std::memcpy(mem(kRegion), s.data(), s.size()); }

        // The hand built table: four slots (nodes nodeAt(0..3), generations 5..8) and the pointer variable set.
        void setupTable()
        {
            std::memset(mem(kRegion), 0, kRegionSize);
            put32(kTab + 4, kSlots);
            put32(kTab + 8, kSlots + 16);
            put32(kTab + 0x14, kGens);
            for (uint32_t i = 0; i < 4; ++i)
            {
                put32(kSlots + 4 * i, nodeAt(i));
                put32(kGens + 4 * i, 5u + i);
            }
            put32(kData_Ptr_HandleTables_t105, kTab);
        }
        // The handles to try: four valid ones, 0, a wrong generation, an index past the slots, and 0xFFFF.
        std::vector<uint32_t> tryHandles()
        {
            return {handleOf(0), handleOf(1), handleOf(2), handleOf(3), 0u, handleOf(1) ^ 0x10000u, (9u << 16) | 4u, 0xFFFFu};
        }
        // The slot index a handle resolves to, -1 when it does not (independent of the natives: generation and range as listed).
        int resolved(uint32_t handle)
        {
            const uint32_t idx = handle & 0xFFFFu;
            if (handle == 0u || idx >= 4u || (handle >> 16) != 5u + idx)
                return -1;
            return static_cast<int>(idx);
        }
    } // namespace

    // ---------------------------------------------------------------------------------------------------- C00120 / C00121
    int runWT105HandleQueries()
    {
        const int before = counters().failures;
        Env105 env;
        const uint32_t selfWords[] = {0u, nodeAt(0), nodeAt(1), nodeAt(2), nodeAt(3), 0x1234u};
        for (int emptySlot = 0; emptySlot < 2; ++emptySlot)
        {
            setupTable();
            if (emptySlot)
                put32(kSlots + 12, 0u); // slot 3 resolves, but holds no node
            for (uint32_t h : tryHandles())
                for (uint32_t w : selfWords)
                {
                    put32(kSelf + 0xC, w);
                    const int r = resolved(h);
                    const uint32_t node = (r < 0 || (emptySlot && r == 3)) ? 0u : nodeAt(static_cast<uint32_t>(r));
                    const int32_t want = (node != 0u && w != 0u && w == node) ? 1 : 0;
                    GA2T_CHECK(Common_HandleIsWordC_C00120(gptr<void>(kSelf), h) == want);
                }
            // C00121: the node's word +0xC against the whole 64 bit register
            const uint32_t owners[] = {0u, 0x00850000u, 0x80850000u, 0xFFFFFFFFu};
            for (uint32_t k = 0; k < 4; ++k)
                put32(nodeAt(k) + 0xC, owners[k]);
            const uint64_t args[] = {0u, 0x00850000u, 0x80850000u, 0xFFFFFFFFu, sext(0x80850000u), sext(0xFFFFFFFFu), 0x100850000u,
                                     0x100000000u, ~uint64_t(0), 0xFFFFFFFF00850000u};
            for (uint32_t h : tryHandles())
                for (uint64_t a : args)
                {
                    const int r = resolved(h);
                    const bool has = r >= 0 && !(emptySlot && r == 3);
                    const uint32_t w = has ? owners[r] : 0u;
                    const int32_t want = (has && w != 0u && sext(w) == a) ? 1 : 0;
                    GA2T_CHECK(Common_HandleOwnerIs_C00121(a, h) == want);
                }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105HandleQueries);

    // ---------------------------------------------------------------------------------------------------- C00093
    namespace
    {
        // The owner's list model: nodes in order; head +0x10, tail +0x14, count +0x18 of the owner; node: next +0, previous +4, owner +0xC.
        void writeList(uint32_t ownerAddr, uint32_t ownerWord, const std::vector<uint32_t> &order)
        {
            for (size_t i = 0; i < order.size(); ++i)
            {
                const uint32_t n = nodeAt(order[i]);
                put32(n, i + 1 < order.size() ? nodeAt(order[i + 1]) : 0u);
                put32(n + 4, i > 0 ? nodeAt(order[i - 1]) : 0u);
                put32(n + 0xC, ownerWord);
            }
            put32(ownerAddr + 0x10, order.empty() ? 0u : nodeAt(order.front()));
            put32(ownerAddr + 0x14, order.empty() ? 0u : nodeAt(order.back()));
            put32(ownerAddr + 0x18, static_cast<uint32_t>(order.size()));
        }
        bool listIs(uint32_t ownerAddr, uint32_t ownerWord, const std::vector<uint32_t> &order, const std::vector<uint32_t> &removed)
        {
            for (size_t i = 0; i < order.size(); ++i)
            {
                const uint32_t n = nodeAt(order[i]);
                if (get32(n) != (i + 1 < order.size() ? nodeAt(order[i + 1]) : 0u) || get32(n + 4) != (i > 0 ? nodeAt(order[i - 1]) : 0u) ||
                    get32(n + 0xC) != ownerWord)
                    return false;
            }
            for (uint32_t k : removed)
                if (get32(nodeAt(k)) != 0u || get32(nodeAt(k) + 4) != 0u || get32(nodeAt(k) + 0xC) != 0u)
                    return false;
            return get32(ownerAddr + 0x10) == (order.empty() ? 0u : nodeAt(order.front())) &&
                   get32(ownerAddr + 0x14) == (order.empty() ? 0u : nodeAt(order.back())) &&
                   get32(ownerAddr + 0x18) == order.size();
        }
    } // namespace

    int runWT105RemoveHandleFromOwnerList()
    {
        const int before = counters().failures;
        Env105 env;
        for (uint32_t ownerWord : {kOwner})
        {
            const uint64_t arg = sext(ownerWord);
            setupTable();
            std::vector<uint32_t> order = {0, 1, 2, 3};
            std::vector<uint32_t> removed;
            writeList(kOwner, ownerWord, order);
            GA2T_CHECK(listIs(kOwner, ownerWord, order, removed));
            // the arguments that do not match leave everything alone (return 1): upper bits, a zero extended view, another value
            const std::vector<uint8_t> image = region();
            for (uint64_t bad : std::vector<uint64_t>{arg ^ 0x100000000ull, arg ^ 0x80000000ull, arg + 4u, 0ull, ~0ull})
            {
                if (bad == arg)
                    continue;
                GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(bad, handleOf(1)) == 1);
                GA2T_CHECK(region() == image);
            }
            // handles that resolve to nothing: 0 and no change
            for (uint32_t h : {0u, handleOf(1) ^ 0x10000u, (9u << 16) | 4u})
            {
                GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(arg, h) == 0);
                GA2T_CHECK(region() == image);
            }
            put32(kSlots + 12, 0u); // slot 3 holds no node
            const std::vector<uint8_t> emptied = region();
            GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(arg, handleOf(3)) == 0);
            GA2T_CHECK(region() == emptied);
            put32(kSlots + 12, nodeAt(3));
            GA2T_CHECK(region() == image);
            // the removals: middle, head, tail, last
            for (uint32_t k : {1u, 0u, 3u, 2u})
            {
                GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(arg, handleOf(k)) == 1);
                for (size_t i = 0; i < order.size(); ++i)
                    if (order[i] == k)
                    {
                        order.erase(order.begin() + static_cast<long>(i));
                        break;
                    }
                removed.push_back(k);
                GA2T_CHECK(listIs(kOwner, ownerWord, order, removed));
            }
            // the removed node's owner word is now zero: a call with the owner (non zero) is a mismatch, return 1, nothing changes
            const std::vector<uint8_t> after = region();
            GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(arg, handleOf(2)) == 1 && region() == after);
        }
        // an owner word with bit 31 set is compared sign extended: the zero extended argument never matches (return 1, no change)
        setupTable();
        put32(nodeAt(1) + 0xC, 0x80850000u);
        const std::vector<uint8_t> high = region();
        GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(0x80850000u, handleOf(1)) == 1 && region() == high);
        // an owner argument of zero matches a node whose owner word is zero: the list head, tail and count are then the words at
        // 0x10, 0x14 and 0x18 (the node's links are copied there, the count word becomes 0 - 1)
        setupTable();
        put32(nodeAt(2) + 0xC, 0u);
        put32(nodeAt(2), 0x3000u);
        put32(nodeAt(2) + 4, 0x4000u);
        put32(0x3004u, 0u);
        put32(0x4000u, 0u);
        put32(0x10u, 0xAAAAAAAAu);
        put32(0x14u, 0xBBBBBBBBu);
        put32(0x18u, 0u);
        GA2T_CHECK(Common_RemoveHandleFromOwnerList_C00093(0u, handleOf(2)) == 1);
        // prev (0x4000) gets next (0x3000); next's +4 (0x3004) gets prev (0x4000); the count at 0x18 goes 0 -> 0xFFFFFFFF
        GA2T_CHECK(get32(0x4000u) == 0x3000u && get32(0x3004u) == 0x4000u && get32(0x18u) == 0xFFFFFFFFu);
        GA2T_CHECK(get32(0x10u) == 0xAAAAAAAAu && get32(0x14u) == 0xBBBBBBBBu);
        GA2T_CHECK(get32(nodeAt(2)) == 0u && get32(nodeAt(2) + 4) == 0u && get32(nodeAt(2) + 0xC) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105RemoveHandleFromOwnerList);

    // ---------------------------------------------------------------------------------------------------- C00122 / C00123
    int runWT105Word30Handles()
    {
        const int before = counters().failures;
        Env105 env;
        // C00122: nodes 0..3 in list 0 (link words +0x1C next, +0x20 previous, list number +0x34; list heads first/last/count at
        // table +0x30 + 12 * list); moving node 2 to list 2
        setupTable();
        for (uint32_t k = 0; k < 4; ++k)
        {
            put32(nodeAt(k) + 0x1C, k + 1 < 4 ? nodeAt(k + 1) + 0x1Cu : 0u);
            put32(nodeAt(k) + 0x20, k > 0 ? nodeAt(k - 1) + 0x1Cu : 0u);
            put32(nodeAt(k) + 0x34, 0u);
        }
        put32(kTab + 0x30, nodeAt(0) + 0x1Cu);
        put32(kTab + 0x34, nodeAt(3) + 0x1Cu);
        put32(kTab + 0x38, 4u);
        put32(kSelf + 0x30, handleOf(2));
        const std::vector<uint8_t> start = region();
        Common_MoveWord30HandleToList_C00122(gptr<void>(kSelf), 2);
        GA2T_CHECK(get32(nodeAt(2) + 0x34) == 2u);
        GA2T_CHECK(get32(nodeAt(1) + 0x1C) == nodeAt(3) + 0x1Cu && get32(nodeAt(3) + 0x20) == nodeAt(1) + 0x1Cu);
        GA2T_CHECK(get32(kTab + 0x38) == 3u && get32(kTab + 0x30) == nodeAt(0) + 0x1Cu && get32(kTab + 0x34) == nodeAt(3) + 0x1Cu);
        GA2T_CHECK(get32(kTab + 0x50) == 1u && get32(kTab + 0x4C) == nodeAt(2) + 0x1Cu && get32(kTab + 0x48) == nodeAt(2) + 0x1Cu);
        const std::vector<uint8_t> mine = region();
        restoreRegion(start);
        GA2T_CHECK(HandleTable_MoveToList(gptr<void>(kTab), handleOf(2), 2) == 1);
        GA2T_CHECK(mine == region());
        // the handle word is the one at +0x30 (another word at +0x34 is ignored); an unresolved handle changes nothing
        restoreRegion(start);
        put32(kSelf + 0x34, handleOf(1));
        put32(kSelf + 0x30, handleOf(3) ^ 0x20000u);
        Common_MoveWord30HandleToList_C00122(gptr<void>(kSelf), 1);
        GA2T_CHECK(get32(kSelf + 0x34) == handleOf(1));
        for (uint32_t k = 0; k < 4; ++k)
            GA2T_CHECK(get32(nodeAt(k) + 0x34) == 0u);

        // C00123: the objects hold flags at +0x3C (bit 2 = already queued), a value at +0x38, the queue node at +0x28; the queue list
        // is head +0x1430, tail +0x1434, count +0x1438 of the table
        setupTable();
        put32(kSelf + 0x30, handleOf(1));
        Common_QueueWord30Handle_C00123(gptr<void>(kSelf), 0xCAFE0001u);
        GA2T_CHECK(get32(nodeAt(1) + 0x38) == 0xCAFE0001u && (get32(nodeAt(1) + 0x3C) & 4u) != 0u);
        GA2T_CHECK(get32(kTab + 0x1430) == nodeAt(1) + 0x28u && get32(kTab + 0x1434) == nodeAt(1) + 0x28u && get32(kTab + 0x1438) == 1u);
        put32(kSelf + 0x30, handleOf(3));
        Common_QueueWord30Handle_C00123(gptr<void>(kSelf), 0xCAFE0003u);
        GA2T_CHECK(get32(nodeAt(3) + 0x38) == 0xCAFE0003u && get32(kTab + 0x1438) == 2u);
        GA2T_CHECK(get32(nodeAt(1) + 0x28) == nodeAt(3) + 0x28u && get32(kTab + 0x1434) == nodeAt(3) + 0x28u);
        // a model: the callee on the restored state with the handle and value as given
        setupTable();
        put32(kSelf + 0x30, handleOf(2));
        const std::vector<uint8_t> start2 = region();
        Common_QueueWord30Handle_C00123(gptr<void>(kSelf), 0x77u);
        const std::vector<uint8_t> mine2 = region();
        restoreRegion(start2);
        GA2T_CHECK(Common_QueueHandleObject_C00083(gptr<void>(kTab), handleOf(2), 0x77u) == 1);
        GA2T_CHECK(mine2 == region());
        // an unresolved handle changes nothing
        restoreRegion(start2);
        put32(kSelf + 0x30, 0u);
        const std::vector<uint8_t> start3 = region();
        Common_QueueWord30Handle_C00123(gptr<void>(kSelf), 0x77u);
        GA2T_CHECK(region() == start3);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105Word30Handles);

    // ---------------------------------------------------------------------------------------------------- C00127 / C00128
    namespace
    {
        // A binary tree with the container conventions of the listing: header +4 root, +8 leftmost, +0xC rightmost; node +4 parent,
        // +8 left, +0xC right, +0x10 key. Position p (0 = leftmost) has the key keys[p % keys.size()].
        struct Tree
        {
            std::vector<uint32_t> keys;
            int shape;
            int n;
            uint32_t addr(int p) const { return kTreeNodes + 0x20u * static_cast<uint32_t>(p); }
            uint32_t build(int lo, int hi, uint32_t parent)
            {
                if (lo >= hi)
                    return 0u;
                int r = (lo + hi) / 2;
                if (shape == 1)
                    r = lo;
                else if (shape == 2)
                    r = hi - 1;
                else if (shape == 3)
                    r = lo + ((hi - lo) * 5) / 8;
                const uint32_t node = addr(r);
                put32(node + 4, parent);
                put32(node + 0x10, keys[static_cast<size_t>(r) % keys.size()]);
                put32(node + 8, build(lo, r, node));
                put32(node + 0xC, build(r + 1, hi, node));
                return node;
            }
            void make()
            {
                std::memset(mem(kHeader), 0, 0x4000);
                std::memset(mem(kTreeNodes), 0, 0x400);
                const uint32_t root = build(0, n, kHeader);
                put32(kHeader + 4, root);
                put32(kHeader + 8, n ? addr(0) : kHeader);
                put32(kHeader + 0xC, n ? addr(n - 1) : kHeader);
                put32(kSelf + 4, kHeader);
            }
        };
        std::vector<uint32_t> expectedValues(const Tree &t)
        {
            std::vector<uint32_t> v;
            for (int p = 0; p < t.n; ++p)
            {
                const int r = resolved(t.keys[static_cast<size_t>(p) % t.keys.size()]);
                if (r >= 0)
                    v.push_back(nodeAt(static_cast<uint32_t>(r)));
            }
            return v;
        }
    } // namespace

    int runWT105CollectHandleValues()
    {
        const int before = counters().failures;
        Env105 env;
        const std::vector<uint32_t> keys = {handleOf(2), 0u, handleOf(0), handleOf(1) ^ 0x10000u, handleOf(3), (9u << 16) | 4u, handleOf(1), handleOf(0)};
        for (int shape = 0; shape < 4; ++shape)
            for (int n = 0; n <= 8; ++n)
            {
                setupTable();
                Tree t{keys, shape, n};
                t.make();
                const std::vector<uint32_t> want = expectedValues(t);
                for (uint32_t i = 0; i < 16; ++i)
                    put32(kOut + 4 * i, 0x5A5A5A5Au);
                const int32_t got = Common_CollectHandleValues_C00127(gptr<void>(kSelf), gptr<uint32_t>(kOut));
                GA2T_CHECK(got == static_cast<int32_t>(want.size()));
                for (uint32_t i = 0; i < 16; ++i)
                    GA2T_CHECK(get32(kOut + 4 * i) == (i < want.size() ? want[i] : 0x5A5A5A5Au));
                // the limited form: limits that are reached, passed, not reached, or only match in the low word
                const int64_t total = static_cast<int64_t>(want.size());
                const int64_t limits[] = {0, -1, 1, 2, 3, total, total + 1, 0x100000001ll, 0x100000000ll + total, INT64_MIN, 100};
                for (int64_t m : limits)
                {
                    for (uint32_t i = 0; i < 16; ++i)
                        put32(kOut + 4 * i, 0x5A5A5A5Au);
                    int64_t stored = total;
                    if (m >= 1 && m <= total)
                        stored = m;
                    const int32_t g = Common_CollectHandleValuesMax_C00128(gptr<void>(kSelf), gptr<uint32_t>(kOut), m);
                    GA2T_CHECK(g == static_cast<int32_t>(stored));
                    for (uint32_t i = 0; i < 16; ++i)
                        GA2T_CHECK(get32(kOut + 4 * i) == (static_cast<int64_t>(i) < stored ? want[i] : 0x5A5A5A5Au));
                }
            }
        // an empty tree never touches the table pointer variable (the listing leaves the loop before the creation test)
        setupTable();
        put32(kData_Ptr_HandleTables_t105, 0u);
        Tree empty{keys, 0, 0};
        empty.make();
        GA2T_CHECK(Common_CollectHandleValues_C00127(gptr<void>(kSelf), gptr<uint32_t>(kOut)) == 0);
        GA2T_CHECK(Common_CollectHandleValuesMax_C00128(gptr<void>(kSelf), gptr<uint32_t>(kOut), 1) == 0);
        GA2T_CHECK(get32(kData_Ptr_HandleTables_t105) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105CollectHandleValues);

    // ---------------------------------------------------------------------------------------------------- C01307
    int runWT105AngelSelectVfn4()
    {
        const int before = counters().failures;
        Env105 env;
        setupTable();
        for (uint32_t k = 0; k < 4; ++k)
        {
            put32(kSelf + 0xC, handleOf(k));
            put32(nodeAt(k) + kAngelOff, 0x11111111u);
            put32(nodeAt(k) + kAngelOff + 4, 0x22222222u);
            put32(nodeAt(k) + kAngelOff - 4, 0x33333333u);
            Game_AngelSelectVfn4_C01307(gptr<void>(kSelf));
            GA2T_CHECK(get32(nodeAt(k) + kAngelOff) == kAngelValue);
            GA2T_CHECK(get32(nodeAt(k) + kAngelOff + 4) == 0x22222222u && get32(nodeAt(k) + kAngelOff - 4) == 0x33333333u);
        }
        // an unresolved handle stores at 0 + the offset
        put32(kSelf + 0xC, 0u);
        put32(kAngelOff, 0u);
        Game_AngelSelectVfn4_C01307(gptr<void>(kSelf));
        GA2T_CHECK(get32(kAngelOff) == kAngelValue);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105AngelSelectVfn4);

    // ---------------------------------------------------------------------------------------------------- C02875
    int runWT105MarkLinkObjectsByByte()
    {
        const int before = counters().failures;
        Env105 env;
        for (int variant = 0; variant < 3; ++variant)
        {
            setupTable();
            // self: word 0 -> kInner, kInner +8 -> kBlock, the byte at block + index + 2 (signed)
            put32(kSelf, kInner);
            put32(kInner + 8, kBlock);
            std::memset(mem(kBlock), 0, 16);
            *mem(kBlock + 2) = 0xFD; // -3
            const uint32_t words[] = {5u, 0xFFFFFFFDu, 0x000000FDu, 0xFFFFFFFDu, 7u};
            const int count = variant == 0 ? 5 : (variant == 1 ? 4 : 0);
            for (int k = 0; k < 5; ++k)
            {
                put32(objAt(static_cast<uint32_t>(k)) + 0x68, words[k]);
                put32(objAt(static_cast<uint32_t>(k)) + 0x64, 0x77u);
                // the link word +0x1C points to the next object's link word; variant 1 ends the chain at object 3 with the word 0x1C
                // (link - 0x1C = 0 ends the walk, the link itself is not zero)
                uint32_t link = k + 1 < count ? objAt(static_cast<uint32_t>(k + 1)) + 0x1Cu : 0u;
                if (variant == 1 && k == 3)
                    link = 0x1Cu;
                put32(objAt(static_cast<uint32_t>(k)) + 0x1C, link);
            }
            put32(kTab + 0x30 + 0x8A * 12, count > 0 ? objAt(0) + 0x1Cu : 0u);
            GA2T_CHECK(Game_MarkLinkObjectsByByte_C02875(gptr<void>(kSelf)) == 0u);
            for (int k = 0; k < 5; ++k)
            {
                const bool visited = k < count;
                const bool match = visited && static_cast<int32_t>(words[k]) == -3;
                GA2T_CHECK(get32(objAt(static_cast<uint32_t>(k)) + 0x64) == (match ? 1u : 0x77u));
                GA2T_CHECK(get32(objAt(static_cast<uint32_t>(k)) + 0x68) == words[k]);
            }
        }
        // a non negative byte: only the objects holding exactly that word match
        setupTable();
        put32(kSelf, kInner);
        put32(kInner + 8, kBlock);
        *mem(kBlock + 2) = 0x7F;
        put32(objAt(0) + 0x68, 0x7Fu);
        put32(objAt(0) + 0x1C, objAt(1) + 0x1Cu);
        put32(objAt(1) + 0x68, 0x7Fu);
        put32(objAt(1) + 0x1C, 0u);
        put32(kTab + 0x30 + 0x8A * 12, objAt(0) + 0x1Cu);
        put32(objAt(0) + 0x64, 0u);
        put32(objAt(1) + 0x64, 0u);
        GA2T_CHECK(Game_MarkLinkObjectsByByte_C02875(gptr<void>(kSelf)) == 0u);
        GA2T_CHECK(get32(objAt(0) + 0x64) == 1u && get32(objAt(1) + 0x64) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105MarkLinkObjectsByByte);

    // ---------------------------------------------------------------------------------------------------- C03988
    int runWT105InterfaceNameLength()
    {
        const int before = counters().failures;
        Env105 env;
        setupTable();
        put32(kData_Ptr_InterfaceMgr_t105, kMgr);
        put32(kMgr + 4, handleOf(1)); // word 4 of the manager: Game_GetTableWord4OrDefault(manager, 0)
        const char *names[] = {"A", "ABCDE", "tenletters", "ELEVEN-CHARS"};
        for (uint32_t k = 0; k < 4; ++k)
            std::memcpy(mem(nodeAt(k) + kStrOff), names[k], std::strlen(names[k]) + 1);
        for (uint32_t k = 0; k < 4; ++k)
        {
            put32(kMgr + 4, handleOf(k));
            GA2T_CHECK(Game_InterfaceNameLengthPlusBias_C03988() == static_cast<int32_t>(std::strlen(names[k]) + kBias));
        }
        // an unresolved handle: the callee reads the string at 0 + the offset
        std::memcpy(mem(kStrOff), "xyz", 4);
        put32(kMgr + 4, 0u);
        GA2T_CHECK(Game_InterfaceNameLengthPlusBias_C03988() == static_cast<int32_t>(3u + kBias));
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105InterfaceNameLength);

    // ---------------------------------------------------------------------------------------------------- C03665
    int runWT105RmbInfoWinVfn2()
    {
        const int before = counters().failures;
        Env105 env;
        const uint32_t order[4] = {2u, 0u, 3u, 1u};
        const uint32_t selectors[] = {0u, 1u, 2u, 3u, 4u, 5u, 33u, 0xFFFFFFFFu, 0x80000000u, 31u, 32u};
        const uint32_t masks[] = {0u, 0xFFFFFFFFu, 0x55555555u, 0xAAAAAAAAu, 2u, 0x7FFFFFFFu, 0x80000000u, 0x40000000u};
        for (uint32_t sel : selectors)
            for (uint32_t mask : masks)
            {
                setupTable();
                put32(kData_Ptr_RmbInfoWinMgr_t105, kMgr);
                put32(kMgr + 0x24, handleOf(2));
                put32(nodeAt(2) + 0x60, sel);
                for (uint32_t i = 0; i < 4; ++i)
                    put32(kData_Words_RmbInfoWinOrder_t105 + 4 * i, order[i]);
                put32(kSelf + 0x48, 0x00880000u);
                put32(kSelf + 0x74, mask);
                uint32_t init[6];
                for (uint32_t j = 0; j < 4; ++j)
                    put32(kSelf + 0x50 + 4 * j, objAt(j));
                put32(kSelf + 0x64, objAt(4));
                put32(kSelf + 0x60, objAt(5));
                for (uint32_t j = 0; j < 6; ++j)
                {
                    init[j] = (j & 1u) ? 0xFFFFFFFFu : 0x2A5A5A5Au; // bit 30 set on the odd ones, clear on the even ones
                    if (j == 0u)
                        init[j] = 0x2A5A5A5Au;
                    put32(objAt(j) + 0x10, init[j]);
                }
                Game_RmbInfoWinVfn2_C03665(gptr<void>(kSelf));
                bool flag[6];
                for (uint32_t i = 0; i < 4; ++i)
                    flag[order[i]] = sel == i; // position i flags the child order[i]
                flag[4] = sel != 0u && ((mask >> ((sel - 1u) & 31u)) & 1u) != 0u;
                flag[5] = sel != 3u && ((mask >> ((sel + 1u) & 31u)) & 1u) != 0u;
                for (uint32_t j = 0; j < 6; ++j)
                {
                    const uint32_t want = flag[j] ? (init[j] | 0x40000000u) : (init[j] & ~0x40000000u);
                    GA2T_CHECK(get32(objAt(j) + 0x10) == want);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105RmbInfoWinVfn2);

    // ---------------------------------------------------------------------------------------------------- the lazy creation paths
    namespace
    {
        // everything the lazy calls may change: the low words, the test region up to the pool, the heap object, the pool and the
        // pointer variables
        std::vector<uint8_t> lazyImage()
        {
            std::vector<uint8_t> image(mem(0), mem(0) + 0x1000);
            auto add = [&](uint32_t a, uint32_t n) { image.insert(image.end(), mem(a), mem(a) + n); };
            add(kRegion, 0x60000u);
            add(kData_Heap_C00077 - 0x100u, 0x300u);
            add(kPool, kPoolSize + 0x40u);
            add(kData_Ptr_HandleTables_t105 & ~0xFFu, 0x100u);
            add(kData_Ptr_InterfaceMgr_t105 & ~0xFFu, 0x100u);
            add(kData_Ptr_RmbInfoWinMgr_t105 & ~0xFFu, 0x100u);
            return image;
        }
        // the listing's creation of the table object
        uint32_t modelTables()
        {
            const uint32_t tables = C00059(0x144Cu).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(tables));
            put32(kData_Ptr_HandleTables_t105, tables);
            return tables;
        }
        // reseeds, sets the common inputs, runs `model` and `run` on identical states and compares the images
        bool lazySame(Env105 &env, const std::function<void()> &model, const std::function<void()> &run)
        {
            auto prepare = [&] {
                env.reseed();
                put32(kSelf + 0xC, handleOf(1));
                put32(kSelf + 0x30, handleOf(2));
                put32(kSelf + 0x48, 0x00880000u);
                put32(kSelf + 0x74, 0x2u);
                for (uint32_t j = 0; j < 4; ++j)
                    put32(kSelf + 0x50 + 4 * j, objAt(j));
                put32(kSelf + 0x64, objAt(4));
                put32(kSelf + 0x60, objAt(5));
                for (uint32_t j = 0; j < 6; ++j)
                    put32(objAt(j) + 0x10, 0x20000000u + j);
                const uint32_t order[4] = {2u, 0u, 3u, 1u};
                for (uint32_t i = 0; i < 4; ++i)
                    put32(kData_Words_RmbInfoWinOrder_t105 + 4 * i, order[i]);
                // a tree with two nodes for the collectors (keys that resolve to nothing in a fresh table)
                put32(kSelf + 4, kHeader);
                put32(kHeader + 4, kTreeNodes);
                put32(kHeader + 8, kTreeNodes);
                put32(kHeader + 0xC, kTreeNodes);
                put32(kTreeNodes + 4, kHeader);
                put32(kTreeNodes + 0x10, handleOf(1));
            };
            prepare();
            model();
            const std::vector<uint8_t> expected = lazyImage();
            prepare();
            run();
            return lazyImage() == expected && get32(kData_Ptr_HandleTables_t105) != 0u;
        }
    } // namespace

    int runWT105LazyCreation()
    {
        const int before = counters().failures;
        Env105 env;
        int32_t r = -1;
        // C00093 / C00120 / C00121: nothing resolves in a fresh table
        GA2T_CHECK(lazySame(env, [&] { modelTables(); }, [&] { r = Common_RemoveHandleFromOwnerList_C00093(0x1234u, 0x10001u); }) && r == 0);
        GA2T_CHECK(lazySame(env, [&] { modelTables(); }, [&] { r = Common_HandleIsWordC_C00120(gptr<void>(kSelf), 0x10001u); }) && r == 0);
        GA2T_CHECK(lazySame(env, [&] { modelTables(); }, [&] { r = Common_HandleOwnerIs_C00121(0u, 0x10001u); }) && r == 0);
        // C00122 / C00123: the callees see an unresolved handle (a no-op on the fresh table)
        GA2T_CHECK(lazySame(env, [&] { const uint32_t t = modelTables(); (void)HandleTable_MoveToList(gptr<void>(t), handleOf(2), 1); },
                            [&] { Common_MoveWord30HandleToList_C00122(gptr<void>(kSelf), 1); }));
        GA2T_CHECK(lazySame(env, [&] { const uint32_t t = modelTables(); (void)Common_QueueHandleObject_C00083(gptr<void>(t), handleOf(2), 9u); },
                            [&] { Common_QueueWord30Handle_C00123(gptr<void>(kSelf), 9u); }));
        // C00127 / C00128: the table is created for the first node
        GA2T_CHECK(lazySame(env, [&] { modelTables(); }, [&] { r = Common_CollectHandleValues_C00127(gptr<void>(kSelf), gptr<uint32_t>(kOut)); }) && r == 0);
        GA2T_CHECK(lazySame(env, [&] { modelTables(); },
                            [&] { r = Common_CollectHandleValuesMax_C00128(gptr<void>(kSelf), gptr<uint32_t>(kOut), 5); }) && r == 0);
        // C01307: the store lands at 0 + the offset
        GA2T_CHECK(lazySame(env, [&] { modelTables(); put32(kAngelOff, kAngelValue); }, [&] { Game_AngelSelectVfn4_C01307(gptr<void>(kSelf)); }));
        // C02875: the link list of the fresh table is empty
        GA2T_CHECK(lazySame(env, [&] { modelTables(); },
                            [&] { r = static_cast<int32_t>(Game_MarkLinkObjectsByByte_C02875(gptr<void>(kSelf))); }) && r == 0);
        // C03988: the table first, then the interface manager (kIfSize bytes, constructor), then the string at 0 + the offset (empty)
        GA2T_CHECK(lazySame(env,
                            [&] {
                                modelTables();
                                const uint32_t m = C00059(kIfSize).addr;
                                AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(m));
                                put32(kData_Ptr_InterfaceMgr_t105, m);
                            },
                            [&] { r = Game_InterfaceNameLengthPlusBias_C03988(); }) &&
                      r == static_cast<int32_t>(kBias));
        GA2T_CHECK(get32(kData_Ptr_InterfaceMgr_t105) != 0u);
        // C03665: the object singleton first (Game_InitObject2D6308), then the table; selector 0 of the fresh table's missing record
        // (the word at 0x60): child position 0 (order word 2) is flagged, +0x64 is cleared, +0x60 follows bit 1 of +0x74 (set)
        GA2T_CHECK(lazySame(env,
                            [&] {
                                const uint32_t m = C00059(kMgrSize).addr;
                                Game_InitObject2D6308(gptr<void>(m));
                                put32(kData_Ptr_RmbInfoWinMgr_t105, m);
                                modelTables();
                                for (uint32_t j = 0; j < 6; ++j)
                                    put32(objAt(j) + 0x10, 0x20000000u + j);
                                put32(objAt(2) + 0x10, (0x20000000u + 2u) | 0x40000000u);   // order[0] = 2, selector 0
                                put32(objAt(5) + 0x10, (0x20000000u + 5u) | 0x40000000u);   // +0x60: bit 1 of the word +0x74 is set
                            },
                            [&] { Game_RmbInfoWinVfn2_C03665(gptr<void>(kSelf)); }));
        GA2T_CHECK(get32(kData_Ptr_RmbInfoWinMgr_t105) != 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runWT105LazyCreation);
} // namespace tests
GA2_END_DISC_NS
