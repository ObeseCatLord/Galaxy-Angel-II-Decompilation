// t166: art-free tests of the DMA channel brackets, sceMpegAddBs, the masked task group insert / erase, the chained table
// walk, AxlFrameAttach, the small game routines and the two float routines. Expected values are written from the listings.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t151.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t166.h"
#include "ga2/data_addr_wave_t34.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/fpu.h"
#include "ga2/types/CIdxRead.h"
#include "w_strtod_env.h"
#include "w_t157_support.h"
#include "w_t57_env.h"

#include <cmath>
#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace t166
    {
        using ::ga2::gptr;
        using namespace t157test;

        constexpr uint32_t kA = 0x00a40000u, kB = 0x00a50000u;
        uint64_t sign(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
        uint32_t fbits(float f) { return ::ga2::bitsOfFloat(f); }
        void putF(uint32_t at, float f) { put32(at, fbits(f)); }
        void putStr(uint32_t at, const std::string &s) { std::memcpy(mem(at), s.c_str(), s.size() + 1u); }

        struct Guard
        {
            R5900Context *old = ::ga2::g_env.ctx;
            ~Guard() { ::ga2::g_env.ctx = old; }
        };
        bool broke(Env &env, uint32_t at)
        {
            return ((env.ctx.cop0_cause >> 2) & 0x1fu) == 9u && env.ctx.cop0_epc == at;
        }
    }

    // ---------------------------------------------------------------- data addresses against the listings' lui / addiu
    int runW166Addresses()
    {
        using namespace t166;
        const int before = counters().failures;
        constexpr uint32_t d = GA2_DISC;
        constexpr uint32_t fmt[]{0x2f0000u - 0x4590u, 0x310000u - 0x6df0u, 0x2f0000u - 0x28f0u, 0x310000u + 0x7a80u, 0x310000u - 0x5960u};
        constexpr uint32_t file[]{0x2f0000u - 0x4348u, 0x310000u - 0x6ba8u, 0x2f0000u - 0x26a8u, 0x310000u + 0x7cc8u, 0x310000u - 0x5718u};
        constexpr uint32_t func[]{0x2f0000u - 0x3ff0u, 0x310000u - 0x6850u, 0x2f0000u - 0x2350u, 0x320000u - 0x7fe0u, 0x310000u - 0x53c0u};
        constexpr uint32_t child[]{0x2f0000u - 0x43a0u, 0x310000u - 0x6c00u, 0x2f0000u - 0x2700u, 0x310000u + 0x7c70u, 0x310000u - 0x5770u};
        constexpr uint32_t above[]{0x2f0000u - 0x3fe0u, 0x310000u - 0x6840u, 0x2f0000u - 0x2340u, 0x320000u - 0x7fd0u, 0x310000u - 0x53b0u};
        GA2T_CHECK(kData_Str_AssertFmt_C04867_t166 == fmt[d] && kData_Str_AssertFile_C04867_t166 == file[d]);
        GA2T_CHECK(kData_Str_AssertFunc_C04867_t166 == func[d] && kData_Str_AssertExprChild_C04867_t166 == child[d]);
        GA2T_CHECK(kData_Str_AssertExprParent_C04867_t166 == above[d]);
        constexpr uint32_t db[]{0x2d0000u + 0x4820u, 0x2f0000u + 0xe70u, 0x2d0000u + 0x6320u, 0x300000u - 0x1000u, 0x2f0000u + 0x1f30u};
        constexpr uint32_t pair[]{0x2e0000u + 0x6870u, 0x300000u + 0x4000u, 0x2f0000u - 0x7af0u, 0x310000u + 0x2868u, 0x300000u + 0x5490u};
        constexpr uint32_t table[]{0x2d0000u - 0x2658u, 0x300000u - 0x6030u, 0x2d0000u - 0xb38u, 0x300000u - 0x7f40u, 0x2f0000u - 0x4f80u};
        GA2T_CHECK(kData_Ptr_ResourceDb_C04209_t166 == db[d] && kData_Str_PairFmt_C04209_t166 == pair[d]);
        GA2T_CHECK(kData_Ptr_NodeTable_C04209_t166 == table[d]);
#if GA2_DISC_IS(MUGEN_1)
        GA2T_CHECK(kData_Str_VariantSection_C01625_t166 == 0x300000u - 0x4580u);
        GA2T_CHECK(kData_Str_VariantSectionS_C01625_t166 == 0x300000u - 0x4570u);
        GA2T_CHECK(kData_Ptr_Battle_C02722_t166 == 0x2f0000u - 0x6528u && kData_Tab_Burst_C02722_t166 == 0x510000u - 0x6d90u);
        GA2T_CHECK(kData_Dbl_AngleScale_C02940_t166 == 0x300000u + 0xe30u && kData_Dbl_AngleDivisor_C02940_t166 == 0x300e38u);
#elif GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(kData_Str_VariantSection_C01625_t166 == 0x310000u - 0x61c8u);
        GA2T_CHECK(kData_Str_VariantSectionS_C01625_t166 == 0x310000u - 0x61b8u);
        GA2T_CHECK(kData_Ptr_Battle_C02722_t166 == 0x2f0000u + 0x7b88u && kData_Tab_Burst_C02722_t166 == 0x510000u + 0x7af8u);
        GA2T_CHECK(kData_Dbl_AngleScale_C02940_t166 == 0x310000u - 0xbc8u && kData_Dbl_AngleDivisor_C02940_t166 == 0x310000u - 0xbc0u);
#elif GA2_DISC_IS(EIGOU_2)
        GA2T_CHECK(kData_Str_VariantSection_C01625_t166 == 0x300000u - 0x3168u);
        GA2T_CHECK(kData_Str_VariantSectionS_C01625_t166 == 0x300000u - 0x3158u);
        GA2T_CHECK(kData_Ptr_Battle_C02722_t166 == 0x2f0000u - 0x5478u && kData_Tab_Burst_C02722_t166 == 0x510000u - 0x5910u);
        GA2T_CHECK(kData_Dbl_AngleScale_C02940_t166 == 0x300000u + 0x2260u && kData_Dbl_AngleDivisor_C02940_t166 == 0x302268u);
#endif
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166Addresses);

    // ---------------------------------------------------------------- C05815 / C05816
    namespace t166
    {
        constexpr uint32_t kNoFunction = 0x00180000u, kHandler = 0x00180100u, kSp = 0x01ff0000u, kRet = 0x00108000u;
        void unusedHandler(uint8_t *, R5900Context *, PS2Runtime *) {}
    }

    int runW166Dmac()
    {
        using namespace t166;
        const int before = counters().failures;
        PS2Runtime runtime;
        const bool initialized = runtime.memory().initialize();
        GA2T_CHECK(initialized);
        if (!initialized)
            return counters().failures - before;
        uint8_t *const rdram = runtime.memory().getRDRAM();
        auto &scheduler = runtime.eeScheduler();
        const auto previous = runtime.hasFunction(kHandler) ? runtime.lookupFunction(kHandler) : nullptr;
        runtime.registerFunction(kHandler, &unusedHandler);
        const ::ga2::Env saved = ::ga2::g_env;
        struct Case
        {
            void (*thunk)(uint8_t *, R5900Context *, PS2Runtime *);
            int32_t (*call)(uint64_t);
            uint32_t entry, leaf;
            uint32_t number;
        };
        const Case cases[] = {
            {&::ga2::abi::callin<&DisableDmac, 0u>, &DisableDmac, kAddr_DisableDmac, kAddr__DisableDmac, 23u},
            {&::ga2::abi::callin<&EnableDmac, 0u>, &EnableDmac, kAddr_EnableDmac, kAddr__EnableDmac, 22u},
        };
        for (const Case &c : cases)
            for (const uint32_t eie : {0x10000u, 0u})
                for (const bool guest : {true, false})
                {
                    R5900Context initial{};
                    scheduler.reset(rdram, initial);
                    scheduler.bindMainContextForSyscall(initial, rdram);
                    R5900Context *const active = scheduler.currentContext();
                    GA2T_CHECK(active != nullptr);
                    if (!active)
                        break;
                    R5900Context &ctx = *active;
                    const auto prepare = [&] {
                        ctx.cop0_status = (ctx.cop0_status & ~0x10000u) | eie;
                        ::t36test::set(ctx, 4u, 0x1234567800000005ull);
                        ::t36test::set(ctx, 16u, 0x1111222233334444ull);
                        ::t36test::set(ctx, 17u, 0x5555666677778888ull);
                        ::t36test::set(ctx, 29u, kSp);
                        ::t36test::set(ctx, 31u, kRet);
                        ctx.pc = guest ? c.entry : 0x00104000u;
                        ::ga2::g_env.ctx = &ctx;
                        ::ga2::g_env.rdram = rdram;
                        ::ga2::g_env.runtime = &runtime;
                    };
                    // an override naming no function: the kernel answers -1 exactly when it received this number
                    runtime.setEeSyscallOverride(rdram, c.number, kNoFunction);
                    prepare();
                    int32_t result = 0;
                    if (guest)
                    {
                        c.thunk(rdram, &ctx, &runtime);
                        result = static_cast<int32_t>(::t36test::get(ctx, 2u));
                        GA2T_CHECK(::t36test::get(ctx, 2u) == ~0ull);
                        GA2T_CHECK(ctx.pc == kRet);
                    }
                    else
                    {
                        result = c.call(0x1234567800000005ull);
                        GA2T_CHECK(ctx.pc == 0x00104000u);
                    }
                    GA2T_CHECK(result == -1);
                    GA2T_CHECK(::t36test::get(ctx, 4u) == 0x1234567800000005ull); // the channel reaches the leaf whole
                    GA2T_CHECK((ctx.cop0_status & 0x10000u) == eie);
                    GA2T_CHECK(::t36test::get(ctx, 29u) == kSp);
                    GA2T_CHECK(::t36test::get(ctx, 16u) == 0x1111222233334444ull);
                    GA2T_CHECK(::t36test::get(ctx, 17u) == 0x5555666677778888ull);
                    // the frame: s0, s1, ra
                    uint64_t word = 0;
                    std::memcpy(&word, rdram + kSp - 0x30u, 8u);
                    GA2T_CHECK(word == 0x1111222233334444ull);
                    std::memcpy(&word, rdram + kSp - 0x10u, 8u);
                    GA2T_CHECK(word == kRet);

                    // with a real handler the kernel leaves at once: interrupts are off when the leaf runs
                    runtime.setEeSyscallOverride(rdram, c.number, kHandler);
                    prepare();
                    bool transferred = false;
                    try
                    {
                        c.thunk(rdram, &ctx, &runtime);
                    }
                    catch (const EeDispatcherTransfer &)
                    {
                        transferred = true;
                    }
                    GA2T_CHECK(transferred);
                    GA2T_CHECK((ctx.cop0_status & 0x10000u) == 0u);
                    GA2T_CHECK(ctx.pc == c.leaf + 8u);
                    runtime.setEeSyscallOverride(rdram, c.number, 0u);
                    ::ga2::g_env = saved;
                }
        ::ga2::g_env = saved;
        if (previous)
            runtime.registerFunction(kHandler, previous);
        R5900Context last{};
        scheduler.reset(rdram, last);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166Dmac);

    // ---------------------------------------------------------------- C05249
    int runW166MpegAddBs()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
        constexpr uint32_t kMp = 0x00920000u, kWork = 0x00930000u, kTags = (kWork + 0x118fu) & ~0xfu;
        struct Case
        {
            int32_t size;
            uint32_t qwc; // 0: nothing is queued
        };
        const Case cases[] = {{0, 1u}, {0x2d, 4u}, {0x2c, 3u}, {0x10000, 0x1001u}, {-0x13, 0u}, {-0x14, 0u}, {-0x30, 0u},
                              {static_cast<int32_t>(0x80000000u), 0u}};
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                put32(kMp + 0x40u, kWork);
                std::memset(mem(kTags), 0xee, 0x20u);
                env.prepare();
                const uint64_t got = invoke<&sceMpegAddBs>(env, guest, kAddr_sceMpegAddBs, gptr<void>(kMp), 0x80400000u, c.size);
                GA2T_CHECK(got == 1u);
                if (c.qwc != 0u)
                    GA2T_CHECK(::ga2::load<uint64_t>(kTags) == ((uint64_t{0x00400000u} << 32) | c.qwc));
                else
                    GA2T_CHECK(get32(kTags) == 0xeeeeeeeeu);
                GA2T_CHECK(::ga2::load<uint32_t>(0x1000b430u) == kTags);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                {
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
                    GA2T_CHECK(env.preserved());
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166MpegAddBs);

    // ---------------------------------------------------------------- C00132 / C00140
    namespace t166
    {
        constexpr uint32_t kSelf = 0x00c60000u, kTrees = 0x00c60100u, kHeads = 0x00c61000u, kMask = 0x00c64000u;

        void buildTrees(uint32_t count)
        {
            std::memset(mem(kSelf), 0, 0x4100u);
            put32(kSelf + 4u, kTrees);
            put32(kSelf + 8u, kTrees + 16u * count);
            for (uint32_t i = 0; i < count; ++i)
            {
                const uint32_t tree = kTrees + 16u * i, head = kHeads + 0x40u * i;
                put32(tree + 4u, head);
                put32(head + 8u, head);
                put32(head + 0xcu, head);
            }
        }
        void walkKeys(uint32_t node, std::vector<uint32_t> &keys)
        {
            if (node == 0u)
                return;
            walkKeys(get32(node + 8u), keys);
            keys.push_back(get32(node + 0x10u));
            walkKeys(get32(node + 0xcu), keys);
        }
        std::vector<uint32_t> keysOf(uint32_t index)
        {
            std::vector<uint32_t> keys;
            walkKeys(get32(kHeads + 0x40u * index + 4u), keys);
            return keys;
        }
    }

    int runW166TaskGroups()
    {
        using namespace t166;
        const int before = counters().failures;
        constexpr uint32_t kCount = 40u; // two mask words
        for (const bool guest : {true, false})
        {
            t57env::Env57 env;
            auto &ctx = env.ctx;
            buildTrees(kCount);
            std::vector<std::set<uint32_t>> model(kCount);
            const auto apply = [&](bool insert, uint32_t key, uint64_t mask) {
                put32(kMask, static_cast<uint32_t>(mask));
                put32(kMask + 4u, static_cast<uint32_t>(mask >> 32));
                for (uint32_t i = 0; i < kCount; ++i)
                    if (mask >> i & 1u)
                    {
                        if (insert)
                            model[i].insert(key);
                        else
                            model[i].erase(key);
                    }
                if (guest)
                {
                    ::t36test::set(ctx, 4u, kSelf);
                    ::t36test::set(ctx, 5u, 0x7700000000000000ull + key);
                    ::t36test::set(ctx, 6u, kMask);
                    for (unsigned r = 16u; r <= 20u; ++r)
                        ::t36test::set(ctx, r, pattern(r));
                    ::t36test::set(ctx, 31u, kReturn);
                    ctx.pc = insert ? kAddr_Common_InsertKeyInMaskedGroups_C00132 : kAddr_Common_EraseKeyFromMaskedGroups_C00140;
                    if (insert)
                        ::ga2::abi::callin<&Common_InsertKeyInMaskedGroups_C00132, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    else
                        ::ga2::abi::callin<&Common_EraseKeyFromMaskedGroups_C00140, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                    for (unsigned r = 16u; r <= 20u; ++r)
                        GA2T_CHECK(::t36test::get(ctx, r) == pattern(r));
                    const uint32_t frame = t57env::kStack57 - (insert ? 0x60u : 0x40u);
                    GA2T_CHECK(get32(frame) == key);
                    GA2T_CHECK(::ga2::load<uint64_t>(frame + (insert ? 0x58u : 0x30u)) == kReturn);
                }
                else if (insert)
                    Common_InsertKeyInMaskedGroups_C00132(gptr<void>(kSelf), key, gptr<const uint32_t>(kMask));
                else
                    Common_EraseKeyFromMaskedGroups_C00140(gptr<void>(kSelf), key, gptr<const uint32_t>(kMask));
                GA2T_CHECK(::t36test::get(ctx, 29u) == t57env::kStack57);
                for (uint32_t i = 0; i < kCount; ++i)
                {
                    GA2T_CHECK(keysOf(i) == std::vector<uint32_t>(model[i].begin(), model[i].end()));
                    GA2T_CHECK(get32(kTrees + 16u * i + 8u) == model[i].size());
                }
            };
            apply(true, 7u, 0x8100000001ull | 4ull);
            apply(true, 0x80000000u, 0x8000000005ull);
            apply(true, 3u, 0xffffffffffull);
            apply(true, 3u, 0x2ull);       // already there: unique
            apply(true, 9u, 0ull);         // nothing selected
            apply(false, 3u, 0x8000000003ull);
            apply(false, 7u, 0xffffffffffull);
            apply(false, 1234u, 0xffffffffffull); // absent
            apply(false, 3u, 0ull);
            // an empty vector: nothing is touched
            put32(kSelf + 8u, kTrees);
            put32(kMask, 0xffffffffu);
            const std::vector<uint8_t> image(mem(kSelf), mem(kSelf) + 0x4000u);
            Common_InsertKeyInMaskedGroups_C00132(gptr<void>(kSelf), 55u, gptr<const uint32_t>(kMask));
            Common_EraseKeyFromMaskedGroups_C00140(gptr<void>(kSelf), 3u, gptr<const uint32_t>(kMask));
            GA2T_CHECK(image == std::vector<uint8_t>(mem(kSelf), mem(kSelf) + 0x4000u));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166TaskGroups);

    // ---------------------------------------------------------------- C07240 / C04471
    namespace t166
    {
        constexpr uint32_t kTable = 0x00c70000u, kBuckets = kTable + 0x100u;
        constexpr uint32_t kBlock = 0x00a00000u;
        uint32_t g_blocks[5];

        void (*g_effect)(unsigned call) = nullptr;
        void walkEffect(unsigned, R5900Context *)
        {
            if (g_effect)
                g_effect(static_cast<unsigned>(stubs().seen.size() - 1u));
        }

    }

    int runW166TableWalk()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr auto walk = &Asn_ForEachEntry_C07240;
        const uint32_t entry = kAddr_Asn_ForEachEntry_C07240;
#else
        constexpr auto walk = &Asn_ForEachEntry_C04471;
        const uint32_t entry = kAddr_Asn_ForEachEntry_C04471;
#endif
        constexpr uint64_t kUser = 0x0123456789abcdefull;
        // a call of -1 is the report (0, 0, user, 1)
        struct Case
        {
            std::vector<std::vector<unsigned>> buckets;
            std::vector<uint64_t> verdicts;
            void (*effect)(unsigned);
            std::vector<int> calls;
            std::vector<std::vector<unsigned>> after;
            unsigned freed;
        };
        const std::vector<std::vector<unsigned>> two{{0u, 1u, 2u}, {}, {3u, 4u}};
        const Case cases[] = {
            {two, {0, 0, 0, 0, 0}, nullptr, {0, 1, 2, 3, 4}, two, 0u},
            {two, {0, 1}, nullptr, {0, 1}, two, 0u},
            // free the head, then the (new) head again, then a last entry
            {two, {2, 2, 0, 0, 2}, nullptr, {0, 1, 2, 3, 4}, {{2u}, {}, {3u}}, 3u},
            // free a middle entry: the previous one takes its next
            {two, {0, 2, 0, 2, 0}, nullptr, {0, 1, 2, 3, 4}, {{0u, 2u}, {}, {4u}}, 2u},
            // revalidation succeeds (head and a later entry)
            {two, {3, 3, 3, 0, 0}, nullptr, {0, 1, 2, 3, 4}, two, 0u},
            // any other value, compared as a whole register, calls the same entry again
            {two, {4, 0x100000000ull, 0x100000002ull, ~0ull, 1}, nullptr, {0, 0, 0, 0, 0}, two, 0u},
            // revalidation: the callback drops the entry from its chain
            {two, {0, 3, 7}, [](unsigned call) { if (call == 1u) put32(g_blocks[0] + 0xcu, g_blocks[2]); }, {0, 1, -1},
             {{0u, 2u}, {}, {3u, 4u}}, 0u},
            // the callback empties the bucket
            {two, {3}, [](unsigned call) { if (call == 0u) put32(kBuckets, 0u); }, {0, -1}, {{}, {}, {3u, 4u}}, 0u},
            // the callback shrinks the table below the bucket
            {two, {0, 0, 0, 3}, [](unsigned call) { if (call == 3u) put32(kTable + 4u, 2u); }, {0, 1, 2, 3, -1}, two, 0u},
            // the count is read again after a chain: a shrunk table stops the walk
            {two, {0}, [](unsigned call) { if (call == 0u) put32(kTable + 4u, 1u); }, {0, 1, 2}, two, 0u},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedHeap(kData_Heap_Default, kBlock, 0x10000u);
                std::vector<uint32_t> blocks;
                std::memset(mem(kTable), 0, 0x200u);
                env.prepare();
                // the entries are real heap blocks so that the release can run
                for (unsigned i = 0; i < 5u; ++i)
                    blocks.push_back(C00022(gptr<void>(kData_Heap_Default), 0x20u, 16u, gptr<const char>(0u), gptr<const char>(0u), 0u).addr);
                const auto node = [&](unsigned i) { return blocks[i]; };
                uint32_t total = 0;
                put32(kTable + 4u, static_cast<uint32_t>(c.buckets.size()));
                put32(kTable + 0xcu, kBuckets);
                for (size_t b = 0; b < c.buckets.size(); ++b)
                {
                    put32(kBuckets + 4u * static_cast<uint32_t>(b), c.buckets[b].empty() ? 0u : node(c.buckets[b][0]));
                    for (size_t j = 0; j < c.buckets[b].size(); ++j, ++total)
                    {
                        const unsigned i = c.buckets[b][j];
                        put32(node(i) + 4u, 0x80000100u + i);
                        put32(node(i) + 8u, 0x200u + i);
                        put32(node(i) + 0xcu, j + 1u < c.buckets[b].size() ? node(c.buckets[b][j + 1u]) : 0u);
                    }
                }
                put32(kTable + 8u, total);
                put32(kData_Word_AsnFreeCount_t157, 100u);
                // the scripted effects name entries by index
                for (unsigned i = 0; i < 5u; ++i)
                    g_blocks[i] = blocks[i];
                g_effect = c.effect;
                stubs().reset();
                stubs().results[0] = c.verdicts;
                stubs().effect = &walkEffect;
                env.prepare();
                invoke<walk>(env, guest, entry, gptr<void>(kTable), stubAddress(0u), kUser);
                const auto &seen = stubs().seen;
                GA2T_CHECK(seen.size() == c.calls.size());
                for (size_t k = 0; k < seen.size() && k < c.calls.size(); ++k)
                {
                    const int i = c.calls[k];
                    GA2T_CHECK(seen[k].a0 == (i < 0 ? 0u : sign(0x80000100u + i)));
                    GA2T_CHECK(seen[k].a1 == (i < 0 ? 0u : uint64_t{0x200u} + i));
                    GA2T_CHECK(seen[k].a2 == kUser);
                    GA2T_CHECK(seen[k].a3 == (i < 0 ? 1u : 0u));
                    if (guest)
                    {
                        for (unsigned reg = 0; reg < 8u; ++reg)
                            GA2T_CHECK(seen[k].frame[reg] == pattern(16u + reg));
                        GA2T_CHECK(seen[k].frame[8] == pattern(30u) && seen[k].frame[9] == kReturn);
                    }
                    GA2T_CHECK(static_cast<uint32_t>(seen[k].sp) == kStack - 0x50u - kCalloutGap);
                }
                uint32_t left = 0;
                for (size_t b = 0; b < c.after.size(); ++b)
                {
                    uint32_t at = get32(kBuckets + 4u * static_cast<uint32_t>(b));
                    for (const unsigned i : c.after[b])
                    {
                        GA2T_CHECK(at == node(i));
                        at = at ? get32(at + 0xcu) : 0u;
                        ++left;
                    }
                    GA2T_CHECK(at == 0u);
                }
                GA2T_CHECK(get32(kData_Word_AsnFreeCount_t157) == 100u + c.freed);
                GA2T_CHECK(get32(kTable + 8u) == total - c.freed);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        // no buckets: nothing is read or called
        for (const uint32_t count : {0u, 0xffffffffu, 0x80000000u})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            put32(kTable + 4u, count);
            put32(kTable + 0xcu, 0x01ffffffu);
            env.prepare();
            invoke<walk>(env, true, entry, gptr<void>(kTable), stubAddress(0u), kUser);
            GA2T_CHECK(stubs().seen.empty() && env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166TableWalk);

    // ---------------------------------------------------------------- C04867
    int runW166FrameAttach()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
        constexpr uint32_t kP = 0x00a10000u, kC = 0x00a10100u, kS1 = 0x00a10200u, kS2 = 0x00a10300u, kOld = 0x00a10400u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kChildLine = 0x6d7u, kParentLine = 0x6d8u;
#else
        constexpr uint32_t kChildLine = 0x6dau, kParentLine = 0x6dbu;
#endif
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            const auto seed = [&] {
                std::memset(mem(kP), 0, 0x500u);
                put32(kP, 0x1111u);
                put32(kC, 0x2222u);
                put32(kS1, 0x3333u);
            };
            const auto run = [&](uint64_t childArg, uint64_t parentArg) {
                env.prepare();
                env.ctx.cop0_cause = 0u;
                env.ctx.cop0_epc = 0u;
                invoke<&AxlFrameAttach>(env, guest, kAddr_AxlFrameAttach, childArg, parentArg);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                {
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x20u) == pattern(16u));
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x18u) == pattern(17u));
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x10u) == kReturn);
                }
            };
            // first child
            seed();
            put32(kC + 0x18u, 77u);
            run(kC, kP);
            GA2T_CHECK(get32(kP + 0x20u) == kC && get32(kP + 0x1cu) == 0x2222u);
            GA2T_CHECK(get32(kC + 0x10u) == kP && get32(kC + 0x14u) == 0xffffffffu && get32(kC + 0x0cu) == 0x1111u &&
                       get32(kC + 0x18u) == 0u);
            GA2T_CHECK(env.ctx.cop0_epc == 0u);
            // one sibling, then two: appended at the tail
            for (const unsigned siblings : {1u, 2u})
            {
                seed();
                put32(kP + 0x20u, kS1);
                if (siblings == 2u)
                    put32(kS1 + 0x18u, kS2);
                const uint32_t tail = siblings == 2u ? kS2 : kS1;
                put32(kP + 0x1cu, 0x9999u);
                put32(kC + 0x18u, 77u);
                run(kC, kP);
                GA2T_CHECK(get32(tail + 0x18u) == kC && get32(tail + 0x14u) == 0x2222u);
                GA2T_CHECK(get32(kP + 0x20u) == kS1 && get32(kP + 0x1cu) == 0x9999u);
                GA2T_CHECK(get32(kC + 0x10u) == kP && get32(kC + 0x14u) == 0xffffffffu && get32(kC + 0x0cu) == 0x1111u &&
                           get32(kC + 0x18u) == 0u);
            }
            // already attached elsewhere: detached first (the old parent loses its first child)
            seed();
            put32(kC + 0x10u, kOld);
            put32(kC + 0x14u, 0x4444u);
            put32(kOld + 0x20u, kC);
            run(kC, kP);
            GA2T_CHECK(get32(kOld + 0x20u) == 0u && get32(kOld + 0x1cu) == 0x4444u);
            GA2T_CHECK(get32(kP + 0x20u) == kC && get32(kC + 0x10u) == kP);

            // the failed assertions, each printing file, line, function, expression, then going on
            const auto seedAssert = [&] {
                seedStdio();
                putText(kData_Str_AssertFmt_C04867_t166, "%x,%x,%x,%x|");
            };
            seed();
            std::memset(mem(0u), 0, 0x40u);
            seedAssert();
            run(0u, kP);
            GA2T_CHECK(printed() == assertText(kData_Str_AssertFile_C04867_t166, kChildLine, kData_Str_AssertFunc_C04867_t166,
                                               kData_Str_AssertExprChild_C04867_t166));
            GA2T_CHECK(broke(env, kAddr_AxlFrameAttach + 0x44u));
            GA2T_CHECK(get32(kP + 0x20u) == 0u && get32(0x10u) == kP && get32(0x14u) == 0xffffffffu);
            seed();
            std::memset(mem(0u), 0, 0x40u);
            seedAssert();
            run(kC, 0u);
            GA2T_CHECK(printed() == assertText(kData_Str_AssertFile_C04867_t166, kParentLine, kData_Str_AssertFunc_C04867_t166,
                                               kData_Str_AssertExprParent_C04867_t166));
            GA2T_CHECK(broke(env, kAddr_AxlFrameAttach + 0x78u));
            GA2T_CHECK(get32(0x20u) == kC && get32(0x1cu) == 0x2222u && get32(kC + 0x10u) == 0u);
            std::memset(mem(0u), 0, 0x40u);
            // whole registers are tested: a zero low word with upper bits is no failure
            seed();
            std::memset(mem(0u), 0, 0x40u);
            seedAssert();
            run(0x100000000ull, kP);
            GA2T_CHECK(printed().empty() && env.ctx.cop0_epc == 0u);
            GA2T_CHECK(get32(kP + 0x20u) == 0u && get32(0x10u) == kP);
            std::memset(mem(0u), 0, 0x40u);
            seed();
            seedAssert();
            run(kC, 0x100000000ull);
            GA2T_CHECK(printed().empty() && env.ctx.cop0_epc == 0u);
            GA2T_CHECK(get32(0x20u) == kC);
            std::memset(mem(0u), 0, 0x40u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166FrameAttach);

    // ---------------------------------------------------------------- C01933 / C01625
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    int runW166ClumpFrame()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kOffset = 0x76cu;
#else
        constexpr uint32_t kOffset = 0x68cu;
#endif
        constexpr uint32_t kObject = 0x00a20000u, kRecord = 0x00a21000u, kEntries = 0x00a22000u, kKeys = 0x00a23000u,
                           kRecords = 0x00a24000u, kEntry = 0x00a25000u, kClump = 0x00a26000u, kFrames = 0x00a27000u;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            put32(kObject + kOffset, kRecord);
            put32(kRecord + 0x50u, 2u);
            put32(kRecord + 0x44u, kEntries);
            put32(kRecord + 0x24u, kRecords);
            put32(kEntries + 8u, kKeys);
            put32(kKeys, 5u);
            put32(kRecords + 20u, kEntry);
            put32(kEntry + 4u, kClump);
            put32(kClump + 4u, kFrames);
            put32(kClump + 8u, 3u);
            const uint32_t ids[]{7u, 0x80000009u, 11u};
            for (unsigned i = 0; i < 3u; ++i)
                put32(kFrames + 0xc0u * i + 4u, ids[i]);
            const std::pair<uint64_t, uint32_t> cases[]{{7u, kFrames},
                                                        {0xffffffff80000009ull, kFrames + 0xc0u},
                                                        {0x80000009ull, 0u},
                                                        {11u, kFrames + 0x180u},
                                                        {0x10000000bull, 0u},
                                                        {12u, 0u}};
            for (const auto &c : cases)
            {
                env.prepare();
                const uint64_t got = invoke<&Game_GetClumpFrameByUserId_C01933>(
                    env, guest, kAddr_Game_GetClumpFrameByUserId_C01933, gptr<void>(kObject), c.first);
                GA2T_CHECK(static_cast<uint32_t>(got) == c.second);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166ClumpFrame);

    int runW166VariantSection()
    {
        using namespace t166;
        using ::ga2::types::CIdxRead;
        const int before = counters().failures;
        Guard guard;
        constexpr uint32_t kIdx = 0x00a30000u, kData = 0x00a31000u, kSections = 0x00a32000u, kNames = 0x00a33000u;
        const auto hash = [](const std::string &s) {
            uint32_t h = 0;
            for (const char ch : s)
                h = h * 0x25u + static_cast<uint8_t>(ch);
            return h;
        };
        struct Case
        {
            uint64_t a1, a2;
            int32_t flag;
            std::vector<std::string> sections;
            int32_t result;
            uint32_t selected;
        };
        const Case cases[] = {
            {3u, 7u, 1, {"030700", "030700s"}, 1, 1u},
            {3u, 7u, -1, {"030700s"}, 1, 0u},
            {3u, 7u, 1, {"x", "030700"}, 1, 1u},
            {3u, 7u, 0, {"030700s", "030700"}, 1, 1u},
            {3u, 7u, 0, {"030700s"}, 0, 9u},
            {3u, 7u, static_cast<int32_t>(0x80000000u), {"030700s"}, 1, 0u},
            {0x12345678ffffffffull, 123u, 1, {"-112300s"}, 1, 0u},
            {0u, 0u, 1, {}, 0, 9u},
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                seedStdio();
                strtodenv::seedDivisionTables();
                putText(kData_Str_VariantSection_C01625_t166, "%02d%02d00");
                putText(kData_Str_VariantSectionS_C01625_t166, "%02d%02d00s");
                put32(kIdx + 4u, 1u);
                put32(kIdx + 8u, 9u);
                put32(kIdx + 0xcu, kData);
                put32(kData + 8u, kSections);
                put32(kData + 0x10u, static_cast<uint32_t>(c.sections.size()));
                for (uint32_t i = 0; i < c.sections.size(); ++i)
                {
                    putStr(kNames + 0x20u * i, c.sections[i]);
                    put32(kSections + 12u * i, hash(c.sections[i]));
                    put32(kSections + 12u * i + 4u, kNames + 0x20u * i);
                }
                env.prepare();
                const uint64_t got = invoke<&Game_OpenVariantSection_C01625>(
                    env, guest, kAddr_Game_OpenVariantSection_C01625, gptr<CIdxRead>(kIdx), c.a1, c.a2, c.flag);
                GA2T_CHECK(static_cast<int32_t>(got) == c.result);
                GA2T_CHECK(get32(kIdx + 8u) == c.selected);
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                // the two names in the frame, the flag word at its base
                const uint32_t sp = kStack - 0x60u;
                GA2T_CHECK(get32(sp) == static_cast<uint32_t>(c.flag));
                if (c.a1 == 3u)
                {
                    GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(sp + 0x10u))) == "030700");
                    GA2T_CHECK(std::string(reinterpret_cast<const char *>(mem(sp + 0x20u))) == "030700s");
                }
                if (guest)
                    GA2T_CHECK(env.preserved());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166VariantSection);
#endif

    // ---------------------------------------------------------------- C04209
    int runW166AdvNodeState()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
        constexpr uint32_t kSelf = 0x00b00000u, kDesc = 0x00b00100u, kDb = 0x00b01000u, kElements = 0x00b02000u,
                           kTable = 0x00b03000u, kObject = 0x00b04000u, kNode = 0x00b05000u, kNameWord = 0x00b06000u;
        constexpr uint32_t kHeapBlock = 0x00a00000u;
        const auto link = kNode + 0x88u;
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            const auto run = [&](uint32_t bits, uint32_t busy, uint32_t kind, const std::string &node, uint32_t nodeFlags,
                                 bool database) {
                std::memset(mem(kSelf), 0, 0x200u);
                std::memset(mem(kDb), 0, 0x200u);
                std::memset(mem(kObject), 0, 0x200u);
                seedStdio();
                putText(kData_Str_PairFmt_C04209_t166, "%s%s");
                seedHeap(kData_Heap_Default, kHeapBlock, 0x10000u);
                put32(kData_RepallocName_C03221, kNameWord);
                put32(kNameWord, 0u);
                put32(kSelf + 0x48u, bits);
                put32(kSelf + 0x60u, busy);
                put32(kSelf + 0x58u, kDesc);
                put32(kDesc, kind);
                put32(kDesc + 8u, 1u);
                if (kind == 8u)
                    putStr(kDesc + 8u, "Text8");
                // the database: name at +0x14, elements of 0x28 bytes between the words +0x40 and +0x44
                putStr(kDb + 0x14u, "abc");
                put32(kDb + 0x40u, kElements);
                put32(kDb + 0x44u, kElements + 3u * 0x28u);
                putStr(kElements + 0x28u, "xyz");
                put32(kData_Ptr_ResourceDb_C04209_t166, database ? kDb : 0u);
                put32(kData_Ptr_NodeTable_C04209_t166, kTable);
                put32(kTable + 4u, kObject);
                put32(kObject + 0x78u, link);
                std::memset(mem(kNode), 0, 0x100u);
                putStr(kNode, node);
                put32(link, kObject + 0x78u);
                put32(kNode + 0x90u, nodeFlags);
                env.prepare();
                const uint64_t got = invoke<&Game_IsAdvNodeStateOne_C04209>(env, guest, kAddr_Game_IsAdvNodeStateOne_C04209,
                                                                            gptr<void>(kSelf));
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                {
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0xa0u + 0x98u) == kReturn);
                }
                return static_cast<int32_t>(got);
            };
            GA2T_CHECK(run(2u, 1u, 1u, "abcxyz", 0u, true) == 0);
            GA2T_CHECK(run(3u, 0u, 1u, "", 0u, true) == 1);
            GA2T_CHECK(run(1u, 1u, 1u, "abcxyz", 0u, true) == 1);
            GA2T_CHECK(run(1u, 1u, 3u, "abcxyz", 0u, true) == 1);
            GA2T_CHECK(run(1u, 1u, 3u, "abcxyz", 1u, true) == 0); // state 2
            GA2T_CHECK(run(1u, 1u, 3u, "abcxyz", 4u, true) == 0); // state 3
            GA2T_CHECK(run(1u, 1u, 1u, "abcxy", 0u, true) == 0);  // no node
            GA2T_CHECK(run(1u, 1u, 8u, "Text8", 0u, true) == 1);
            GA2T_CHECK(run(1u, 1u, 8u, "Other", 0u, true) == 0);
            for (const uint32_t other : {0u, 2u, 4u, 7u, 10u, 0x80000000u, 0xffffffffu})
                GA2T_CHECK(run(1u, 1u, other, "nothing", 0u, true) == 1);
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(run(1u, 1u, 9u, "abcxyz", 0u, true) == 1);
            GA2T_CHECK(run(1u, 1u, 9u, "nothing", 0u, true) == 0);
#else
            GA2T_CHECK(run(1u, 1u, 9u, "nothing", 0u, true) == 1);
#endif
            // no database yet: one of 0x154 bytes is allocated, constructed and stored; its name is empty and it has no
            // elements, so the pair prints as "(null)"
            GA2T_CHECK(run(1u, 1u, 1u, "(null)", 0u, false) == 1);
            const uint32_t made = get32(kData_Ptr_ResourceDb_C04209_t166);
            GA2T_CHECK(made >= kHeapBlock && made < kHeapBlock + 0x10000u);
            GA2T_CHECK(get32(made) == kData_Vtbl_AdvModeCResourceDB_C03221);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166AdvNodeState);

    // ---------------------------------------------------------------- C03883
    int runW166KeyedRecord()
    {
        using namespace t166;
        const int before = counters().failures;
        constexpr uint32_t kTree = 0x00c60000u, kHead = 0x00c60040u, kSource = 0x00c62000u, kBlock = 0x00a00000u;
        for (const bool guest : {true, false})
        {
            t57env::Env57 env;
            seedHeap(kData_Heap_Default, kBlock, 0x20000u);
            std::memset(mem(kTree), 0, 0x3000u);
            put32(kTree + 4u, kHead);
            put32(kHead + 8u, kHead);
            put32(kHead + 0xcu, kHead);
            std::map<int32_t, std::vector<uint8_t>> model;
            const struct
            {
                uint32_t key, variant, misalign;
            } cases[] = {{5u, 0u, 0u}, {5u, 1u, 1u}, {0x1234u, 0x8000u, 3u}, {5u, 0x10000u, 4u}, {0x80000001u, 0u, 7u},
                         {0xffffu, 0xffffu, 2u}};
            unsigned seed = 1u;
            for (const auto &c : cases)
            {
                const uint32_t at = kSource + c.misalign;
                std::vector<uint8_t> record(0x104u);
                for (uint8_t &b : record)
                    b = static_cast<uint8_t>(seed = seed * 75u + 74u);
                std::memcpy(mem(at), record.data(), record.size());
                const uint32_t combined = c.key | (c.variant << 16);
                model.emplace(static_cast<int32_t>(combined), record); // a second insert of a key keeps the first record
                auto &ctx = env.ctx;
                if (guest)
                {
                    ::t36test::set(ctx, 4u, kTree);
                    ::t36test::set(ctx, 5u, c.key);
                    ::t36test::set(ctx, 6u, c.variant);
                    ::t36test::set(ctx, 7u, at);
                    ::t36test::set(ctx, 31u, kReturn);
                    ctx.pc = kAddr_Game_InsertKeyedRecord_C03883;
                    ::ga2::abi::callin<&Game_InsertKeyedRecord_C03883, 0u>(::ga2::g_arena, &ctx, &env.scope.runtime);
                    GA2T_CHECK(ctx.pc == kReturn);
                    const uint32_t sp = t57env::kStack57 - 0x250u;
                    GA2T_CHECK(get32(sp) == combined && get32(sp + 0x20u) == combined);
                    GA2T_CHECK(std::memcmp(mem(sp + 0x24u), record.data(), record.size()) == 0);
                    GA2T_CHECK(::ga2::load<uint64_t>(sp + 0x240u) == kReturn);
                }
                else
                    Game_InsertKeyedRecord_C03883(gptr<void>(kTree), c.key, c.variant, gptr<const void>(at));
                GA2T_CHECK(::t36test::get(ctx, 29u) == t57env::kStack57);
                std::vector<std::pair<int32_t, uint32_t>> nodes;
                const auto walk = [&](const auto &self, uint32_t node) -> void {
                    if (node == 0u)
                        return;
                    self(self, get32(node + 8u));
                    nodes.emplace_back(static_cast<int32_t>(get32(node + 0x10u)), node);
                    self(self, get32(node + 0xcu));
                };
                walk(walk, get32(kHead + 4u));
                GA2T_CHECK(nodes.size() == model.size());
                size_t i = 0;
                for (const auto &entry : model)
                {
                    if (i >= nodes.size())
                        break;
                    GA2T_CHECK(nodes[i].first == entry.first);
                    GA2T_CHECK(std::memcmp(mem(nodes[i].second + 0x14u), entry.second.data(), 0x104u) == 0);
                    ++i;
                }
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166KeyedRecord);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------- C02722
    int runW166RandomBurst()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
        constexpr uint32_t kOut166 = 0x00b10000u, kBattle = 0x00b11000u, kPart = 0x00b12000u, kVtable = 0x00b13000u,
                           kFound = 0x00b14000u, kBlock166 = 0x00b15000u;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kState = 0x14u, kPartOffset = 0x764u, kOtherState = 0xau;
#else
        constexpr uint32_t kState = 0xau, kPartOffset = 0x684u, kOtherState = 0x14u;
#endif
        const float directions[][3] = {{3.0f, 5.0f, 4.0f}, {-3.0f, 9.0f, 4.0f}, {-3.0f, 0.0f, -4.0f}, {0.00005f, 1.0f, 0.00005f},
                                       {5.0f, 1.0f, -7.0f}, {-0.0f, 2.0f, 1.0f}, {-2.0f, 0.0f, 0.5f}, {0.0002f, 0.0f, -1.0f}};
        for (const bool guest : {true, false})
            for (const bool virtualSize : {false, true})
                for (unsigned d = 0; d < sizeof directions / sizeof directions[0]; ++d)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        break;
                    const float *v = directions[d];
                    const unsigned row = d & 3u;
                    const float size = 100.5f + static_cast<float>(d) * 7.25f;
                    std::memset(mem(kOut166), 0x5a, 0x200u);
                    put32(kData_Ptr_Battle_C02722_t166, kBattle);
                    put32(kBattle + 0x16cu, virtualSize ? kOtherState : kState);
                    put32(kBattle + kPartOffset, kPart);
                    for (unsigned i = 0; i < 3u; ++i)
                        putF(kBattle + 0x1a0u + 4u * i, v[i]);
                    put32(kBattle + 0x1acu, 0x12345678u);
                    putF(kPart + 0x30u, virtualSize ? -1.0f : size);
                    if (virtualSize)
                    {
                        vtableSlot(kPart, kVtable, 0xa8u, -0x20, stubAddress(0u));
                        stubs().results[0] = {kFound};
                        put32(kFound + 0x20u, kBlock166);
                        putF(kBlock166 + 0x24u, size);
                    }
                    put32(kData_RandomIndex, 0xffffffffu);
                    put32(kData_RandomState, (4u * d + row) << 1);
                    for (unsigned r = 0; r < 4u; ++r)
                        for (unsigned k = 0; k < 4u; ++k)
                            putF(kData_Tab_Burst_C02722_t166 + 16u * r + 4u * k, 0.5f + static_cast<float>(10u * r + k));
                    env.prepare();
                    const uint64_t got = invoke<&Game_SetupRandomBurst_C02722>(env, guest, kAddr_Game_SetupRandomBurst_C02722,
                                                                               gptr<void>(kOut166));
                    GA2T_CHECK(got == 1u);

                    // the reference: x, z below 0.0001 both gives 0, else the normalised (x, 0, z)
                    const float limit = ::ga2::floatFromBits(0x38D1B717u);
                    const bool none = v[0] < limit && v[2] < limit;
                    float angle = 0.0f, ux = 0.0f, uz = 0.0f, inverse = 0.0f;
                    if (!none)
                    {
                        float sum = v[0] * v[0] + 0.0f * 0.0f;
                        sum = sum + v[2] * v[2];
                        const float length = 0.0f + std::sqrt(std::fabs(sum));
                        inverse = 1.0f / length;
                        ux = v[0] * inverse;
                        uz = v[2] * inverse;
                        float dot = ux * 0.0f + (0.0f * inverse) * 0.0f;
                        dot = dot + uz * 1.0f;
                        const float a = Libc_ieee754_acosf_C05488(dot);
                        angle = 0.0f <= ux ? a : -a;
                    }
                    const auto table = [&](unsigned k) { return 0.5f + static_cast<float>(10u * row + k); };
                    float height = size * 1.5f;
                    height = height + 350.0f;
                    height = height * 0.25f;
                    float width = size * ::ga2::floatFromBits(0x3F4CCCCCu);
                    width = width * 0.25f;
                    GA2T_CHECK(get32(kOut166 + 0x190u) == 0u);
                    GA2T_CHECK(get32(kOut166 + 0x198u) == fbits(table(2u)));
                    GA2T_CHECK(get32(kOut166 + 0x19cu) == fbits(angle + table(0u)));
                    GA2T_CHECK(get32(kOut166 + 0x15cu) == fbits(height));
                    GA2T_CHECK(get32(kOut166 + 0x1a0u) == fbits(table(3u)));
                    GA2T_CHECK(get32(kOut166 + 0x1a4u) == fbits(table(1u)));
                    GA2T_CHECK(get32(kOut166 + 0x1a8u) == fbits(width));
                    GA2T_CHECK(get32(kOut166 + 0x194u) == 0x5a5a5a5au);
                    if (!none)
                    {
                        float lanes[4];
                        _mm_storeu_ps(lanes, env.ctx.vu0_vf[6]);
                        GA2T_CHECK(fbits(lanes[0]) == fbits(ux) && lanes[1] == 0.0f && fbits(lanes[2]) == fbits(uz) && lanes[3] == 0.0f);
                        _mm_storeu_ps(lanes, env.ctx.vu0_vf[5]);
                        GA2T_CHECK(lanes[0] == 0.0f && lanes[1] == 0.0f && lanes[2] == 1.0f && lanes[3] == 0.0f);
                        _mm_storeu_ps(lanes, env.ctx.vu0_vf[4]);
                        GA2T_CHECK(fbits(lanes[2]) == fbits(uz) && lanes[3] == 0.0f);
                        GA2T_CHECK(fbits(env.ctx.vu0_q) == fbits(inverse));
                    }
                    if (virtualSize)
                    {
                        GA2T_CHECK(stubs().seen.size() == 1u);
                        if (stubs().seen.size() == 1u)
                        {
                            const Seen &seen = stubs().seen[0];
                            GA2T_CHECK(seen.a0 == kPart - 0x20u);
                            GA2T_CHECK(static_cast<uint32_t>(seen.sp) == kStack - 0x50u - kCalloutGap);
                            if (guest)
                                GA2T_CHECK(seen.frame[4] == pattern(16u) && seen.frame[5] == pattern(17u) && seen.frame[6] == kReturn);
                        }
                    }
                    else
                        GA2T_CHECK(stubs().seen.empty());
                    GA2T_CHECK(get(env.ctx, 29u) == kStack);
                    if (guest)
                        GA2T_CHECK(env.preserved());
                }
        // no battle object
        for (const bool guest : {true, false})
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                break;
            std::memset(mem(kOut166), 0x5a, 0x200u);
            put32(kData_Ptr_Battle_C02722_t166, 0u);
            env.prepare();
            const uint64_t got = invoke<&Game_SetupRandomBurst_C02722>(env, guest, kAddr_Game_SetupRandomBurst_C02722,
                                                                       gptr<void>(kOut166));
            GA2T_CHECK(got == 0u);
            GA2T_CHECK(get32(kOut166 + 0x190u) == 0xffffffffu && get32(kOut166 + 0x198u) == 0x5a5a5a5au);
            GA2T_CHECK(!guest || env.preserved());
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166RandomBurst);

    // ---------------------------------------------------------------- C02940
    int runW166PolarOffset()
    {
        using namespace t166;
        const int before = counters().failures;
        Guard guard;
        constexpr uint32_t kObj166 = 0x00b20000u;
        struct Case
        {
            uint32_t total, step;
            float start[3], end[3];
            bool resets;
        };
        const Case cases[] = {
            {10u, 0u, {5.0f, 30.0f, 12.0f}, {1.0f, 8.0f, -20.0f}, false},
            {10u, 4u, {100.25f, -40.0f, 33.0f}, {7.5f, 45.0f, -5.0f}, false},
            {10u, 9u, {5.0f, 30.0f, 12.0f}, {2.5f, 8.0f, -20.0f}, true},
            {3u, 7u, {5.0f, 30.0f, 12.0f}, {1.0f, 8.0f, -20.0f}, true},
            {0xfffffffcu, 0u, {2.0f, 10.0f, 10.0f}, {1.0f, -10.0f, 5.0f}, true}, // a negative total compares signed
        };
        for (const bool guest : {true, false})
            for (const Case &c : cases)
            {
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    break;
                std::memset(mem(kObj166), 0, 0x200u);
                const uint64_t scale = strtodenv::bits(3.14159265358979);
                const uint64_t divisor = strtodenv::bits(180.0);
                strtodenv::put64(kData_Dbl_AngleScale_C02940_t166, scale);
                strtodenv::put64(kData_Dbl_AngleDivisor_C02940_t166, divisor);
                put32(kObj166 + 0x1a0u, c.total);
                put32(kObj166 + 0x1a4u, c.step);
                for (unsigned i = 0; i < 3u; ++i)
                {
                    putF(kObj166 + 0x180u + 4u * i, c.start[i]);
                    putF(kObj166 + 0x190u + 4u * i, c.end[i]);
                }
                env.prepare();
                invoke<&Game_StepPolarOffset_C02940>(env, guest, kAddr_Game_StepPolarOffset_C02940, gptr<void>(kObj166));

                // the reference, through the program's own double routines
                const float left = static_cast<float>(static_cast<int32_t>(c.total - (c.step + 1u)));
                const float t = ::ga2::fdivS(left, static_cast<float>(static_cast<int32_t>(c.total)));
                const auto wide = [](float f) { return Libgcc_extendsfdf2(f); };
                const uint64_t rest = Libgcc_subdf3(strtodenv::bits(1.0), wide(t));
                float mix[3];
                for (unsigned i = 0; i < 3u; ++i)
                    mix[i] = Libgcc_truncdfsf2(Libgcc_adddf3(wide(t * c.start[i]), Libgcc_muldf3(rest, wide(c.end[i]))));
                const float radius = mix[0];
                const float yaw = Libgcc_truncdfsf2(Libgcc_divdf3(Libgcc_muldf3(wide(mix[1]), scale), divisor));
                const float pitch = Libgcc_truncdfsf2(Libgcc_divdf3(Libgcc_muldf3(wide(mix[2]), scale), divisor));
                const float x = Libgcc_truncdfsf2(
                    Libgcc_muldf3(Libgcc_muldf3(wide(radius), Libc_cos(wide(yaw))), Libc_cos(wide(pitch))));
                const float y = Libgcc_truncdfsf2(Libgcc_muldf3(wide(radius), Libc_sin(wide(yaw))));
                const float z = Libgcc_truncdfsf2(
                    Libgcc_muldf3(Libgcc_muldf3(wide(radius), Libc_cos(wide(yaw))), Libc_sin(wide(pitch))));
                GA2T_CHECK(get32(kObj166 + 0x170u) == fbits(x));
                GA2T_CHECK(get32(kObj166 + 0x174u) == fbits(y));
                GA2T_CHECK(get32(kObj166 + 0x178u) == fbits(z));
                GA2T_CHECK(get32(kObj166 + 0x1a0u) == (c.resets ? 0u : c.total));
                GA2T_CHECK(get32(kObj166 + 0x1a4u) == (c.resets ? 0u : c.step + 1u));
                GA2T_CHECK(get(env.ctx, 29u) == kStack);
                if (guest)
                {
                    GA2T_CHECK(env.preserved());
                    GA2T_CHECK(::ga2::load<uint64_t>(kStack - 0x60u + 0x38u) == kReturn);
                }
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW166PolarOffset);
#endif
} // namespace tests
GA2_END_DISC_NS
