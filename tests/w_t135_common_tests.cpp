// t135: art-free tests of the common natives C00777 (world matrix of a node), C00753 (the same for a chain of nodes), C00107 (flag
// word applier), C00050 (CSceneControl::vfn_13) and C04275 (request block). Each case runs as a guest entry (registers set,
// call-in thunk) and as a C++ call. Expected values are written out from the instruction listings (matrix rows with the listing's
// single-precision steps in its order, the links, stamps and words by hand); the stubs of tests/w_t115_support.h stand for the
// jalr targets. The per-disc data addresses are checked against the lui / addiu pairs of the listings.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t135.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t54.h"
#include "w_t129_support.h"

#include <cstdint>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    using ::ga2::gptr;
    using namespace ::t115test;
    using ::t129test::CtxGuard;

    namespace
    {
        constexpr uint32_t L135(uint32_t high, int32_t imm) { return (high << 16) + static_cast<uint32_t>(imm); }
#if GA2_DISC_IS(ZETTAI)
        static_assert(kData_Word_Counter_2b6940_t135 == L135(0x2B, 0x6940));
        static_assert(kData_Byte_Flag_2ce3f4_t135 == L135(0x2D, -0x1C0C) && kData_Block_Request_2cec40_t135 == L135(0x2D, -0x13C0));
        static_assert(kData_Ptr_Callback_2ce3ec_t135 == L135(0x2D, -0x1C14) && kData_Word_Busy_2ce3f0_t135 == L135(0x2D, -0x1C10));
        static_assert(kData_Block_Result_7ede80_t135 == L135(0x7F, -0x2180));
#elif GA2_DISC_IS(MUGEN_1)
        static_assert(kData_Word_Counter_2b6940_t135 == L135(0x2D, 0x2E40));
        static_assert(kData_Byte_Flag_2ce3f4_t135 == L135(0x2F, -0x560C) && kData_Block_Request_2cec40_t135 == L135(0x2F, -0x4DC0));
        static_assert(kData_Ptr_Callback_2ce3ec_t135 == L135(0x2F, -0x5614) && kData_Word_Busy_2ce3f0_t135 == L135(0x2F, -0x5610));
        static_assert(kData_Block_Result_7ede80_t135 == L135(0x51, -0x4640));
#elif GA2_DISC_IS(MUGEN_2)
        static_assert(kData_Word_Counter_2b6940_t135 == L135(0x2C, -0x7BC0));
        static_assert(kData_Byte_Flag_2ce3f4_t135 == L135(0x2D, -0x10C) && kData_Block_Request_2cec40_t135 == L135(0x2D, 0x740));
        static_assert(kData_Ptr_Callback_2ce3ec_t135 == L135(0x2D, -0x114) && kData_Word_Busy_2ce3f0_t135 == L135(0x2D, -0x110));
        static_assert(kData_Block_Result_7ede80_t135 == L135(0x7F, -0x500));
#elif GA2_DISC_IS(EIGOU_1)
        static_assert(kData_Word_Counter_2b6940_t135 == L135(0x2E, 0xEC0));
        static_assert(kData_Byte_Flag_2ce3f4_t135 == L135(0x30, -0x750C) && kData_Block_Request_2cec40_t135 == L135(0x30, -0x6CC0));
        static_assert(kData_Ptr_Callback_2ce3ec_t135 == L135(0x30, -0x7514) && kData_Word_Busy_2ce3f0_t135 == L135(0x30, -0x7510));
        static_assert(kData_Block_Result_7ede80_t135 == L135(0x52, -0x5DC0));
#else
        static_assert(kData_Word_Counter_2b6940_t135 == L135(0x2D, 0x3EC0));
        static_assert(kData_Byte_Flag_2ce3f4_t135 == L135(0x2F, -0x454C) && kData_Block_Request_2cec40_t135 == L135(0x2F, -0x3D00));
        static_assert(kData_Ptr_Callback_2ce3ec_t135 == L135(0x2F, -0x4554) && kData_Word_Busy_2ce3f0_t135 == L135(0x2F, -0x4550));
        static_assert(kData_Block_Result_7ede80_t135 == L135(0x51, -0x31C0));
#endif

        // ---------------------------------------------------------------- matrices
        struct Mat
        {
            float m[4][4];
        };
        Mat makeMat(float seed)
        {
            Mat r;
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j)
                    r.m[i][j] = seed + 0.37f * static_cast<float>(i * 4 + j) - (j == 2 ? 1.9f : 0.0f) * static_cast<float>(i + 1);
            return r;
        }
        void putMat(uint32_t at, const Mat &x)
        {
            std::memcpy(mem(at), x.m, 64);
        }
        Mat getMat(uint32_t at)
        {
            Mat r;
            std::memcpy(r.m, mem(at), 64);
            return r;
        }
        // The listing's row product: ACC = P0 * x (vmulax); ACC += P1 * y; ACC += P2 * z; result = ACC + P3 * w (every product and
        // every sum rounded to single precision), lane by lane.
        void rowProduct(const Mat &parent, const float row[4], float acc[4], float result[4])
        {
            for (int l = 0; l < 4; ++l)
            {
                const float p0 = parent.m[0][l] * row[0];
                float a = p0;
                const float p1 = parent.m[1][l] * row[1];
                a = a + p1;
                const float p2 = parent.m[2][l] * row[2];
                a = a + p2;
                const float p3 = parent.m[3][l] * row[3];
                acc[l] = a;
                result[l] = a + p3;
            }
        }
        struct Product
        {
            Mat out;
            float lastAcc[4];
        };
        Product multiply(const Mat &parent, const Mat &local)
        {
            Product p{};
            for (int r = 0; r < 4; ++r)
                rowProduct(parent, local.m[r], p.lastAcc, p.out.m[r]);
            return p;
        }
        bool sameBits(const Mat &a, const Mat &b) { return std::memcmp(a.m, b.m, 64) == 0; }
        bool vecIs(__m128 v, const float f[4]) { return std::memcmp(&v, f, 16) == 0; }
        void seedVu0(R5900Context &ctx)
        {
            for (unsigned n = 4; n <= 9; ++n)
                ctx.vu0_vf[n] = _mm_set_ps(100.0f + n, 90.0f + n, 80.0f + n, 70.0f + n);
            ctx.vu0_acc = _mm_set_ps(5.0f, 6.0f, 7.0f, 8.0f);
        }
        bool vuUntouched(const R5900Context &ctx)
        {
            bool ok = true;
            for (unsigned n = 4; n <= 9; ++n)
            {
                const __m128 e = _mm_set_ps(100.0f + n, 90.0f + n, 80.0f + n, 70.0f + n);
                ok = ok && std::memcmp(&ctx.vu0_vf[n], &e, 16) == 0;
            }
            const __m128 a = _mm_set_ps(5.0f, 6.0f, 7.0f, 8.0f);
            return ok && std::memcmp(&ctx.vu0_acc, &a, 16) == 0;
        }

        // What the callback stubs saw: the object, the busy word and the stamp word at the time of the call.
        struct CallbackSeen
        {
            unsigned stub;
            uint32_t object;
            uint32_t busy;
            uint32_t stamp;
            uint64_t a1;
        };
        std::vector<CallbackSeen> &callbackSeen()
        {
            static std::vector<CallbackSeen> v;
            return v;
        }
        void recordCallback(unsigned stub, R5900Context *ctx)
        {
            const uint32_t object = static_cast<uint32_t>(get(*ctx, 4u));
            callbackSeen().push_back({stub, object, get32(object + 0x98u), get32(object + 0x8Cu), get(*ctx, 5u)});
        }

        // ================================================================ C00777
        constexpr uint32_t kObj = 0x00900000u, kPar = 0x00910000u;

        struct MatrixCase
        {
            bool parent = false;
            uint32_t callback = 0; // 0 none, 1 stub 0
            uint32_t busy = 0;
            uint32_t argument = 0xFFFFFFF0u;
            uint32_t counter = 0x80000007u;
            uint32_t pre8c = 0x11112222u;
        };

        void matrixCase(const MatrixCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedVu0(env.ctx);
            callbackSeen().clear();
            stubs().effect = &recordCallback;
            const Mat local = makeMat(0.25f), parentWorld = makeMat(-1.5f);
            putMat(kObj, local);
            std::memset(mem(kObj + 0x40u), 0xCC, 0x40);
            put32(kObj + 0x80u, c.parent ? kPar : 0u);
            put32(kObj + 0x8Cu, c.pre8c);
            put32(kObj + 0x90u, c.callback ? stubAddress(0) : 0u);
            put32(kObj + 0x94u, c.argument);
            put32(kObj + 0x98u, c.busy);
            putMat(kPar + 0x40u, parentWorld);
            put32(kData_Word_Counter_2b6940_t135, c.counter);
            invoke<&Common_UpdateWorldMatrix_C00777>(env, guest, kAddr_Common_UpdateWorldMatrix_C00777, gptr<void>(kObj));
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const Mat world = getMat(kObj + 0x40u);
            if (c.parent)
            {
                const Product p = multiply(parentWorld, local);
                GA2T_CHECK(sameBits(world, p.out));
                GA2T_CHECK(vecIs(env.ctx.vu0_vf[4], parentWorld.m[0]) && vecIs(env.ctx.vu0_vf[5], parentWorld.m[1]));
                GA2T_CHECK(vecIs(env.ctx.vu0_vf[6], parentWorld.m[2]) && vecIs(env.ctx.vu0_vf[7], parentWorld.m[3]));
                GA2T_CHECK(vecIs(env.ctx.vu0_vf[8], local.m[3]) && vecIs(env.ctx.vu0_vf[9], p.out.m[3]));
                GA2T_CHECK(vecIs(env.ctx.vu0_acc, p.lastAcc));
            }
            else
            {
                GA2T_CHECK(sameBits(world, local));
                GA2T_CHECK(vuUntouched(env.ctx));
            }
            GA2T_CHECK(get32(kObj + 0x8Cu) == c.counter);
            GA2T_CHECK(get32(kData_Word_Counter_2b6940_t135) == c.counter);
            GA2T_CHECK(sameBits(getMat(kObj), local));
            const bool called = c.callback != 0 && c.busy == 0;
            GA2T_CHECK(get32(kObj + 0x98u) == c.busy);
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == (called ? 1u : 0u));
            if (called && seen.size() == 1u)
            {
                GA2T_CHECK(seen[0].a0 == kObj && seen[0].a1 == sx(c.argument));
                GA2T_CHECK(seen[0].sp == kStack - 0x10u - kCalloutGap);
                GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == kReturn);
                GA2T_CHECK(callbackSeen().size() == 1u && callbackSeen()[0].busy == 1u && callbackSeen()[0].stamp == c.counter);
                GA2T_CHECK(get32(kObj + 0x98u) == 0u);
            }
            GA2T_CHECK(env.preserved());
            stubs().effect = nullptr;
        }

        // ================================================================ C00753
        constexpr uint32_t kNode[3] = {0x00900000u, 0x00902000u, 0x00904000u}; // leaf (self), its parent, the root

        struct ChainCase
        {
            unsigned depth = 3;                 // 1..3 nodes (kNode[0] is self)
            uint32_t stamp[3] = {0, 0, 0};      // initial +0x8C of leaf, middle, root
            bool callback[3] = {false, false, false};
            uint32_t busy[3] = {0, 0, 0};
            uint32_t counter = 100;
        };

        void chainCase(const ChainCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedVu0(env.ctx);
            callbackSeen().clear();
            stubs().effect = &recordCallback;
            Mat local[3], world[3];
            for (unsigned i = 0; i < c.depth; ++i)
            {
                local[i] = makeMat(0.5f * static_cast<float>(i) + 0.125f);
                world[i] = makeMat(-3.0f + static_cast<float>(i));
                putMat(kNode[i], local[i]);
                putMat(kNode[i] + 0x40u, world[i]);
                put32(kNode[i] + 0x80u, i + 1 < c.depth ? kNode[i + 1] : 0u);
                put32(kNode[i] + 0x8Cu, c.stamp[i]);
                put32(kNode[i] + 0x90u, c.callback[i] ? stubAddress(i) : 0u);
                put32(kNode[i] + 0x94u, 0xFFFF0000u + i);
                put32(kNode[i] + 0x98u, c.busy[i]);
            }
            put32(kData_Word_Counter_2b6940_t135, c.counter);
            const uint64_t got = invoke<&Common_UpdateWorldMatrixChain_C00753>(env, guest, kAddr_Common_UpdateWorldMatrixChain_C00753,
                                                                                gptr<void>(kNode[0]));
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            // the listing's walk, written out: the root first, then each child down to self
            const unsigned root = c.depth - 1u;
            uint32_t counter = c.counter;
            uint32_t stamp[3] = {c.stamp[0], c.stamp[1], c.stamp[2]};
            Mat expectWorld[3] = {world[0], world[1], world[2]};
            uint32_t dirty = 0;
            uint32_t walk = stamp[root];
            std::vector<unsigned> order; // nodes whose callback the listing runs, in order
            if (stamp[root] == 0u)
            {
                expectWorld[root] = local[root];
                counter += 1u;
                stamp[root] = counter;
                if (c.callback[root] && c.busy[root] == 0u)
                    order.push_back(root);
                walk = stamp[root];
                dirty = 1;
            }
            Product last{};
            bool anyProduct = false;
            unsigned previous = root;
            for (unsigned k = root; k-- > 0;)
            {
                if (dirty == 0)
                {
                    if (((stamp[k] - walk) & 0x80000000u) == 0u)
                        walk = stamp[k];
                    else
                    {
                        counter += 1u;
                        dirty = 1;
                    }
                }
                if (dirty != 0)
                {
                    last = multiply(expectWorld[previous], local[k]);
                    expectWorld[k] = last.out;
                    anyProduct = true;
                    stamp[k] = counter;
                    if (c.callback[k] && c.busy[k] == 0u)
                        order.push_back(k);
                }
                previous = k;
            }
            GA2T_CHECK(got == dirty);
            GA2T_CHECK(get32(kData_Word_Counter_2b6940_t135) == counter);
            for (unsigned i = 0; i < c.depth; ++i)
            {
                GA2T_CHECK(sameBits(getMat(kNode[i] + 0x40u), expectWorld[i]));
                GA2T_CHECK(sameBits(getMat(kNode[i]), local[i]));
                GA2T_CHECK(get32(kNode[i] + 0x8Cu) == stamp[i]);
                GA2T_CHECK(get32(kNode[i] + 0x98u) == c.busy[i]);
                GA2T_CHECK(get32(kNode[i] + 0x80u) == (i + 1 < c.depth ? kNode[i + 1] : 0u));
            }
            if (anyProduct)
            {
                // vf4..vf7 hold the last parent (the previous node's world), vf9 the last result row, vf8 the last local row
                GA2T_CHECK(vecIs(env.ctx.vu0_vf[9], last.out.m[3]) && vecIs(env.ctx.vu0_acc, last.lastAcc));
            }
            else
            {
                GA2T_CHECK(vuUntouched(env.ctx));
            }
            const auto &seen = stubs().seen;
            GA2T_CHECK(seen.size() == order.size());
            for (size_t i = 0; i < seen.size() && i < order.size(); ++i)
            {
                GA2T_CHECK(seen[i].stub == order[i]);
                GA2T_CHECK(seen[i].a0 == kNode[order[i]] && seen[i].a1 == sx(0xFFFF0000u + order[i]));
                GA2T_CHECK(seen[i].sp == kStack - 0x150u - kCalloutGap);
                GA2T_CHECK(callbackSeen()[i].busy == 1u && callbackSeen()[i].stamp == stamp[order[i]]);
            }
            // the saved registers in the frame (s0..s7, fp, ra at +0x100 .. +0x148)
            for (unsigned i = 0; i < 8u; ++i)
                GA2T_CHECK(get64(kStack - 0x150u + 0x100u + 8u * i) == pattern(16 + i));
            GA2T_CHECK(get64(kStack - 0x150u + 0x140u) == pattern(30) && get64(kStack - 0x150u + 0x148u) == kReturn);
            GA2T_CHECK(env.preserved());
            stubs().effect = nullptr;
        }
    }

    int runW135WorldMatrix()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            for (const bool parent : {false, true})
            {
                MatrixCase c;
                c.parent = parent;
                matrixCase(c, guest);
                c.callback = 1;
                matrixCase(c, guest);
                c.busy = 1;
                matrixCase(c, guest);
                c.busy = 0xFFFFFFFFu;
                c.argument = 5;
                matrixCase(c, guest);
            }
            // a stored counter of 0 is copied as it is
            MatrixCase zero;
            zero.counter = 0;
            matrixCase(zero, guest);
            ChainCase c;
            // root never computed: everything is recomputed; stamps become the incremented counter
            c.stamp[0] = 7; c.stamp[1] = 9; c.stamp[2] = 0;
            chainCase(c, guest);
            c.callback[0] = c.callback[1] = c.callback[2] = true;
            chainCase(c, guest);
            c.busy[1] = 3;
            chainCase(c, guest);
            // all stamps current: nothing is recomputed (equal stamps, increasing stamps)
            ChainCase same;
            same.stamp[0] = 50; same.stamp[1] = 50; same.stamp[2] = 50;
            chainCase(same, guest);
            same.stamp[0] = 80; same.stamp[1] = 60; same.stamp[2] = 50;
            same.callback[0] = same.callback[1] = same.callback[2] = true;
            chainCase(same, guest);
            // the middle node older than the root: counter incremented, middle and leaf recomputed
            ChainCase old;
            old.stamp[0] = 80; old.stamp[1] = 40; old.stamp[2] = 50;
            old.callback[0] = old.callback[1] = old.callback[2] = true;
            chainCase(old, guest);
            // only the leaf older than its parent
            old.stamp[0] = 40; old.stamp[1] = 60; old.stamp[2] = 50;
            chainCase(old, guest);
            old.busy[0] = 1;
            chainCase(old, guest);
            // the difference wraps through 2^31: 0x80000001 - 5 is positive in 32 bits (current), 5 - 0x80000001 is negative (older)
            ChainCase wrap;
            wrap.stamp[0] = 0x80000001u; wrap.stamp[1] = 5; wrap.stamp[2] = 5;
            chainCase(wrap, guest);
            wrap.stamp[0] = 5; wrap.stamp[1] = 5; wrap.stamp[2] = 0x80000001u;
            chainCase(wrap, guest);
            // two nodes, one node
            ChainCase two;
            two.depth = 2; two.stamp[0] = 1; two.stamp[1] = 9;
            chainCase(two, guest);
            two.stamp[1] = 0; two.callback[0] = two.callback[1] = true;
            chainCase(two, guest);
            ChainCase one;
            one.depth = 1; one.stamp[0] = 5;
            chainCase(one, guest);
            one.stamp[0] = 0; one.callback[0] = true;
            chainCase(one, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135WorldMatrix);

    // ==================================================================== C00107
    namespace
    {
        constexpr uint32_t kSelf = 0x00900000u, kList = 0x00920000u, kObjects = 0x00A00000u;
        uint32_t objectOf(uint32_t idx) { return kObjects + idx * 0x100u; }

        void flagCase(int32_t flags, const std::vector<int32_t> &listed, int64_t count, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            put32(kSelf, 0u);
            for (uint32_t idx = 0; idx < 256u; ++idx)
            {
                put32(kSelf + 0x30u + idx * 0xCu, objectOf(idx) + 0x1Cu); // the link; its word 0 (next link) stays 0
                put32(objectOf(idx) + 0x3Cu, 0xA5A5A5A4u | (idx & 1u));
            }
            for (size_t i = 0; i < listed.size(); ++i)
                put32(kList + 4u * static_cast<uint32_t>(i), static_cast<uint32_t>(listed[i]));
            invoke<&Common_ApplyFlagWordSkipListed_C00107>(env, guest, kAddr_Common_ApplyFlagWordSkipListed_C00107, gptr<void>(kSelf),
                                                           flags, gptr<void>(kList), count);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            for (uint32_t idx = 0; idx < 256u; ++idx)
            {
                bool skipped = false;
                if (count > 0)
                    for (int64_t i = 0; i < count && i < static_cast<int64_t>(listed.size()); ++i)
                        skipped = skipped || static_cast<int64_t>(listed[static_cast<size_t>(i)]) == static_cast<int64_t>(idx);
                const uint32_t initial = 0xA5A5A5A4u | (idx & 1u);
                const uint32_t expected = skipped ? initial : (flags != 0 ? (initial | 1u) : (initial & ~1u));
                GA2T_CHECK(get32(objectOf(idx) + 0x3Cu) == expected);
            }
            // the frame: the flag word at its base, s0..s3 and ra above
            GA2T_CHECK(get32(kStack - 0x40u) == static_cast<uint32_t>(flags));
            for (unsigned i = 0; i < 4u; ++i)
                GA2T_CHECK(get64(kStack - 0x40u + 0x10u + 8u * i) == pattern(16 + i));
            GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
            GA2T_CHECK(env.preserved());
        }
    }

    int runW135FlagWordSkipListed()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            flagCase(1, {3, 7, 255, 0}, 4, guest);
            flagCase(0, {3, 7, 255, 0}, 4, guest);
            flagCase(-1, {3, 7, 255, 0}, 4, guest);
            flagCase(0x100, {3, 7, 255, 0}, 4, guest);
            // only the first `count` words are looked at
            flagCase(1, {9, 11, 13}, 2, guest);
            // out of range entries never match
            flagCase(1, {256, -1, 0x7FFFFFFF, static_cast<int32_t>(0x80000000)}, 4, guest);
            // sign-extended words: -1 is not index 255
            flagCase(0, {-1, -256}, 2, guest);
            // count zero and negative: nothing is skipped
            flagCase(1, {3, 7}, 0, guest);
            flagCase(1, {3, 7}, -5, guest);
            // a 64 bit count: the low word 3 with upper bits set is negative as a whole: nothing is skipped
            flagCase(1, {3, 7, 9}, static_cast<int64_t>(0xFFFFFFFF00000003ull), guest);
            // one word
            flagCase(1, {128}, 1, guest);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135FlagWordSkipListed);

    // ==================================================================== C00050
    namespace
    {
        constexpr uint32_t kCtlSelf = 0x00900000u, kFactory = 0x00910000u, kFactoryVt = 0x00920000u, kElement = 0x00930000u,
                           kElementVt = 0x00940000u, kBuffer = 0x00950000u, kHeapBlock = 0x00B00000u;
        constexpr uint64_t kArg = 0x1122334455667788ull;

        enum class Kind
        {
            Room,       // finish before the capacity end
            NullFinish, // finish null, capacity not
            Full        // finish == capacity: C06064 grows the vector
        };
        struct SceneCase
        {
            int64_t index = 5;
            int64_t mode = 0;
            Kind kind = Kind::Room;
            uint32_t fullCount = 0; // elements of a full vector
            int16_t adjFactory = -0x20, adj30 = 0x18, adj8 = -8;
        };

        void sceneCase(const SceneCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            seedHeap(kData_Heap_Default, kHeapBlock, 0x4000u);
            put32(kData_Label_VecAux8, 0u);
            put32(kCtlSelf, kFactory);
            put32(kFactory, kFactoryVt);
            put16(kFactoryVt + 8u, static_cast<uint16_t>(c.adjFactory));
            put32(kFactoryVt + 0xCu, stubAddress(0));
            put32(kElement + 4u, kElementVt);
            put16(kElementVt + 0x30u, static_cast<uint16_t>(c.adj30));
            put32(kElementVt + 0x34u, stubAddress(1));
            put16(kElementVt + 8u, static_cast<uint16_t>(c.adj8));
            put32(kElementVt + 0xCu, stubAddress(2));
            uint32_t start = kBuffer, finish = kBuffer, capacity = kBuffer + 0x40u;
            if (c.kind == Kind::NullFinish)
            {
                finish = 0u;
                capacity = 0x1000u;
            }
            if (c.kind == Kind::Full)
            {
                start = c.fullCount != 0u
                            ? C00022(gptr<void>(kData_Heap_Default), 8u * c.fullCount, 0x10u, gptr<const char>(0u), gptr<const char>(0u), 0x7bu).addr
                            : 0u;
                finish = capacity = start + 8u * c.fullCount;
            }
            put32(kCtlSelf + 0x18u, start);
            put32(kCtlSelf + 0x1Cu, finish);
            put32(kCtlSelf + 0x20u, capacity);
            if (c.kind != Kind::Full)
                std::memset(mem(kBuffer), 0, 0x100);
            for (uint32_t i = 0; i < (c.kind == Kind::Full ? c.fullCount : 2u); ++i)
                put64((c.kind == Kind::Full ? start : kBuffer) + 8u * i, i == 0 ? 0x0123456789ABCDEFull : 0x0FEDCBA987654321ull);
            put32(kElement, 0xDEADBEEFu);
            stubs().results[0] = {kElement};
            stubs().peekAddress = kStack - 0x40u + 4u;
            invoke<&CSceneControl_vfn_13>(env, guest, kAddr_CSceneControl_vfn_13, gptr<void>(kCtlSelf), c.index, c.mode, kArg);
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            const auto &seen = stubs().seen;
            if (c.index < 0)
            {
                GA2T_CHECK(seen.empty());
                GA2T_CHECK(get32(kCtlSelf + 0x1Cu) == finish && get32(kElement) == 0xDEADBEEFu);
                GA2T_CHECK(env.preserved());
                return;
            }
            // the factory first (a0 = the object plus the entry's adjustment), the frame's index word still -1 then
            GA2T_CHECK(!seen.empty());
            if (seen.empty())
                return;
            GA2T_CHECK(seen[0].stub == 0u && seen[0].a0 == sx(kFactory + static_cast<uint32_t>(static_cast<int32_t>(c.adjFactory))));
            GA2T_CHECK(seen[0].a1 == static_cast<uint64_t>(c.index));
            GA2T_CHECK(seen[0].sp == kStack - 0x40u - kCalloutGap && seen[0].peek == 0xFFFFFFFFu);
            GA2T_CHECK(get32(kElement) == kCtlSelf);
            const uint32_t pairElement = kElement, pairIndex = static_cast<uint32_t>(c.index);
            uint32_t newStart = kBuffer, newFinish;
            if (c.kind == Kind::Full)
            {
                // C06064 grew the vector into a new block: the old elements, then the pair at the end
                newStart = get32(kCtlSelf + 0x18u);
                GA2T_CHECK(newStart >= kHeapBlock && newStart < kHeapBlock + 0x4000u);
                const uint32_t oldCount = c.fullCount;
                for (uint32_t i = 0; i < oldCount; ++i)
                    GA2T_CHECK(get64(newStart + 8u * i) == (i == 0 ? 0x0123456789ABCDEFull : 0x0FEDCBA987654321ull));
                GA2T_CHECK(get32(newStart + 8u * oldCount) == pairElement && get32(newStart + 8u * oldCount + 4u) == pairIndex);
                newFinish = newStart + 8u * (oldCount + 1u);
                GA2T_CHECK(get32(kCtlSelf + 0x1Cu) == newFinish);
                GA2T_CHECK(get32(kCtlSelf + 0x20u) == newStart + 8u * (oldCount ? 2u * oldCount : 1u));
            }
            else if (finish != 0u)
            {
                GA2T_CHECK(get32(finish) == pairElement && get32(finish + 4u) == pairIndex);
                GA2T_CHECK(get32(kCtlSelf + 0x1Cu) == finish + 8u);
                GA2T_CHECK(get32(kCtlSelf + 0x20u) == capacity);
            }
            else
            {
                GA2T_CHECK(get32(kCtlSelf + 0x1Cu) == 8u);
            }
                        // the element's entries: +0x30 for mode 1 only, then +8
            const size_t entries = c.mode == 1 ? 2u : 1u;
            GA2T_CHECK(seen.size() == 1u + entries);
            size_t at = 1;
            if (c.mode == 1 && seen.size() > at)
            {
                GA2T_CHECK(seen[at].stub == 1u && seen[at].a0 == sx(kElement + static_cast<uint32_t>(static_cast<int32_t>(c.adj30))));
                GA2T_CHECK(seen[at].a1 == kArg && seen[at].sp == kStack - 0x40u - kCalloutGap);
                ++at;
            }
            if (seen.size() > at)
            {
                GA2T_CHECK(seen[at].stub == 2u && seen[at].a0 == sx(kElement + static_cast<uint32_t>(static_cast<int32_t>(c.adj8))));
                GA2T_CHECK(seen[at].a1 == kArg && seen[at].sp == kStack - 0x40u - kCalloutGap);
            }
            // the frame: the pair at +0 / +4, then s0..s3 and ra
            GA2T_CHECK(get32(kStack - 0x40u) == pairElement && get32(kStack - 0x40u + 4u) == pairIndex);
            for (unsigned i = 0; i < 4u; ++i)
                GA2T_CHECK(get64(kStack - 0x40u + 0x10u + 8u * i) == pattern(16 + i));
            GA2T_CHECK(get64(kStack - 0x40u + 0x30u) == kReturn);
            GA2T_CHECK(env.preserved());
        }
    }

    int runW135SceneControl13()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            // negative index (64 bit): nothing is called or written, also with a non-negative low word
            for (const int64_t index : {static_cast<int64_t>(-1), static_cast<int64_t>(0x8000000000000000ull),
                                        static_cast<int64_t>(0xFFFFFFFF00000005ull)})
            {
                SceneCase c;
                c.index = index;
                c.mode = 1;
                sceneCase(c, guest);
            }
            // room left: modes 0, 1 and others (a 64 bit compare: 0x100000001 is not 1)
            for (const int64_t mode : {static_cast<int64_t>(0), static_cast<int64_t>(1), static_cast<int64_t>(2), static_cast<int64_t>(-1),
                                       static_cast<int64_t>(0x100000001ll)})
            {
                SceneCase c;
                c.mode = mode;
                sceneCase(c, guest);
            }
            {
                SceneCase c; // index 0 and a large positive 64 bit index (its low word is stored)
                c.index = 0; c.mode = 1; sceneCase(c, guest);
                c.index = 0x100000005ll; sceneCase(c, guest);
                c.index = 0x7FFFFFFFFFFFFFFFll; sceneCase(c, guest);
            }
            {
                SceneCase c; // the end pointer null (the capacity end not): the end becomes 8
                c.kind = Kind::NullFinish; c.mode = 1;
                sceneCase(c, guest);
            }
            {
                SceneCase c; // the vector is full (also empty): C06064 grows it
                c.kind = Kind::Full; c.mode = 1;
                for (const uint32_t count : {2u, 1u, 0u})
                {
                    c.fullCount = count;
                    sceneCase(c, guest);
                }
            }
            {
                SceneCase c;
                c.adjFactory = 0x1230; c.adj30 = -0x40; c.adj8 = 0; c.mode = 1;
                sceneCase(c, guest);
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135SceneControl13);

    // ==================================================================== C04275
    namespace
    {
        constexpr uint32_t kRequest = 0x00900000u;

        struct RequestCase
        {
            uint32_t id = 5;
            uint32_t callback = 0;      // 0 none, else stub 0 answering `answer`
            uint64_t answer = 0;
            uint32_t state = 0;         // the state word +0x10 before
            uint32_t length = 0x80;
            uint32_t base = 0x00A00040u;
        };

        void requestCase(const RequestCase &c, bool guest)
        {
            CtxGuard guard;
            Env env;
            GA2T_CHECK(env.ok);
            if (!env.ok)
                return;
            env.prepare();
            const uint32_t words[7] = {c.id, 0x1001u, c.length, 0x1003u, c.base, 0x1005u, 0x1006u};
            for (unsigned i = 0; i < 7u; ++i)
                put32(kRequest + 4u * i, words[i]);
            const uint32_t block = kData_Block_Request_2cec40_t135, result = kData_Block_Result_7ede80_t135;
            std::memset(mem(block), 0x77, 0x30);
            std::memset(mem(result), 0x55, 0x20);
            put32(block + 0x10u, c.state);
            put32(kData_Ptr_Callback_2ce3ec_t135, c.callback ? stubAddress(0) : 0u);
            put32(kData_Word_Busy_2ce3f0_t135, 0x66666666u);
            put32(result + 0x18u, 0x44444444u);
            stubs().results[0] = {c.answer};
            stubs().peekAddress = kData_Word_Busy_2ce3f0_t135;
            const uint64_t got = invoke<&Common_SetRequestBlock_C04275>(env, guest, kAddr_Common_SetRequestBlock_C04275, uint64_t{0xABCDEF01234567ull},
                                                                        gptr<const void>(kRequest));
            if (guest)
                GA2T_CHECK(env.ctx.pc == kReturn);
            GA2T_CHECK(got == sx(result));
            GA2T_CHECK(get32(block) == c.id && get32(block + 4u) == 0x1001u && get32(block + 8u) == c.length && get32(block + 0xCu) == 0x1003u);
            GA2T_CHECK(get32(block + 0x20u) == c.base && get32(block + 0x24u) == 0x1005u && get32(block + 0x28u) == 0x1006u);
            GA2T_CHECK(mem(kData_Byte_Flag_2ce3f4_t135)[0] == 1u);
            GA2T_CHECK(get32(block + 0x14u) == 0x77777777u && get32(block + 0x1Cu) == 0x77777777u && get32(block + 0x2Cu) == 0x77777777u);
            const auto &seen = stubs().seen;
            if (c.id == 999u)
            {
                // the cache range [base, base + length - 1] was invalidated; nothing else changed
                GA2T_CHECK(seen.empty());
                GA2T_CHECK(get32(block + 0x10u) == c.state && get32(kData_Word_Busy_2ce3f0_t135) == 0x66666666u);
                GA2T_CHECK(get32(result) == 0x55555555u && get32(result + 4u) == 0x55555555u && get32(result + 8u) == 0x55555555u);
                GA2T_CHECK(get32(result + 0x18u) == 0x44444444u);
                GA2T_CHECK(env.preserved());
                return;
            }
            uint32_t state = c.state;
            uint32_t word4 = 0;
            if (c.callback != 0u)
            {
                GA2T_CHECK(seen.size() == 1u);
                if (seen.size() == 1u)
                {
                    GA2T_CHECK(seen[0].peek == 1u && seen[0].sp == kStack - 0x30u - kCalloutGap);
                    GA2T_CHECK(seen[0].frame[0] == pattern(16) && seen[0].frame[1] == pattern(17) && seen[0].frame[5] == kReturn);
                }
                GA2T_CHECK(get32(result + 8u) == 0u && get32(result + 0x18u) == 0u && get32(kData_Word_Busy_2ce3f0_t135) == 0u);
                word4 = static_cast<uint32_t>(c.answer) & 0xFFFFFFF0u;
                const uint32_t nibble = static_cast<uint32_t>(c.answer & 0xFu);
                if (nibble == 2u || nibble == 4u)
                    state = nibble;
            }
            else
            {
                GA2T_CHECK(seen.empty());
                GA2T_CHECK(get32(result + 8u) == 0x55555555u && get32(result + 0x18u) == 0x44444444u);
                GA2T_CHECK(get32(kData_Word_Busy_2ce3f0_t135) == 0x66666666u);
            }
            GA2T_CHECK(get32(result + 4u) == word4);
            if (state == 3u)
                state = 2u;
            GA2T_CHECK(get32(block + 0x10u) == state);
            GA2T_CHECK(get32(result) == (state == 2u ? 0u : 1u));
            GA2T_CHECK(env.preserved());
        }
    }

    int runW135RequestBlock()
    {
        const int before = counters().failures;
        for (const bool guest : {true, false})
        {
            // id 999: the cache range is invalidated (a0 is not read)
            {
                RequestCase c;
                c.id = 999u;
                requestCase(c, guest);
                c.callback = 1;
                requestCase(c, guest);
                c.length = 1;
                requestCase(c, guest);
            }
            // another id (also one that only matches in its low word is not 999 here: the compare is of the word)
            for (const uint32_t id : {0u, 998u, 1000u, 0xFFFFFFFFu, 0x80000000u + 999u})
            {
                RequestCase c;
                c.id = id;
                requestCase(c, guest);
            }
            // no callback: the state word 3 becomes 2, other states stay; the result flag is 0 only for state 2
            for (const uint32_t state : {0u, 1u, 2u, 3u, 4u, 5u})
            {
                RequestCase c;
                c.state = state;
                requestCase(c, guest);
            }
            // a callback: the answer's low nibble 2 or 4 becomes the state; the word is the answer with the nibble cleared
            for (const uint64_t answer : {0x12345672ull, 0x12345674ull, 0x12345671ull, 0x12345673ull, 0x12345670ull, 0x1234567Full,
                                           0xFFFFFFFF80000002ull, 0x0000000100000004ull, 0x0000000300000000ull})
                for (const uint32_t state : {0u, 3u, 4u})
                {
                    RequestCase c;
                    c.callback = 1;
                    c.answer = answer;
                    c.state = state;
                    requestCase(c, guest);
                }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW135RequestBlock);
}
GA2_END_DISC_NS
