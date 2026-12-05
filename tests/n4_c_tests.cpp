// Art-free tests of the N4 batch, group C (compiled once per disc). Every function runs on synthetic guest memory and is
// compared with hand-computed effects or an independently written model (a plain bit reader for the MPEG header readers, a
// vector model for the handle table lists, double arithmetic for the geometry); the real check against the original code is
// the lockstep harness. AdvMode::CGuideWin::vfn_2 and AdvMode::CPlaceBoard::vfn_2 call the Cg function of cluster C00600 (Cg_GetEndTime,
// group B), which is only callable once that function is native: their tests run when GA2_N4C_C00600_NATIVE is defined.
#define GA2_N4C_C00600_NATIVE 1 // Cg_GetEndTime (group B, n4b_cgfade.cpp) is native
#include "ga2gen.h"

#include "ga2/data_addr_n4_c.h"
#include "ga2/bits.h"
#include "ga2/fpu.h"
#include "test_support.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using ::ga2::gptr;
        using namespace ::ga2test;

        constexpr uint32_t kA = 0x00800000u;
        constexpr uint32_t kB = 0x00900000u;
        constexpr uint32_t kC = 0x00a00000u;

        uint32_t rd32(uint32_t a) { return ::ga2::load<uint32_t>(a); }
        void wr32(uint32_t a, uint32_t v) { ::ga2::store<uint32_t>(a, v); }
        float rdf(uint32_t a) { return ::ga2::load<float>(a); }
        void wrf(uint32_t a, float v) { ::ga2::store<float>(a, v); }
        gptr<void> gp(uint32_t a) { return gptr<void>(a); }

        // ---------------------------------------------------------------------------------------------- accessors

        void testAccessors()
        {
            const uint32_t s = kA;
            std::memset(mem(s), 0, 0x400);
            wr32(s + 0x6c, 0xfffffffeu);
            GA2T_CHECK(Game_GetBit0OfWord6C(gp(s)) == 0u);
            wr32(s + 0x6c, 0x00000003u);
            GA2T_CHECK(Game_GetBit0OfWord6C(gp(s)) == 1u);

            wr32(s + 0x14, kB);
            wr32(kB + 0x90, 0x11223344u);
            wr32(kB + 0x8c, 0x99aabbccu);
            GA2T_CHECK(Game_GetWord90ViaLink14(gp(s)) == 0x11223344u);
            GA2T_CHECK(Game_GetWord8CViaLink14(gp(s)) == 0x99aabbccu);

            wr32(s + 0x20, 0xdeadbeefu);
            wr32(s + 0x24, 0);
            GA2T_CHECK(Game_GetWord20IfWord24(gp(s)) == 0u);
            wr32(s + 0x24, 1);
            GA2T_CHECK(Game_GetWord20IfWord24(gp(s)) == 0xdeadbeefu);

            for (uint32_t bit = 0; bit < 32; ++bit)
            {
                wr32(s + 0, 1u << bit);
                GA2T_CHECK(Game_GetBit1OfWord0(gp(s)) == (bit == 1 ? 1u : 0u));
                wr32(s + 0x48, 1u << bit);
                GA2T_CHECK(Game_GetBit4OfWord48(gp(s)) == (bit == 4 ? 1u : 0u));
                GA2T_CHECK(Game_GetBit6OfWord48(gp(s)) == (bit == 6 ? 1u : 0u));
            }
            wr32(s + 0, 0xfffffffdu);
            GA2T_CHECK(Game_GetBit1OfWord0(gp(s)) == 0u);
            wr32(s + 0, 0x80000002u);
            GA2T_CHECK(Game_GetBit1OfWord0(gp(s)) == 1u);
            wr32(s + 0x48, 0xffffffefu);
            GA2T_CHECK(Game_GetBit4OfWord48(gp(s)) == 0u && Game_GetBit6OfWord48(gp(s)) == 1u);

            wr32(s + 4, 0x00123400u);
            GA2T_CHECK(CLODModel_GetAddr64(gp(s)).addr == 0x00123464u);
            GA2T_CHECK(CLODModel_GetAddr68Elem(gp(s), 0).addr == 0x00123468u);
            GA2T_CHECK(CLODModel_GetAddr68Elem(gp(s), 5).addr == 0x00123468u + 20u);
            GA2T_CHECK(CLODModel_GetAddr68Elem(gp(s), 0x40000000u).addr == 0x00123468u);
            GA2T_CHECK(CLODModel_GetAddrD0(gp(s)).addr == 0x001234d0u);
            GA2T_CHECK(CLODModel_GetAddr90(gp(s)).addr == 0x00123490u);

            wr32(s + 0x14, kC);
            wr32(kC + 8, 0x00456000u);
            GA2T_CHECK(CEnemyUnitModel_GetAddr64(gp(s)).addr == 0x00456064u);
            GA2T_CHECK(CEnemyUnitModel_GetAddr68Elem(gp(s), 0).addr == 0x00456068u);
            GA2T_CHECK(CEnemyUnitModel_GetAddr68Elem(gp(s), 7).addr == 0x00456068u + 28u);
            GA2T_CHECK(CEnemyUnitModel_GetAddrD0(gp(s)).addr == 0x004560d0u);
            GA2T_CHECK(CEnemyUnitModel_GetAddr90(gp(s)).addr == 0x00456090u);

            // Common_GetWord30, Common_GetSpan4To18
            wr32(s + 0x30, 0x80000001u);
            GA2T_CHECK(Common_GetWord30(gp(s)) == 0x80000001u);
            wr32(s + 4, 0x100);
            wr32(s + 0x18, 0x180);
            GA2T_CHECK(Common_GetSpan4To18(gp(s)) == 0x80);
            wr32(s + 4, 0x180);
            wr32(s + 0x18, 0x100);
            GA2T_CHECK(Common_GetSpan4To18(gp(s)) == -0x80);
            wr32(s + 4, 0xffffff00u);
            wr32(s + 0x18, 0x100u);
            GA2T_CHECK(Common_GetSpan4To18(gp(s)) == 0x200);
        }

        // ------------------------------------------------------------------------------------------------ geometry

        double orientModel(double x0, double y0, double x1, double y1, double px, double py)
        {
            return (x1 - x0) * (py - y0) - (y1 - y0) * (px - x0);
        }

        void testGeometry()
        {
            for (int i = -3; i <= 3; ++i)
                for (int j = -3; j <= 3; ++j)
                    GA2T_CHECK(Math_Orient2D(1.0f, 2.0f, static_cast<float>(i) + 5.0f, static_cast<float>(j) - 1.0f, 0.5f,
                                             -4.0f) == static_cast<float>(orientModel(1, 2, i + 5, j - 1, 0.5, -4)));
            // the exact operation order: (x1 - x0) * (py - y0) + (y1 - y0) * (x0 - px)
            {
                const float x0 = 0.1f, y0 = 0.7f, x1 = 3.3f, y1 = -2.9f, px = 1.7f, py = 0.3f;
                const float expect = (x1 - x0) * (py - y0) + (y1 - y0) * (x0 - px);
                GA2T_CHECK(Math_Orient2D(x0, y0, x1, y1, px, py) == expect);
            }
            const float tri[2][3][2] = {{{0, 0}, {4, 0}, {0, 4}}, {{0, 0}, {0, 4}, {4, 0}}};
            for (int t = 0; t < 2; ++t)
            {
                const uint32_t base = kA + 0x100;
                std::memset(mem(base), 0, 0x80);
                for (int v = 0; v < 3; ++v)
                {
                    wrf(base + 0x10u * v + 0, tri[t][v][0]);
                    wrf(base + 0x10u * v + 8, tri[t][v][1]);
                    wrf(base + 0x10u * v + 4, 77.0f); // never read
                }
                for (int px = -2; px <= 6; ++px)
                    for (int py = -2; py <= 6; ++py)
                    {
                        const double c1 = orientModel(tri[t][0][0], tri[t][0][1], tri[t][1][0], tri[t][1][1], px, py);
                        const double c2 = orientModel(tri[t][1][0], tri[t][1][1], tri[t][2][0], tri[t][2][1], px, py);
                        const double c3 = orientModel(tri[t][2][0], tri[t][2][1], tri[t][0][0], tri[t][0][1], px, py);
                        const uint32_t expect = (c1 * c2 < 0 || c1 * c3 < 0) ? 0u : 1u;
                        GA2T_CHECK(Game_PointInTriangle(0x1234u, gptr<float>(base), static_cast<float>(px), static_cast<float>(py)) ==
                                   expect);
                    }
                GA2T_CHECK(Game_PointInTriangle(0, gptr<float>(base), 1.0f, 1.0f) == 1u);
                GA2T_CHECK(Game_PointInTriangle(0, gptr<float>(base), 3.0f, 3.0f) == 0u);
            }
            // a degenerate triangle (vertices on one line): a point on that line gives only zero products (inside), a point
            // off it makes the first and third edge functions differ in sign
            {
                const uint32_t base = kA + 0x100;
                for (int v = 0; v < 3; ++v)
                {
                    wrf(base + 0x10u * v, static_cast<float>(v));
                    wrf(base + 0x10u * v + 8, static_cast<float>(v));
                }
                GA2T_CHECK(Game_PointInTriangle(0, gptr<float>(base), 5.0f, 5.0f) == 1u);
                GA2T_CHECK(Game_PointInTriangle(0, gptr<float>(base), 9.0f, -9.0f) == 0u);
            }
        }

        // ------------------------------------------------------------------------------------------------ handle table

        struct ListModel
        {
            std::vector<uint32_t> l[3];
        };

        constexpr uint32_t kTab = kA;
        constexpr uint32_t kSlots = kA + 0x200;
        constexpr uint32_t kGens = kA + 0x300;
        uint32_t nodeAt(int i) { return kB + 0x100u * static_cast<uint32_t>(i); }
        uint32_t handleOf(int i) { return ((5u + static_cast<uint32_t>(i)) << 16) | static_cast<uint32_t>(i); }

        // writes the lists of the model into guest memory (links at +0x1c: next, +0x20: previous; list number at +0x34)
        void writeLists(const ListModel &m)
        {
            for (int L = 0; L < 3; ++L)
            {
                const uint32_t head = kTab + 0x30u + 12u * static_cast<uint32_t>(L);
                const auto &v = m.l[L];
                wr32(head, v.empty() ? 0u : v.front() + 0x1cu);
                wr32(head + 4, v.empty() ? 0u : v.back() + 0x1cu);
                wr32(head + 8, static_cast<uint32_t>(v.size()));
                for (size_t k = 0; k < v.size(); ++k)
                {
                    wr32(v[k] + 0x1c, k + 1 < v.size() ? v[k + 1] + 0x1cu : 0u);
                    wr32(v[k] + 0x20, k > 0 ? v[k - 1] + 0x1cu : 0u);
                    wr32(v[k] + 0x34, static_cast<uint32_t>(L));
                }
            }
        }

        bool listsMatch(const ListModel &m)
        {
            for (int L = 0; L < 3; ++L)
            {
                const uint32_t head = kTab + 0x30u + 12u * static_cast<uint32_t>(L);
                const auto &v = m.l[L];
                if (rd32(head) != (v.empty() ? 0u : v.front() + 0x1cu))
                    return false;
                if (rd32(head + 4) != (v.empty() ? 0u : v.back() + 0x1cu))
                    return false;
                if (rd32(head + 8) != v.size())
                    return false;
                for (size_t k = 0; k < v.size(); ++k)
                {
                    if (rd32(v[k] + 0x1c) != (k + 1 < v.size() ? v[k + 1] + 0x1cu : 0u))
                        return false;
                    if (rd32(v[k] + 0x20) != (k > 0 ? v[k - 1] + 0x1cu : 0u))
                        return false;
                    if (rd32(v[k] + 0x34) != static_cast<uint32_t>(L))
                        return false;
                }
            }
            return true;
        }

        void modelMove(ListModel &m, uint32_t node, int to)
        {
            for (int L = 0; L < 3; ++L)
                for (size_t k = 0; k < m.l[L].size(); ++k)
                    if (m.l[L][k] == node)
                    {
                        if (L == to)
                            return;
                        m.l[L].erase(m.l[L].begin() + static_cast<long>(k));
                        m.l[to].push_back(node);
                        return;
                    }
        }

        void testHandleTable()
        {
            std::memset(mem(kA), 0, 0x400);
            std::memset(mem(kB), 0, 0x400);
            wr32(kTab + 4, kSlots);
            wr32(kTab + 8, kSlots + 16);
            wr32(kTab + 0x14, kGens);
            for (int i = 0; i < 4; ++i)
            {
                wr32(kSlots + 4u * static_cast<uint32_t>(i), nodeAt(i));
                wr32(kGens + 4u * static_cast<uint32_t>(i), 5u + static_cast<uint32_t>(i));
            }
            // Find / Get / GetValue
            for (int i = 0; i < 4; ++i)
            {
                GA2T_CHECK(HandleTable_Find(gp(kTab), handleOf(i)).addr == kSlots + 4u * static_cast<uint32_t>(i));
                GA2T_CHECK(HandleTable_Get(gp(kTab), handleOf(i)).addr == kSlots + 4u * static_cast<uint32_t>(i));
                GA2T_CHECK(HandleTable_GetValue(gp(kTab), handleOf(i)) == nodeAt(i));
            }
            GA2T_CHECK(HandleTable_Find(gp(kTab), 0u).addr == 0u);
            GA2T_CHECK(HandleTable_GetValue(gp(kTab), 0u) == 0u);
            GA2T_CHECK(HandleTable_Find(gp(kTab), (6u << 16) | 0u).addr == 0u);      // generation of index 0 is 5
            GA2T_CHECK(HandleTable_Find(gp(kTab), (9u << 16) | 4u).addr == 0u);      // index 4 is out of range (4 slots)
            GA2T_CHECK(HandleTable_Find(gp(kTab), 0x0000ffffu).addr == 0u);
            GA2T_CHECK(HandleTable_Find(gp(kTab), 0x00050000u).addr == kSlots);      // index 0, generation 5: valid
            wr32(kGens, 0);                                                          // generation 0, index 0: handle 0 is refused anyway
            GA2T_CHECK(HandleTable_Find(gp(kTab), 0u).addr == 0u);
            wr32(kGens, 5);
            // an end pointer below the start gives a negative count (arithmetic shift): every index is "below" it as an
            // unsigned 64-bit compare of the sign-extended count
            wr32(kTab + 8, kSlots - 16);
            GA2T_CHECK(HandleTable_Find(gp(kTab), handleOf(2)).addr == kSlots + 8u);
            wr32(kTab + 8, kSlots + 16);

            // MoveToList against the vector model
            ListModel m;
            m.l[0] = {nodeAt(0), nodeAt(1), nodeAt(2)};
            m.l[2] = {nodeAt(3)};
            writeLists(m);
            GA2T_CHECK(listsMatch(m));
            struct Step
            {
                int node, to;
            };
            const Step steps[] = {{0, 1}, {1, 1}, {2, 2}, {3, 0}, {1, 0}, {0, 0}, {1, 2}, {2, 2}, {3, 2}, {0, 1}, {1, 1}, {3, 1}};
            for (const Step &s : steps)
            {
                modelMove(m, nodeAt(s.node), s.to);
                GA2T_CHECK(HandleTable_MoveToList(gp(kTab), handleOf(s.node), s.to) == 1);
                GA2T_CHECK(listsMatch(m));
            }
            // unresolved handle: 0 and nothing changes
            GA2T_CHECK(HandleTable_MoveToList(gp(kTab), 0u, 1) == 0 && listsMatch(m));
            GA2T_CHECK(HandleTable_MoveToList(gp(kTab), (7u << 16) | 0u, 1) == 0 && listsMatch(m));
            // slot without a node
            wr32(kSlots + 12, 0);
            GA2T_CHECK(HandleTable_MoveToList(gp(kTab), handleOf(3), 0) == 0 && listsMatch(m));
            GA2T_CHECK(HandleTable_GetValue(gp(kTab), handleOf(3)) == 0u);
            // a node whose recorded list number is the target is left alone (no pointer is touched)
            wr32(kSlots + 12, nodeAt(3));
            wr32(nodeAt(2) + 0x1c, 0x1111u);
            wr32(nodeAt(2) + 0x34, 1);
            GA2T_CHECK(HandleTable_MoveToList(gp(kTab), handleOf(2), 1) == 1 && rd32(nodeAt(2) + 0x1c) == 0x1111u);
        }

        // ---------------------------------------------------------------------------------------------- Cg users

        void testCgSmall()
        {
            const uint32_t mgr = kA;
            const uint32_t self = kC;
            const uint32_t o = kB;
            // Game_HideCgAndClearMode
            std::memset(mem(self), 0, 0x100);
            std::memset(mem(o), 0, 0x100);
            wr32(self, mgr);
            wr32(self + 4, o);
            wr32(self + 0xc, 3);
            wr32(o + 0x10, 0x20000000u);
            GA2T_CHECK(Game_HideCgAndClearMode(gp(self)) == 1u && rd32(o + 0x10) == 0u && rd32(self + 0xc) == 0u);
            wr32(self + 0xc, 3);
            wr32(self + 4, 0);
            GA2T_CHECK(Game_HideCgAndClearMode(gp(self)) == 0u && rd32(self + 0xc) == 0u);

            // Game_StepCgToggle
            auto prep = [&](uint32_t flags, int32_t counter, float t) {
                std::memset(mem(o), 0, 0x100);
                std::memset(mem(self), 0, 0x100);
                wr32(self, mgr);
                wr32(self + 4, o);
                wr32(self + 8, static_cast<uint32_t>(counter));
                wrf(self + 0xc, t);
                wr32(o + 0x10, flags);
                wr32(o + 0x38, 0x12345678u);
            };
            prep(0x20000000u, 0, 1.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000000u && rd32(self + 8) == 0u && rd32(o + 0x38) == 0x12345678u);
            prep(0x20000000u, -2, 1.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000000u && rd32(self + 8) == 0xfffffffeu);
            // even counter: mode 1 (kind 0: bit 0 and 29 set, bit 1 clear, +0x74 = t, +0x70 = 0, high byte of +0x38 cleared)
            prep(0x20000000u, 2, 1.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000001u && rdf(o + 0x74) == 1.5f && rd32(o + 0x70) == 0u &&
                       rd32(o + 0x38) == 0x00345678u && rd32(self + 8) == 1u);
            // flag 1 (bit 0) set: nothing
            prep(0x20000001u, 2, 1.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000001u && rd32(self + 8) == 2u && rd32(o + 0x38) == 0x12345678u);
            // flag 2 (bit 1) set: nothing
            prep(0x20000002u, 3, 1.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000002u && rd32(self + 8) == 3u && rd32(o + 0x38) == 0x12345678u);
            // odd counter: mode 2 (needs bit 29 set and bit 1 clear: bit 1 set, high byte of +0x38 set)
            prep(0x20000000u, 3, 2.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000002u && rdf(o + 0x74) == 2.5f && rd32(o + 0x38) == 0xff345678u && rd32(self + 8) == 2u);
            // odd counter, bit 29 clear: Cg_Start refuses (mode 2), the counter still drops
            prep(0u, 1, 2.5f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0u && rd32(o + 0x38) == 0x12345678u && rd32(self + 8) == 0u);
            // a negative duration: Cg_Start returns -1 and changes nothing; the counter still drops
            prep(0x20000000u, 2, -1.0f);
            Game_StepCgToggle(gp(self));
            GA2T_CHECK(rd32(o + 0x10) == 0x20000000u && rd32(self + 8) == 1u);
        }

        // Game_StepCgFade: the object is of kind 0, so Cg_SetColor stores d << 24 | a << 16 | b << 8 | c at +0x38
        void testFade()
        {
            const uint32_t mgr = kA;
            const uint32_t self = kC;
            const uint32_t o = kB;
            auto prep = [&](uint32_t mode, float cur, float limit, uint32_t colour) {
                std::memset(mem(o), 0, 0x100);
                std::memset(mem(self), 0, 0x100);
                wr32(self, mgr);
                wr32(self + 4, o);
                wr32(self + 8, colour);
                wr32(self + 0xc, mode);
                wrf(self + 0x14, limit);
                wrf(self + 0x18, cur);
                wr32(o + 0x10, 0x20000000u);
                wr32(o + 0x38, 0xa5a5a5a5u);
            };
            auto colourOf = [](uint32_t alpha, uint32_t b2, uint32_t b1, uint32_t b0) { return (alpha << 24) | (b2 << 16) | (b1 << 8) | b0; };
            // mode 0: nothing at all
            prep(0, 0.0f, 2.0f, colourOf(0x80, 1, 2, 3));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 0.0f && rd32(o + 0x38) == 0xa5a5a5a5u && rd32(o + 0x10) == 0x20000000u);
            // mode 2: alpha 128 * (0.5 / 2) = 32; the colour bytes (b0, b1, b2) become (a, b, c), d is the alpha
            prep(2, 0.0f, 2.0f, colourOf(0x80, 0x33, 0x22, 0x11));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 0.5f && rd32(o + 0x38) == ((32u << 24) | (0x11u << 16) | (0x22u << 8) | 0x33u));
            // mode 1: 255 * ((2 - 1.5) / 2) = 63.75 -> 63
            prep(1, 1.0f, 2.0f, colourOf(0xff, 0x30, 0x20, 0x10));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 1.5f && rd32(o + 0x38) == ((63u << 24) | (0x10u << 16) | (0x20u << 8) | 0x30u) &&
                       rd32(self + 0xc) == 1u);
            // mode 1 reaching the limit (clamped): hidden, mode cleared, colour untouched
            prep(1, 1.75f, 2.0f, colourOf(0xff, 0x30, 0x20, 0x10));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 2.0f && rd32(self + 0xc) == 0u && rd32(o + 0x10) == 0u && rd32(o + 0x38) == 0xa5a5a5a5u);
            // mode 1 already at the limit: no new time store, hidden
            prep(1, 2.0f, 2.0f, colourOf(0xff, 0x30, 0x20, 0x10));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 2.0f && rd32(self + 0xc) == 0u && rd32(o + 0x10) == 0u);
            // mode 2 at the limit: not hidden, alpha scaled by 1
            prep(2, 1.75f, 2.0f, colourOf(0x7f, 0x03, 0x02, 0x01));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 2.0f && rd32(self + 0xc) == 2u && rd32(o + 0x10) == 0x20000000u &&
                       rd32(o + 0x38) == ((0x7fu << 24) | (1u << 16) | (2u << 8) | 3u));
            // mode 3 counts like mode 2 (elapsed fraction)
            prep(3, 0.0f, 4.0f, colourOf(0x40, 0, 0, 0));
            Game_StepCgFade(gp(self), 2.0f);
            GA2T_CHECK(rd32(o + 0x38) == (32u << 24));
            // time past the limit, mode 2: no clamp (cur < limit is false), fraction above 1; 1 * 1e7 -> 10000000 & 0xff = 0x80
            prep(2, 1.0e7f, 1.0f, colourOf(1, 0, 0, 0));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rdf(self + 0x18) == 1.0e7f && rd32(o + 0x38) == (0x80u << 24));
            // 3 * 1e9 = 3e9 >= 2^31: converted as (3e9 - 2^31) | 0x80000000; the low byte of 852516352 is 0
            prep(2, 1.0e9f, 1.0f, colourOf(3, 0, 0, 0));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rd32(o + 0x38) == 0u); // 852516352 = 0x32d05e00
            // 255 * 1e9: the conversion saturates, low byte 0xff
            prep(2, 1.0e9f, 1.0f, colourOf(0xff, 0, 0, 0));
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rd32(o + 0x38) == (0xffu << 24));
            // mode 1 with an object of kind 4: Cg_SetColor refuses, nothing is stored
            prep(1, 0.0f, 2.0f, colourOf(0xff, 1, 2, 3));
            wr32(o + 8, 4);
            Game_StepCgFade(gp(self), 0.5f);
            GA2T_CHECK(rd32(o + 0x38) == 0xa5a5a5a5u && rdf(self + 0x18) == 0.5f);
        }

#ifdef GA2_N4C_C00600_NATIVE
        // an image-manager object of kind 4 with a description: halfword +0xc (duration, 1/60 s), +0xe, no parts
        void makeKind4(uint32_t o, uint32_t desc, uint16_t half0c, uint16_t half0e, uint32_t flags)
        {
            std::memset(mem(o), 0, 0x100);
            std::memset(mem(desc), 0, 0x100);
            wr32(o + 8, 4);
            wr32(o + 0x10, flags);
            wr32(o + 0x28, desc);
            wr32(o + 0x2c, desc + 0x80);
            wr32(desc + 0x14, 0);
            ::ga2::store<uint16_t>(desc + 0xc, half0c);
            ::ga2::store<uint16_t>(desc + 0xe, half0e);
        }

        float secs(uint16_t h) { return static_cast<float>(static_cast<int32_t>(h)) * ::ga2::floatFromBits(0x3c888888u); }

        void testBoardAndGuide()
        {
            const uint32_t mgr = kA;
            const uint32_t self = kC;
            const uint32_t objC = kB, objA = kB + 0x400, objD = kB + 0x800;
            const uint32_t dC = kB + 0x1000, dA = kB + 0x1400, dD = kB + 0x1800;
            auto prep = [&]() {
                std::memset(mem(self), 0, 0x100);
                wr32(self + 0x48, mgr);
                wr32(self + 0x4c, objC);
                wr32(self + 0x50, objA);
                wr32(self + 0x54, objD);
                makeKind4(objC, dC, 30, 60, 0);
                makeKind4(objA, dA, 120, 60, 0);
                makeKind4(objD, dD, 90, 90, 0);
            };
            // CPlaceBoard::vfn_2: word +0x70 set: nothing
            prep();
            wr32(objA + 0x10, 0x20000000u);
            wrf(objA + 0x30, secs(60));
            wr32(self + 0x70, 1);
            AdvMode_CPlaceBoard_vfn_2(gp(self));
            GA2T_CHECK(rd32(objA + 0x10) == 0x20000000u && rd32(objC + 0x10) == 0u);
            // object not visible: nothing
            prep();
            wrf(objA + 0x30, secs(60));
            AdvMode_CPlaceBoard_vfn_2(gp(self));
            GA2T_CHECK(rd32(objA + 0x10) == 0u && rd32(objC + 0x10) == 0u);
            // visible, time differs from the +0xe value: nothing
            prep();
            wr32(objA + 0x10, 0x20000000u);
            wrf(objA + 0x30, secs(59));
            AdvMode_CPlaceBoard_vfn_2(gp(self));
            GA2T_CHECK(rd32(objA + 0x10) == 0x20000000u && rd32(objC + 0x10) == 0u && rd32(objC + 0x30) == 0u);
            // time equals the +0xe value (60/60): both shown, the time of objC set to its duration (30/60)
            prep();
            wr32(objA + 0x10, 0x20000000u);
            wrf(objA + 0x30, secs(60));
            AdvMode_CPlaceBoard_vfn_2(gp(self));
            GA2T_CHECK(rd32(objA + 0x10) == 0x20000800u && rd32(objC + 0x10) == 0x20000800u && rdf(objC + 0x30) == secs(30));

            // CGuideWin::vfn_2: word +0x58 clear: nothing
            prep();
            wr32(objC + 0x10, 0x20000000u);
            wrf(objC + 0x30, secs(30));
            wr32(self + 0x5c, 1);
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objC + 0x10) == 0x20000000u && rd32(objA + 0x10) == 0u);
            // +0x5c set, objC invisible: nothing
            prep();
            wr32(self + 0x58, 1);
            wr32(self + 0x5c, 1);
            wrf(objC + 0x30, secs(30));
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objC + 0x10) == 0u && rd32(objA + 0x10) == 0u);
            // +0x5c set, visible, time != duration: nothing
            prep();
            wr32(self + 0x58, 1);
            wr32(self + 0x5c, 1);
            wr32(objC + 0x10, 0x20000000u);
            wrf(objC + 0x30, secs(29));
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objC + 0x10) == 0x20000000u && rd32(objA + 0x10) == 0u);
            // +0x5c set, time == duration: objC hidden (kind 4: bits 0..2 cleared too), objA and objD restarted (time 0, mode 1)
            prep();
            wr32(self + 0x58, 1);
            wr32(self + 0x5c, 1);
            wr32(objC + 0x10, 0x20000007u);
            wrf(objC + 0x30, secs(30));
            wr32(objA + 0x10, 2);
            wr32(objD + 0x10, 0);
            wr32(objA + 0x30, 0x3f800000u);
            wr32(objA + 0x34, 9);
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objC + 0x10) == 0u && rd32(objA + 0x10) == 0x20000f01u && rd32(objD + 0x10) == 0x20000f01u &&
                       rd32(objA + 0x30) == 0u && rd32(objA + 0x34) == 0u);
            // +0x5c clear, objA invisible: nothing
            prep();
            wr32(self + 0x58, 1);
            wr32(objD + 0x10, 0x20000000u);
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objD + 0x10) == 0x20000000u);
            // +0x5c clear, objA visible, objD visible, time == duration (120/60): objD hidden, Cg_SetBits(objA, 0)
            prep();
            wr32(self + 0x58, 1);
            wr32(objA + 0x10, 0x20000000u);
            wr32(objD + 0x10, 0x20000000u);
            wrf(objA + 0x30, secs(120));
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objD + 0x10) == 0u && rd32(objA + 0x10) == 0x20000100u && rd32(objC + 0x10) == 0u);
            // objD invisible: untouched; time == the +0xe value (60/60): objA hidden, objC shown, its time set to 30/60
            prep();
            wr32(self + 0x58, 1);
            wr32(objA + 0x10, 0x20000000u);
            wr32(objD + 0x10, 0x00000042u);
            wrf(objA + 0x30, secs(60));
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objD + 0x10) == 0x42u && rd32(objA + 0x10) == 0u && rd32(objC + 0x10) == 0x20000800u &&
                       rdf(objC + 0x30) == secs(30));
            // neither: only objD is hidden
            prep();
            wr32(self + 0x58, 1);
            wr32(objA + 0x10, 0x20000000u);
            wr32(objD + 0x10, 0x20000000u);
            wrf(objA + 0x30, secs(7));
            AdvMode_CGuideWin_vfn_2(gp(self));
            GA2T_CHECK(rd32(objD + 0x10) == 0u && rd32(objA + 0x10) == 0x20000000u && rd32(objC + 0x10) == 0u);
        }
#endif

        // ------------------------------------------------------------------------------------------------ SDK pieces

        void testSce()
        {
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0x70000000u) == 0x80000000u);
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0x70003ff0u) == 0x80003ff0u);
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0x7fffffffu) == 0x8fffffffu);
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0x00123450u) == 0x00123450u);
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0x80003ff0u) == 0x80003ff0u);
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0xf0000000u) == 0xf0000000u);
            GA2T_CHECK(Sce_DmaAddrFromScratchpad(0x60000000u) == 0x60000000u);

            for (uint32_t i = 0; i < 10; ++i)
                wr32(kData_SceTable10 + 4u * i, 0x1000u + i * 0x111u);
            for (uint32_t i = 0; i < 10; ++i)
                GA2T_CHECK(Sce_GetTable10Word(i) == 0x1000u + i * 0x111u);
            wr32(kData_SceTable10 + 40, 0xbad0bad0u);
            GA2T_CHECK(Sce_GetTable10Word(10) == 0u && Sce_GetTable10Word(11) == 0u && Sce_GetTable10Word(0xffffffffu) == 0u &&
                       Sce_GetTable10Word(0x80000000u) == 0u);

            // 64-byte copy: low four address bits ignored, all reads before any write
            {
                Rng rng(11);
                std::vector<uint8_t> src(0x80);
                for (auto &b : src)
                    b = static_cast<uint8_t>(rng.next());
                std::memset(mem(kA), 0xee, 0x400);
                std::memcpy(mem(kA + 0x100), src.data(), 0x80);
                Sce_Copy64Bytes(gp(kA + 0x200), gp(kA + 0x100));
                GA2T_CHECK(std::memcmp(mem(kA + 0x200), src.data(), 0x40) == 0 && mem(kA + 0x240)[0] == 0xee && mem(kA + 0x1ff)[0] == 0xee);
                Sce_Copy64Bytes(gp(kA + 0x30c), gp(kA + 0x10b)); // both truncated to 16-byte boundaries: 0x300 <- 0x100
                GA2T_CHECK(std::memcmp(mem(kA + 0x300), src.data(), 0x40) == 0);
                // overlap: destination 0x10 above the source
                Sce_Copy64Bytes(gp(kA + 0x110), gp(kA + 0x100));
                GA2T_CHECK(std::memcmp(mem(kA + 0x110), src.data(), 0x40) == 0 && std::memcmp(mem(kA + 0x100), src.data(), 0x10) == 0);
            }

            // packet: init / reset
            const uint32_t pk = kC;
            std::memset(mem(pk), 0xcc, 0x40);
            Sce_Packet_Init(gp(pk), 0x00123450u);
            GA2T_CHECK(rd32(pk) == 0x00123450u && rd32(pk + 4) == 0x00123450u && rd32(pk + 8) == 0u && rd32(pk + 0xc) == 0xccccccccu);
            wr32(pk, 0x00123999u);
            wr32(pk + 8, 0x77u);
            GA2T_CHECK(Sce_Packet_Reset(gp(pk)) == 0x00123450u && rd32(pk) == 0x00123450u && rd32(pk + 8) == 0u && rd32(pk + 4) == 0x00123450u);

            // align: writes at 0x...104 .. 0x...10c (bits 2 and 3 set), stops at 0x...110
            std::memset(mem(kA), 0xff, 0x400);
            wr32(pk, kA + 0x104);
            wr32(pk + 8, 0);
            GA2T_CHECK(Sce_Packet_AlignQw(gp(pk)) == kA + 0x110 && rd32(pk) == kA + 0x110 && rd32(pk + 8) == 0u);
            GA2T_CHECK(rd32(kA + 0x100) == 0xffffffffu && rd32(kA + 0x104) == 0 && rd32(kA + 0x108) == 0 && rd32(kA + 0x10c) == 0 &&
                       rd32(kA + 0x110) == 0xffffffffu);
            // already aligned: nothing written
            wr32(pk, kA + 0x120);
            GA2T_CHECK(Sce_Packet_AlignQw(gp(pk)) == kA + 0x120 && rd32(kA + 0x120) == 0xffffffffu);
            // an open tag at 0x...0f0 gets the quadword count - 1 added to its first word
            wr32(kA + 0x0f0, 0x10000002u);
            wr32(pk, kA + 0x144);
            wr32(pk + 8, kA + 0x0f0);
            GA2T_CHECK(Sce_Packet_AlignQw(gp(pk)) == kA + 0x150 && rd32(kA + 0x0f0) == 0x10000002u + ((0x150u - 0xf0u) >> 4) - 1u &&
                       rd32(pk + 8) == 0u && rd32(pk) == kA + 0x150);
            // open tag: aligned pointer becomes the tag pointer, tag words written, pointer advances by 8, +0xc cleared
            std::memset(mem(kA), 0xff, 0x400);
            wr32(pk, kA + 0x204);
            wr32(pk + 8, 0);
            wr32(pk + 0xc, 0x55);
            GA2T_CHECK(Sce_Packet_OpenTag(gp(pk), 0x4) == kA + 0x218);
            GA2T_CHECK(rd32(pk) == kA + 0x218 && rd32(pk + 8) == kA + 0x210 && rd32(pk + 0xc) == 0u && rd32(kA + 0x210) == 0x10000004u &&
                       rd32(kA + 0x214) == 0u && rd32(kA + 0x204) == 0u && rd32(kA + 0x218) == 0xffffffffu);
            // a second tag closes the first: the first word of the first tag counts the quadwords between
            wr32(kA + 0x210, 0x10000000u);
            GA2T_CHECK(Sce_Packet_OpenTag(gp(pk), 0x0123u) == kA + 0x228);
            GA2T_CHECK(rd32(kA + 0x210) == 0x10000000u + ((0x220u - 0x210u) >> 4) - 1u && rd32(pk + 8) == kA + 0x220 &&
                       rd32(kA + 0x220) == 0x10000123u && rd32(kA + 0x224) == 0u && rd32(pk) == kA + 0x228);
            // tagBits already carrying bit 28
            wr32(pk, kA + 0x300);
            wr32(pk + 8, 0);
            GA2T_CHECK(Sce_Packet_OpenTag(gp(pk), 0x10000007u) == kA + 0x308 && rd32(kA + 0x300) == 0x10000007u);

            // sceSifCheckStatRpc
            const uint32_t cd = kC + 0x100;
            const uint32_t srv = kC + 0x200;
            std::memset(mem(kC + 0x100), 0, 0x200);
            GA2T_CHECK(sceSifCheckStatRpc(gp(cd)) == 0);
            wr32(cd, srv);
            wr32(cd + 4, 7);
            wr32(srv + 0x18, 8);
            wr32(srv + 0x10, 1);
            GA2T_CHECK(sceSifCheckStatRpc(gp(cd)) == 0);
            wr32(srv + 0x18, 7);
            GA2T_CHECK(sceSifCheckStatRpc(gp(cd)) == 1);
            wr32(srv + 0x10, 0xfffffffeu);
            GA2T_CHECK(sceSifCheckStatRpc(gp(cd)) == 0);
            wr32(srv + 0x10, 0x3u);
            GA2T_CHECK(sceSifCheckStatRpc(gp(cd)) == 1);
            wr32(cd, 0);
            GA2T_CHECK(sceSifCheckStatRpc(gp(cd)) == 0);
        }

        // ------------------------------------------------------------------------------------------------ MPEG readers

        // a plain bit reader over a cyclic byte string (independent of the state block's refill scheme)
        struct BitModel
        {
            const std::vector<uint8_t> &data;
            uint64_t pos = 0;
            explicit BitModel(const std::vector<uint8_t> &d) : data(d) {}
            uint32_t bit(uint64_t at) const { return (data[(at >> 3) % data.size()] >> (7 - (at & 7))) & 1u; }
            uint64_t peek(uint32_t n) const
            {
                uint64_t v = 0;
                for (uint32_t i = 0; i < n; ++i)
                    v = (v << 1) | bit(pos + i);
                return v;
            }
            uint64_t get(uint32_t n)
            {
                const uint64_t v = peek(n);
                pos += n;
                return v;
            }
        };

        struct BitWriter
        {
            std::vector<uint8_t> out;
            uint64_t n = 0;
            void put(uint64_t v, uint32_t bits)
            {
                for (uint32_t i = 0; i < bits; ++i)
                {
                    if ((n & 7) == 0)
                        out.push_back(0);
                    if ((v >> (bits - 1 - i)) & 1u)
                        out.back() = static_cast<uint8_t>(out.back() | (0x80u >> (n & 7)));
                    ++n;
                }
            }
        };

        constexpr uint32_t kSt = kC + 0x400;
        constexpr uint32_t kBuf = kB + 0x2000;
        constexpr uint32_t kOut = kC + 0x600;

        void loadState(const std::vector<uint8_t> &data)
        {
            std::memset(mem(kSt), 0, 0x40);
            std::memcpy(mem(kBuf), data.data(), data.size());
            uint64_t buf = 0;
            for (int i = 0; i < 8; ++i)
                buf = (buf << 8) | data[static_cast<size_t>(i) % data.size()];
            ::ga2::store<uint64_t>(kSt, buf);
            ::ga2::store<uint64_t>(kSt + 8, 0);
            wr32(kSt + 0x14, kBuf + 8u % static_cast<uint32_t>(data.size()));
            wr32(kSt + 0x18, 64);
            wr32(kSt + 0x1c, kBuf);
            wr32(kSt + 0x20, kBuf + static_cast<uint32_t>(data.size()));
        }

        // the state block must be consistent with a model that has consumed `bits` bits
        bool stateMatches(const std::vector<uint8_t> &data, uint64_t bits)
        {
            const uint64_t pos = ::ga2::load<uint64_t>(kSt + 8);
            const int32_t cnt = static_cast<int32_t>(rd32(kSt + 0x18));
            if (pos != bits || cnt < 0x39 || cnt > 64)
                return false;
            BitModel m(data);
            m.pos = bits;
            const uint64_t buf = ::ga2::load<uint64_t>(kSt);
            for (int32_t i = 0; i < cnt; ++i)
                if (((buf >> (63 - i)) & 1u) != m.bit(bits + static_cast<uint64_t>(i)))
                    return false;
            if (cnt < 64 && (buf << cnt) != 0)
                return false; // below the valid bits only zeros
            // pointer: the number of bytes loaded so far, cyclic
            const uint64_t loaded = (bits + static_cast<uint64_t>(cnt)) / 8;
            return rd32(kSt + 0x14) == kBuf + static_cast<uint32_t>(loaded % data.size());
        }

        struct PackModel
        {
            uint32_t ext = 0, scrLow = 0, scrHigh = 0, flag = 0;
            uint64_t bits = 0;
        };

        PackModel packModel(const std::vector<uint8_t> &data)
        {
            BitModel m(data);
            PackModel r;
            m.get(34);
            const uint32_t a = static_cast<uint32_t>(m.get(3));
            m.get(1);
            const uint32_t b = static_cast<uint32_t>(m.get(15));
            m.get(1);
            const uint32_t c = static_cast<uint32_t>(m.get(15));
            m.get(1);
            r.ext = static_cast<uint32_t>(m.get(9));
            m.get(30);
            const uint32_t stuff = static_cast<uint32_t>(m.get(3));
            m.get(8u * stuff);
            r.scrLow = ((a & 3u) << 30) | (b << 15) | c;
            r.scrHigh = a >> 2;
            r.flag = m.peek(32) == 0x1bbu ? 1u : 0u;
            if (r.flag)
            {
                m.get(56);
                m.get(40);
                while (m.peek(1) == 1)
                    m.get(24);
            }
            r.bits = m.pos;
            return r;
        }

        std::vector<uint8_t> makePack(Rng &rng, uint32_t stuffing, bool systemHeader, uint32_t pstdEntries, uint32_t tailBytes)
        {
            BitWriter w;
            w.put(0x1ba, 32);
            w.put(1, 2);
            w.put(rng.below(8), 3);
            w.put(1, 1);
            w.put(rng.below(1u << 15), 15);
            w.put(1, 1);
            w.put(rng.below(1u << 15), 15);
            w.put(1, 1);
            w.put(rng.below(512), 9);
            w.put(rng.next(), 30);
            w.put(stuffing, 3);
            for (uint32_t i = 0; i < stuffing; ++i)
                w.put(rng.below(256), 8);
            if (systemHeader)
            {
                w.put(0x1bb, 32);
                w.put(rng.next(), 24); // the 56 bits skipped first: 32 (start code, consumed again) ...
                w.put(rng.next(), 24);
                w.put(rng.next(), 16);
                for (uint32_t i = 0; i < pstdEntries; ++i)
                {
                    w.put(0x80 | rng.below(0x80), 8); // first bit of the 24-bit entry set
                    w.put(rng.next(), 16);
                }
                w.put(rng.below(0x80), 8); // first bit clear: ends the loop
                w.put(rng.next(), 16);
            }
            else
            {
                w.put(0x1e0, 32);
            }
            for (uint32_t i = 0; i < tailBytes; ++i)
                w.put(rng.below(256), 8);
            return w.out;
        }

        void testMpeg()
        {
            Rng rng(5);
            int cases = 0;
            for (uint32_t stuffing = 0; stuffing < 8; ++stuffing)
                for (int sysHdr = 0; sysHdr < 2; ++sysHdr)
                    for (uint32_t pstd = 0; pstd < 4; ++pstd)
                    {
                        if (!sysHdr && pstd)
                            continue;
                        std::vector<uint8_t> data = makePack(rng, stuffing, sysHdr != 0, pstd, 24);
                        loadState(data);
                        std::memset(mem(kOut), 0xcc, 0x20);
                        const PackModel expect = packModel(data);
                        GA2T_CHECK(expect.flag == (sysHdr ? 1u : 0u));
                        GA2T_CHECK(Mpeg_ReadPackHeader(gp(kSt), gp(kOut)) == 1);
                        GA2T_CHECK(rd32(kOut) == expect.ext && rd32(kOut + 4) == expect.scrLow && rd32(kOut + 8) == expect.scrHigh &&
                                   rd32(kOut + 12) == expect.flag && rd32(kOut + 16) == 0xccccccccu);
                        GA2T_CHECK(stateMatches(data, expect.bits));
                        ++cases;
                    }
            GA2T_CHECK(cases == 8 * (1 + 4));

            // wrap-around: a short cyclic stream (16 bytes) read far past its end
            for (uint32_t trial = 0; trial < 20; ++trial)
            {
                std::vector<uint8_t> data(16);
                for (auto &b : data)
                    b = static_cast<uint8_t>(rng.next());
                loadState(data);
                std::memset(mem(kOut), 0xcc, 0x20);
                const PackModel expect = packModel(data);
                Mpeg_ReadPackHeader(gp(kSt), gp(kOut));
                GA2T_CHECK(rd32(kOut) == expect.ext && rd32(kOut + 4) == expect.scrLow && rd32(kOut + 8) == expect.scrHigh &&
                           rd32(kOut + 12) == expect.flag);
                GA2T_CHECK(stateMatches(data, expect.bits));
            }

            // Mpeg_SkipSystemHeader on its own: 56 + 40 bits, then 24 bits while the next bit is set
            for (uint32_t n = 0; n < 5; ++n)
            {
                BitWriter w;
                w.put(rng.next(), 32);
                w.put(rng.next(), 24);
                w.put(rng.next(), 40);
                for (uint32_t i = 0; i < n; ++i)
                {
                    w.put(0x80 | rng.below(0x80), 8);
                    w.put(rng.next(), 16);
                }
                w.put(rng.below(0x80), 8);
                for (uint32_t i = 0; i < 12; ++i)
                    w.put(rng.below(256), 8);
                loadState(w.out);
                BitModel m(w.out);
                m.get(96);
                while (m.peek(1) == 1)
                    m.get(24);
                GA2T_CHECK(Mpeg_SkipSystemHeader(gp(kSt)) == 1);
                GA2T_CHECK(stateMatches(w.out, m.pos));
                GA2T_CHECK(m.pos == 96u + 24u * n);
            }
        }
    }

    int runN4C()
    {
        ::ga2test::installArena();
        const int before = counters().failures;
        testAccessors();
        testGeometry();
        testHandleTable();
        testCgSmall();
        testFade();
#ifdef GA2_N4C_C00600_NATIVE
        testBoardAndGuide();
#else
        std::fprintf(stderr, "[%s] N4C: AdvMode::CGuideWin/CPlaceBoard::vfn_2 tests skipped (Cg function C00600 not native yet)\n",
                     GA2_DISC_NAME);
#endif
        testSce();
        testMpeg();
        return counters().failures - before;
    }
}
GA2_END_DISC_NS
