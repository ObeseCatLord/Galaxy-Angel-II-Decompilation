// t168: art-free tests of the Asn VM frees (C07242, C07248, C04518), the discarded format (C01402), the two destructors
// (C03918, C02329), the hinted map insert (C06482), the turns and the cone search (C03070, C03129, C03130). Expected values
// are host models of the listings; library callees (acosf, the quaternion routines) are used as the references.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_wave_t131.h"
#include "ga2/data_addr_wave_t40.h"
#include "ga2/data_addr_wave_t154.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t168.h"
#include "w_t157_support.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace t157test;

    namespace
    {
        constexpr uint32_t kHeapBlock168 = 0x00a00000u, kHeapSize168 = 0x20000u, kObj168 = 0x00b00000u;

        struct Restore168
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~Restore168() { ::ga2::g_env.ctx = old; }
        };
        uint32_t bits168(float f) { return floatBitsOf(f); }
        void putF168(uint32_t at, float f) { put32(at, bits168(f)); }
        float getF168(uint32_t at) { return floatOf(get32(at)); }
        void putQuad168(uint32_t at, const float (&v)[4])
        {
            for (uint32_t i = 0; i < 4u; ++i)
                putF168(at + 4u * i, v[i]);
        }
        bool sameQuad168(uint32_t at, const float (&v)[4])
        {
            bool same = true;
            for (uint32_t i = 0; i < 4u; ++i)
                same = same && get32(at + 4u * i) == bits168(v[i]);
            return same;
        }
        uint32_t allocate168(uint32_t bytes) { return tests::t57env::allocate57(bytes).addr; }
        std::vector<uint8_t> image168()
        {
            std::vector<uint8_t> out(mem(kData_Heap_Default - 0x100u), mem(kData_Heap_Default - 0x100u) + 0x300u);
            out.insert(out.end(), mem(kHeapBlock168), mem(kHeapBlock168) + kHeapSize168 + 0x40u);
            return out;
        }
        void restore168(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300u);
            std::memcpy(mem(kHeapBlock168), image.data() + 0x300u, kHeapSize168 + 0x40u);
        }
    }

    // ---------------------------------------------------------------- C07242 / C07248 / C04518
    int runW168AsnFree()
    {
        const int before = counters().failures;
        Restore168 restore;
#if GA2_FAMILY_IS(A)
        {
            const std::vector<std::vector<unsigned>> shapes{{}, {0u}, {1u}, {0u, 3u, 0u, 2u, 0u}, {2u, 0u, 1u}};
            for (const bool guest : {false, true})
                for (const auto &shape : shapes)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    seedHeap(kData_Heap_Default, kHeapBlock168, kHeapSize168);
                    env.prepare();
                    const uint32_t table = allocate168(0x20u), array = allocate168(0x40u);
                    std::vector<uint32_t> order;
                    for (uint32_t i = 0; i < shape.size(); ++i)
                    {
                        std::vector<uint32_t> chain;
                        for (unsigned n = 0; n < shape[i]; ++n)
                            chain.push_back(allocate168(0x20u));
                        for (size_t n = 0; n < chain.size(); ++n)
                            put32(chain[n] + 0xcu, n + 1 < chain.size() ? chain[n + 1] : 0u);
                        put32(array + 4u * i, chain.empty() ? 0u : chain[0]);
                        order.insert(order.end(), chain.begin(), chain.end());
                    }
                    put32(table + 4u, static_cast<uint32_t>(shape.size()));
                    put32(table + 0xcu, array);
                    order.push_back(array);
                    order.push_back(table);
                    put32(kData_Word_AsnFreeCount_t157, 100u);
                    const auto start = image168();
                    for (const uint32_t block : order)
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block), kData_Str_AsnMemFile_t157, 0x3du);
                    const auto expected = image168();
                    restore168(start);
                    env.prepare();
                    const uint64_t got = invoke<&Asn_DestroyChainTable_C07242>(env, guest, kAddr_Asn_DestroyChainTable_C07242,
                                                                               gptr<void>(table));
                    GA2T_CHECK(static_cast<uint32_t>(got) == 100u + order.size());
                    GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == 100u + order.size());
                    GA2T_CHECK(image168() == expected);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }
#endif
        for (const bool guest : {false, true})
        {
            const auto one = [&](auto call) {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return;
                seedHeap(kData_Heap_Default, kHeapBlock168, kHeapSize168);
                env.prepare();
                const uint32_t block = allocate168(0x40u);
                put32(kData_Word_AsnFreeCount_t157, 7u);
                const auto start = image168();
                (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(block), kData_Str_AsnMemFile_t157, 0x3du);
                const auto expected = image168();
                restore168(start);
                env.prepare();
                GA2T_CHECK(call(env, block) == 0u);
                GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == 8u && image168() == expected);
                GA2T_CHECK(!guest || env.preserved());
            };
#if GA2_FAMILY_IS(A)
                one([&](Env &env, uint32_t block) {
                    return invoke<&Asn_VmFreeOperand_C07248>(env, guest, kAddr_Asn_VmFreeOperand_C07248, gptr<void>(kObj168),
                                                             gptr<void>(block));
                });
#else
                one([&](Env &env, uint32_t block) {
                    return invoke<&Asn_VmFreeOperand_C04518>(env, guest, kAddr_Asn_VmFreeOperand_C04518, gptr<void>(kObj168),
                                                             gptr<void>(block));
                });
#endif
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168AsnFree);

    // ---------------------------------------------------------------- C01402
    int runW168Format()
    {
        const int before = counters().failures;
        Restore168 restore;
        constexpr uint32_t kFmt = 0x00902000u, kStr = 0x00903000u;
        for (const bool guest : {false, true})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            seedStdio();
            env.prepare();
            putText(kFmt, "%x %s %x %x %x|");
            putText(kStr, "text");
            const uint64_t got = invoke<&Game_FormatDiscarded_C01402>(
                env, guest, kAddr_Game_FormatDiscarded_C01402, uint64_t(1), uint64_t(2), gptr<const char>(kFmt), uint64_t(0x1a),
                uint64_t(kStr), uint64_t(0x2b), uint64_t(0x3c), uint64_t(0x4d), 1.5f, 2.5f, 3.5f, 4.5f, 5.5f, 6.5f, 7.5f, 8.5f);
            const std::string expected = "1a text 2b 3c 4d|";
            GA2T_CHECK(static_cast<int32_t>(got) == static_cast<int32_t>(expected.size()));
            const uint32_t sp = kStack - 0x480u;
            GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(sp))) == expected);
            GA2T_CHECK(get32(sp + 0x400u) == sp + 0x458u && *mem(sp + 0x3ffu) == 0u);
            GA2T_CHECK(get64(sp + 0x458u) == 0x1au && get64(sp + 0x478u) == 0x4du);
            for (uint32_t i = 0; i < 8u; ++i)
                GA2T_CHECK(get32(sp + 0x438u + 4u * i) == bits168(1.5f + static_cast<float>(i)));
            GA2T_CHECK(get(env.ctx, 29u) == kStack);
            GA2T_CHECK(!guest || env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168Format);

    // ---------------------------------------------------------------- C03918
    int runW168ReleaseRecords()
    {
        const int before = counters().failures;
        Restore168 restore;
        for (const bool guest : {false, true})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            seedHeap(kData_Heap_Default, kHeapBlock168, kHeapSize168);
            env.prepare();
            const uint32_t self = kObj168, vtable = kObj168 + 0x200u, allocator = kObj168 + 0x300u;
            put16(vtable + 8u, static_cast<uint16_t>(-16));
            put32(vtable + 0xcu, stubAddress(0));
            put32(allocator, 0x80005555u);
            put32(allocator + 8u, stubAddress(1));
            std::vector<std::pair<unsigned, uint32_t>> calls; // stub, first argument of interest
            std::vector<uint32_t> records;
            for (uint32_t slot = 0; slot < 16u; ++slot)
                put32(self + 0x18u + 4u * slot, 0u);
            for (const uint32_t slot : {0u, 5u, 15u})
            {
                const uint32_t record = allocate168(0xc0u);
                records.push_back(record);
                put32(self + 0x18u + 4u * slot, record);
                for (uint32_t i = 0; i < 12u; ++i)
                {
                    const uint32_t anim = kObj168 + 0x1000u + 0x20u * (slot * 12u + i);
                    put32(anim + 0x10u, allocator);
                    put32(record + 0x88u + 4u * i, anim);
                    const bool hasObject = ((slot + i) % 3u) != 0u;
                    const uint32_t object = kObj168 + 0x4000u + 0x20u * (slot * 12u + i);
                    put32(object + 8u, vtable);
                    put32(record + 0x58u + 4u * i, hasObject ? object : 0u);
                    if (hasObject)
                        calls.push_back({0u, object - 16u});
                    calls.push_back({1u, anim});
                }
            }
            put32(self + 0x58u, 0x77777777u); // past the sixteen slots
            const auto start = image168();
            for (const uint32_t record : records)
                (void)C00060(gptr<void>(record));
            const auto expected = image168();
            restore168(start);
            env.prepare();
            if (guest)
            {
                set(env.ctx, 4u, self);
                env.ctx.pc = kAddr_Game_ReleaseAnimRecords_C03918;
                ::ga2::abi::callin<&Game_ReleaseAnimRecords_C03918, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                GA2T_CHECK(env.preserved());
            }
            else
                Game_ReleaseAnimRecords_C03918(gptr<void>(self));
            GA2T_CHECK(stubs().seen.size() == calls.size());
            for (size_t i = 0; i < calls.size() && i < stubs().seen.size(); ++i)
            {
                const Seen &s = stubs().seen[i];
                GA2T_CHECK(s.stub == calls[i].first);
                if (calls[i].first == 0u)
                    GA2T_CHECK(static_cast<uint32_t>(s.a0) == calls[i].second && s.a1 == 3u);
                else
                    GA2T_CHECK(static_cast<uint32_t>(s.a0) == 0x80005555u && static_cast<uint32_t>(s.a1) == calls[i].second);
            }
            for (uint32_t slot = 0; slot < 16u; ++slot)
                GA2T_CHECK(get32(self + 0x18u + 4u * slot) == 0u);
            GA2T_CHECK(get32(self + 0x58u) == 0x77777777u);
            GA2T_CHECK(image168() == expected);
            GA2T_CHECK(get(env.ctx, 29u) == kStack);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168ReleaseRecords);

    // ---------------------------------------------------------------- C02329
    int runW168EnemyUnitModelDtor()
    {
        const int before = counters().failures;
        Restore168 restore;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kCount = 0x6cu, kModels = 0x70u;
        constexpr bool kShared = true;
#else
        constexpr uint32_t kCount = 0x70u, kModels = 0x74u;
        constexpr bool kShared = false;
#endif
        for (const bool guest : {false, true})
            for (const uint32_t flags : {0u, 1u, 2u, 3u})
                for (const bool buffered : {false, true})
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    seedHeap(kData_Heap_Default, kHeapBlock168, kHeapSize168);
                    env.prepare();
                    const uint32_t self = allocate168(0x100u);
                    std::memset(mem(self), 0, 0x100u);
                    const uint32_t buffer = buffered ? allocate168(0x40u) : 0u;
                    put32(self + 8u, buffer);
                    put32(self + 0xcu, buffer); // an empty vector
                    put32(self + kCount, 3u);
                    const uint32_t model = kObj168 + 0x100u, table = kObj168 + 0x8000u;
                    put32(self + kModels + 4u, model);
                    put32(kData_Word_C00090_HandleTable_t131, table); // an empty handle table
                    const uint32_t allocator = kObj168 + 0x300u, animA = kObj168 + 0x400u, animB = kObj168 + 0x440u;
                    put32(allocator, 0x1234u);
                    put32(allocator + 8u, stubAddress(1));
                    put32(animA + 0x10u, allocator);
                    put32(animB + 0x10u, allocator);
                    const uint32_t pool = kData_Obj_NodePool_C00038, freeNode = kObj168 + 0x500u, node = kObj168 + 0x600u;
                    if constexpr (kShared)
                    {
                        put32(pool + 8u, freeNode);
                        put32(pool + 0xcu, 0u);
                        put32(pool + 0x10u, 0u);
                        put32(pool + 0x14u, 0u);
                        put32(kData_Ptr_SharedNode_t168, node);
                        put32(kData_Word_SharedAnimA_t168, animA);
                        put32(kData_Word_SharedAnimB_t168, animB);
                    }
                    const auto start = image168();
                    if constexpr (kShared)
                        (void)Common_PoolPushNode_C00038(gptr<void>(pool), kAddr_Common_ReleasePoolNode_C00195 - 0x20u, node,
                                                         0u, 2u);
                    if (buffered)
                        (void)C00024(gptr<void>(kData_Heap_EnemyModel_t168), gptr<void>(buffer), kData_Str_Repalloc_t168, 0x86u);
                    if (flags & 1u)
                        (void)C00060(gptr<void>(self));
                    auto expected = image168();
                    restore168(start);
                    env.prepare();
                    if (guest)
                    {
                        set(env.ctx, 4u, self);
                        set(env.ctx, 5u, flags);
                        env.ctx.pc = kAddr_CEnemyUnitModel_vfn_1;
                        ::ga2::abi::callin<&CEnemyUnitModel_vfn_1, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                        GA2T_CHECK(env.preserved());
                    }
                    else
                        CEnemyUnitModel_vfn_1(gptr<void>(self), flags);
                    if (!(flags & 1u))
                    {
                        GA2T_CHECK(get32(self) == kData_Vtable_SLGModel_t168);
                        // the object's own words are not part of the heap state the reference made
                        std::memcpy(expected.data() + 0x300u + (self - kHeapBlock168), mem(self), 0x100u);
                    }
                    GA2T_CHECK(image168() == expected);
                    if constexpr (kShared)
                    {
                        GA2T_CHECK(stubs().seen.size() == 2u);
                        if (stubs().seen.size() == 2u)
                            GA2T_CHECK(static_cast<uint32_t>(stubs().seen[0].a1) == animA &&
                                       static_cast<uint32_t>(stubs().seen[1].a1) == animB);
                        GA2T_CHECK(get32(kData_Ptr_SharedNode_t168) == 0u);
                        GA2T_CHECK(get32(freeNode + 8u) == node && get32(pool + 0xcu) == freeNode);
                    }
                    else
                        GA2T_CHECK(stubs().seen.empty());
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168EnemyUnitModelDtor);

    // ---------------------------------------------------------------- C06482
    int runW168MapInsertHint()
    {
        const int before = counters().failures;
        Restore168 restore;
        constexpr uint32_t kTree = kObj168, kHeader = kObj168 + 0x40u, kResult = kObj168 + 0x80u, kKey = kObj168 + 0x90u,
                           kHint = kObj168 + 0xa0u;
        for (const bool guest : {false, true})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            seedHeap(kData_Heap_Default, kHeapBlock168, kHeapSize168);
            std::memset(mem(kTree), 0, 0x100u);
            put32(kTree + 4u, kHeader);
            put32(kHeader + 8u, kHeader);
            put32(kHeader + 0xcu, kHeader);
            std::map<int32_t, uint32_t> model;
            Rng rng(168u);
            // the leading keys reach the arms at an empty tree, begin() and end(); the rest use random hints
            const int32_t first[] = {50, 40, 60, 60, 40, 45, 70, -3, 0x7fffffff, static_cast<int32_t>(0x80000000u)};
            for (unsigned step = 0; step < 120u; ++step)
            {
                const int32_t key = step < 10u ? first[step] : static_cast<int32_t>(rng.below(90u)) - 20;
                uint32_t hint = kHeader;
                const unsigned mode = step < 10u ? (step % 2u) : rng.below(4u);
                if (!model.empty())
                {
                    if (mode == 0u)
                        hint = model.begin()->second;
                    else if (mode == 2u)
                    {
                        const auto it = model.lower_bound(key);
                        hint = it == model.end() ? kHeader : it->second;
                    }
                    else if (mode == 3u)
                    {
                        auto it = model.begin();
                        std::advance(it, rng.below(static_cast<uint32_t>(model.size())));
                        hint = it->second;
                    }
                }
                else
                    hint = get32(kHeader + 8u);
                put32(kHint, hint);
                put32(kKey, static_cast<uint32_t>(key));
                put32(kKey + 4u, static_cast<uint32_t>(key) ^ 0x5a5a5a5au);
                put32(kResult, 0xddddddddu);
                env.prepare();
                const uint64_t got = invoke<&Game_PairMapInsertHint_C06482>(
                    env, guest, kAddr_Game_PairMapInsertHint_C06482, uint64_t{kResult}, gptr<void>(kTree), gptr<void>(kHint),
                    gptr<const void>(kKey));
                GA2T_CHECK(got == kResult);
                const uint32_t node = get32(kResult);
                const auto found = model.find(key);
                if (found != model.end())
                    GA2T_CHECK(node == found->second);
                else
                {
                    GA2T_CHECK(node >= kHeapBlock168 && get32(node + 0x10u) == static_cast<uint32_t>(key));
                    GA2T_CHECK(get32(node + 0x14u) == (static_cast<uint32_t>(key) ^ 0x5a5a5a5au));
                    model[key] = node;
                }
                GA2T_CHECK(get32(kTree + 8u) == model.size());
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                GA2T_CHECK(!guest || env.preserved());
                std::vector<int32_t> order, expect;
                const auto walk = [&](const auto &self, uint32_t at) -> void {
                    if (at == 0u || order.size() > 200u)
                        return;
                    self(self, get32(at + 8u));
                    order.push_back(static_cast<int32_t>(get32(at + 0x10u)));
                    self(self, get32(at + 0xcu));
                };
                walk(walk, get32(kHeader + 4u));
                for (const auto &entry : model)
                    expect.push_back(entry.first);
                GA2T_CHECK(order == expect);
                GA2T_CHECK(get32(kHeader + 8u) == model.begin()->second && get32(kHeader + 0xcu) == model.rbegin()->second);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168MapInsertHint);

    // ---------------------------------------------------------------- C03070 / C03129
    namespace
    {
        struct V168
        {
            float v[4];
        };
        float dot3_168(const V168 &a, const V168 &b)
        {
            const float px = a.v[0] * b.v[0], py = a.v[1] * b.v[1], pz = a.v[2] * b.v[2];
            float sum = px + py;
            sum = sum + pz;
            return sum;
        }
        V168 unit168(const V168 &a)
        {
            const float q = 1.0f / std::sqrt(dot3_168(a, a));
            return V168{{a.v[0] * q, a.v[1] * q, a.v[2] * q, 0.0f}};
        }
        float angle168(const V168 &a, const V168 &b)
        {
            const float la = std::sqrt(dot3_168(a, a)), lb = std::sqrt(dot3_168(b, b));
            if (!(0.0f < la && 0.0f < lb))
                return 0.0f;
            const float product = la * lb;
            float c = dot3_168(a, b) / product;
            if (!(c < 1.0f))
                c = 1.0f;
            else if (c < -1.0f)
                c = -1.0f;
            return Libc_acosf_C05483(c);
        }
    }

    int runW168Turns()
    {
        const int before = counters().failures;
        Restore168 restore;
        constexpr uint32_t kOut = kObj168, kIn = kObj168 + 0x100u, kFrom = kObj168 + 0x200u, kTo = kObj168 + 0x210u,
                           kQuat = kObj168 + 0x300u, kAxis = kObj168 + 0x320u, kMatrix = kObj168 + 0x340u;
        struct Case
        {
            V168 row2, from, to;
            float limit;
        };
        const Case cases[]{
            {{{0, 0, 1, 0}}, {{1, 2, 3, 1}}, {{4, 3, 5, 1}}, 0.25f},
            {{{0, 0, 2, 0}}, {{0, 0, 0, 1}}, {{1, 0, 1, 1}}, 3.0f},
            {{{0.6f, 0.0f, 0.8f, 0}}, {{5, 5, 5, 1}}, {{-2, 7, 1, 1}}, 0.5f},
            {{{0, 0, 1, 0}}, {{0, 0, 0, 1}}, {{0, 0, 9, 1}}, 0.5f},     // parallel: no axis
            {{{0, 0, 1, 0}}, {{1, 1, 1, 1}}, {{1, 1, 1, 1}}, 0.5f},     // no difference
            {{{0, 0, 1, 0}}, {{0, 0, 0, 1}}, {{1, 0, 0, 1}}, floatOf(0x3A83126Eu)}, // not above the constant
            {{{0, 0, 1, 0}}, {{0, 0, 0, 1}}, {{1, 0, 0, 1}}, 0.001f},              // 0.001f itself is above it
            {{{0, 0, 1, 0}}, {{0, 0, 0, 1}}, {{1, 0, 0, 1}}, -1.0f},
        };
        const auto run = [&](auto fn, uint32_t entry, bool toward) {
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    env.prepare();
                    V168 rows[4]{{{1, 0, 0, 0}}, {{0, 1, 0, 0}}, c.row2, {{10, 20, 30, 1}}};
                    for (uint32_t r = 0; r < 4u; ++r)
                        putQuad168(kIn + 16u * r, rows[r].v);
                    putQuad168(kFrom, c.from.v);
                    putQuad168(kTo, c.to.v);
                    std::memset(mem(kOut), 0x5a, 0x40u);
                    const V168 diff{{c.to.v[0] - c.from.v[0], c.to.v[1] - c.from.v[1], c.to.v[2] - c.from.v[2], c.to.v[3]}};
                    float turn = c.limit;
                    if (toward)
                    {
                        const float angle = angle168(c.row2, diff);
                        turn = c.limit < angle ? c.limit : angle;
                    }
                    const V168 &a = c.row2;
                    const V168 cross{{a.v[1] * diff.v[2] - diff.v[1] * a.v[2], a.v[2] * diff.v[0] - diff.v[2] * a.v[0],
                                      a.v[0] * diff.v[1] - diff.v[0] * a.v[1], 0.0f}};
                    const float small = floatOf(0x3A83126Eu); // the listing's constant, one step below 0.001f
                    const bool turns = small < turn && small < std::sqrt(dot3_168(cross, cross));
                    V168 expected[4];
                    if (turns)
                    {
                        const V168 axis = unit168(cross);
                        std::memset(mem(kQuat), 0, 0x80u);
                        putQuad168(kAxis, axis.v);
                        const float identity[4][4]{{1, 0, 0, 0}, {0, 1, 0, 0}, {0, 0, 1, 0}, {0, 0, 0, 1}};
                        for (uint32_t r = 0; r < 4u; ++r)
                            putQuad168(kMatrix + 16u * r, identity[r]);
                        Axl_AxisAngleToQuat(gptr<float>(kQuat), gptr<float>(kAxis), turn);
                        Axl_QuatToMatrix(gptr<float>(kMatrix), gptr<float>(kQuat));
                        V168 m[4];
                        for (uint32_t r = 0; r < 3u; ++r)
                        {
                            V168 row;
                            for (uint32_t i = 0; i < 4u; ++i)
                                row.v[i] = getF168(kMatrix + 16u * r + 4u * i);
                            m[r] = unit168(row);
                        }
                        m[3] = V168{{0, 0, 0, 1}};
                        for (uint32_t r = 0; r < 4u; ++r)
                            for (uint32_t i = 0; i < 4u; ++i)
                            {
                                float acc = m[0].v[i] * rows[r].v[0];
                                acc = acc + m[1].v[i] * rows[r].v[1];
                                acc = acc + m[2].v[i] * rows[r].v[2];
                                expected[r].v[i] = acc + m[3].v[i] * rows[r].v[3];
                            }
                        expected[3] = rows[3];
                    }
                    env.prepare();
                    if (guest)
                    {
                        set(env.ctx, 4u, kOut);
                        set(env.ctx, 5u, kIn);
                        set(env.ctx, 6u, kFrom);
                        set(env.ctx, 7u, kTo);
                        env.ctx.f[12] = c.limit;
                        env.ctx.pc = entry;
                        fn(true, env);
                    }
                    else
                        fn(false, env);
                    for (uint32_t r = 0; r < 4u; ++r)
                    {
                        if (turns)
                            GA2T_CHECK(sameQuad168(kOut + 16u * r, expected[r].v));
                        else
                            for (uint32_t i = 0; i < 4u; ++i)
                                GA2T_CHECK(get32(kOut + 16u * r + 4u * i) == 0x5a5a5a5au);
                    }
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                }
        };
#if !GA2_FAMILY_IS(A)
        if constexpr (kOnDisc_Game_TurnMatrixByStep_C03070)
        {
            unsigned index = 0;
            const auto next = [&](bool guest, Env &env) {
                if (guest)
                    ::ga2::abi::callin<&Game_TurnMatrixByStep_C03070, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                else
                    Game_TurnMatrixByStep_C03070(gptr<float>(kOut), gptr<float>(kIn), gptr<float>(kFrom), gptr<float>(kTo),
                                                 cases[index % std::size(cases)].limit);
                ++index;
            };
            run(next, kAddr_Game_TurnMatrixByStep_C03070, false);
        }
        if constexpr (kOnDisc_Game_TurnMatrixToward_C03129)
        {
            unsigned index = 0;
            const auto next = [&](bool guest, Env &env) {
                if (guest)
                    ::ga2::abi::callin<&Game_TurnMatrixToward_C03129, 0u>(::ga2::g_arena, &env.ctx, &env.scope.runtime);
                else
                    Game_TurnMatrixToward_C03129(gptr<float>(kOut), gptr<float>(kIn), gptr<float>(kFrom), gptr<float>(kTo),
                                                 cases[index % std::size(cases)].limit);
                ++index;
            };
            run(next, kAddr_Game_TurnMatrixToward_C03129, true);
        }
#else
        (void)run;
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168Turns);

    // ---------------------------------------------------------------- C03130
    int runW168NearestInCone()
    {
        const int before = counters().failures;
        Restore168 restore;
#if !GA2_FAMILY_IS(A)
        if constexpr (kOnDisc_Game_FindNearestInCone_C03130)
        {
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t kLast = 0x308u, kAlive = 0x3ECu, kCount = 0x208u, kTab = 0x76Cu;
#else
            constexpr uint32_t kLast = 0x2B8u, kAlive = 0x3BCu, kCount = 0x204u, kTab = 0x6A8u;
#endif
            constexpr uint32_t kGame = 0x00b00000u, kSelf = 0x00b10000u, kPos = 0x00b10400u, kView = 0x00b10500u,
                               kRecords = 0x00b20000u;
            const auto record = [](uint32_t i) { return kRecords + 0x1000u * i; };
            struct Obj
            {
                V168 position;
                bool alive;
                int32_t count;
                bool slot;
            };
            const Obj objects[]{
                {{{0, 0, 100, 1}}, true, 1, true},   // ahead, far
                {{{0, 0, 10, 1}}, true, 1, false},   // nearest, no slot flag
                {{{1, 0, 30, 1}}, true, 1, true},    // ahead, near
                {{{0, 0, 20, 1}}, false, 1, true},   // dead
                {{{0, 0, 15, 1}}, true, 0, true},    // no count left
                {{{40, 0, 1, 1}}, true, 5, true},    // far off the direction
                {{{0, 0, 0, 1}}, true, 2, true},     // at the position: the angle counts as 0
            };
            constexpr uint32_t n = 7u;
            struct Case
            {
                uint32_t used; // objects 0 .. used-1
                uint64_t exclude;
                float maxAngle;
                int expect; // -1: exclude
            };
            const Case cases[]{{0u, 0x123u, 1.0f, -1},          {1u, 0u, 1.0f, 0},          {3u, 0u, 1.0f, 2},
                               {3u, record(2), 1.0f, 0},        {3u, 0x100000000ull + record(2), 1.0f, 2},
                               {6u, 0u, 1.0f, 2},               {6u, 0u, 0.01f, 0},         {6u, 0u, 0.0f, -1},
                               {6u, 0u, 3.0f, 2},               {7u, 0u, 1.0f, 6},          {7u, record(6), 1.0f, 2}};
            for (const bool guest : {false, true})
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    env.prepare();
                    put32(kData_Ptr_AimManager_t168, kGame);
                    put32(kData_Float_AimBest_t168, bits168(1.0e30f));
                    put32(kGame + kLast, c.used - 1u);
                    put32(kSelf + 0x174u, 1u);
                    const float origin[4]{0, 0, 0, 1}, direction[4]{0, 0, 1, 0};
                    putQuad168(kPos, origin);
                    putQuad168(kView + 0x20u, direction);
                    for (uint32_t i = 0; i < n; ++i)
                    {
                        const uint32_t at = record(i);
                        put32(kGame + 0x178u + 4u * i, at);
                        putQuad168(at + 0x190u, objects[i].position.v);
                        put32(at + 0x174u, i);
                        put32(at + kAlive, objects[i].alive ? 1u : 0u);
                        put32(at + kCount, static_cast<uint32_t>(objects[i].count));
                        // Game_IsSlotFlagA also wants the alive word; its table word decides the rest
                        put32(kGame + kTab + 4u * (3u + i), objects[i].slot ? 1u : 0u);
                    }
                    // a pointer word of the game the slot flag reads
                    put32(kData_GamePtr_2cca6c, kGame);
                    const uint64_t got = invoke<&Game_FindNearestInCone_C03130>(
                        env, guest, kAddr_Game_FindNearestInCone_C03130, gptr<void>(kSelf), c.exclude, gptr<float>(kPos),
                        gptr<float>(kView), c.maxAngle);
                    const uint64_t expected = c.expect < 0 ? c.exclude : uint64_t{record(static_cast<uint32_t>(c.expect))};
                    GA2T_CHECK(got == expected);
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                    GA2T_CHECK(!guest || env.preserved());
                }
        }
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW168NearestInCone);
}
GA2_END_DISC_NS
