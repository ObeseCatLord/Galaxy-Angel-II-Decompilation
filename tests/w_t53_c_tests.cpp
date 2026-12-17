// Art-free tests of the wave t53 natives, part 3 (compiled once per disc): the node vector destruction (C01681), the particle
// effect constructor (C03509), the SPECIAL_PARAMS float reader (C02066) and the list span sum (C03998). Expected values are worked out
// from the instruction listings (dossiers); the callees run for real (the heap fixture is that of tests/w_t44_heap_tests.cpp) and the
// per-disc numbers below are the listings' lui / addiu pairs and offsets, not the sources under test.
#include "w_t44_idx_env.h"

#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t53.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"
#include "runtime/ps2_memory.h"
#include "test_support.h"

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
    using ::ga2::types::CIdxRead;
    using namespace ::ga2test;

    namespace
    {
        constexpr uint32_t pair(uint32_t high, int32_t low) { return (high << 16) + static_cast<uint32_t>(low); }
        constexpr uint32_t kPool = 0x900000u;
        constexpr uint32_t kGrow = 0xA00u; // the free block of the fixture is enlarged by this much (its size words and footer follow)
        constexpr uint32_t kPoolBytes = 0x1000u + kGrow;
        uint32_t w53(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void put53(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }

        template <class F>
        int withHeap53(F body)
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
                        for (uint32_t o = 0; o < 0x70u; o += 4u) put53(h + o, 0u);
                        put53(debug[GA2_DISC], UINT32_MAX);
                        put53(debug[GA2_DISC] + 4u, 0u);
                        put53(debug[GA2_DISC] + 8u, 0u);
                        put53(h + 0x20u, base + 0x200u);
                        put53(h + 0x24u, 0x1a0u + kGrow);
                        put53(h + 0x28u, base + 0x210u);
                        put53(h + 0x2cu, 1u);
                        put53(h + 0x3cu, 0x180u + kGrow);
                        put53(h + 0x40u, 0x190u + kGrow);
                        put53(h + 0x44u, 0x180u + kGrow);
                        put53(h + 0x48u, 1u);
                        put53(h + 0x5cu, 0xffffu);
                        put53(h + 0x60u, 0xffffu);
                        put53(base + 0x200u, 0u);
                        put53(base + 0x204u, 0u);
                        put53(base + 0x208u, 3u);
                        put53(base + 0x20cu, 0x180u + kGrow);
                        put53(base + 0x210u, 0u);
                        put53(base + 0x214u, 0u);
                        put53(base + 0x218u, 0u);
                        put53(base + 0x21cu, 0x180u + kGrow);
                        put53(base + 0x390u + kGrow, 0x180u + kGrow);
                        put53(base + 0x398u + kGrow, 1u);
                        put53(base + 0x39cu + kGrow, 0u);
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

        // The program's double to float conversion (Libgcc_truncdfsf2) truncates toward zero.
        float narrow53(double d)
        {
            float f = static_cast<float>(d);
            if (std::fabs(static_cast<double>(f)) > std::fabs(d))
                f = std::nextafter(f, 0.0f);
            return f;
        }
        uint32_t floatBits53(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
    } // namespace

    // ------------------------------------------------------------------------------------------------ C01681
    int runW53DestroyNodeVector()
    {
        // the generated data addresses against the listings' lui / lw / addiu numbers
#if GA2_DISC_IS(ZETTAI)
        GA2T_CHECK(kData_Global_C01681 == pair(0x2D, -0x358C) && kData_Heap_C01681 == pair(0x2B, 0x6420) && kData_Str_File_C01681 == pair(0x2E, -0x1198));
#elif GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Global_C01681 == pair(0x2F, -0x703C) && kData_Heap_C01681 == pair(0x2D, 0x2920) && kData_Str_File_C01681 == pair(0x30, -0x4428));
#elif GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(kData_Global_C01681 == pair(0x2D, -0x1A6C) && kData_Heap_C01681 == pair(0x2B, 0x7F20) && kData_Str_File_C01681 == pair(0x2E, 0xB08));
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Global_C01681 == pair(0x2F, 0x7078) && kData_Heap_C01681 == pair(0x2E, 0x9A0) && kData_Str_File_C01681 == pair(0x31, -0x6020));
#else
        GA2T_CHECK(kData_Global_C01681 == pair(0x2F, -0x5F8C) && kData_Heap_C01681 == pair(0x2D, 0x39A0) && kData_Str_File_C01681 == pair(0x30, -0x3018));
#endif
        constexpr uint32_t nameStr = 0x00A00300u, extra = 0x00A10000u, poolNodes = 0x00A20000u;
        return withHeap53([&](R5900Context *, auto &&seed) {
            put53(nameStr, 0u);
            const uint32_t heap = kData_Heap_C01681;
            const uint32_t pool = kData_Obj_NodePool_C00038;
            const uint32_t global = kData_Global_C01681;
            auto alloc = [&](uint32_t bytes) {
                return C00022(gptr<void>(heap), bytes, 0x10u, gptr<const char>(nameStr), gptr<const char>(kData_Str_File_C01681), 0x7Bu).addr;
            };
            auto grab = [&]() {
                std::vector<uint8_t> v(mem(heap - 0x20), mem(heap - 0x20) + 0xC0);
                v.insert(v.end(), mem(kPool), mem(kPool) + kPoolBytes);
                v.insert(v.end(), mem(pool), mem(pool) + 0x40);
                v.insert(v.end(), mem(poolNodes), mem(poolNodes) + 0x200);
                v.insert(v.end(), mem(extra), mem(extra) + 0x1000);
                v.insert(v.end(), mem(global), mem(global) + 4);
                return v;
            };
            auto restore = [&](const std::vector<uint8_t> &s) {
                std::memcpy(mem(heap - 0x20), s.data(), 0xC0);
                std::memcpy(mem(kPool), s.data() + 0xC0, kPoolBytes);
                std::memcpy(mem(pool), s.data() + 0xC0 + kPoolBytes, 0x40);
                std::memcpy(mem(poolNodes), s.data() + 0xC0 + kPoolBytes + 0x40, 0x200);
                std::memcpy(mem(extra), s.data() + 0xC0 + kPoolBytes + 0x240, 0x1000);
                std::memcpy(mem(global), s.data() + 0xC0 + kPoolBytes + 0x1240, 4);
            };
            // payload words of the vector: 0 none (the buffer is not allocated), else the list (a zero word is not released)
            const std::vector<std::vector<uint32_t>> shapes = {{}, {0x1001u}, {0x1001u, 0u, 0x1003u}, {0x1001u, 0x1002u, 0x1003u, 0x1004u, 0x1005u}};
            for (int variant = 0; variant < 5; ++variant)
            {
                const std::vector<uint32_t> &payloads = shapes[static_cast<size_t>(variant) % shapes.size()]; // variant 4: the shape of 0 with no object
                seed();
                std::memset(mem(extra), 0, 0x1000);
                std::memset(mem(poolNodes), 0, 0x200);
                uint32_t n[6];
                for (uint32_t i = 0; i < 6; ++i)
                    n[i] = poolNodes + 0x40 * i;
                put53(pool + 8, n[0]);
                put53(pool + 0xc, 0u);
                put53(pool + 0x10, 6u);
                put53(pool + 0x14, 1u);
                for (uint32_t i = 0; i < 6; ++i)
                    put53(n[i] + 0x10, i + 1 < 6 ? n[i + 1] : 0u);
                const uint32_t object = alloc(0x20);
                for (uint32_t o = 0; o < 0x20; o += 4)
                    put53(object + o, 0u);
                uint32_t buffer = 0;
                if (!payloads.empty())
                {
                    buffer = alloc(0x40);
                    for (uint32_t o = 0; o < 0x40; o += 4)
                        put53(buffer + o, 0u);
                    for (size_t i = 0; i < payloads.size(); ++i)
                        put53(buffer + 4 * static_cast<uint32_t>(i), payloads[i]);
                    put53(object + 4, buffer);
                    put53(object + 8, buffer + 4 * static_cast<uint32_t>(payloads.size()));
                }
                put53(global, variant == 4 ? 0u : object); // variant 4: the global is null
                const auto before = grab();
                Game_DestroyNodeVectorGlobal_C01681();
                const auto mine = grab();
                GA2T_CHECK(w53(global) == 0u);
                // the same calls in the listing's order on the restored state
                restore(before);
                if (variant != 4)
                {
                    const uint32_t begin = w53(object + 4), end = w53(object + 8);
                    for (uint32_t p = begin; p != end; p += 4)
                        Common_ReleasePoolNode_C00195(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(w53(p)))));
                    put53(object + 8, end - (end - begin));
                    if (w53(object + 4) != 0u)
                        (void)C00024(gptr<void>(heap), gptr<void>(w53(object + 4)), kData_Str_File_C01681, 0x86u);
                    (void)C00060(gptr<void>(object));
                    put53(global, 0u);
                }
                const auto reference = grab();
                GA2T_CHECK(mine == reference);
                // the released payloads, in order, sit in the pool nodes (word +8 of the nodes taken from the free list)
                if (variant != 4)
                {
                    restore(before);
                    Game_DestroyNodeVectorGlobal_C01681();
                    uint32_t k = 0;
                    for (uint32_t payload : payloads)
                        if (payload != 0u)
                            GA2T_CHECK(w53(n[k++] + 8) == payload);
                }
                else
                {
                    GA2T_CHECK(mine == before); // no object: nothing at all changes
                }
            }
        });
    }
    GA2T_REGISTER(runW53DestroyNodeVector);

    // ------------------------------------------------------------------------------------------------ C03509
    int runW53ParticleEffect()
    {
        // the vtable and tag numbers of each disc's listing (lui / addiu pairs)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kVtbl = pair(0x2D, 0x5E08), kTag = pair(0x29, 0x4278);
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kVtbl = pair(0x2F, 0x2620), kTag = pair(0x2B, 0x728);
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kVtbl = pair(0x2D, 0x7950), kTag = pair(0x29, 0x5D88);
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kVtbl = pair(0x30, 0x860), kTag = pair(0x2C, -0x1890);
#else
        constexpr uint32_t kVtbl = pair(0x2F, 0x36E0), kTag = pair(0x2B, 0x17A8);
#endif
        GA2T_CHECK(kData_Vtbl_C03509 == kVtbl);
        constexpr uint32_t self = 0x00800000u, parent = 0x00810000u, head = 0x00812000u, src = 0x00820000u, block = 0x00C00000u;
        struct Case
        {
            float x, y;
            uint32_t key, word8;
            uint32_t count;
        };
        const Case cases[] = {{500.5f, -20.25f, 9u, 0x77u, 2u}, {0.1f, 0.2f, 0xFFFFFFF0u, 0x80000001u, 1u}, {320.0f, 240.0f, 0u, 0u, 0u},
                              {-1.0e7f, 12345.678f, 0x12345678u, 0xFFFFFFFFu, 3u}};
        return withHeap53([&](R5900Context *, auto &&seed) {
            for (const Case &c : cases)
            {
                seed();
                for (uint32_t off = 0; off < 0x100; off += 4)
                    put53(self + off, 0x5A5A5A5Au);
                std::memset(mem(parent), 0, 0x100);
                std::memset(mem(head), 0, 0x40);
                put53(parent + 0x48, head);
                put53(head, head);
                put53(head + 4, head);
                // the fixed pool of Common_AllocSortedNode: one free block
                const uint32_t pool = kData_FixedPool_2b6690;
                put53(pool + 0xC, 1u);
                put53(pool + 0x10, block);
                put53(block, 0u);
                for (uint32_t o = 4; o < 0x80; o += 4)
                    put53(block + o, 0xCCCCCCCCu);
                put53(src + 0xC0, c.count);
                put53(src + 0xD4, 0x40490FDBu);
                Game_InitParticleEffect_C03509(c.x, c.y, gptr<void>(self), gptr<void>(parent), gptr<void>(src), c.key, c.word8);
                GA2T_CHECK(w53(self + 0) == parent && w53(self + 4) == 0u && w53(self + 8) == c.word8);
                GA2T_CHECK(w53(self + 0xC) == floatBits53(c.x) && w53(self + 0x10) == floatBits53(c.y));
                GA2T_CHECK(w53(self + 0x14) == c.key && w53(self + 0x18) == kVtbl);
                // the node: the single block of the fixed pool, in the list of the parent's word +0x48
                GA2T_CHECK(w53(self + 0x1C) == block);
                GA2T_CHECK(w53(head) == block && w53(head + 4) == block);
                GA2T_CHECK(w53(block + 0x78) == kTag && w53(block + 0x7C) == self && w53(block + 0xC) == c.key && w53(block + 0x10) == 0x60000000u);
                // the record block of the second object built from (x - 320, y - 240, 0, 1)
                const uint32_t b = w53(self + 0x20);
                GA2T_CHECK(b != 0u && (b & 0xFu) == 0u);
                if (b != 0u)
                {
                    GA2T_CHECK(w53(b + 0) == floatBits53(c.x - 320.0f) && w53(b + 4) == floatBits53(c.y - 240.0f));
                    GA2T_CHECK(w53(b + 8) == 0u && w53(b + 0xC) == 0x3F800000u);
                    GA2T_CHECK(w53(b + 0x10) == src && w53(b + 0x24) == 0x40490FDBu);
                }
                GA2T_CHECK(w53(self + 0x24) == 0u && w53(self + 0x28) == 0u && w53(self + 0x2C) == 0x5A5A5A5Au);
                // the parent and the source are not written (but the list head)
                GA2T_CHECK(w53(parent + 0x48) == head && w53(src + 0xC0) == c.count);
            }
        });
    }
    GA2T_REGISTER(runW53ParticleEffect);

    // ------------------------------------------------------------------------------------------------ C02066
    int runW53SpecialParamsB()
    {
        using namespace t40;
        using namespace t44idx;
        // the generated data addresses against the listings' lui / addiu numbers (strings and the six float globals)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kNameAddr = pair(0x2E, 0xEC0), kKey0 = pair(0x2E, 0xED0), kKey5 = pair(0x2E, 0xF58), kGlob0 = pair(0x2D, -0x2ED8);
        constexpr uint32_t kKeys[6] = {pair(0x2E, 0xED0), pair(0x2E, 0xEF0), pair(0x2E, 0xF10), pair(0x2E, 0xF28), pair(0x2E, 0xF40), pair(0x2E, 0xF58)};
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kNameAddr = pair(0x30, -0x1E40), kKey0 = pair(0x30, -0x1E30), kKey5 = pair(0x30, -0x1DA8), kGlob0 = pair(0x2F, -0x6950);
        constexpr uint32_t kKeys[6] = {pair(0x30, -0x1E30), pair(0x30, -0x1E10), pair(0x30, -0x1DF0), pair(0x30, -0x1DD8), pair(0x30, -0x1DC0), pair(0x30, -0x1DA8)};
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kNameAddr = pair(0x2E, 0x2B60), kKey0 = pair(0x2E, 0x2B70), kKey5 = pair(0x2E, 0x2BF8), kGlob0 = pair(0x2D, -0x13B8);
        constexpr uint32_t kKeys[6] = {pair(0x2E, 0x2B70), pair(0x2E, 0x2B90), pair(0x2E, 0x2BB0), pair(0x2E, 0x2BC8), pair(0x2E, 0x2BE0), pair(0x2E, 0x2BF8)};
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kNameAddr = pair(0x31, -0x37F0), kKey0 = pair(0x31, -0x37E0), kKey5 = pair(0x31, -0x3758), kGlob0 = pair(0x2F, 0x7760);
        constexpr uint32_t kKeys[6] = {pair(0x31, -0x37E0), pair(0x31, -0x37C0), pair(0x31, -0x37A0), pair(0x31, -0x3788), pair(0x31, -0x3770), pair(0x31, -0x3758)};
#else
        constexpr uint32_t kNameAddr = pair(0x30, -0xA10), kKey0 = pair(0x30, -0xA00), kKey5 = pair(0x30, -0x978), kGlob0 = pair(0x2F, -0x58A0);
        constexpr uint32_t kKeys[6] = {pair(0x30, -0xA00), pair(0x30, -0x9E0), pair(0x30, -0x9C0), pair(0x30, -0x9A8), pair(0x30, -0x990), pair(0x30, -0x978)};
#endif
        (void)kKey0;
        (void)kKey5;
        GA2T_CHECK(kData_Str_C02066_SPECIAL_PARAMS == kNameAddr);
        GA2T_CHECK(kData_Param_C02066_SPATTACK_START_RANGE_MAX == kGlob0 && kData_Param_C02066_SPATTACK_FINISH_LAG == kGlob0 + 20);
        const uint32_t keyAddr[6] = {kData_Str_C02066_SPATTACK_START_RANGE_MAX, kData_Str_C02066_SPATTACK_START_RANGE_MIN, kData_Str_C02066_SPATTACK_MAX_TIME,
                                     kData_Str_C02066_SPATTACK_FIRE_ANGLE, kData_Str_C02066_SPATTACK_START_LAG, kData_Str_C02066_SPATTACK_FINISH_LAG};
        for (int i = 0; i < 6; ++i)
            GA2T_CHECK(keyAddr[i] == kKeys[i]);
        const char *const names[6] = {"SPATTACK_START_RANGE_MAX", "SPATTACK_START_RANGE_MIN", "SPATTACK_MAX_TIME", "SPATTACK_FIRE_ANGLE", "SPATTACK_START_LAG", "SPATTACK_FINISH_LAG"};
        GEnv f;
        const int before = counters().failures;
        setupLibc();
        putText(kData_Str_C02066_SPECIAL_PARAMS, "SPECIAL_PARAMS");
        for (int i = 0; i < 6; ++i)
            putText(keyAddr[i], names[i]);
        const char *const sets[][6] = {{"123.5", "-2.25", "0.1", "1e3", "7", "-0.001"},
                                       {"3.25", "100", "-100.75", "0.5", "2.5", "16777217"},
                                       {nullptr, "4", nullptr, "5", nullptr, "6"},
                                       {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}};
        for (const auto &set : sets)
        {
            Section secs[2]{{"OTHER", {{"SPATTACK_MAX_TIME", "99"}}}, {"SPECIAL_PARAMS", {}}};
            for (int i = 0; i < 6; ++i)
                if (set[i])
                    secs[1].entries.push_back({names[i], set[i]});
            buildTable({secs[0], secs[1]});
            for (int i = 0; i < 6; ++i)
                wr(kGlob0 + 4u * static_cast<uint32_t>(i), 0xA5A5A5A5u);
            f.enter(0u); // a fresh scheduler turn: the float parser spins many cycles
            Game_LoadSpecialParamsB_C02066(gptr<CIdxRead>(kReader));
            for (int i = 0; i < 6; ++i)
            {
                const uint32_t expected = set[i] ? floatBits53(narrow53(std::strtod(set[i], nullptr))) : 0u;
                GA2T_CHECK(rd(kGlob0 + 4u * static_cast<uint32_t>(i)) == expected);
            }
            GA2T_CHECK((rd(kReader + 4) & 2) == 0 && rd(kReader + 8) == 0); // the section is closed again
        }
        // a table without the section: every global is overwritten with the default 0
        buildTable({Section{"OTHER", {{"SPATTACK_MAX_TIME", "99"}}}});
        for (int i = 0; i < 6; ++i)
            wr(kGlob0 + 4u * static_cast<uint32_t>(i), 0xA5A5A5A5u);
        f.enter(0u);
        Game_LoadSpecialParamsB_C02066(gptr<CIdxRead>(kReader));
        for (int i = 0; i < 6; ++i)
            GA2T_CHECK(rd(kGlob0 + 4u * static_cast<uint32_t>(i)) == 0u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53SpecialParamsB);

    // ------------------------------------------------------------------------------------------------ C03998
    int runW53SumListSpan()
    {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffValue = 0x9E;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t kOffValue = 0x6A;
#else
        constexpr uint32_t kOffValue = 0x5E;
#endif
        constexpr uint32_t self = 0x00800000u, list = 0x00900000u, nodes = 0x00910000u;
        installArena();
        const int before = counters().failures;
        // six nodes in a circular list around the sentinel at list + 0x10: next at +0, previous at +4
        struct Node
        {
            uint16_t type;
            int16_t value;
        };
        const Node tab[6] = {{1, 5}, {4, 99}, {2, 99}, {0xFFFF, 99}, {1, static_cast<int16_t>(0x8000)}, {3, 99}};
        const int32_t sums[6] = {5, 5, 6, 6, 6 - 32768, 6 - 32768 + 1};
        auto build = [&](uint32_t count, uint32_t shown) {
            installArena();
            ::ga2::store<uint32_t>(self + 4, list);
            ::ga2::store<uint32_t>(self + 0x10, 0x7777u);
            ::ga2::store<uint32_t>(list + 0x18, count);
            const uint32_t sentinel = list + 0x10;
            for (uint32_t i = 0; i < shown; ++i)
            {
                const uint32_t a = nodes + 0x100u * i;
                ::ga2::store<uint32_t>(a, i + 1 < shown ? a + 0x100u : sentinel);
                ::ga2::store<uint32_t>(a + 4, i == 0 ? sentinel : a - 0x100u);
                ::ga2::store<uint16_t>(a + 0xA, tab[i].type);
                // the three per-disc value offsets: only the listing's one holds the value
                for (uint32_t off : {0x5Eu, 0x6Au, 0x9Eu})
                    ::ga2::store<uint16_t>(a + off, off == kOffValue ? static_cast<uint16_t>(tab[i].value) : static_cast<uint16_t>(0x0123u));
            }
            ::ga2::store<uint32_t>(sentinel, shown ? nodes : sentinel);
            ::ga2::store<uint32_t>(sentinel + 4, shown ? nodes + 0x100u * (shown - 1) : sentinel);
        };
        auto sum = [&](int64_t index) { return Game_SumListSpanValues_C03998(gptr<void>(self), index); };
        build(6, 6);
        for (int64_t i = 0; i < 5; ++i)
            GA2T_CHECK(sum(i) == sums[i]);
        // an index not below count - 1: the word +0x10 of self; a negative one: 0 (the whole 64-bit register)
        const int64_t negatives[] = {-1, -5, -0x100000000ll, -0x7FFFFFFFFFFFFFFFll, static_cast<int64_t>(0x8000000000000000ull), static_cast<int64_t>(0xFFFFFFFF00000001ull)};
        for (int64_t i : {5ll, 6ll, 100ll, 0x7FFFFFFFll, 0x100000000ll, 0x100000001ll, 0x7FFFFFFFFFFFFFFFll})
            GA2T_CHECK(sum(i) == 0x7777);
        for (const int64_t i : negatives)
            GA2T_CHECK(sum(i) == 0);
        // the word +0x10 as a negative int
        ::ga2::store<uint32_t>(self + 0x10, 0xFFFFFFF0u);
        GA2T_CHECK(sum(7) == -16);
        // no nodes: 0, whatever the index
        build(0, 0);
        for (int64_t i : {0ll, 1ll, -1ll, 0x100000000ll})
            GA2T_CHECK(sum(i) == 0);
        // one node: any index is not below count - 1 = 0 except the negative ones
        build(1, 1);
        GA2T_CHECK(sum(0) == 0x7777 && sum(1) == 0x7777 && sum(-1) == 0);
        // two nodes: index 0 is the first node only
        build(2, 2);
        GA2T_CHECK(sum(0) == 5 && sum(1) == 0x7777);
        // a count with the top bit (the count - 1 is a 32-bit sum): 0x80000000 gives the limit 0x7FFFFFFF
        build(6, 6);
        ::ga2::store<uint32_t>(list + 0x18, 0x80000000u);
        GA2T_CHECK(sum(0x7FFFFFFFll) == 0x7777);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW53SumListSpan);
} // namespace tests
GA2_END_DISC_NS
