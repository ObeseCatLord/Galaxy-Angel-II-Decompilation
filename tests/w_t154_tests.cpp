// t154: art-free tests of the chained hash lookup (C04470), the node vector destructor pair (C00370, C00376) and the libmpeg
// work area carve (C05266). Indirect calls go to stubs (tests/w_t115_support.h); heap releases are compared with a replay of
// the expected C00024 / C00060 sequence on a snapshot. Expected values come from the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "w_t115_support.h"

#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;

    namespace
    {
        struct CtxGuard154
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~CtxGuard154() { ::ga2::g_env.ctx = old; }
        };

        // ================================================================ C04470
        constexpr uint32_t kTableObj = 0x00900000u, kFunctions = 0x00901000u, kBuckets = 0x00902000u, kNodes = 0x00903000u,
                           kOut = 0x00904000u;

        struct FindCase
        {
            uint64_t key, hash;
            uint32_t bucketCount;
            std::vector<std::array<uint32_t, 3>> nodes; // hash, key, value
            std::vector<uint64_t> compares;              // the v0 of compare() call n
            uint64_t expect;
            uint32_t value;                              // value stored when found
            std::vector<uint32_t> comparedKeys;
        };

        void findCase(const FindCase &c, bool guest, uint64_t out)
        {
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kTableObj, kFunctions);
            put32(kTableObj + 4u, c.bucketCount);
            put32(kTableObj + 0xCu, kBuckets);
            put32(kFunctions, stubAddress(0));
            put32(kFunctions + 4u, stubAddress(1));
            const uint32_t index = static_cast<uint32_t>(c.hash) % c.bucketCount;
            for (uint32_t i = 0; i < c.bucketCount; ++i)
                put32(kBuckets + 4u * i, 0u);
            for (size_t i = 0; i < c.nodes.size(); ++i)
            {
                const uint32_t node = kNodes + 0x20u * static_cast<uint32_t>(i);
                put32(node, c.nodes[i][0]);
                put32(node + 4u, c.nodes[i][1]);
                put32(node + 8u, c.nodes[i][2]);
                put32(node + 0xCu, i + 1u < c.nodes.size() ? node + 0x20u : 0u);
            }
            if (!c.nodes.empty())
                put32(kBuckets + 4u * index, kNodes);
            put32(kOut, 0x5a5a5a5au);
            stubs().results[1] = {c.hash};
            stubs().results[0] = c.compares;
            const uint64_t got = invoke<&Common_HashTableFind_C04470>(env, guest, kAddr_Common_HashTableFind_C04470,
                                                                      gptr<void>(kTableObj), uint64_t{c.key}, uint64_t{out});
            GA2T_CHECK(got == c.expect);
            GA2T_CHECK(env.preserved());
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const bool stored = c.expect == 1u && out != 0u;
            GA2T_CHECK(get32(kOut) == (stored ? c.value : 0x5a5a5a5au));
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == 1u + c.comparedKeys.size());
            if (seen.size() != 1u + c.comparedKeys.size())
                return;
            GA2T_CHECK(seen[0].stub == 1u && seen[0].a0 == c.key && seen[0].sp == kStack - 0x30u - kCalloutGap);
            GA2T_CHECK(get64(kStack - 0x30u + 0x28u) == kReturn && get64(kStack - 0x30u) == pattern(16));
            for (size_t i = 0; i < c.comparedKeys.size(); ++i)
                GA2T_CHECK(seen[i + 1u].stub == 0u && seen[i + 1u].a0 == c.key && seen[i + 1u].a1 == sx(c.comparedKeys[i]));
        }
    }

    int runW154HashFind()
    {
        const int before = counters().failures;
        const std::vector<FindCase> cases = {
            // empty bucket
            {0x10u, 7u, 5u, {}, {}, 0u, 0u, {}},
            // head matches by key: no compare call
            {0x10u, 7u, 5u, {{7u, 0x10u, 111u}}, {}, 1u, 111u, {}},
            // head matches through compare() == 0
            {0x10u, 7u, 5u, {{7u, 0x20u, 112u}}, {0u}, 1u, 112u, {0x20u}},
            // head differs (compare 1), then an other hash, then a key match
            {0x10u, 7u, 5u, {{7u, 0x20u, 1u}, {12u, 0x10u, 2u}, {7u, 0x10u, 3u}}, {1u}, 1u, 3u, {0x20u}},
            // head hash differs; second matches by compare() == 0
            {0x10u, 7u, 5u, {{2u, 0x10u, 1u}, {7u, 0x30u, 4u}}, {0u}, 1u, 4u, {0x30u}},
            // compare nonzero only in the upper half still means different
            {0x10u, 7u, 5u, {{2u, 0x10u, 1u}, {7u, 0x30u, 4u}, {7u, 0x40u, 5u}}, {0x100000000ull, 0u}, 1u, 5u, {0x30u, 0x40u}},
            // nothing matches: hash mismatch everywhere, and a compare that differs at the tail
            {0x10u, 7u, 5u, {{2u, 0x10u, 1u}, {12u, 0x10u, 2u}}, {}, 0u, 0u, {}},
            {0x10u, 7u, 5u, {{7u, 0x20u, 1u}, {7u, 0x30u, 2u}}, {1u, 1u}, 0u, 0u, {0x20u, 0x30u}},
            // the hash compare is 64 bit: hash() returning 0x1_00000007 never equals a node word 7
            {0x10u, 0x100000007ull, 5u, {{7u, 0x10u, 9u}}, {}, 0u, 0u, {}},
            // a negative node hash is sign extended and equals a sign extended hash
            {0x10u, 0xffffffff80000001ull, 5u, {{0x80000001u, 0x10u, 9u}}, {}, 1u, 9u, {}},
            // the key compare is 64 bit: upper bits make compare() decide
            {0x100000010ull, 7u, 5u, {{7u, 0x10u, 9u}}, {1u}, 0u, 0u, {0x10u}},
            // a negative key equals its sign extended node key
            {0xffffffff80000000ull, 7u, 1u, {{7u, 0x80000000u, 9u}}, {}, 1u, 9u, {}},
        };
        for (const bool guest : {true, false})
            for (const FindCase &c : cases)
                for (const uint64_t out : {uint64_t{kOut}, uint64_t{0u}})
                    findCase(c, guest, out);
        {
            // no buckets: `break 0, 7` at the branch at entry + 0x44, then on with HI = the hash as the bucket index
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                env.prepare();
                put32(kTableObj, kFunctions);
                put32(kTableObj + 4u, 0u);
                put32(kTableObj + 0xCu, kBuckets);
                put32(kFunctions, stubAddress(0));
                put32(kFunctions + 4u, stubAddress(1));
                put32(kBuckets + 8u, kNodes);
                put32(kNodes, 2u);
                put32(kNodes + 4u, 0x10u);
                put32(kNodes + 8u, 55u);
                put32(kNodes + 0xCu, 0u);
                stubs().results[1] = {2u};
                env.ctx.cop0_epc = 0u;
                env.ctx.cop0_cause = 0u;
                GA2T_CHECK(invoke<&Common_HashTableFind_C04470>(env, false, kAddr_Common_HashTableFind_C04470, gptr<void>(kTableObj),
                                                                uint64_t{0x10u}, uint64_t{kOut}) == 1u);
                GA2T_CHECK(get32(kOut) == 55u);
                GA2T_CHECK(env.ctx.cop0_epc == kAddr_Common_HashTableFind_C04470 + 0x44u);
                GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154HashFind);

    // ================================================================ C00370 / C00376
    namespace
    {
        constexpr uint32_t kBlock = 0x00B00000u, kBlockSize = 0x8000u, kLow = kData_Heap_Default_t154 - 0xA0u;
        uint32_t allocate154(uint32_t bytes)
        {
            const uint32_t p =
                C00022(gptr<void>(kData_Heap_Default_t154), bytes, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr;
            std::memset(mem(p), 0, bytes);
            return p;
        }
        struct Heap154
        {
            std::vector<uint8_t> block, object;
            bool operator==(const Heap154 &o) const { return block == o.block && object == o.object; }
        };
        Heap154 snap154()
        {
            return {{mem(kBlock), mem(kBlock) + kBlockSize}, {mem(kLow), mem(kLow) + 0x100}};
        }
        void restore154(const Heap154 &s)
        {
            std::memcpy(mem(kBlock), s.block.data(), s.block.size());
            std::memcpy(mem(kLow), s.object.data(), s.object.size());
        }
        void freeHeap(uint32_t p)
        {
            (void)C00024(gptr<void>(kData_Heap_Default_t154), gptr<void>(p), kData_Str_RepallocFile_C00370_t154, 0x86u);
        }
        // payload words of released objects belong to the object, not the heap
        void clearPayloads(const std::vector<uint32_t> &payloads)
        {
            for (const uint32_t p : payloads)
                std::memset(mem(p), 0, 0x40u);
        }

        struct Tree
        {
            uint32_t self, block, plain, holder, child, childNode, childBlock, shared, sharedHolder;
        };

        // self's nodes: a plain node (kind 1, word +0x24 ignored), a kind 4 node owning `child` (count 1) and a kind 4 node
        // referring to `shared` (count 2); child owns one plain node.
        Tree build()
        {
            seedHeap(kData_Heap_Default_t154, kBlock, kBlockSize);
            Tree t{};
            t.self = allocate154(0x40u);
            t.block = allocate154(0x40u);
            t.plain = allocate154(0x40u);
            t.holder = allocate154(0x40u);
            t.child = allocate154(0x40u);
            t.childNode = allocate154(0x40u);
            t.childBlock = allocate154(0x40u);
            t.shared = allocate154(0x40u);
            t.sharedHolder = allocate154(0x40u);
            put32(t.self + 4u, t.block);
            put32(t.self + 8u, t.block + 12u);
            put32(t.block, t.plain);
            put32(t.block + 4u, t.holder);
            put32(t.block + 8u, t.sharedHolder);
            put32(t.plain, 1u);
            put32(t.plain + 0x24u, t.shared);
            put32(t.holder, 4u);
            put32(t.holder + 0x24u, t.child);
            put32(t.sharedHolder, 4u);
            put32(t.sharedHolder + 0x24u, t.shared);
            put32(t.shared + 0x24u, 2u);
            put32(t.child + 0x24u, 1u);
            put32(t.child + 4u, t.childBlock);
            put32(t.child + 8u, t.childBlock + 4u);
            put32(t.childBlock, t.childNode);
            put32(t.childNode, 4u); // kind 4 with no reference
            return t;
        }

        void destroyCase(uint32_t flags, bool guest)
        {
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            const Tree t = build();
            const Heap154 pre = snap154();
            invoke<&Common_DestroyNodeVector_C00370>(env, guest, kAddr_Common_DestroyNodeVector_C00370, gptr<void>(t.self),
                                                     uint32_t{flags});
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            GA2T_CHECK(env.preserved());
            std::vector<uint32_t> freed = {t.plain, t.childNode, t.childBlock, t.child, t.holder, t.sharedHolder, t.block};
            if (flags & 1u)
                freed.push_back(t.self);
            clearPayloads(freed);
            const Heap154 after = snap154();
            restore154(pre);
            put32(t.child + 0x24u, 0u);
            put32(t.shared + 0x24u, 1u);
            (void)C00060(gptr<void>(t.plain));
            (void)C00060(gptr<void>(t.childNode));
            freeHeap(t.childBlock);
            (void)C00060(gptr<void>(t.child));
            (void)C00060(gptr<void>(t.holder));
            (void)C00060(gptr<void>(t.sharedHolder));
            freeHeap(t.block);
            if (flags & 1u)
                (void)C00060(gptr<void>(t.self));
            clearPayloads(freed);
            GA2T_CHECK(snap154() == after);
            GA2T_CHECK(!(pre == after));
        }

        // empty vector: [+4] == [+8] frees only the block (nothing at all when it is null)
        void emptyCase(bool withBlock, uint32_t flags, bool guest)
        {
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedHeap(kData_Heap_Default_t154, kBlock, kBlockSize);
            const uint32_t self = allocate154(0x40u), block = allocate154(0x40u);
            put32(self + 4u, withBlock ? block : 0u);
            put32(self + 8u, withBlock ? block : 0u);
            const Heap154 pre = snap154();
            invoke<&Common_DestroyNodeVector_C00370>(env, guest, kAddr_Common_DestroyNodeVector_C00370, gptr<void>(self),
                                                     uint32_t{flags});
            GA2T_CHECK(env.preserved());
            std::vector<uint32_t> freed;
            if (withBlock)
                freed.push_back(block);
            if (flags & 1u)
                freed.push_back(self);
            clearPayloads(freed);
            const Heap154 after = snap154();
            restore154(pre);
            if (withBlock)
                freeHeap(block);
            if (flags & 1u)
                (void)C00060(gptr<void>(self));
            clearPayloads(freed);
            GA2T_CHECK(snap154() == after);
        }

        void releaseCase(uint32_t count, uint64_t upper, bool guest)
        {
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedHeap(kData_Heap_Default_t154, kBlock, kBlockSize);
            const uint32_t self = allocate154(0x40u), block = allocate154(0x40u);
            put32(self + 4u, block);
            put32(self + 8u, block);
            put32(self + 0x24u, count);
            const Heap154 pre = snap154();
            const uint64_t got = invoke<&Common_ReleaseNodeRef_C00376>(env, guest, kAddr_Common_ReleaseNodeRef_C00376,
                                                                       uint64_t{upper | self});
            const int32_t next = static_cast<int32_t>(count - 1u);
            GA2T_CHECK(got == sx(count - 1u));
            GA2T_CHECK(env.preserved());
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const bool destroy = next <= 0;
            if (destroy)
                clearPayloads({self, block});
            const Heap154 after = snap154();
            restore154(pre);
            put32(self + 0x24u, count - 1u);
            if (destroy)
            {
                freeHeap(block);
                (void)C00060(gptr<void>(self));
                clearPayloads({self, block});
            }
            GA2T_CHECK(snap154() == after);
        }
    }

    int runW154NodeVector()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const uint32_t flags : {0u, 1u, 3u, 2u})
                destroyCase(flags, guest);
            for (const bool withBlock : {true, false})
                for (const uint32_t flags : {0u, 1u})
                    emptyCase(withBlock, flags, guest);
            for (const uint32_t count : {3u, 2u, 1u, 0u, 0x80000001u, 0x80000000u})
                releaseCase(count, 0u, guest);
            releaseCase(1u, 0x1234567800000000ull, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154NodeVector);

    // ================================================================ C05266
    namespace
    {
        constexpr uint32_t kArea = 0x00905000u, kMpeg = 0x00906000u, kOwner = 0x00907000u, kEvents = 0x00908000u;

        void carveCase(uint32_t base, uint32_t length, uint32_t cursor, uint64_t size, uint64_t align, bool guest)
        {
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            env.ctx.cop0_status = 1u;
            put32(kArea, base);
            put32(kArea + 4u, length);
            put32(kArea + 8u, cursor);
            // the error path: _sceMpegError sends event 0 to the owner's table (stub 0)
            put32(kMpeg + 0x868u, kOwner);
            put32(kMpeg + 0xCu, 1u);
            put32(kOwner + 0x40u, kEvents);
            put32(kEvents + 0xCu, stubAddress(0));
            put32(kEvents + 0x10u, 0x1000u);
            put32(kEvents + 0x14u, 0u);
            stubs().peekAddress = kStack - 0x10u - 0x20u + 4u; // the message word of _sceMpegError's frame
            const uint64_t got = invoke<&Sce_CarveMpegWork_C05266>(env, guest, kAddr_Sce_CarveMpegWork_C05266, uint64_t{kMpeg},
                                                                   gptr<uint32_t>(kArea), uint64_t{size}, uint64_t{align});
            // model: the next multiple of align (unsigned), a divide by zero giving quotient 0xffffffff
            const uint32_t d = static_cast<uint32_t>(align);
            const uint32_t q = d == 0u ? 0xFFFFFFFFu : (cursor + d - 1u) / d;
            const uint32_t start = static_cast<uint32_t>(static_cast<uint64_t>(q) * d);
            const uint32_t end = start + static_cast<uint32_t>(size);
            const bool fail = base + length < end;
            GA2T_CHECK(got == (fail ? 0u : sx(start)));
            GA2T_CHECK(get32(kArea + 8u) == (fail ? cursor : end));
            GA2T_CHECK(get32(kArea) == base && get32(kArea + 4u) == length);
            GA2T_CHECK(stubs().seen.size() == (fail ? 1u : 0u));
            if (fail && !stubs().seen.empty())
                GA2T_CHECK(stubs().seen[0].a0 == kOwner && stubs().seen[0].peek == kData_Str_MpegWorkOverflow_C05266_t154);
            if (align != 0u)
            {
                GA2T_CHECK(env.preserved());
                if (guest)
                    GA2T_CHECK(env.ctx.pc == kReturn);
                GA2T_CHECK(get64(kStack - 0x10u) == kReturn);
            }
        }
    }

    int runW154MpegCarve()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            carveCase(0x00A00000u, 0x1000u, 0x00A00001u, 0x40u, 0x40u, guest);  // rounds up, fits
            carveCase(0x00A00000u, 0x1000u, 0x00A00040u, 0x40u, 0x40u, guest);  // already aligned
            carveCase(0x00A00000u, 0x80u, 0x00A00040u, 0x40u, 0x10u, guest);    // ends exactly at the end: fits
            carveCase(0x00A00000u, 0x80u, 0x00A00040u, 0x41u, 0x10u, guest);    // one byte over: error
            carveCase(0x00A00000u, 0x100u, 0x00A00005u, 0x10u, 3u, guest);      // not a power of two
            carveCase(0x80000000u, 0x1000u, 0x80000011u, 0x10u, 0x20u, guest);  // result is sign extended, compare unsigned
            carveCase(0x7FFFFFF0u, 0x100u, 0x7FFFFFF1u, 0x10u, 0x10u, guest);
            carveCase(0x00A00000u, 0x1000u, 0x00A00001u, 0x10u, 0x100000040ull, guest); // only the low word divides
        }
        // the zero divisor: the break is raised at the branch in front of it, then the code goes on with LO = -1
        carveCase(0x00A00000u, 0x1000u, 0x00A00001u, 0x10u, 0u, true);
        {
            CtxGuard154 guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                env.prepare();
                put32(kArea, 0x00A00000u);
                put32(kArea + 4u, 0x1000u);
                put32(kArea + 8u, 0x00A00001u);
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_epc = 0u;
                (void)invoke<&Sce_CarveMpegWork_C05266>(env, false, kAddr_Sce_CarveMpegWork_C05266, uint64_t{kMpeg},
                                                        gptr<uint32_t>(kArea), uint64_t{0x10u}, uint64_t{0u});
                GA2T_CHECK(env.ctx.cop0_epc == kAddr_Sce_CarveMpegWork_C05266 + 0xCu);
                GA2T_CHECK(((env.ctx.cop0_cause >> 2) & 0x1Fu) == 9u);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154MpegCarve);
}
GA2_END_DISC_NS
