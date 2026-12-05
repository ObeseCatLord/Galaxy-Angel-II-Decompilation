// Axl node-list accessors (N6, fast-path natives, group F): the recompiled original runs the declined call.
#include "ga2gen.h"

#include "ga2/data_addr_n6_f.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

#include <algorithm>
#include <vector>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;
namespace vu0 = ::ga2::vu0;
using vu0::Vec;
using vu0::XYZW;
using vu0::bc;
using vu0::lqc2;
using vu0::sqc2;

namespace
{
    // The n-th node of the circular list whose head is the object's word block at +0x50 (the original walks `n` links
    // from the first node and reaches the assert handler, C05648, when the head, or an empty list, comes first).
    // Returns false when it would (or when a node is not RAM): the caller declines. item = node - 0x10.
    bool listItem(uint32_t obj, uint32_t n, uint32_t &item)
    {
        const uint32_t head = obj + 0x50u;
        if (Ps2IsSpecialAddress(head))
            return false;
        uint32_t node = at<uint32_t>(head);
        if (node == head)
            return false; // UNVERIFIED: the assert (empty list)
        if (n != 0u)
        {
            uint32_t a3 = 0;
            for (;;)
            {
                if (Ps2IsSpecialAddress(node))
                    return false; // UNVERIFIED: not RAM
                node = at<uint32_t>(node);
                if (node == head)
                    return false; // UNVERIFIED: the assert (index beyond the list)
                ++a3;
                if (!(a3 < n))
                    break;
            }
        }
        item = node - 0x10u;
        return true;
    }

    // C04875 as two plain helpers (the fast-path rule): the predicate, pure (reads only), and the body, which assumes the
    // predicate was false. The predicate is true when the original calls the assert handler, or when an address it would
    // touch is not RAM.
    bool listSetDeclines(uint32_t obj, uint32_t n)
    {
        uint32_t item;
        if (!listItem(obj, n, item))
            return true;
        return item != 0u && Ps2IsSpecialAddress(item + 0xcu);
    }
    uint32_t listSetBody(uint32_t obj, uint32_t n, uint32_t value)
    {
        uint32_t item = 0;
        listItem(obj, n, item);
        if (item == 0u)
            return 0u;
        at<uint32_t>(item + 0xcu) = value;
        return 1u;
    }

    // ---- read-only pre-scan machinery of the frame-update natives (C04886, C00643) ----
    // A range of RAM offsets [lo, hi) (the cached, uncached and kseg0 views alias: addresses are taken modulo the RAM size).
    struct Rng
    {
        uint32_t lo, hi;
    };
    struct RangeSet
    {
        std::vector<Rng> v;
        void add(uint32_t a, uint32_t len)
        {
            const uint32_t lo = a & PS2_RAM_MASK, hi = lo + len, size = PS2_RAM_MASK + 1u;
            if (hi > size)
            {
                v.push_back({lo, size});
                v.push_back({0u, hi - size});
            }
            else
                v.push_back({lo, hi});
        }
    };
    inline bool ramOk(uint32_t a, uint32_t len) // both ends of [a, a+len) are RAM
    {
        return len == 0u || (!Ps2IsSpecialAddress(a) && !Ps2IsSpecialAddress(a + len - 1u));
    }
    // Do two sets of ranges share a byte? (sorted by start, then a merge walk)
    bool intersects(RangeSet &a, RangeSet &b)
    {
        const auto byLo = [](const Rng &x, const Rng &y) { return x.lo < y.lo; };
        std::sort(a.v.begin(), a.v.end(), byLo);
        std::sort(b.v.begin(), b.v.end(), byLo);
        size_t i = 0, j = 0;
        while (i < a.v.size() && j < b.v.size())
        {
            if (a.v[i].hi <= b.v[j].lo)
                ++i;
            else if (b.v[j].hi <= a.v[i].lo)
                ++j;
            else
                return true;
        }
        return false;
    }
    // The words the original reads for its control flow after its first effect (r) and everything it writes (w).
    struct Scan
    {
        RangeSet r, w;
        uint32_t budget;
        void reset()
        {
            r.v.clear();
            w.v.clear();
            budget = 1u << 20;
        }
        bool tick() { return budget-- != 0u; } // false: the call is too long to pre-scan
    };
    Scan &scan()
    {
        static thread_local Scan s;
        s.reset();
        return s;
    }
    constexpr uint32_t kMaxInner = 0x400u; // longest inner list the pre-scan follows

    // The per-frame matrix of the update loops: S = scale (frame + 0x30..0x38) on the unit matrix, R = QuatToMatrix of
    // frame + 0x40, local = R * S in frame-local storage, then dst + 0x30 = local with the translation (frame + 0x10)
    // added (sceVu0TransMatrix). F is the guest frame the original keeps in its stack.
    void frameLocal(uint32_t F, uint32_t src, uint32_t dst)
    {
        sceVu0UnitMatrix(gptr<float>(F + 0x40u));
        sceVu0UnitMatrix(gptr<float>(F + 0x80u));
        at<uint32_t>(F + 0x40u) = at<uint32_t>(src + 0x30u);
        at<uint32_t>(F + 0x54u) = at<uint32_t>(src + 0x34u);
        at<uint32_t>(F + 0x68u) = at<uint32_t>(src + 0x38u);
        Axl_QuatToMatrix(gptr<float>(F + 0x80u), gptr<float>(src + 0x40u));
        sceVu0MulMatrix(gptr<float>(F), gptr<float>(F + 0x80u), gptr<float>(F + 0x40u));
        sceVu0TransMatrix(gptr<float>(dst + 0x30u), gptr<float>(F), gptr<float>(src + 0x10u));
    }

    // The per-element matrix of the second loops: the 16-byte constant at `konst` (two 64-bit loads) is copied to
    // F + 0xc0, the matrices at F, F + 0x40 and F + 0x80 start as unit matrices, entries are patched from the constant (its
    // first two words, then negated by vmulx with -1.0f from f20) and the source element `elem`; RotMatrixZ of the
    // element's angle (elem + 0x28) goes on F + 0x40, and the result is F + 0x40 * local, then F + 0x80 * (that) stored at
    // elem + 0x40. Returns elem + 0x40.
    uint32_t elemMatrix(uint32_t F, uint32_t elem, uint32_t konst)
    {
        at<uint64_t>(F + 0xc0u) = at<uint64_t>(konst);
        at<uint64_t>(F + 0xc8u) = at<uint64_t>(konst + 8u);
        sceVu0UnitMatrix(gptr<float>(F));
        sceVu0UnitMatrix(gptr<float>(F + 0x40u));
        sceVu0UnitMatrix(gptr<float>(F + 0x80u));
        at<uint32_t>(F + 0xa0u) = at<uint32_t>(F + 0xc0u);
        at<uint32_t>(F + 0xa4u) = at<uint32_t>(F + 0xc4u);
        Vec vf4 = lqc2(F + 0xc0u);
        const Vec vf5 = vu0::qmtc2AfterMfc1(-1.0f, 25); // mfc1 $t9, $f20 (f20 = -1.0f); qmtc2.ni $t9, $vf5
        vf4 = vu0::mul<XYZW>(vf4, vf4, bc<vu0::x>(vf5));
        sqc2(F + 0xc0u, vf4);
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        at<uint32_t>(F + 0x60u) = at<uint32_t>(F + 0xc0u);
        at<uint32_t>(F + 0x64u) = at<uint32_t>(F + 0xc4u);
        sceVu0RotMatrixZ(gptr<float>(F + 0x40u), gptr<float>(F + 0x40u), at<float>(elem + 0x28u));
        at<uint32_t>(F + 0x20u) = at<uint32_t>(elem + 0x10u);
        at<uint32_t>(F + 0x24u) = at<uint32_t>(elem + 0x14u);
        at<uint32_t>(F + 0x80u) = at<uint32_t>(elem + 0x30u);
        at<uint32_t>(F + 0x94u) = at<uint32_t>(elem + 0x34u);
        sceVu0MulMatrix(gptr<float>(F), gptr<float>(F + 0x40u), gptr<float>(F));
        const uint32_t out = elem + 0x40u;
        sceVu0MulMatrix(gptr<float>(out), gptr<float>(F + 0x80u), gptr<float>(F));
        return out;
    }

    // ---- C04886 ----
    // true: the original reaches the assert handler (or touches a non-RAM address or aliases its own reads), decided
    // from the entry state with no effect (see Axl_UpdateClumpFrames).
    bool clumpUpdateDeclines(uint32_t clump)
    {
        Scan &s = scan();
        if (!ramOk(clump, 0x1cu))
            return true;
        const uint32_t H = at<uint32_t>(clump + 0xcu);
        if (H == 0u)
            return true; // UNVERIFIED: the assert (word +0xc is null)
        if (!ramOk(H, 0x18u))
            return true;
        const uint32_t frames = at<uint32_t>(H + 4u);
        if (frames == 0u || at<uint32_t>(H + 8u) == 0u)
            return true; // UNVERIFIED: the asserts (words +4, +8 of the header are null)
        if (!ramOk(kData_ClumpVec_2ec3e0, 16u))
            return true;
        s.r.add(clump + 8u, 2u);
        s.r.add(clump + 0xau, 2u);
        s.r.add(clump + 0xcu, 4u);
        s.r.add(clump + 0x18u, 4u);
        s.r.add(H + 0x10u, 8u);
        const uint32_t count1 = at<uint16_t>(clump + 8u);
        if (count1 != 0u)
        {
            uint32_t f = at<uint32_t>(clump + 0x14u), d = frames;
            for (uint32_t k = 0; k < count1; ++k, f += 0x50u, d += 0xc0u)
            {
                if (!s.tick() || !ramOk(f, 4u))
                    return true;
                s.r.add(f, 4u);
                if ((at<uint32_t>(f) & 1u) != 0u)
                    continue;
                if (!ramOk(f, 0x50u) || !ramOk((f + 0x10u) & ~15u, 16u) || !ramOk((d + 0x30u) & ~15u, 0x40u) || !ramOk(d + 0xb0u, 4u))
                    return true;
                s.w.add((d + 0x30u) & ~15u, 0x40u);
                s.w.add(d + 0xb0u, 4u);
            }
        }
        const uint32_t count2 = at<uint16_t>(clump + 0xau);
        if (count2 != 0u)
        {
            const uint32_t G = at<uint32_t>(clump + 0x18u), A = at<uint32_t>(H + 0x10u), limit = at<uint32_t>(H + 0x14u);
            if (A == 0u)
                return true; // UNVERIFIED: the assert (word +0x10 of the header is null)
            for (uint32_t j = 0; j < count2; ++j)
            {
                if (!s.tick())
                    return true;
                if (!(j < limit))
                    return true; // UNVERIFIED: the assert (index not below the header's count)
                const uint32_t s3 = G + 0x20u * j, fp = A + (j << 7);
                if (!ramOk(s3, 0x18u) || !ramOk(s3 & ~15u, 16u) || !ramOk((fp + 0x10u) & ~15u, 16u))
                    return true;
                s.r.add(s3 + 0x10u, 8u);
                s.w.add((fp + 0x10u) & ~15u, 16u);
                const uint32_t n = at<uint32_t>(s3 + 0x10u);
                if (n == 0u)
                    continue;
                if (n > kMaxInner)
                    return true;
                const uint32_t P = at<uint32_t>(s3 + 0x14u), head = fp + 0x50u;
                if (!ramOk(head, 4u))
                    return true;
                s.r.add(head, 4u);
                uint32_t node = at<uint32_t>(head); // the list's m-th node, walked once for the ranges
                for (uint32_t m = 0; m < n; ++m)
                {
                    if (!s.tick() || listSetDeclines(fp, m) || node == head)
                        return true; // UNVERIFIED: the assert of C04875 (list too short) or not RAM
                    if (node != 0x10u) // item = node - 0x10 is stored at item + 0xc
                    {
                        s.w.add(node - 4u, 4u);
                    }
                    const uint32_t pm = P + (m << 7);
                    if (!ramOk(pm + 0x10u, 0x28u) || !ramOk((pm + 0x40u) & ~15u, 0x40u))
                        return true;
                    s.w.add((pm + 0x40u) & ~15u, 0x40u);
                    if (m + 1u < n)
                    {
                        if (!ramOk(node, 4u))
                            return true;
                        s.r.add(node, 4u);
                        node = at<uint32_t>(node);
                    }
                }
            }
        }
        return intersects(s.r, s.w);
    }

    void clumpUpdateBody(uint32_t clump)
    {
        ::ga2::GuestFrame frame(0x140u); // the original's frame (locals at sp + 0 .. 0xcf)
        const uint32_t F = frame.addr();
        uint32_t H = at<uint32_t>(clump + 0xcu);
        uint32_t d = at<uint32_t>(H + 4u);
        uint32_t count = at<uint16_t>(clump + 8u);
        if (count != 0u)
        {
            uint32_t f = at<uint32_t>(clump + 0x14u);
            uint32_t k = 0;
            do
            {
                if ((at<uint32_t>(f) & 1u) == 0u)
                {
                    frameLocal(F, f, d);
                    at<uint32_t>(d + 0xb0u) = at<uint32_t>(f + 4u);
                    count = at<uint16_t>(clump + 8u);
                }
                ++k;
                f += 0x50u;
                d += 0xc0u;
            } while (static_cast<int32_t>(k) < static_cast<int32_t>(count));
        }
        const uint32_t count2 = at<uint16_t>(clump + 0xau);
        uint32_t s3 = at<uint32_t>(clump + 0x18u);
        if (count2 == 0u)
            return;
        uint32_t limit = count2;
        uint32_t j = 0;
        do
        {
            H = at<uint32_t>(clump + 0xcu);
            const uint32_t fp = at<uint32_t>(H + 0x10u) + (j << 7);
            ::ga2::store128(fp + 0x10u, ::ga2::load128(s3));
            if (at<uint32_t>(s3 + 0x10u) != 0u)
            {
                uint32_t m = 0;
                do
                {
                    const uint32_t elem = at<uint32_t>(s3 + 0x14u) + (m << 7);
                    const uint32_t out = elemMatrix(F, elem, kData_ClumpVec_2ec3e0);
                    listSetBody(fp, m, out);
                    ++m;
                } while (m < at<uint32_t>(s3 + 0x10u));
            }
            ++j;
            limit = at<uint16_t>(clump + 0xau);
            s3 += 0x20u;
        } while (static_cast<int32_t>(j) < static_cast<int32_t>(limit));
    }

    // ---- C00643 ----
    // The object's word +4 is the clump (counts at +8 and +0xa); +8 the head of a chain of nodes (+4 destination frame,
    // +8 target object with its list at +0x50, +0xc source frame, +0x10 element source, +0x14 elements, +0x18 next).
    bool objUpdateDeclines(uint32_t X)
    {
        Scan &s = scan();
        if (!ramOk(X, 0xcu) || !ramOk(kData_ObjVec_2dbbb0, 16u))
            return true;
        const uint32_t Z = at<uint32_t>(X + 4u), Y = at<uint32_t>(X + 8u);
        if (!ramOk(Z, 0xcu))
            return true;
        s.r.add(X + 4u, 8u);
        s.r.add(Z + 8u, 4u);
        const uint32_t count1 = at<uint16_t>(Z + 8u);
        if (count1 != 0u)
        {
            uint32_t s1 = Y;
            for (uint32_t k = 0; k < count1; ++k)
            {
                if (!s.tick() || !ramOk(s1, 0x1cu))
                    return true;
                s.r.add(s1 + 4u, 4u);
                s.r.add(s1 + 0xcu, 4u);
                s.r.add(s1 + 0x18u, 4u);
                const uint32_t s0 = at<uint32_t>(s1 + 0xcu), s2 = at<uint32_t>(s1 + 4u);
                if (!ramOk(s0, 4u))
                    return true;
                s.r.add(s0, 4u);
                if ((at<uint32_t>(s0) & 1u) == 0u)
                {
                    if (!ramOk(s0, 0x50u) || !ramOk((s0 + 0x10u) & ~15u, 16u) || !ramOk((s2 + 0x30u) & ~15u, 0x40u) || !ramOk(s2 + 0xb0u, 4u))
                        return true;
                    s.w.add((s2 + 0x30u) & ~15u, 0x40u);
                    s.w.add(s2 + 0xb0u, 4u);
                }
                s1 = at<uint32_t>(s1 + 0x18u);
            }
        }
        const uint32_t count2 = at<uint16_t>(Z + 0xau);
        if (count2 != 0u)
        {
            uint32_t s1 = Y;
            for (uint32_t k = 0; k < count2; ++k)
            {
                if (!s.tick() || !ramOk(s1, 0x1cu))
                    return true;
                s.r.add(s1 + 8u, 4u);
                s.r.add(s1 + 0x10u, 4u);
                s.r.add(s1 + 0x14u, 4u);
                s.r.add(s1 + 0x18u, 4u);
                const uint32_t s3 = at<uint32_t>(s1 + 8u), P = at<uint32_t>(s1 + 0x10u);
                if (!ramOk(P & ~15u, 16u) || !ramOk(P + 0x10u, 4u) || !ramOk((s3 + 0x10u) & ~15u, 16u))
                    return true;
                s.r.add(P + 0x10u, 4u);
                s.w.add((s3 + 0x10u) & ~15u, 16u);
                if (at<uint32_t>(P + 0x10u) != 0u)
                {
                    const uint32_t elem = at<uint32_t>(s1 + 0x14u);
                    if (!ramOk(elem + 0x10u, 0x28u) || !ramOk((elem + 0x40u) & ~15u, 0x40u) || !ramOk(s3 + 0x50u, 4u))
                        return true;
                    s.w.add((elem + 0x40u) & ~15u, 0x40u);
                    s.r.add(s3 + 0x50u, 4u);
                    if (listSetDeclines(s3, 0u))
                        return true; // UNVERIFIED: the assert of C04875 (empty list) or not RAM
                    const uint32_t node = at<uint32_t>(s3 + 0x50u);
                    if (node != 0x10u)
                        s.w.add(node - 4u, 4u);
                }
                s1 = at<uint32_t>(s1 + 0x18u);
            }
        }
        return intersects(s.r, s.w);
    }

    void objUpdateBody(uint32_t X)
    {
        ::ga2::GuestFrame frame(0x130u); // the original's frame (locals at sp + 0 .. 0xcf)
        const uint32_t F = frame.addr();
        uint32_t s1 = at<uint32_t>(X + 8u);
        uint32_t a0 = at<uint32_t>(X + 4u);
        uint32_t count = at<uint16_t>(a0 + 8u);
        if (count != 0u)
        {
            uint32_t k = 0;
            do
            {
                const uint32_t s0 = at<uint32_t>(s1 + 0xcu);
                const uint32_t s2 = at<uint32_t>(s1 + 4u);
                if ((at<uint32_t>(s0) & 1u) == 0u)
                {
                    frameLocal(F, s0, s2);
                    const uint32_t f0 = at<uint32_t>(s0 + 4u);
                    s1 = at<uint32_t>(s1 + 0x18u);
                    at<uint32_t>(s2 + 0xb0u) = f0;
                    a0 = at<uint32_t>(X + 4u);
                }
                else
                    s1 = at<uint32_t>(s1 + 0x18u);
                count = at<uint16_t>(a0 + 8u);
                ++k;
            } while (static_cast<int32_t>(k) < static_cast<int32_t>(count));
        }
        s1 = at<uint32_t>(X + 8u);
        uint32_t limit = at<uint16_t>(a0 + 0xau);
        if (limit == 0u)
            return;
        uint32_t k = 0;
        do
        {
            const uint32_t s3 = at<uint32_t>(s1 + 8u), P = at<uint32_t>(s1 + 0x10u);
            ::ga2::store128(s3 + 0x10u, ::ga2::load128(P));
            if (at<uint32_t>(P + 0x10u) != 0u)
            {
                const uint32_t out = elemMatrix(F, at<uint32_t>(s1 + 0x14u), kData_ObjVec_2dbbb0);
                listSetBody(s3, 0u, out);
            }
            const uint32_t v1 = at<uint32_t>(X + 4u);
            ++k;
            limit = at<uint16_t>(v1 + 0xau);
            s1 = at<uint32_t>(s1 + 0x18u);
        } while (static_cast<int32_t>(k) < static_cast<int32_t>(limit));
    }
} // namespace

// orig zettai 0x0023a278, mugen-1 0x00253cf8, mugen-2 0x0023bd28, eigou-1 0x002609f8, eigou-2 0x00254d68; cluster 4871
// Returns the first word of the n-th element of the circular node list at obj + 0x50 (each element's list link is at
// +0x10 of the element; the list head's link words are at obj + 0x50), or 0 when the element address is 0.
// Decline condition: the list is empty or has fewer than n + 1 nodes (the assert handler C05648 is called; the
// original then returns 0). Nothing is written, so there is nothing to hoist. Not RAM addresses also decline.
uint32_t Axl_GetListElementWord0(gptr<void> obj, uint32_t n)
{
    uint32_t item;
    if (!listItem(obj.addr, n, item))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert path (or not RAM)
    if (Ps2IsSpecialAddress(item))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    return item == 0u ? 0u : at<uint32_t>(item);
}

// orig zettai 0x0023a5f0, mugen-1 0x00254070, mugen-2 0x0023c0a0, eigou-1 0x00260d70, eigou-2 0x002550e0; cluster 4875
// Stores `value` at +0xc of the n-th element of the circular node list at obj + 0x50 and returns 1 (0 when the element
// address is 0: nothing stored). Decline condition as Axl_GetListElementWord0 (C05648 would be called): decided from
// reads only, before the single store at the end.
uint32_t Axl_SetListElementWordC(gptr<void> obj, uint32_t n, uint32_t value)
{
    if (listSetDeclines(obj.addr, n))
        ::ga2::decline("assert C05648 or pointer not RAM"); // UNVERIFIED: the assert path (or not RAM)
    return listSetBody(obj.addr, n, value);
}

// orig zettai 0x0023b840, mugen-1 0x002552c0, mugen-2 0x0023d2f0, eigou-1 0x00261fc0, eigou-2 0x00256330; cluster 4886
// Rebuilds the matrices of a clump (the asserts in it are from axl_clump.h: AxlClumpGetFrame / AxlClumpGetMatTex). Clump
// words: +8 (u16) frame count, +0xa (u16) element-group count, +0xc header (+4 destination frame array, 0xc0-byte
// records; +8 must be nonzero; +0x10 group array of 0x80-byte records; +0x14 its count), +0x14 source frames (0x50-byte
// records), +0x18 element groups (0x20-byte records: +0x10 count, +0x14 elements of 0x80 bytes). Loop 1: for each source
// frame whose flag (bit 0 of word +0) is clear, dst + 0x30 = (QuatToMatrix(frame + 0x40) * scale(frame + 0x30..0x38)) with
// the translation frame + 0x10 added, and the word frame + 4 goes to dst + 0xb0. Loop 2: for each group j, the quadword
// at the group record is copied to group-array record j + 0x10; for each element m the matrix from elemMatrix (a stack
// constant at the program's 16-byte vector, RotMatrixZ of the element's angle, products) is stored at element + 0x40 and
// the word C of the m-th list node of record j (C04875) is set to its address. VU0 registers and Q follow the original
// (the natives called and the inline unit/product sequences are the original's).
// Decline condition: the assert handler is reached: header word +0xc null, header +4 or +8 null, group array null, group
// index not below the header count, or C04875's list too short. Hoisting: the original asserts in loop 2 after loop 1 and
// earlier groups have written. The native pre-scans both loops without any effect (all control-flow reads and all write
// ranges, including C04875's word store, which comes from listSetDeclines/the node chain), declines when a write range
// can overlap any word the original reads for its control flow after its first write (modular RAM-offset compare), when a
// touched address is not RAM, or when the call is too long to scan (inner count above 0x400 or about a million steps).
// The original's stack locals (frame 0x140) are a GuestFrame of the same size; the register-saving stores of the original's stack are omitted.
void Axl_UpdateClumpFrames(gptr<void> clump)
{
    if (clumpUpdateDeclines(clump.addr))
        ::ga2::decline("assert C05648 or write aliases a hoisted read or pointer not RAM"); // UNVERIFIED: the assert path, aliasing, or not RAM
    clumpUpdateBody(clump.addr);
}

// orig zettai 0x001254e0, mugen-1 0x001256b0, mugen-2 0x00125560, eigou-1 0x001256b0, eigou-2 0x001256b0; cluster 643
// The same update as Axl_UpdateClumpFrames for an object whose word +4 is the clump and +8 a chain of nodes (+4 destination
// frame record, +0xc source frame record, +8 target object, +0x10 element source, +0x14 elements, +0x18 next): returns at
// once for a null object or chain; loop 1 follows the chain once per frame count of the clump, loop 2 once per element-group
// count. Each element source with a nonzero count word (+0x10 of the source) gets the element matrix and word C of the first
// list node of its target object (C04875 with index 0). No assert string of its own; the only assert is C04875's (empty list).
// Decline condition: C04875's list head empty (or not RAM). Hoisting as Axl_UpdateClumpFrames: both loops are pre-scanned
// read-only and the call declines if any write range can overlap a control-flow word read after the first write.
void Common_UpdateObjectFrames(gptr<void> obj)
{
    const uint32_t X = obj.addr;
    if (X == 0u)
        return;
    if (!ramOk(X, 0xcu))
        ::ga2::decline("pointer not RAM"); // UNVERIFIED: not RAM
    if (at<uint32_t>(X + 8u) == 0u)
        return;
    if (objUpdateDeclines(X))
        ::ga2::decline("assert C05648 or write aliases a hoisted read or pointer not RAM"); // UNVERIFIED: the assert path (empty list), aliasing, or not RAM
    objUpdateBody(X);
}

GA2_END_DISC_NS
