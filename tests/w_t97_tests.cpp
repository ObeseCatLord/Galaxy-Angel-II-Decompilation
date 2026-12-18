// Art-free tests of the wave t97 natives (compiled once per disc): the child walk C00045, the tagged pool release C00567, the BGM
// table singleton release C00690, the camera matrix C00768, the vtable slots C00871 / C00876 (src/common/w_t97_common.cpp), the
// CConfigWin1 slot C01061, the name copy C01211, the re-keying C03436, the counted float store C03897 and the member vector walk
// C04116 (src/game/w_t97_game.cpp) and the short string store C04661 (src/axl/w_t97_axl.cpp). Expected values are worked out from the
// instruction listings (dossiers plus the code behind the first branch target, read from the recompiled sources), not from the
// sources under test; the per-disc numbers below are literals of those listings. The callees run for real on the same memory image
// and their documented effects are what the tests look at (pool push: the node record and the pool words; list re-insertion: the
// ring order; the tree and member walks have no stores, so they are judged by what they leave alone).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "test_support.h"
#include "w_t40_env.h"
#include "w_t57_env.h"

#include <algorithm>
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
        constexpr uint32_t kSp97 = 0x00F00000u;
        struct CtxGuard97
        {
            R5900Context *ctx = ::ga2::g_env.ctx;
            uint8_t *rdram = ::ga2::g_env.rdram;
            ~CtxGuard97()
            {
                ::ga2::g_env.ctx = ctx;
                ::ga2::g_env.rdram = rdram;
            }
        };
        uint32_t R32(uint32_t a) { uint32_t v; std::memcpy(&v, mem(a), 4); return v; }
        void W32(uint32_t a, uint32_t v) { std::memcpy(mem(a), &v, 4); }
        uint32_t fb(float f) { uint32_t b; std::memcpy(&b, &f, 4); return b; }
        std::vector<uint8_t> snap(uint32_t a, uint32_t n) { return std::vector<uint8_t>(mem(a), mem(a) + n); }
        void begin97()
        {
            installArena();
            R5900Context &c = installContext();
            c.r[29] = _mm_cvtsi64_si128(static_cast<int64_t>(kSp97));
        }
        // One literal per disc, in the order zettai, mugen-1, mugen-2, eigou-1, eigou-2.
        template <class T>
        T pd(T z, T m1, T m2, T e1, T e2)
        {
            const T all[]{z, m1, m2, e1, e2};
            return all[GA2_DISC];
        }
    } // namespace

    // ---------------------------------------------------------------------------------------------------------- C00045
    // Common_VisitTree_C00046 has no stores: the walk is judged by the memory it leaves alone, and (entered as the recompiled caller
    // enters it, the first call only) by the registers the first visit leaves: a1 = the depth 1 (a leaf), 2 for a grandchild.
    int runW97VisitTreeChildren()
    {
        t40::GEnv f;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00800000u, kids = 0x00801000u, grand = 0x00802000u;
        for (uint32_t count = 0; count <= 5; ++count)
        {
            std::memset(mem(self), 0, 0x4000);
            t40::wr(self + 4, count != 0 ? kids : 0u);
            for (uint32_t i = 0; i < count; ++i)
            {
                t40::wr(kids + 0x100u * i + 8, i + 1 < count ? kids + 0x100u * (i + 1) : 0u);
                if (i % 2 == 1)
                {
                    t40::wr(kids + 0x100u * i + 4, grand + 0x100u * i);
                    t40::wr(grand + 0x100u * i + 8, grand + 0x100u * i + 0x80u);
                }
            }
            const auto start = snap(self, 0x4000);
            f.enter(0u);
            Common_VisitTreeChildren_C00045(gptr<void>(self));
            GA2T_CHECK(snap(self, 0x4000) == start);
            GA2T_CHECK(f.reg(29u) == t40::GEnv::kStack);
        }
        // first child a leaf: the first visit is C00046(child, 1); with a leaf its only effect is a1 = 1
        std::memset(mem(self), 0, 0x4000);
        t40::wr(self + 4, kids);
        t40::wr(kids + 8, kids + 0x100u);
        f.set(4u, 0x1111u);
        f.set(5u, 0x2222u);
        f.enter(kAddr_Common_VisitTree_C00046);
        Common_VisitTreeChildren_C00045(gptr<void>(self));
        GA2T_CHECK(f.returned(kAddr_Common_VisitTree_C00046 + 0x70u));
        GA2T_CHECK(f.reg(5u) == 1u && f.reg(4u) == 0x1111u);
        // first child with a grandchild: the visit of the grandchild is made with depth 2 (a0 = the grandchild)
        std::memset(mem(self), 0, 0x4000);
        t40::wr(self + 4, kids);
        t40::wr(kids + 4, grand);
        t40::wr(kids + 8, kids + 0x100u);
        f.set(4u, 0x1111u);
        f.set(5u, 0x2222u);
        f.enter(kAddr_Common_VisitTree_C00046);
        Common_VisitTreeChildren_C00045(gptr<void>(self));
        GA2T_CHECK(f.returned(kAddr_Common_VisitTree_C00046 + 0x70u));
        GA2T_CHECK(f.reg(5u) == 2u && f.reg(4u) == grand);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97VisitTreeChildren);

    // ---------------------------------------------------------------------------------------------------------- C00567
    int runW97ReleasePoolNodeTagged()
    {
        t40::GEnv f;
        const int before = counters().failures;
        // the listing: a0 = lui 0x2b / 0x2d / 0x2b / 0x2e / 0x2d + the addiu of the disc (the node pool object), a1 = 0x120a98 etc.
        const uint32_t pool = pd(0x2B6490u, 0x2D2990u, 0x2B7F90u, 0x2E0A10u, 0x2D3A10u);
        const uint32_t tag = pd(0x120A98u, 0x120CB0u, 0x120B18u, 0x120CB0u, 0x120CB0u);
        constexpr uint32_t n0 = 0x00C02000u, n1 = 0x00C02100u;
        const auto setup = [&] {
            t40::wr(pool + 8, n0);
            t40::wr(n0 + 0x10, n1);
            t40::wr(pool + 0xC, 0x5555u);
            t40::wr(pool + 0x10, 1u);
            t40::wr(pool + 0x14, 1u);
            t40::wr(n0, 0xDEADu);
        };
        const uint64_t nodes[] = {0x00C03000u, 0x80000000u, 0x100000000ull, 0xFFFFFFFF00C04000ull, 1u};
        for (const uint64_t node : nodes)
        {
            setup();
            f.enter(0u);
            Common_ReleasePoolNodeTagged_C00567(node);
            // the node is pushed through C00038: the record is (0, tag, node low word, 2) and becomes the pool's last node
            GA2T_CHECK(t40::rd(n0) == 0u && t40::rd(n0 + 4) == tag && t40::rd(n0 + 8) == static_cast<uint32_t>(node) && t40::rd(n0 + 0xC) == 2u);
            GA2T_CHECK(t40::rd(pool + 8) == n1 && t40::rd(pool + 0xC) == n0 && t40::rd(pool + 0x10) == 2u);
        }
        setup();
        f.enter(0u);
        Common_ReleasePoolNodeTagged_C00567(0u);
        GA2T_CHECK(t40::rd(n0) == 0xDEADu && t40::rd(pool + 8) == n0 && t40::rd(pool + 0xC) == 0x5555u && t40::rd(pool + 0x10) == 1u);
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97ReleasePoolNodeTagged);

    // ---------------------------------------------------------------------------------------------------------- C00690
    namespace
    {
        void restoreHeap97(const std::vector<uint8_t> &image)
        {
            std::memcpy(mem(kData_Heap_Default - 0x100u), image.data(), 0x300);
            std::memcpy(mem(t57env::kBlock57), image.data() + 0x300, t57env::kBlockSize57 + 0x40u);
        }
    } // namespace

    int runW97ReleaseBgmTable()
    {
        const int before = counters().failures;
        const uint32_t global = pd(0x2B68F0u, 0x2D2DF0u, 0x2B83F0u, 0x2E0E70u, 0x2D3E70u);
        // the table object of C00693: record count and the second table offset per disc (read from that function's listing)
        const uint32_t count = pd(0x60u, 0x89u, 0x69u, 0xADu, 0x89u);
        const uint32_t second = pd(0x3C0Cu, 0x55ACu, 0x41ACu, 0x6C2Cu, 0x55ACu);
        for (int hasBuffer = 0; hasBuffer < 2; ++hasBuffer)
            for (int hasObject = 0; hasObject < 2; ++hasObject)
            {
                t57env::Env57 env;
                const uint32_t self = t57env::allocate57(0xE000u).addr;
                const uint32_t buffer = hasBuffer ? t57env::allocate57(0x40u).addr : 0u;
                std::memset(mem(self), 0, 0xE000);
                for (uint32_t i = 0; i != count; ++i)
                {
                    W32(self + 0xA0u * i + 0xCu + 0x9Cu, 0x5A5Au);
                    W32(self + 0xA0u * i + second + 0x9Cu, 0x6B6Bu);
                }
                W32(self + 4, buffer);
                W32(global, hasObject ? self : 0u);
                const auto start = t57env::heapImage57();
                const auto selfBefore = t57env::snapshot57(self, 0x100);
                Common_ReleaseBgmTableSingleton_C00690();
                const auto mine = t57env::heapImage57();
                GA2T_CHECK(R32(global) == 0u);
                if (!hasObject)
                {
                    // a null word: nothing at all happens
                    GA2T_CHECK(mine == start && t57env::snapshot57(self, 0x100) == selfBefore);
                    continue;
                }
                GA2T_CHECK(mine != start);
                GA2T_CHECK(R32(self + 0xCu + 0x9Cu) == 0u && R32(self + 0xA0u * (count - 1) + second + 0x9Cu) == 0u);
                // the listing: C00692(object, 3) = the table teardown C00693(object), then C00060(object) (bit 0 of the flags)
                restoreHeap97(start);
                Common_TeardownBgmTable_C00693(gptr<void>(self));
                (void)C00060(gptr<void>(self));
                GA2T_CHECK(mine == t57env::heapImage57());
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97ReleaseBgmTable);

    // ---------------------------------------------------------------------------------------------------------- C00768
    int runW97CameraMatrixYUp()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        begin97();
        struct Case
        {
            float p[4], zd[4];
        };
        const Case cases[] = {
            {{0.0f, 0.0f, 0.0f, 1.0f}, {0.0f, 0.0f, 1.0f, 0.0f}},
            {{1.5f, -2.0f, 0.25f, 1.0f}, {0.0f, 0.0f, -1.0f, 0.0f}},
            {{100.0f, 50.0f, -25.0f, 1.0f}, {0.6f, 0.0f, 0.8f, 0.0f}},
            {{-3.0f, 2.5f, 8.0f, 1.0f}, {0.0f, 1.0f, 0.0f, 0.0f}}, // along the up vector: the cross product is zero
            {{2.0f, 3.0f, 4.0f, 1.0f}, {3.0f, -4.0f, 12.0f, 0.0f}},
        };
        constexpr uint32_t out = 0x00800000u, expected = 0x00800100u, p = 0x00800200u, zd = 0x00800300u, yd = 0x00800400u;
        for (const Case &c : cases)
        {
            for (uint32_t i = 0; i < 0x200u / 4u; ++i)
                W32(out + 4 * i, 0xEEEEEEEEu);
            for (uint32_t i = 0; i < 4; ++i)
            {
                W32(p + 4 * i, fb(c.p[i]));
                W32(zd + 4 * i, fb(c.zd[i]));
            }
            const float up[4] = {0.0f, 1.0f, 0.0f, 0.0f};
            for (uint32_t i = 0; i < 4; ++i)
                W32(yd + 4 * i, fb(up[i]));
            for (uint32_t i = 0; i < 0x100u / 4u; ++i)
                W32(kSp97 - 0x100u + 4 * i, 0xEEEEEEEEu);
            Common_CameraMatrixYUp_C00768(gptr<float>(out), gptr<float>(p), gptr<float>(zd));
            GA2T_CHECK(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[29]) == static_cast<int64_t>(kSp97));
            // the up vector the listing builds at sp - 0x20: (0, 1.0, 0, 0)
            GA2T_CHECK(R32(kSp97 - 0x20u) == 0u && R32(kSp97 - 0x1Cu) == 0x3F800000u && R32(kSp97 - 0x18u) == 0u && R32(kSp97 - 0x14u) == 0u);
            GA2T_CHECK(R32(kSp97 - 0x10u) == 0xEEEEEEEEu); // nothing above the frame
            // the matrix of the SDK routine for that vector
            sceVu0CameraMatrix(gptr<float>(expected), gptr<float>(p), gptr<float>(zd), gptr<float>(yd));
            bool same = true;
            for (uint32_t i = 0; i < 16; ++i)
                same = same && R32(out + 4 * i) == R32(expected + 4 * i);
            GA2T_CHECK(same);
            GA2T_CHECK(R32(out + 0x40) == 0xEEEEEEEEu);
            // an axis aligned camera at the origin looking along +z has the identity as its view matrix
            if (c.p[0] == 0.0f && c.zd[2] == 1.0f && c.p[1] == 0.0f)
            {
                const float identity[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1};
                for (uint32_t i = 0; i < 16; ++i)
                    GA2T_CHECK(R32(out + 4 * i) == fb(identity[i]));
            }
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97CameraMatrixYUp);

    // ---------------------------------------------------------------------------------------------------------- C00871
    int runW97KeepVfn7()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        begin97();
        constexpr uint32_t self = 0x00800000u;
        // the fifth float (f16 -> +0x80) is stored by the listings of mugen-1, eigou-1 and eigou-2 only
        const bool storesFifth = pd(false, true, false, true, true);
        const uint32_t patterns[] = {0x3F800000u, 0x7FC00001u, 0x80000000u, 0xDEADBEEFu, 0xFFFFFFFFu, 0x00000001u};
        const uint64_t flags[] = {0u, 1u, 2u, 0x80000000u, 0x100000000ull, 0xFFFFFFFF00000000ull, 0xFFFFFFFFFFFFFFFFull};
        const uint32_t words[] = {0u, 1u, 0xFFFFFFFFu, 0xFFFFFFFEu, 0x12345678u, 0x80000001u};
        uint32_t k = 0;
        for (const uint64_t flag : flags)
            for (const uint32_t word : words)
            {
                std::vector<uint8_t> expected(0x100, 0xA5);
                std::memset(mem(self), 0xA5, 0x100);
                W32(self + 0x14, word);
                const uint32_t a = patterns[k % 6], b = patterns[(k + 1) % 6], c = patterns[(k + 2) % 6], d = patterns[(k + 3) % 6],
                               e = patterns[(k + 4) % 6];
                ++k;
                CSpaceSoundSourceControlKeep1_vfn_7(gptr<void>(self), flag, ::ga2::floatFromBits(a), ::ga2::floatFromBits(b),
                                                    ::ga2::floatFromBits(c), ::ga2::floatFromBits(d), ::ga2::floatFromBits(e));
                const auto put = [&](uint32_t off, uint32_t v) { std::memcpy(expected.data() + off, &v, 4); };
                put(0x14, flag != 0u ? (word | 1u) : (word & 0xFFFFFFFEu));
                put(0x70, a);
                put(0x74, b);
                put(0x78, c);
                put(0x7C, d);
                if (storesFifth)
                    put(0x80, e);
                GA2T_CHECK(snap(self, 0x100) == expected);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97KeepVfn7);

    // ---------------------------------------------------------------------------------------------------------- C00876
    int runW97Keep2Vfn2()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        begin97();
        // the listing: base = a0 + 0x60 (which == 0) or a0 + 0x90 / 0xa0, result base + 0x20 / 0x30; 0 when the base is 0
        const uint32_t other = pd(0x90u, 0xA0u, 0x90u, 0xA0u, 0xA0u), adjust = pd(0x20u, 0x30u, 0x20u, 0x30u, 0x30u);
        // hand worked values for the self 0x00800000: the sum of the two offsets
        const int32_t zeroSelf = pd(0x00800080, 0x00800090, 0x00800080, 0x00800090, 0x00800090);
        const int32_t oneSelf = pd(0x008000B0, 0x008000D0, 0x008000B0, 0x008000D0, 0x008000D0);
        GA2T_CHECK(CSpaceSoundSourceControlKeep2_vfn_2(gptr<void>(0x00800000u), 0u) == zeroSelf);
        GA2T_CHECK(CSpaceSoundSourceControlKeep2_vfn_2(gptr<void>(0x00800000u), 1u) == oneSelf);
        const uint32_t selves[] = {0u, 0x00800000u, 0x7FFFFF00u, 0x7FFFFFF0u, 0x80000000u, 0xFFFFFF00u, 0u - 0x60u, 0u - other, 0u - 0x60u - adjust,
                                   0u - other - adjust, 0xFFFFFFF0u};
        const uint64_t whiches[] = {0u, 1u, 2u, 0x80000000u, 0x100000000ull, 0xFFFFFFFF00000000ull, 0xFFFFFFFFFFFFFFFFull};
        for (const uint32_t self : selves)
            for (const uint64_t which : whiches)
            {
                const uint32_t base = static_cast<uint32_t>(static_cast<uint64_t>(self) + (which != 0u ? other : 0x60u));
                const int32_t expected = base == 0u ? 0 : static_cast<int32_t>(base + adjust);
                GA2T_CHECK(CSpaceSoundSourceControlKeep2_vfn_2(gptr<void>(self), which) == expected);
            }
        // the two null results: self = -0x60 with which 0, self = -other with which != 0
        GA2T_CHECK(CSpaceSoundSourceControlKeep2_vfn_2(gptr<void>(0u - 0x60u), 0u) == 0);
        GA2T_CHECK(CSpaceSoundSourceControlKeep2_vfn_2(gptr<void>(0u - other), 0x100000000ull) == 0);
        GA2T_CHECK(CSpaceSoundSourceControlKeep2_vfn_2(gptr<void>(0u - 0x60u), 0x100000000ull) == static_cast<int32_t>(0u - 0x60u + other + adjust));
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97Keep2Vfn2);

    // ---------------------------------------------------------------------------------------------------------- C01061
    int runW97ConfigWin1Vfn2()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00800000u, ref = 0x00810000u, v34 = 0x00820000u, v38 = 0x00821000u;
        for (uint32_t current : {0u, 1u, 2u, 3u, 0x80000001u})
            for (uint32_t present = 0; present < 8; ++present)
            {
                begin97();
                std::memset(mem(self), 0x5A, 0x100);
                W32(self + 0x20, 0x20202020u);
                W32(self + 0x34, v34);
                W32(self + 0x38, v38);
                W32(self + 0x3C, current);
                for (uint32_t i = 0; i < 3; ++i)
                {
                    W32(self + 0x28 + 4 * i, (present >> i) & 1u ? ref + 0x1000u * i : 0u);
                    W32(ref + 0x1000u * i + 8, 0u);
                    W32(ref + 0x1000u * i + 0x28, 0u);
                }
                W32(v34 + 0x18, 10u);
                W32(v38 + 0x18, 20u);
                auto expected = snap(self, 0x100);
                for (const uint32_t off : {0x8u, 0xCu, 0x14u, 0x1Cu})
                    std::memset(expected.data() + off, 0, 4);
                CConfigWin1_vfn_2(gptr<void>(self));
                GA2T_CHECK(snap(self, 0x100) == expected);
                // the replacement of the three references (C01066): the entry named by +0x3c takes the +0x38 value, the others +0x34
                uint32_t others = 0, named = 0;
                for (uint32_t i = 0; i < 3; ++i)
                {
                    if (!((present >> i) & 1u))
                        continue;
                    const bool isNamed = current == i;
                    GA2T_CHECK(R32(ref + 0x1000u * i + 0x28) == (isNamed ? v38 : v34));
                    (isNamed ? named : others) += 1u;
                }
                GA2T_CHECK(R32(v34 + 0x18) == 10u + others && R32(v38 + 0x18) == 20u + named);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97ConfigWin1Vfn2);

    // ---------------------------------------------------------------------------------------------------------- C01211
    int runW97CopyName62()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        begin97();
        constexpr uint32_t self = 0x00800000u, src = 0x00801000u;
        const uint32_t name = pd(0x14u, 0x1Cu, 0x14u, 0x1Cu, 0x1Cu);
        const size_t lengths[] = {0, 1, 5, 61, 62, 63, 64, 100};
        for (const size_t length : lengths)
        {
            std::memset(mem(self), 0xA5, 0x100);
            for (size_t i = 0; i < 0x100; ++i)
                *mem(src + static_cast<uint32_t>(i)) = i < length ? static_cast<uint8_t>('A' + i % 26) : 0;
            auto expected = snap(self, 0x100);
            // strncpy of 62 bytes: the string up to its end padded with zeros, no terminator when it is longer
            for (size_t i = 0; i < 62; ++i)
                expected[name + i] = i < length ? static_cast<uint8_t>('A' + i % 26) : 0;
            const gptr<char> result = Game_CopyName62_C01211(gptr<void>(self), gptr<const char>(src));
            GA2T_CHECK(result.addr == self + name);
            GA2T_CHECK(snap(self, 0x100) == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97CopyName62);

    // ---------------------------------------------------------------------------------------------------------- C03436
    int runW97RekeyCgNode()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00800000u, head = 0x00810000u, nodes = 0x00811000u;
        // ring of keyed nodes (next at +0, previous at +4, key at +0xc), sorted by the unsigned key; the node `moved` is the one the
        // object word +0x18 names. The result is 1 in every case (the SLTIU result, or the result of the re-insertion).
        const std::vector<uint32_t> keys = {0x100u, 0x44Bu, 0x44Cu, 0x500u, 0x1000u, 0x20000u, 0x80000000u, 0xFFFFFFFFu};
        for (size_t moved = 0; moved <= keys.size(); ++moved)
        {
            begin97();
            const bool none = moved == keys.size();
            std::vector<uint32_t> ring;
            for (size_t i = 0; i < keys.size(); ++i)
                ring.push_back(nodes + 0x100u * static_cast<uint32_t>(i));
            std::vector<uint32_t> chain = {head};
            chain.insert(chain.end(), ring.begin(), ring.end());
            for (size_t i = 0; i < chain.size(); ++i)
            {
                W32(chain[i], chain[(i + 1) % chain.size()]);
                W32(chain[i] + 4, chain[(i + chain.size() - 1) % chain.size()]);
                if (i != 0)
                    W32(chain[i] + 0xC, keys[i - 1]);
            }
            W32(self + 4, head);
            W32(self + 0x18, none ? 0u : ring[moved]);
            W32(self + 0x1C, 0xCAFEF00Du);
            const uint32_t result = Game_RekeyCgNodeIfLate_C03436(gptr<void>(self));
            GA2T_CHECK(result == 1u);
            GA2T_CHECK(R32(self + 0x1C) == 0xCAFEF00Du && R32(self + 4) == head);
            // expected ring: the moved node carries key - 0x258 when the key is at least 0x44c, and the ring is in key order
            std::vector<std::pair<uint32_t, uint32_t>> order; // key, node
            for (size_t i = 0; i < keys.size(); ++i)
            {
                uint32_t key = keys[i];
                if (i == moved && key >= 0x44Cu)
                    key -= 0x258u;
                order.push_back({key, ring[i]});
            }
            std::sort(order.begin(), order.end());
            std::vector<uint32_t> seen;
            uint32_t at = R32(head);
            for (int guardCount = 0; at != head && guardCount < 32; ++guardCount)
            {
                seen.push_back(at);
                GA2T_CHECK(R32(R32(at) + 4) == at); // the next node's previous link
                at = R32(at);
            }
            GA2T_CHECK(at == head && R32(head + 4) == (seen.empty() ? head : seen.back()));
            std::vector<uint32_t> want;
            for (const auto &entry : order)
                want.push_back(entry.second);
            GA2T_CHECK(seen == want);
            for (const auto &entry : order)
                GA2T_CHECK(R32(entry.second + 0xC) == entry.first);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97RekeyCgNode);

    // ---------------------------------------------------------------------------------------------------------- C03897
    int runW97StoreFiveFloatsNextSlot()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00800000u;
        const uint32_t pats[] = {0x3F800000u, 0xC0000000u, 0x40490FDBu, 0x7FC00001u, 0x00000001u};
        const int32_t counters97[] = {0, 1, 2, -1, -2, -3, 7, 0x7FFFFFFF, static_cast<int32_t>(0x80000000u), static_cast<int32_t>(0x80000001u)};
        for (const int32_t count : counters97)
        {
            std::memset(mem(self), 0xA5, 0x400);
            W32(self + 0x3C, static_cast<uint32_t>(count));
            auto expected = snap(self, 0x400);
            const uint32_t result = Game_StoreFiveFloatsNextSlot_C03897(
                gptr<void>(self), ::ga2::floatFromBits(pats[0]), ::ga2::floatFromBits(pats[1]), ::ga2::floatFromBits(pats[2]),
                ::ga2::floatFromBits(pats[3]), ::ga2::floatFromBits(pats[4]));
            if (count > 0)
            {
                GA2T_CHECK(result == 0u && snap(self, 0x400) == expected);
                continue;
            }
            GA2T_CHECK(result == 1u);
            // the counter goes up first, then the five floats are stored in the record index * 20 + 0x40 (32 bit): for -1 the fifth
            // float lands on the counter itself, so it holds the float and not the count + 1
            const uint32_t record = self + static_cast<uint32_t>(count) * 20u + 0x40u;
            const auto put = [&](uint32_t addr, uint32_t v) { std::memcpy(expected.data() + (addr - self), &v, 4); };
            put(self + 0x3C, static_cast<uint32_t>(count) + 1u);
            for (uint32_t i = 0; i < 5; ++i)
                put(record + 4 * i, pats[i]);
            GA2T_CHECK(snap(self, 0x400) == expected);
            if (count == -1)
                GA2T_CHECK(R32(self + 0x3C) == pats[4]);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97StoreFiveFloatsNextSlot);

    // ---------------------------------------------------------------------------------------------------------- C04116
    // Game_VisitTypedMembers_C04110 has no stores: the walk is judged by what it leaves alone (and by ending, which needs the right
    // element size and header offsets for a vector whose end is a multiple of the size from its begin).
    int runW97VisitTypedMemberVector()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        constexpr uint32_t self = 0x00800000u, elements = 0x00820000u, object = 0x00840000u, child = 0x00840100u;
        const uint32_t vector = pd(0x58u, 0x5Cu, 0x58u, 0x5Cu, 0x5Cu);
        const uint32_t stride = pd(0xDCu, 0xE8u, 0xDCu, 0xECu, 0xE8u);
        const uint32_t firstMember = pd(0x50u, 0x5Cu, 0x50u, 0x5Cu, 0x5Cu);
        for (uint32_t count = 0; count <= 4; ++count)
            for (int typed = 0; typed < 2; ++typed)
            {
                begin97();
                std::memset(mem(self), 0, 0x200);
                std::memset(mem(elements), 0, 0x1000);
                W32(self + vector + 4, elements);
                W32(self + vector + 8, elements + count * stride);
                W32(object, 2u); // a typed member (type word 2 or 3) with a child and a next node
                W32(object + 4, child);
                W32(object + 8, child);
                W32(child, 5u);
                for (uint32_t i = 0; i < count; ++i)
                    if (typed)
                        W32(elements + i * stride + firstMember, object);
                // the words around the vector header must not be read as its bounds: a wild begin would run away
                W32(self + vector + 0xC, 0x00DEAD00u);
                const auto start = snap(self, 0x200);
                const auto items = snap(elements, 0x1000);
                const auto obj = snap(object, 0x200);
                Game_VisitTypedMemberVector_C04116(gptr<void>(self));
                GA2T_CHECK(snap(self, 0x200) == start && snap(elements, 0x1000) == items && snap(object, 0x200) == obj);
            }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97VisitTypedMemberVector);

    // ---------------------------------------------------------------------------------------------------------- C04661
    int runW97StoreShortString()
    {
        CtxGuard97 guard;
        const int before = counters().failures;
        begin97();
        constexpr uint32_t src = 0x00800000u;
        const uint32_t buffer = pd(0x2CEEF8u, 0x2EB4F8u, 0x2D09F8u, 0x2F95F8u, 0x2EC5B8u);
        const size_t lengths[] = {0, 1, 2, 63, 0x7E, 0x7F, 0x80, 0x81, 0xFF, 300};
        for (const size_t length : lengths)
        {
            std::memset(mem(buffer - 0x10u), 0xEE, 0x200);
            for (size_t i = 0; i < 400; ++i)
                *mem(src + static_cast<uint32_t>(i)) = i < length ? static_cast<uint8_t>('a' + i % 26) : 0;
            auto expected = snap(buffer - 0x10u, 0x200);
            const uint32_t result = Axl_StoreShortString_C04661(gptr<const char>(src));
            if (length < 0x80)
            {
                GA2T_CHECK(result == 1u);
                for (size_t i = 0; i < length; ++i)
                    expected[0x10 + i] = static_cast<uint8_t>('a' + i % 26);
                expected[0x10 + length] = 0;
            }
            else
            {
                GA2T_CHECK(result == 0u);
            }
            GA2T_CHECK(snap(buffer - 0x10u, 0x200) == expected);
        }
        return counters().failures - before;
    }
    GA2T_REGISTER(runW97StoreShortString);
} // namespace tests
GA2_END_DISC_NS
