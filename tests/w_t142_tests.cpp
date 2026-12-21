// t142: art-free tests of the slg_sys_modelcol_to_rescache gap routines (src/game/w_t142_modelcol_a.cpp, w_t142_modelcol_b.cpp).
// Every case runs as a guest entry (call-in thunk) and as a C++ call. The constructor and update calls through vtables go to the
// stub handlers of tests/w_t115_support.h (a0, sp and the frame the native built are recorded); expected values are computed here
// from the listings (float steps in the listing's order, list links by hand).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t131.h"
#include "w_t128_support.h"

#include <cmath>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t128test;

    namespace
    {
        constexpr uint32_t kMgr = 0x00900000u, kM = kMgr + 0x60u; // manager and its effect block (+0x60)
        constexpr uint32_t kNodes = 0x00910000u, kVt = 0x00920000u, kOther = 0x00930000u;
        constexpr uint32_t nodeOf(uint32_t i) { return kNodes + 0x200u * i; }
        constexpr uint32_t kSentinel = 0xa5a5a5a5u;

        uint32_t bitsOf(float f) { return floatBitsOf(f); }
        float fl(uint32_t bits) { return floatOf(bits); }

        // The vtable of every node: constructor entry (+0x10: halfword adjust, function) and update entry (+0x18).
        void nodeVtable(uint32_t node, int16_t ctorAdjust, int16_t updateAdjust)
        {
            put32(node + 0x78u, kVt);
            put16(kVt + 0x10u, static_cast<uint16_t>(ctorAdjust));
            put32(kVt + 0x14u, stubAddress(0));
            put16(kVt + 0x18u, static_cast<uint16_t>(updateAdjust));
            put32(kVt + 0x1cu, stubAddress(1));
        }

        // The C00090 world of state 2: a handle table object whose handle lookup finds nothing, so the callee only builds its frame
        // (the handle words of self + 0x30 at the callee's sp + 0 and + 4).
        void queueWorld() { put32(kData_Word_C00090_HandleTable_t131, 0x00940000u); }

        // ----------------------------------------------------------------------------- update (C02972, C02975)
        struct UpdateCase
        {
            float a[3], b[3];
            uint32_t wA, wB; // the w words of the two vectors
            float age;
            uint32_t before, after; // +0x74, +0x70 of the node
            int16_t adjust;
        };
        uint32_t g_effectAge = 0;
        void ageEffect(unsigned, R5900Context *) { put32(nodeOf(0) + 0x40u, g_effectAge); }

        template <auto Fn>
        int runUpdate(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            const uint32_t prevNode = nodeOf(1), nextNode = nodeOf(2);
            const std::vector<UpdateCase> cases = {
                {{1.0f, 2.0f, 3.0f}, {4.0f, 5.0f, 6.0f}, 0x11111111u, 0x22222222u, 0.0f, 0u, 0u, 0x20},
                {{-1.0f, 2.0f, -3.0f}, {4.0f, 5.0f, 6.0f}, 0x11111111u, 0x22222222u, 4.999f, 0u, 0u, -0x10},
                {{1.0f, 0.0f, 0.0f}, {-1.0f, 0.0f, 0.0f}, 0x33333333u, 0x44444444u, 5.0f, prevNode, nextNode, 0x30},
                {{1.0e-3f, 0.0f, 0.0f}, {1.0e-3f, 0.0f, 5.0e-5f}, 7u, 8u, 7.5f, prevNode, 0u, 0x30},
                {{0.0f, 0.0f, 0.0f}, {1.0f, 1.0f, 1.0f}, 9u, 10u, 5.0f, 0u, nextNode, 0x30},
                {{2.0f, 2.0f, 2.0f}, {1.0f, 1.0f, 1.0f}, 9u, 10u, 100.0f, 0u, 0u, 0x30},
                {{2.0f, 2.0f, 2.0f}, {1.0f, 1.0f, 1.0f}, 9u, 10u, std::nanf(""), prevNode, nextNode, 0x30},
            };
            for (bool guest : {true, false})
                for (const UpdateCase &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    nodeVtable(nodeOf(0), 0x10, c.adjust);
                    for (uint32_t n : {nodeOf(0), prevNode, nextNode})
                        for (uint32_t o = 0; o < 0x80u; o += 4u)
                            if (o != 0x78u || n != nodeOf(0))
                                put32(n + o, kSentinel);
                    const uint32_t N = nodeOf(0);
                    put32(N + 0x78u, kVt);
                    for (unsigned i = 0; i < 3u; ++i)
                    {
                        put32(N + 0x10u + 4u * i, bitsOf(c.a[i]));
                        put32(N + 0x20u + 4u * i, bitsOf(c.b[i]));
                    }
                    put32(N + 0x1cu, c.wA);
                    put32(N + 0x2cu, c.wB);
                    put32(N + 0x40u, 0x3f800000u); // the call replaces it (the age is read after the vtable call)
                    put32(N + 0x74u, c.before);
                    put32(N + 0x70u, c.after);
                    put32(prevNode + 0x70u, N);
                    put32(prevNode + 0x74u, 0x1234u);
                    put32(nextNode + 0x74u, N);
                    put32(nextNode + 0x70u, 0x5678u);
                    const uint32_t freeHead = 0x00960000u;
                    put32(kM + 8u, freeHead);
                    put32(kM + 0xCu, nextNode);
                    g_effectAge = bitsOf(c.age);
                    stubs().effect = &ageEffect;
                    invoke<Fn>(env, guest, entry, gptr<void>(kMgr), gptr<void>(N));
                    // the update entry of the vtable ran once with a0 = node + adjustment, below the 0x20 byte frame (s0, s1, ra)
                    GA2T_CHECK(stubs().seen.size() == 1u);
                    if (stubs().seen.size() == 1u)
                    {
                        const Seen &s = stubs().seen[0];
                        GA2T_CHECK(s.stub == 1u);
                        GA2T_CHECK(s.a0 == sx(N + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                        GA2T_CHECK(s.sp == kStack - 0x20u - kCalloutGap);
                        GA2T_CHECK(s.frame[0] == pattern(16) && s.frame[1] == pattern(17) && s.frame[2] == kReturn);
                    }
                    // the vectors: cleared to vf0 = (0, 0, 0, 1) when the xyz dot product (vmul.xyz, vaddy.x, vaddz.x) is positive
                    float x = c.a[0] * c.b[0];
                    const float y = c.a[1] * c.b[1], z = c.a[2] * c.b[2];
                    x = x + y;
                    x = x + z;
                    const bool cleared = 0.0f < x;
                    for (unsigned i = 0; i < 3u; ++i)
                    {
                        GA2T_CHECK(get32(N + 0x10u + 4u * i) == (cleared ? 0u : bitsOf(c.a[i])));
                        GA2T_CHECK(get32(N + 0x20u + 4u * i) == (cleared ? 0u : bitsOf(c.b[i])));
                    }
                    GA2T_CHECK(get32(N + 0x1cu) == (cleared ? 0x3f800000u : c.wA));
                    GA2T_CHECK(get32(N + 0x2cu) == (cleared ? 0x3f800000u : c.wB));
                    // the fade words
                    const float fade = 1.0f - c.age / 5.0f;
                    GA2T_CHECK(get32(N + 0x44u) == bitsOf(fade) && get32(N + 0x48u) == bitsOf(fade));
                    // the unlink
                    const bool unlink = 5.0f <= c.age;
                    GA2T_CHECK(get32(N + 0x40u) == bitsOf(c.age));
                    if (!unlink)
                    {
                        GA2T_CHECK(get32(kM + 8u) == freeHead && get32(kM + 0xCu) == nextNode);
                        GA2T_CHECK(get32(N + 0x74u) == c.before && get32(N + 0x70u) == c.after);
                        GA2T_CHECK(get32(prevNode + 0x70u) == N && get32(nextNode + 0x74u) == N);
                    }
                    else
                    {
                        uint32_t tail = nextNode;
                        if (c.before != 0u && c.after == 0u)
                        {
                            tail = c.before;
                            GA2T_CHECK(get32(c.before + 0x70u) == 0u);
                        }
                        else if (c.before != 0u)
                        {
                            GA2T_CHECK(get32(c.before + 0x70u) == c.after && get32(c.after + 0x74u) == c.before);
                        }
                        else if (c.after == 0u)
                            tail = 0u;
                        else
                            GA2T_CHECK(get32(c.after + 0x74u) == 0u);
                        GA2T_CHECK(get32(kM + 0xCu) == tail);
                        GA2T_CHECK(get32(N + 0x74u) == freeHead && get32(kM + 8u) == N);
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            return counters().failures - before;
        }
                // ----------------------------------------------------------------------------- shared world helpers
        // The Axl library's generator (Rng_NextGlobal): counter word at kData_AxlBss + 0x1da0, the n-th draw is the word at +4 (n + 1)
        // after the counter was incremented. Reseeding makes the same draws come again.
        void seedAxl(uint32_t seed)
        {
            const uint32_t st = kData_AxlBss + 0x1da0u;
            put32(st, 0u);
            uint32_t x = seed;
            for (uint32_t i = 1; i <= 0x20Au; ++i)
            {
                x = x * 1664525u + 1013904223u;
                put32(st + 4u * i, x);
            }
        }
        // The lagged generator of the common library (Common_RandomNext31): index word, then the state words; with the index at -1
        // the n-th draw is state[n] >> 1.
        void seedCommon(uint32_t seed)
        {
            put32(kData_RandomIndex, 0xffffffffu);
            uint32_t x = seed;
            for (uint32_t i = 0; i < 0x209u; ++i)
            {
                x = x * 22695477u + 1u;
                put32(kData_RandomState + 4u * i, x ^ (x >> 15));
            }
        }
        uint32_t commonDraw(uint32_t n) { return get32(kData_RandomState + 4u * n) >> 1; }

        void checkQueueFrame(uint32_t frameBytes, uint32_t handle)
        {
            // Common_QueueTreeOfWord30_C00090 (frame 0x30) stores the handle word of self + 0x30 at its sp + 0 and + 4
            GA2T_CHECK(get32(kStack - frameBytes - 0x30u) == handle && get32(kStack - frameBytes - 0x2cu) == handle);
            GA2T_CHECK(get64(kStack - frameBytes - 0x08u) == kReturn); // its ra spill
        }

        // The free list of `free` nodes (node 0 first), the active list tail `tail` and the effect block's state fields.
        void freeWorld(uint32_t free, uint32_t tail, int16_t ctorAdjust)
        {
            for (uint32_t i = 0; i < 40u; ++i)
                for (uint32_t o = 0; o < 0x80u; o += 4u)
                    put32(nodeOf(i) + o, kSentinel);
            for (uint32_t o = 0; o < 0x80u; o += 4u)
                put32(kOther + o, kSentinel);
            for (uint32_t i = 0; i < free; ++i)
            {
                nodeVtable(nodeOf(i), ctorAdjust, 0);
                put32(nodeOf(i) + 0x74u, i + 1u < free ? nodeOf(i + 1u) : 0u);
            }
            put32(kM + 8u, free ? nodeOf(0) : 0u);
            put32(kM + 0xCu, tail);
        }
        // After the loop: the list links of the `popped` first nodes.
        void checkLists(uint32_t free, uint32_t popped, uint32_t tail)
        {
            uint32_t prev = tail;
            for (uint32_t i = 0; i < popped; ++i)
            {
                GA2T_CHECK(get32(nodeOf(i) + 0x74u) == prev);
                GA2T_CHECK(get32(nodeOf(i) + 0x70u) == (i + 1u < popped ? nodeOf(i + 1u) : 0u));
                prev = nodeOf(i);
            }
            GA2T_CHECK(get32(kM + 0xCu) == prev);
            GA2T_CHECK(get32(kM + 8u) == (popped < free ? nodeOf(popped) : 0u));
            for (uint32_t i = popped; i < free; ++i)
                GA2T_CHECK(get32(nodeOf(i) + 0x70u) == kSentinel); // the free nodes are untouched
        }

        // ----------------------------------------------------------------------------- spawn rows (C02982, C02979)
        constexpr auto Fn976 = &Game_SpawnModelColNode_C02976;
        constexpr uint32_t kScratch = 0x00970000u;
        template <auto Fn, int Count, uint32_t FirstBits, bool EightRule>
        int runSpawnRows(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            struct Case
            {
                uint32_t free, tail;
                int16_t adjust;
            };
            const std::vector<Case> cases = {{0u, 0u, 0x20}, {1u, 0u, 0x30}, {5u, kOther, -0x20}, {Count + 1u, 0u, 0x40},
                                             {Count + 4u, kOther, 0x10}};
            for (bool guest : {true, false})
            {
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedAxl(17u);
                    freeWorld(c.free, c.tail, c.adjust);
                    put32(kM + 0x18u, 1u);
                    put32(kM + 0x2cu, 0u);
                    put32(kM + 0x1cu, bitsOf(1.5f));
                    put32(kM + 0x20u, bitsOf(-2.25f));
                    put32(kM + 0x24u, bitsOf(3.0f));
                    invoke<Fn>(env, guest, entry, gptr<void>(kMgr));
                    const uint32_t popped = c.free < Count + 1u ? c.free : Count + 1u;
                    GA2T_CHECK(stubs().seen.size() == popped);
                    for (uint32_t i = 0; i < popped && i < stubs().seen.size(); ++i)
                    {
                        const Seen &s = stubs().seen[i];
                        GA2T_CHECK(s.stub == 0u);
                        GA2T_CHECK(s.a0 == sx(nodeOf(i) + static_cast<uint32_t>(static_cast<int32_t>(c.adjust))));
                        GA2T_CHECK(s.sp == kStack - 0x90u - kCalloutGap);
                        const uint32_t base = kStack - 0x90u;
                        GA2T_CHECK(get64(base + 0x40u) == pattern(16) && get64(base + 0x48u) == pattern(17) &&
                                   get64(base + 0x50u) == pattern(18) && get64(base + 0x58u) == pattern(19) &&
                                   get64(base + 0x60u) == pattern(20) && get64(base + 0x68u) == kReturn);
                    }
                    GA2T_CHECK(get32(kM + 0x2cu) == 1u && get32(kM + 0x18u) == 1u);
                    checkLists(c.free, popped, c.tail);
                    if (popped)
                    {
                        // the identity matrix the rotation reads: rows at sp + 0 .. 0x30
                        const uint32_t sp = kStack - 0x90u;
                        const uint32_t one = 0x3f800000u;
                        const uint32_t ident[16] = {one, 0, 0, 0, 0, one, 0, 0, 0, 0, one, 0, 0, 0, 0, one};
                        for (uint32_t k = 0; k < 16u; ++k)
                            GA2T_CHECK(get32(sp + 4u * k) == ident[k]);
                        GA2T_CHECK(::ga2::g_env.ctx != nullptr);
                    }
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                    // the rows: replay the generator and the rotation row (a native callee) for every node
                    seedAxl(17u);
                    for (uint32_t i = 0; i < popped; ++i)
                    {
                        const uint32_t N = nodeOf(i);
                        GA2T_CHECK(get32(N + 0x0u) == bitsOf(1.5f) && get32(N + 0x4u) == bitsOf(-2.25f));
                        GA2T_CHECK(get32(N + 0x8u) == bitsOf(3.0f) && get32(N + 0xCu) == 0x3f800000u);
                        const uint32_t one = 0x3f800000u;
                        const uint32_t ident[16] = {one, 0, 0, 0, 0, one, 0, 0, 0, 0, one, 0, 0, 0, 0, one};
                        for (uint32_t k = 0; k < 16u; ++k)
                            put32(kScratch + 4u * k, ident[k]);
                        Game_RandomRotationRow2_C02242(gptr<void>(kScratch + 0x80u), gptr<void>(kScratch), fl(0x40490fdau), 0.0f);
                        uint32_t row[4], row2[4];
                        for (uint32_t k = 0; k < 3u; ++k)
                        {
                            row[k] = bitsOf(fl(get32(kScratch + 0x80u + 4u * k)) * fl(FirstBits));
                            row2[k] = bitsOf(fl(row[k]) * -1.0f);
                        }
                        row[3] = row2[3] = get32(kScratch + 0x8cu);
                        for (uint32_t k = 0; k < 4u; ++k)
                        {
                            GA2T_CHECK(get32(N + 0x10u + 4u * k) == row[k]);
                            GA2T_CHECK(get32(N + 0x20u + 4u * k) == row2[k]);
                        }
                    }
                }
                // the other states and the end of state 1
                struct Gate
                {
                    int32_t state;
                    uint32_t spawned, tailWord, scaleWord;
                    int32_t expectState;
                };
                const std::vector<Gate> gates = EightRule
                    ? std::vector<Gate>{{1, 1u, 0u, bitsOf(8.5f), 2}, {1, 1u, 0u, bitsOf(8.0f), 1}, {1, 1u, 5u, bitsOf(7.0f), 1},
                                        {1, 1u, 0u, 0x7fc00000u, 1}, {1, 1u, 0u, bitsOf(100.0f), 2}, {0, 0u, 0u, 0u, 0},
                                        {3, 0u, 0u, 0u, 3}, {-5, 1u, 0u, bitsOf(9.0f), -5}}
                    : std::vector<Gate>{{1, 1u, 0u, 0u, 2}, {1, 1u, 7u, 0u, 1}, {1, 1u, 0u, bitsOf(100.0f), 2}, {0, 0u, 0u, 0u, 0},
                                        {3, 0u, 0u, 0u, 3}, {-5, 1u, 0u, 0u, -5}};
                for (const Gate &g : gates)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    freeWorld(3u, 0u, 0x20);
                    put32(kM + 0x18u, static_cast<uint32_t>(g.state));
                    put32(kM + 0x2cu, g.spawned);
                    put32(kM + 0xCu, g.tailWord);
                    put32(kM + 0x10u, g.scaleWord);
                    invoke<Fn>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(get32(kM + 0x18u) == static_cast<uint32_t>(g.expectState));
                    GA2T_CHECK(stubs().seen.empty() && get32(kM + 8u) == nodeOf(0) && get32(kM + 0x2cu) == g.spawned);
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                // state 2: C00090 (queue tree) with self, below the 0x90 byte frame
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    queueWorld();
                    freeWorld(2u, 0u, 0x20);
                    put32(kM + 0x18u, 2u);
                    put32(kM + 0x2cu, 1u);
                    put32(kMgr + 0x30u, 0x00000003u);
                    invoke<Fn>(env, guest, entry, gptr<void>(kMgr));
                    checkQueueFrame(0x90u, 3u);
                    GA2T_CHECK(get32(kM + 0x18u) == 2u && stubs().seen.empty() && get32(kM + 8u) == nodeOf(0));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
            }
            return counters().failures - before;
        }

        // ----------------------------------------------------------------------------- C02976
        int runSpawnNode(uint32_t entry)
        {
            EnvGuard guard;
            const int before = counters().failures;
            struct Case
            {
                int32_t state;
                uint32_t x, y; // [m + 0x10], [m + 0x14] as bits
                uint32_t free;
                bool spawn;
                int32_t expectState;
                bool decrement;
            };
            const uint32_t y1 = bitsOf(0.5f);
            const std::vector<Case> cases = {
                {1, bitsOf(1.0f), y1, 2u, true, 1, true},       {1, bitsOf(2.0f), y1, 0u, false, 1, true},
                {1, bitsOf(0.0f), 0x3D4CCCCCu, 1u, true, 1, true},     {1, bitsOf(0.0f), 0x3D4CCCCDu, 1u, true, 1, true},
                {1, bitsOf(0.0f), 0x3D4CCCCBu, 1u, false, 1, false},   {1, bitsOf(2.25f), y1, 1u, false, 1, false},
                {1, bitsOf(2.5f), y1, 1u, false, 1, false},            {1, bitsOf(2.5001f), y1, 1u, false, 2, false},
                {1, 0x7fc00000u, y1, 1u, false, 2, false},             {0, bitsOf(1.0f), y1, 1u, false, 0, false},
                {3, bitsOf(1.0f), y1, 1u, false, 3, false},
            };
            for (bool guest : {true, false})
            {
                for (const Case &c : cases)
                {
                    Env env;
                    GA2T_CHECK(env.ok);
                    if (!env.ok)
                        return counters().failures - before;
                    env.prepare();
                    seedCommon(5u);
                    freeWorld(c.free, 0u, 0x20);
                    put32(kM + 0x18u, static_cast<uint32_t>(c.state));
                    put32(kM + 0x10u, c.x);
                    put32(kM + 0x14u, c.y);
                    put32(kM + 0x1cu, bitsOf(1.5f));
                    put32(kM + 0x20u, bitsOf(-2.25f));
                    put32(kM + 0x24u, bitsOf(3.0f));
                    invoke<Fn976>(env, guest, entry, gptr<void>(kMgr));
                    GA2T_CHECK(get32(kM + 0x18u) == static_cast<uint32_t>(c.expectState));
                    const uint32_t N = nodeOf(0);
                    const uint32_t popped = c.spawn || (c.free && c.decrement) ? 1u : 0u;
                    GA2T_CHECK(stubs().seen.size() == popped);
                    if (popped)
                    {
                        GA2T_CHECK(stubs().seen[0].a0 == sx(N + 0x20u));
                        GA2T_CHECK(stubs().seen[0].sp == kStack - 0x40u - kCalloutGap);
                        const uint32_t base = kStack - 0x40u;
                        GA2T_CHECK(get64(base) == pattern(16) && get64(base + 8u) == pattern(17) && get64(base + 0x10u) == kReturn);
                        GA2T_CHECK(get32(base + 0x18u) == floatBitsOf(floatOf(0x3f000000u + 20u)) &&
                                   get32(base + 0x30u) == floatBitsOf(floatOf(0x3f000000u + 23u)));
                        // position words, three draws, the listing's float steps
                        const float f20 = fl(0x4EFFFFFFu), f23 = 0.5f, f22 = 10.0f, f21 = 200.0f, f3 = 4.0f;
                        float v1 = static_cast<float>(static_cast<int32_t>(commonDraw(0)));
                        v1 = ((v1 / f20) - f23) * f22 * f21;
                        float v2 = static_cast<float>(static_cast<int32_t>(commonDraw(1)));
                        v2 = ((v2 / f20) - f23) * f22 * f21;
                        float v3 = static_cast<float>(static_cast<int32_t>(commonDraw(2)));
                        v3 = ((v3 / f20) - f23) * f22 * f21;
                        GA2T_CHECK(get32(N) == bitsOf(1.5f) && get32(N + 4u) == bitsOf(-2.25f) && get32(N + 8u) == bitsOf(3.0f));
                        GA2T_CHECK(get32(N + 0x10u) == bitsOf(v1) && get32(N + 0x14u) == bitsOf(v2) && get32(N + 0x18u) == bitsOf(v3));
                        GA2T_CHECK(get32(N + 0x20u) == bitsOf(-v1 * f3) && get32(N + 0x24u) == bitsOf(-v2 * f3));
                        GA2T_CHECK(get32(N + 0x28u) == bitsOf(-v3 * f3));
                        GA2T_CHECK(get32(kM + 0xCu) == N && get32(N + 0x74u) == 0u && get32(N + 0x70u) == 0u);
                        GA2T_CHECK(get32(kM + 8u) == (c.free > 1u ? nodeOf(1) : 0u));
                    }
                    GA2T_CHECK(get32(kM + 0x14u) == (c.decrement ? bitsOf(fl(c.y) - fl(0x3D4CCCCCu)) : c.y));
                    GA2T_CHECK(env.preserved() && entered(env, guest));
                }
                Env env;
                GA2T_CHECK(env.ok);
                if (!env.ok)
                    return counters().failures - before;
                env.prepare();
                queueWorld();
                freeWorld(1u, 0u, 0x20);
                put32(kM + 0x18u, 2u);
                put32(kMgr + 0x30u, 3u);
                invoke<Fn976>(env, guest, entry, gptr<void>(kMgr));
                checkQueueFrame(0x40u, 3u);
                GA2T_CHECK(stubs().seen.empty() && env.preserved() && entered(env, guest));
            }
            return counters().failures - before;
        }
    }

    int runW142SpawnNodeC02976() { return runSpawnNode(kAddr_Game_SpawnModelColNode_C02976); }
    GA2T_REGISTER(runW142SpawnNodeC02976);
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
    int runW142UpdateC02972() { return runUpdate<&Game_UpdateModelColNode_C02972>(kAddr_Game_UpdateModelColNode_C02972); }
    GA2T_REGISTER(runW142UpdateC02972);
    int runW142UpdateC02975() { return runUpdate<&Game_UpdateModelColNode_C02975>(kAddr_Game_UpdateModelColNode_C02975); }
    GA2T_REGISTER(runW142UpdateC02975);
    int runW142SpawnRowsC02982() { return runSpawnRows<&Game_SpawnModelColRows_C02982, 0xB, 0x43960000u, false>(kAddr_Game_SpawnModelColRows_C02982); }
    GA2T_REGISTER(runW142SpawnRowsC02982);
    int runW142SpawnRowsC02979() { return runSpawnRows<&Game_SpawnModelColRows_C02979, 0x1F, 0x44160000u, true>(kAddr_Game_SpawnModelColRows_C02979); }
    GA2T_REGISTER(runW142SpawnRowsC02979);
#endif
}
GA2_END_DISC_NS
