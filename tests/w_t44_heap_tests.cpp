// Art-free test of the wave t44 routine that releases through the heap (C01807). The runtime-backed heap fixture is that of
// tests/w_t34_small_tests.cpp: a real memory map, the disc's default heap reseeded with one free block, and the node pool; the expected
// state is the result of the listing's callee calls in the listing's order on the restored state.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t44.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t kPool = 0x900000u;
        constexpr uint32_t kGrow = 0xA00u; // the free block of the fixture is enlarged by this much (its size words and footer follow)
        constexpr uint32_t kPoolBytes = 0x1000u + kGrow;
        uint32_t w(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void put(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }

        template <class F>
        int withHeap(F body)
        {
            const int before = counters().failures;
            auto *oldRam = ::ga2::g_env.rdram;
            auto *oldCtx = ::ga2::g_env.ctx;
            auto *oldArena = ::ga2::g_arena;
            auto *oldRuntime = ::ga2::g_env.runtime;
            PS2Runtime rt;
            GA2T_CHECK(rt.memory().initialize());
            if (rt.memory().getRDRAM())
            {
                auto *ram = rt.memory().getRDRAM();
                R5900Context initial{};
                rt.eeScheduler().reset(ram, initial);
                rt.eeScheduler().bindMainContextForSyscall(initial, ram);
                auto *ctx = rt.eeScheduler().currentContext();
                GA2T_CHECK(ctx != nullptr);
                if (ctx)
                {
                    ::ga2::g_env.rdram = ram;
                    ::ga2::g_env.ctx = ctx;
                    ::ga2::g_env.runtime = &rt;
                    ::ga2::g_arena = ram;
                    auto seed = [&]() {
                        ::ga2::abi::setScalarReg(ctx->r[29], 0x1fc0000u);
                        ::ga2::abi::setScalarReg(ctx->r[31], 0x12345678u);
                        constexpr uint32_t debug[]{0x2b6408u, 0x2d2908u, 0x2b7f08u, 0x2e0988u, 0x2d3988u};
                        const uint32_t h = debug[GA2_DISC] + 0x18u;
                        const uint32_t base = kPool;
                        for (uint32_t o = 0; o < 0x70u; o += 4u) put(h + o, 0u);
                        put(debug[GA2_DISC], UINT32_MAX);
                        put(debug[GA2_DISC] + 4u, 0u);
                        put(debug[GA2_DISC] + 8u, 0u);
                        put(h + 0x20u, base + 0x200u);
                        put(h + 0x24u, 0x1a0u + kGrow);
                        put(h + 0x28u, base + 0x210u);
                        put(h + 0x2cu, 1u);
                        put(h + 0x3cu, 0x180u + kGrow);
                        put(h + 0x40u, 0x190u + kGrow);
                        put(h + 0x44u, 0x180u + kGrow);
                        put(h + 0x48u, 1u);
                        put(h + 0x5cu, 0xffffu);
                        put(h + 0x60u, 0xffffu);
                        put(base + 0x200u, 0u);
                        put(base + 0x204u, 0u);
                        put(base + 0x208u, 3u);
                        put(base + 0x20cu, 0x180u + kGrow);
                        put(base + 0x210u, 0u);
                        put(base + 0x214u, 0u);
                        put(base + 0x218u, 0u);
                        put(base + 0x21cu, 0x180u + kGrow);
                        put(base + 0x390u + kGrow, 0x180u + kGrow);
                        put(base + 0x398u + kGrow, 1u);
                        put(base + 0x39cu + kGrow, 0u);
                    };
                    seed();
                    body(ctx, seed);
                }
            }
            ::ga2::g_env.rdram = oldRam;
            ::ga2::g_env.ctx = oldCtx;
            ::ga2::g_arena = oldArena;
            ::ga2::g_env.runtime = oldRuntime;
            return counters().failures - before;
        }
    } // namespace

    int runWT44HeapTests()
    {
        constexpr uint32_t nameStr = 0x00A00300u, extra = 0x00A10000u, poolNodes = 0x00A20000u;
        return withHeap([&](R5900Context *, auto &&seed) {
            put(kData_RepallocName_C03256, nameStr);
            put(nameStr, 0u);
            const uint32_t heap = kData_Heap_C01807;
            const uint32_t pool = kData_Obj_NodePool_C00038;
            auto alloc = [&](uint32_t bytes) {
                return C00022(gptr<void>(heap), bytes, 0x10u, gptr<const char>(nameStr), gptr<const char>(kData_RepallocFile_C03256), 0x7Bu).addr;
            };
            // the heap state, the node pool and the whole of extra memory the objects live in
            auto grab = [&]() {
                std::vector<uint8_t> v(mem(heap - 0x20), mem(heap - 0x20) + 0xC0);
                v.insert(v.end(), mem(kPool), mem(kPool) + kPoolBytes);
                v.insert(v.end(), mem(pool), mem(pool) + 0x40);
                v.insert(v.end(), mem(poolNodes), mem(poolNodes) + 0x200);
                v.insert(v.end(), mem(extra), mem(extra) + 0x1000);
                return v;
            };
            auto restore = [&](const std::vector<uint8_t> &s) {
                std::memcpy(mem(heap - 0x20), s.data(), 0xC0);
                std::memcpy(mem(kPool), s.data() + 0xC0, kPoolBytes);
                std::memcpy(mem(pool), s.data() + 0xC0 + kPoolBytes, 0x40);
                std::memcpy(mem(poolNodes), s.data() + 0xC0 + kPoolBytes + 0x40, 0x200);
                std::memcpy(mem(extra), s.data() + 0xC0 + kPoolBytes + 0x240, 0x1000);
            };
            for (const uint32_t flags : {0u, 1u, 2u, 0xFFFFFFFEu, 0xFFFFFFFFu})
            {
                for (uint32_t shape = 0; shape < 3; ++shape)
                {
                    seed();
                    std::memset(mem(extra), 0, 0x1000);
                    std::memset(mem(poolNodes), 0, 0x200);
                    // a node pool with six free nodes n0 -> n1 -> ... -> n5
                    uint32_t n[6];
                    for (uint32_t i = 0; i < 6; ++i)
                        n[i] = poolNodes + 0x40 * i;
                    put(pool + 8, n[0]);
                    put(pool + 0xc, 0u);
                    put(pool + 0x10, 6u);
                    put(pool + 0x14, 1u);
                    for (uint32_t i = 0; i < 6; ++i)
                        put(n[i] + 0x10, i + 1 < 6 ? n[i + 1] : 0u);
                    const uint32_t self = alloc(0x200);
                    for (uint32_t o = 0; o < 0x200; o += 4)
                        put(self + o, 0u);
                    // the tree container at +0x14c: shape 0 empty, 1 one node, 2 the seven nodes of a perfect tree (keys 1..7)
                    const uint32_t tree = self + 0x14c;
                    const uint32_t head = alloc(0x20);
                    for (uint32_t o = 0; o < 0x20; o += 4)
                        put(head + o, 0u);
                    uint32_t node[8] = {};
                    const uint32_t count = shape == 0 ? 0u : shape == 1 ? 1u : 7u;
                    for (uint32_t k = 1; k <= count; ++k)
                    {
                        node[k] = alloc(0x20);
                        for (uint32_t o = 0; o < 0x20; o += 4)
                            put(node[k] + o, 0u);
                        put(node[k] + 0x14, k == 3 ? 0u : 0x1000u + k); // payload 3 is null: no pool release
                    }
                    auto link = [&](uint32_t parent, uint32_t left, uint32_t right, uint32_t child) {
                        put(child + 4, parent);
                        put(child + 8, left);
                        put(child + 0xC, right);
                    };
                    if (shape == 1)
                    {
                        link(head, 0, 0, node[1]);
                        put(head + 4, node[1]);
                        put(head + 8, node[1]);
                        put(head + 0xC, node[1]);
                    }
                    else if (shape == 2)
                    {
                        link(head, node[2], node[6], node[4]);
                        link(node[4], node[1], node[3], node[2]);
                        link(node[4], node[5], node[7], node[6]);
                        link(node[2], 0, 0, node[1]);
                        link(node[2], 0, 0, node[3]);
                        link(node[6], 0, 0, node[5]);
                        link(node[6], 0, 0, node[7]);
                        put(head + 4, node[4]);
                        put(head + 8, node[1]);
                        put(head + 0xC, node[7]);
                    }
                    else
                    {
                        put(head + 4, 0u);
                        put(head + 8, head);
                        put(head + 0xC, head);
                    }
                    put(tree + 4, head);
                    put(tree + 8, count);
                    // the vector at +4 / +8: three records of 0x14 bytes: two with element buffers of two 0x18 byte elements, one empty
                    const uint32_t records = alloc(0x3c);
                    for (uint32_t o = 0; o < 0x3c; o += 4)
                        put(records + o, 0u);
                    uint32_t buffers[2] = {alloc(0x30), alloc(0x30)};
                    for (uint32_t b = 0; b < 2; ++b)
                        for (uint32_t o = 0; o < 0x30; o += 4)
                            put(buffers[b] + o, 0u);
                    put(records + 8, buffers[0]);
                    put(records + 0xc, buffers[0] + 0x30);
                    put(records + 0x14 + 8, buffers[1]);
                    put(records + 0x14 + 0xc, buffers[1] + 0x30);
                    put(self + 4, shape == 0 ? 0u : records);
                    put(self + 8, shape == 0 ? 0u : records + 0x3c);
                    const auto before = grab();
                    Game_DestroyTreeVectorObject_C01807(gptr<void>(self), flags);
                    const auto mine = grab();
                    // the pool nodes took the payloads in order 1, 2, 4, 5, 6, 7 (shape 2), or 1 (shape 1)
                    const uint32_t expectPayloads[6] = {0x1001u, 0x1002u, 0x1004u, 0x1005u, 0x1006u, 0x1007u};
                    const uint32_t pushed = shape == 0 ? 0u : shape == 1 ? 1u : 6u;
                    for (uint32_t k = 0; k < pushed; ++k)
                        GA2T_CHECK(w(n[k] + 8) == expectPayloads[k]);
                    // the same releases in the listing's order on the restored state
                    restore(before);
                    if (shape == 1)
                        Common_ReleasePoolNode_C00195(0x1001u);
                    else if (shape == 2)
                        for (uint32_t k : {1u, 2u, 3u, 4u, 5u, 6u, 7u})
                            if (k != 3)
                                Common_ReleasePoolNode_C00195(0x1000u + k);
                    if (count != 0)
                        C06417(gptr<void>(tree), gptr<void>(node[shape == 1 ? 1 : 4]));
                    put(tree + 8, 0u);
                    put(head + 8, head);
                    put(head + 4, 0u);
                    put(head + 0xC, head);
                    (void)C00024(gptr<void>(heap), gptr<void>(head), kData_Str_File_C01807, 0x86u);
                    if (shape != 0)
                    {
                        for (uint32_t r = 0; r < 3; ++r)
                        {
                            const uint32_t first = w(records + 0x14 * r + 8), last = w(records + 0x14 * r + 0xc);
                            for (uint32_t e = first; e != last; e += 0x18)
                                C01802(gptr<void>(e), 2u);
                            if (first != 0)
                                (void)C00024(gptr<void>(heap), gptr<void>(first), kData_Str_File_C01807, 0x86u);
                        }
                        (void)C00024(gptr<void>(heap), gptr<void>(records), kData_Str_File_C01807, 0x86u);
                    }
                    if (flags & 1u)
                        (void)C00060(gptr<void>(self)); // its result is the hardware timer word: not compared
                    const auto reference = grab();
                    GA2T_CHECK(mine == reference);
                }
            }
        });
    }
    GA2T_REGISTER(runWT44HeapTests);
} // namespace tests
GA2_END_DISC_NS
