// Art-free tests of the wave t83 natives that run real callees with state: the keyed list removal C00429 (heap), the swing reset
// C02179 and the random rotation row C02242 (mugen-1, eigou-1, eigou-2) and the sorted node attach C04179 (fixed pool)
// (src/common/w_t83_common.cpp, src/game/w_t83_game.cpp). Expected values come from the instruction listings: the callee
// calls are the listings' (Common_ListRemoveEqualWord_C06160, Game_UpdateFloats244From16C, Game_StepSwingRotation,
// Game_RandomRotateMatrix_C02239, Common_AllocSortedNode run for real) and the writes between them are made by hand.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/ee.h"
#include "test_support.h"
#include "w_t57_env.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::ga2test;
    using namespace t57env;

    namespace
    {
        struct CtxGuard83g
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard83g()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32g(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32g(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        void WFg(uint32_t a, float v) { std::memcpy(mem(a), &v, 4); }
        std::vector<uint8_t> snapg(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
    }

    // ---------------------------------------------------------------------------------------------------- C00429
    int runW83ListRemove28()
    {
        const int before = counters().failures;
        Env57 env;
        constexpr uint32_t kSelf = 0x00c20000u, kSentinel = 0x00c20400u, kKey = 0x00c20500u;
        constexpr uint32_t kList = kSelf + 0x28u; // the circular list embedded at +0x28 (its sentinel pointer at +0x2c)
        constexpr uint32_t kCount = 4;
        for (uint32_t mask = 0; mask < (1u << kCount); ++mask)
            for (uint32_t key : {7u, 0xFFFFFFFFu})
            {
                uint32_t nodes[kCount];
                auto build = [&]() {
                    env.reseed();
                    std::memset(mem(kSelf), 0x44, 0x600);
                    for (uint32_t i = 0; i < kCount; ++i)
                        nodes[i] = allocate57(0x20u + 0x10u * i).addr;
                    for (uint32_t i = 0; i < kCount; ++i)
                    {
                        W32g(nodes[i] + 0, i + 1 < kCount ? nodes[i + 1] : kSentinel);
                        W32g(nodes[i] + 4, i > 0 ? nodes[i - 1] : kSentinel);
                        W32g(nodes[i] + 8, (mask >> i & 1u) ? key : 0x100u + i);
                    }
                    W32g(kSentinel + 0, nodes[0]);
                    W32g(kSentinel + 4, nodes[kCount - 1]);
                    W32g(kList + 4, kSentinel);
                };
                build();
                Common_RemoveWordFromList28_C00429(gptr<void>(kSelf), key);
                const auto gotHeap = heapImage57();
                const auto gotList = snapg(kSelf, 0x600);
                // the key word sits at the frame's sp + 0 (the frame is 0x20 below the entry sp) and sp comes back
                GA2T_CHECK(R32g(kStack57 - 0x20u) == key);
                GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == kStack57);
                // the oracle: the unlink writes and the releases made by hand, in list order, on an identical build
                build();
                for (uint32_t i = 0; i < kCount; ++i)
                    if (mask >> i & 1u)
                    {
                        const uint32_t previous = R32g(nodes[i] + 4), following = R32g(nodes[i] + 0);
                        W32g(previous + 0, following);
                        W32g(following + 4, previous);
                        (void)C00024(gptr<void>(kData_Heap_Default), gptr<void>(nodes[i]), kData_File_Repalloc_2d9ed0, 0x86u);
                    }
                GA2T_CHECK(heapImage57() == gotHeap);
                GA2T_CHECK(snapg(kSelf, 0x600) == gotList);
                // the survivors in order, linked both ways through the sentinel
                uint32_t cursor = kSentinel;
                bool linked = true;
                for (uint32_t i = 0; i < kCount; ++i)
                    if (!(mask >> i & 1u))
                    {
                        linked = linked && R32g(cursor + 0) == nodes[i] && R32g(nodes[i] + 4) == cursor;
                        cursor = nodes[i];
                    }
                linked = linked && R32g(cursor + 0) == kSentinel && R32g(kSentinel + 4) == cursor;
                GA2T_CHECK(linked);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83ListRemove28);

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    // ---------------------------------------------------------------------------------------------------- C02179
    int runW83ResetFloatsAndStep()
    {
        CtxGuard83g guard;
        const int before = counters().failures;
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kSrc = 0x250u, kDst = 0x254u;
#else
        constexpr uint32_t kSrc = 0x244u, kDst = 0x248u;
#endif
        constexpr uint32_t kA = 0x00c30000u, kB = 0x00c32000u, kSpan = 0x1000u;
        struct Case { uint32_t word16c; float position; float dt; };
        const Case cases[] = {{0u, 0.0f, 0.25f}, {0u, 0.5f, 0.25f}, {0u, -0.75f, 0.5f}, {1u, 0.5f, 0.125f}, {2u, 0.3f, 0.25f}, {1u, 0.0f, 1.0f}};
        for (const Case &c : cases)
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000));
            for (uint32_t o = 0; o < kSpan; o += 4)
                W32g(kA + o, 0x3F000000u + (o * 0x9E3779B1u >> 20)); // small positive floats
            W32g(kA + 0x16C, c.word16c);
            WFg(kA + 0x1CC, c.position); // the position of the swing (the target at +0x1d0 is cleared by the function)
            W32g(kA + 0x1D0, 0x40000000u);
            std::memcpy(mem(kB), mem(kA), kSpan);
            Game_ResetFloatsAndStepSwing_C02179(gptr<void>(kA), c.dt);
            // the listing's steps on a copy: the float set-up, +0x1d0 = 0, the word copy kSrc -> kDst, then the swing step
            Game_UpdateFloats244From16C(gptr<void>(kB));
            const uint32_t word = R32g(kB + kSrc);
            W32g(kB + 0x1D0, 0u);
            W32g(kB + kDst, word);
            Game_StepSwingRotation(gptr<void>(kB), c.dt);
            GA2T_CHECK(snapg(kA, kSpan) == snapg(kB, kSpan));
            GA2T_CHECK(R32g(kA + kDst) == R32g(kA + kSrc));
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29])) == 0x00F00000u);
        }
        // different dt gives a different swing: the argument really reaches Game_StepSwingRotation
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000));
            auto prepare = [&](uint32_t obj) {
                std::memset(mem(obj), 0, kSpan);
                W32g(obj + 0x16C, 0u);
                WFg(obj + 0x1CC, 0.5f);
                WFg(obj + 0x1A0 + 4, 1.0f);
            };
            prepare(kA);
            prepare(kB);
            Game_ResetFloatsAndStepSwing_C02179(gptr<void>(kA), 0.25f);
            Game_ResetFloatsAndStepSwing_C02179(gptr<void>(kB), 0.5f);
            GA2T_CHECK(snapg(kA, kSpan) != snapg(kB, kSpan));
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83ResetFloatsAndStep);

    // ---------------------------------------------------------------------------------------------------- C02242
    int runW83RandomRotationRow()
    {
        CtxGuard83g guard;
        const int before = counters().failures;
        constexpr uint32_t kSp = 0x00380000u, kIn = 0x00330000u, kDst = 0x00331000u, kRef = 0x00332000u;
        struct Case { float range, prev; uint32_t randA, randB; };
        const Case cases[] = {{1.0f, 0.25f, 0x20000000u, 0x30000000u}, {2.0f, 0.0f, 0x7ffffff0u, 0x10000000u},
                              {0.5f, -0.5f, 0xe0000000u, 0x40000000u}, {3.0f, 1.0f, 0x00000000u, 0x80000001u}};
        for (const Case &c : cases)
        {
            auto seed = [&]() {
                installArena();
                R5900Context &ctx = installContext();
                ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp));
                // the generator state (index word at kData_AxlBss + 0x1da0, -1 so the next two draws are words 1 and 2)
                W32g(kData_AxlBss + 0x1da0u, 0xffffffffu);
                W32g(kData_AxlBss + 0x1da0u + 4u, c.randA);
                W32g(kData_AxlBss + 0x1da0u + 8u, c.randB);
                const float in[16] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.8f, 0.6f, 0.0f, 0.0f, -0.6f, 0.8f, 0.0f, 10.0f, 20.0f, 30.0f, 1.0f};
                for (int i = 0; i < 16; ++i)
                    WFg(kIn + 4u * i, in[i]);
                std::memset(mem(kDst), 0xEE, 0x40);
                std::memset(mem(kRef), 0xEE, 0x100);
            };
            seed();
            const float got = Game_RandomRotationRow2_C02242(gptr<void>(kDst), gptr<void>(kIn), c.range, c.prev);
            R5900Context &ctx = *::ga2::g_env.ctx;
            const std::vector<uint8_t> dstAfter = snapg(kDst, 0x40);
            const uint64_t t9Low = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[25]));
            const uint64_t t9High = static_cast<uint64_t>(_mm_cvtsi128_si64(_mm_srli_si128(ctx.r[25], 8)));
            GA2T_CHECK(static_cast<uint32_t>(_mm_cvtsi128_si64(ctx.r[29])) == kSp);
            // the reference: the same random rotation made directly (out = a separate matrix); the destination is its row 2
            seed();
            const float want = Game_RandomRotateMatrix_C02239(c.range, c.prev, gptr<void>(kRef), gptr<void>(kIn));
            GA2T_CHECK(::ga2::bitsOfFloat(got) == ::ga2::bitsOfFloat(want));
            GA2T_CHECK(std::memcmp(dstAfter.data(), mem(kRef + 0x20), 16) == 0);
            for (uint32_t o = 16; o < 0x40; ++o)
                GA2T_CHECK(dstAfter[o] == 0xEE);
            uint64_t row[2];
            std::memcpy(row, mem(kRef + 0x20), 16);
            GA2T_CHECK(t9Low == row[0] && t9High == row[1]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83RandomRotationRow);
#endif

    // ---------------------------------------------------------------------------------------------------- C04179
    int runW83AttachSortedNode()
    {
        CtxGuard83g guard;
        const int before = counters().failures;
        // the lui / addiu pair of the listing (zettai 0x29 : 0x7168, mugen-1 and eigou-2 0x2b : 0x3620 / 0x46a0, mugen-2 0x2a :
        // -0x7388, eigou-1 0x2c : 0x1690)
#if GA2_DISC_IS(ZETTAI)
        constexpr uint32_t kTag = (0x29u << 16) + 0x7168u;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr uint32_t kTag = (0x2Bu << 16) + 0x3620u;
#elif GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t kTag = (0x2Au << 16) - 0x7388u;
#elif GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kTag = (0x2Cu << 16) + 0x1690u;
#else
        constexpr uint32_t kTag = (0x2Bu << 16) + 0x46A0u;
#endif
        constexpr uint32_t kSelf = 0x00c70000u, kHead = 0x00c71000u, kBlockA = 0x00c72000u, kBlockB = 0x00c73000u;
        const uint32_t pool = kData_FixedPool_2b6690;
        for (uint32_t key : {0u, 5u, 0x80000000u, 0xFFFFFFFFu})
        {
            installArena();
            R5900Context &ctx = installContext();
            ctx.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(0x00F00000));
            std::memset(mem(kSelf), 0x31, 0x40);
            W32g(kSelf + 0x10, kHead);
            W32g(kSelf + 0x14, 0xDEADBEEFu);
            // an empty list and a pool with two free blocks
            W32g(kHead, kHead);
            W32g(kHead + 4, kHead);
            for (uint32_t o = 0; o < 0x80; o += 4)
            {
                W32g(kBlockA + o, 0xCCCCCCCCu);
                W32g(kBlockB + o, 0xCCCCCCCCu);
            }
            W32g(pool + 0xC, 2u);
            W32g(pool + 0x10, kBlockA);
            W32g(kBlockA, kBlockB);
            W32g(kBlockB, 0u);
            Game_AttachSortedNode_C04179(gptr<void>(kSelf), key);
            // the node is the first block of the pool; its record holds the tag (+0x78), self (+0x7c), the key (+0xc) and the
            // flag 1 (+0x10 = 0x60000000); it is the only member of the head's list; self keeps it at +0x14
            GA2T_CHECK(R32g(kSelf + 0x14) == kBlockA);
            GA2T_CHECK(R32g(kBlockA + 0x78) == kTag && R32g(kBlockA + 0x7C) == kSelf && R32g(kBlockA + 0xC) == key);
            GA2T_CHECK(R32g(kBlockA + 0x10) == 0x60000000u && R32g(kBlockA + 0x8) == 3u);
            GA2T_CHECK(R32g(kHead) == kBlockA && R32g(kHead + 4) == kBlockA && R32g(kBlockA) == kHead && R32g(kBlockA + 4) == kHead);
            GA2T_CHECK(R32g(pool + 0xC) == 1u && R32g(pool + 0x10) == kBlockB);
            for (uint32_t o = 0; o < 0x40; ++o)
                if (o < 0x10 || o >= 0x18)
                    GA2T_CHECK(*mem(kSelf + o) == 0x31);
            // a second node with the same key goes behind the first (equal keys stay in order)
            W32g(kSelf + 0x10, kHead);
            Game_AttachSortedNode_C04179(gptr<void>(kSelf), key);
            GA2T_CHECK(R32g(kSelf + 0x14) == kBlockB && R32g(kBlockB + 0x78) == kTag);
            GA2T_CHECK(R32g(kHead) == kBlockA && R32g(kBlockA) == kBlockB && R32g(kBlockB) == kHead && R32g(kHead + 4) == kBlockB);
            // the pool is empty: the word +0x14 gets 0 and the list is untouched
            const auto listBefore = snapg(kHead, 0x10);
            Game_AttachSortedNode_C04179(gptr<void>(kSelf), key);
            GA2T_CHECK(R32g(kSelf + 0x14) == 0u && snapg(kHead, 0x10) == listBefore && R32g(pool + 0xC) == 0u);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW83AttachSortedNode);
} // namespace tests
GA2_END_DISC_NS
