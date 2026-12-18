// Art-free tests of C06148 and C06322 (Common_ClearTreeOfObjects_*, src/common/w_t113_tree_clear.cpp): the in-order walk of the tree
// container at +4 of the object (header node pointer at +4, count at +8; nodes: parent +4, left +8, right +0xC, object at +0x58),
// the virtual release of each node's object (stub in the test function table) and the tail (node release callee, header reset).
// The walk is checked against an in-order list built from the tree the test lays out; the tail on a heap fixture is checked
// against the callee's own effect on the restored heap image (as tests/w_t84_tests.cpp checks the callees).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t84.h"
#include "ga2/ee.h"
#include "w_t113_support.h"

#include <algorithm>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t113test;

    namespace
    {
        constexpr uint32_t kStack = 0x01fc0000u, kHandler0 = 0x002bff00u;
        constexpr uint64_t kReturn = 0x0000000000401230ull, kMark = 0x4b5a690000000000ull;
        constexpr uint32_t kSelf = 0x00900400u, kTree = kSelf + 4u, kHeader = 0x00910000u, kArenaNodes = 0x00911000u;
        constexpr uint32_t kObjects = 0x00920000u, kVtables = 0x00922000u, kPool = 0x00940000u; // the heap pool, away from the rest
        constexpr uint32_t kGrow = 0xA00u, kPoolBytes = 0x1000u + kGrow;
        constexpr uint32_t kHeapObject = kData_RepallocHeap_2b6420;
        constexpr int32_t kAdjust[10] = {0x30, -0x20, 0, 0x7ff0, -0x8000, 0x10, 4, -4, 0x100, -0x100};

        uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        uint64_t rd64(uint32_t a) { return ::ga2::load<uint64_t>(a); }
        void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        uint64_t sxw(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

        struct HeapScope
        {
            PS2Runtime rt;
            R5900Context initial{};
            R5900Context *ctx = nullptr;
            PS2Runtime *oldRuntime = ::ga2::g_env.runtime;
            R5900Context *oldCtx = ::ga2::g_env.ctx;
            uint8_t *oldRdram = ::ga2::g_env.rdram;
            uint8_t *oldArena = ::ga2::g_arena;
            uint8_t *ram = nullptr;
            bool ready = false;
            HeapScope()
            {
                ready = rt.memory().initialize();
                if (!ready)
                    return;
                ram = rt.memory().getRDRAM();
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                ctx = rt.eeScheduler().currentContext();
                ready = ctx != nullptr;
                if (!ready)
                    return;
                ::ga2::g_env.rdram = ram;
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.runtime = &rt;
                ::ga2::g_arena = ram;
            }
            ~HeapScope()
            {
                ::ga2::g_env.runtime = oldRuntime;
                ::ga2::g_env.ctx = oldCtx;
                ::ga2::g_env.rdram = oldRdram;
                ::ga2::g_arena = oldArena;
            }
            // the heap fixture of tests/w_t84_tests.cpp: the default repalloc heap at kHeapObject over a pool of kPoolBytes
            void seedHeap()
            {
                const uint32_t h = kHeapObject;
                const uint32_t debug = h - 0x18u;
                const uint32_t base = kPool;
                for (uint32_t o = 0; o < 0x70u; o += 4u)
                    wr32(h + o, 0u);
                wr32(debug, UINT32_MAX);
                wr32(debug + 4u, 0u);
                wr32(debug + 8u, 0u);
                wr32(h + 0x20u, base + 0x200u);
                wr32(h + 0x24u, 0x1a0u + kGrow);
                wr32(h + 0x28u, base + 0x210u);
                wr32(h + 0x2cu, 1u);
                wr32(h + 0x3cu, 0x180u + kGrow);
                wr32(h + 0x40u, 0x190u + kGrow);
                wr32(h + 0x44u, 0x180u + kGrow);
                wr32(h + 0x48u, 1u);
                wr32(h + 0x5cu, 0xffffu);
                wr32(h + 0x60u, 0xffffu);
                wr32(base + 0x200u, 0u);
                wr32(base + 0x204u, 0u);
                wr32(base + 0x208u, 3u);
                wr32(base + 0x20cu, 0x180u + kGrow);
                wr32(base + 0x210u, 0u);
                wr32(base + 0x214u, 0u);
                wr32(base + 0x218u, 0u);
                wr32(base + 0x21cu, 0x180u + kGrow);
                wr32(base + 0x390u + kGrow, 0x180u + kGrow);
                wr32(base + 0x398u + kGrow, 1u);
                wr32(base + 0x39cu + kGrow, 0u);
            }
            std::vector<uint8_t> image() const
            {
                std::vector<uint8_t> v(mem(kHeapObject - 0x20u), mem(kHeapObject - 0x20u) + 0xC0);
                v.insert(v.end(), mem(kPool), mem(kPool) + kPoolBytes);
                return v;
            }
            void restore(const std::vector<uint8_t> &s)
            {
                std::memcpy(mem(kHeapObject - 0x20u), s.data(), 0xC0);
                std::memcpy(mem(kPool), s.data() + 0xC0, kPoolBytes);
            }
        };

        struct Links
        {
            int parent = -1, left = -1, right = -1;
        };
        void inOrder(const std::vector<Links> &l, int n, std::vector<int> &out)
        {
            if (n < 0)
                return;
            inOrder(l, l[static_cast<std::size_t>(n)].left, out);
            out.push_back(n);
            inOrder(l, l[static_cast<std::size_t>(n)].right, out);
        }

        // Lays the tree of the keys (inserted in order into a plain binary search tree) out at the given node addresses. The
        // header: +4 root (rootWord), +8 leftmost, +0xC rightmost; the root's parent is the header. Returns the in-order node
        // numbers. Objects: node i holds object i (a zero pointer when i % 3 == 1) whose vtable pointer (offset vtableOffset) leads
        // to the entry at +8: halfword kAdjust[i], function kHandler0.
        std::vector<int> layOut(const std::vector<int> &keys, const std::vector<uint32_t> &addr, uint32_t vtableOffset, uint32_t rootWord,
                                uint32_t count)
        {
            const int n = static_cast<int>(keys.size());
            std::vector<Links> l(keys.size());
            for (int i = 1; i < n; ++i)
            {
                int cur = 0;
                for (;;)
                {
                    Links &c = l[static_cast<std::size_t>(cur)];
                    int &slot = keys[static_cast<std::size_t>(i)] < keys[static_cast<std::size_t>(cur)] ? c.left : c.right;
                    if (slot < 0)
                    {
                        slot = i;
                        l[static_cast<std::size_t>(i)].parent = cur;
                        break;
                    }
                    cur = slot;
                }
            }
            std::vector<int> order;
            inOrder(l, n > 0 ? 0 : -1, order);
            auto A = [&](int i) { return i < 0 ? 0u : addr[static_cast<std::size_t>(i)]; };
            for (int i = 0; i < n; ++i)
            {
                const Links &c = l[static_cast<std::size_t>(i)];
                const uint32_t a = A(i);
                wr32(a + 4u, i == 0 ? kHeader : A(c.parent));
                wr32(a + 8u, A(c.left));
                wr32(a + 0xCu, A(c.right));
                const uint32_t object = kObjects + 0x100u * static_cast<uint32_t>(i);
                wr32(a + 0x58u, i % 3 == 1 ? 0u : object);
                const uint32_t vtable = kVtables + 0x40u * static_cast<uint32_t>(i);
                wr32(object + vtableOffset, vtable);
                ::ga2::store<uint16_t>(vtable + 8u, static_cast<uint16_t>(kAdjust[i]));
                wr32(vtable + 0xCu, kHandler0);
            }
            wr32(kHeader + 4u, rootWord == 1u ? A(n > 0 ? 0 : -1) : rootWord);
            wr32(kHeader + 8u, n > 0 ? A(order.front()) : kHeader);
            wr32(kHeader + 0xCu, n > 0 ? A(order.back()) : kHeader);
            wr32(kSelf, 0u);
            wr32(kTree + 4u, kHeader);
            wr32(kTree + 8u, count);
            return order;
        }

        const std::vector<std::vector<int>> kShapes = {
            {}, {5}, {5, 3, 8}, {1, 2, 3, 4}, {4, 3, 2, 1}, {5, 3, 8, 1, 4, 7, 9, 2, 6}, {2, 1, 3}, {3, 1, 2},
        };

        struct Variant
        {
            const char *name;
            void (*native)(gptr<void>);
            void (*thunk)(uint8_t *, R5900Context *, PS2Runtime *);
            uint32_t entry, vtableOffset;
            void (*release)(uint64_t, uint64_t);
            uint32_t file;
        };


        void runVariant(const Variant &v)
        {
            HeapScope scope;
            GA2T_CHECK(scope.ready);
            if (!scope.ready)
                return;
            auto &ctx = *scope.ctx;
            auto setup = [&](bool guest) {
                fillRegisters(ctx);
                set(ctx, 29u, kStack);
                set(ctx, 31u, kReturn);
                ctx.pc = guest ? v.entry : 0x00400100u;
            };
            auto enter = [&](bool guest) {
                setup(guest);
                if (guest)
                {
                    set(ctx, 4u, kSelf);
                    v.thunk(scope.ram, &ctx, &scope.rt);
                    GA2T_CHECK(ctx.pc == static_cast<uint32_t>(kReturn));
                }
                else
                    v.native(gptr<void>(kSelf));
            };
            auto checkRegs = [&]() {
                GA2T_CHECK(get(ctx, 29u) == kStack && get(ctx, 31u) == kReturn);
                for (unsigned r : {16u, 17u, 18u, 19u})
                    GA2T_CHECK(get(ctx, r) == kMark + r);
            };
            auto checkFrameWords = [&]() {
                GA2T_CHECK(rd64(kStack - 0x90u + 0x60u) == kMark + 16u && rd64(kStack - 0x90u + 0x68u) == kMark + 17u);
                GA2T_CHECK(rd64(kStack - 0x90u + 0x70u) == kMark + 18u && rd64(kStack - 0x90u + 0x78u) == kMark + 19u);
                GA2T_CHECK(rd64(kStack - 0x90u + 0x80u) == kReturn);
            };
            for (const bool guest : {true, false})
            {
                StubTable table(scope.rt);
                GA2T_CHECK(table.add<0>(kHandler0));
                // 1. the walk and the header reset, release callee called with root 0 (the tree nodes lie outside the heap)
                for (std::size_t s = 0; s < kShapes.size(); ++s)
                {
                    for (const uint32_t countKind : {0u, 1u, 7u, 0xffffffffu})
                    {
                        if (!kShapes[s].empty() && countKind != 0u)
                            continue; // a non-empty tree with a count runs the node release: tested on the heap fixture below
                        std::fill(mem(0x900000u), mem(0x900000u) + 0x30000u, 0);
                        stubs().seen.clear();
                        const std::vector<int> &keys = kShapes[s];
                        std::vector<uint32_t> addr;
                        for (std::size_t i = 0; i < keys.size(); ++i)
                            addr.push_back(kArenaNodes + 0x60u * static_cast<uint32_t>(i));
                        const uint32_t count = countKind == 0u ? 0u : countKind == 1u ? static_cast<uint32_t>(keys.size()) : countKind;
                        const std::vector<int> order = layOut(keys, addr, v.vtableOffset, 1u, count);
                        const uint32_t rootBefore = rd32(kHeader + 4u);
                        const std::vector<uint8_t> nodesBefore(mem(kArenaNodes), mem(kArenaNodes) + 0x60u * 10u);
                        enter(guest);
                        // calls in order, skipping nodes without an object
                        std::vector<int> calls;
                        for (int n : order)
                            if (n % 3 != 1)
                                calls.push_back(n);
                        GA2T_CHECK(stubs().seen.size() == calls.size());
                        for (std::size_t i = 0; i < calls.size() && i < stubs().seen.size(); ++i)
                        {
                            const Seen &sn = stubs().seen[i];
                            const uint32_t object = kObjects + 0x100u * static_cast<uint32_t>(calls[i]);
                            GA2T_CHECK(static_cast<uint32_t>(sn.sp) < kStack - 0x90u);
                            GA2T_CHECK(sn.a[0] == sxw(object + static_cast<uint32_t>(kAdjust[calls[i]])) && sn.a[1] == 3u && sn.a[2] == sxw(object));
                        }
                        // the tree nodes are left alone; the tail runs when the count is not zero
                        GA2T_CHECK(std::equal(nodesBefore.begin(), nodesBefore.end(), mem(kArenaNodes)));
                        if (count != 0u)
                        {
                            GA2T_CHECK(rd32(kTree + 8u) == 0u && rd32(kHeader + 8u) == kHeader && rd32(kHeader + 4u) == 0u &&
                                       rd32(kHeader + 0xCu) == kHeader);
                        }
                        else
                        {
                            GA2T_CHECK(rd32(kTree + 8u) == 0u && rd32(kHeader + 4u) == rootBefore);
                            GA2T_CHECK(rd32(kHeader + 8u) == (keys.empty() ? kHeader : addr[static_cast<std::size_t>(order.front())]));
                        }
                        GA2T_CHECK(rd32(kTree + 4u) == kHeader);
                        checkRegs();
                        checkFrameWords();
                    }
                }
                // 2. real nodes on the heap fixture: the tail hands the container and the root to the release callee
                for (std::size_t s = 1; s < kShapes.size(); ++s)
                {
                    scope.seedHeap();
                    stubs().seen.clear();
                    const std::vector<int> &keys = kShapes[s];
                    std::vector<uint32_t> addr;
                    const uint32_t nameStr = 0x00930300u;
                    wr32(nameStr, 0u);
                    for (std::size_t i = 0; i < keys.size(); ++i)
                    {
                        const uint32_t p = C00022(gptr<void>(kHeapObject), 0x60u, 0x10u, gptr<const char>(nameStr),
                                                  gptr<const char>(v.file), 0x7Bu)
                                               .addr;
                        for (uint32_t o = 0; o < 0x60u; o += 4u)
                            wr32(p + o, 0u);
                        addr.push_back(p);
                    }
                    const std::vector<int> order = layOut(keys, addr, v.vtableOffset, addr[0], static_cast<uint32_t>(keys.size()));
                    for (uint32_t a : addr)
                    {
                        *mem(a + 0x10u) = 0x5a;
                        *mem(a + 0x51u) = 0xa5;
                    }
                    const std::vector<uint8_t> before = scope.image();
                    const std::vector<uint8_t> headerBefore(mem(kHeader), mem(kHeader) + 0x60);
                    enter(guest);
                    const std::vector<uint8_t> mine = scope.image();
                    // the expected: the callee's own effect on the restored image, then the header reset
                    scope.restore(before);
                    v.release(sxw(kTree), sxw(addr[0]));
                    GA2T_CHECK(mine == scope.image());
                    GA2T_CHECK(mine != before);
                    GA2T_CHECK(rd32(kTree + 8u) == 0u && rd32(kHeader + 8u) == kHeader && rd32(kHeader + 4u) == 0u &&
                               rd32(kHeader + 0xCu) == kHeader && rd32(kTree + 4u) == kHeader);
                    unsigned calls = 0;
                    for (int n : order)
                        calls += n % 3 != 1 ? 1u : 0u;
                    GA2T_CHECK(stubs().seen.size() == calls);
                    checkRegs();
                }
            }
        }
    }

    int runW113ClearTree()
    {
        const int before = counters().failures;
        const Variant variants[] = {
            {"C06148", &Common_ClearTreeOfObjects_C06148, &::ga2::abi::callin<&Common_ClearTreeOfObjects_C06148, 0u>,
             kAddr_Common_ClearTreeOfObjects_C06148, 4u, &Common_ReleaseTreeNodes_C06159, kData_RepallocFile_2d9ed0},
            {"C06322", &Common_ClearTreeOfObjects_C06322, &::ga2::abi::callin<&Common_ClearTreeOfObjects_C06322, 0u>,
             kAddr_Common_ClearTreeOfObjects_C06322, 0x10u, &Common_ReleaseTreeNodes_C06333, kData_RepallocFile_2dee68},
        };
        for (const Variant &v : variants)
            runVariant(v);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW113ClearTree);
}
GA2_END_DISC_NS
