// Selection scans of the game proper (wave t19): a weighted pick of a table record and the two state evaluations that walk the
// slot index vectors of the game object (inlined vector iterations of the original, kept as the listings have them: branch
// delay slots, branch-likely forms and per-disc offsets are resolved in the comments). The numbers that differ between the discs
// are taken from each disc's instruction listing.
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    inline uint32_t R(uint32_t a) { return at<uint32_t>(a); }
    inline void W(uint32_t a, uint32_t v) { at<uint32_t>(a) = v; }
    inline float F(uint32_t a) { return at<float>(a); }
    // sra v0, v0, 2 of a 32-bit difference
    inline int32_t count4(uint32_t end, uint32_t begin) { return static_cast<int32_t>(end - begin) >> 2; }
}

// orig zettai 0x00168038, mugen-1 0x00172a20, mugen-2 0x00169ad8, eigou-2 0x00173540; cluster C06826
// Game_SelectEntryRangeByThreshold(self, sel, &first, &end, &sum, ring) gives a count and the record range [first, end) of the
// table at +0xc (0x20-byte records). Without a count: 0. Otherwise a pick value t1 = -1, or (with a positive count and
// Axl_NextRandomFromGlobalState() % 100 < sum) Axl_NextRandomFromGlobalState() % count. The first record in the range that is
// usable (flag byte +0xf: not (bit 0 set and bit 2 set), bit 3 clear) and either has bit 1 set or whose running weight (the
// byte +0xd summed over the unpicked records) passes t1 is picked: the word +0 of self is stored at *out, its counter +0x14 is
// incremented and the record is returned; 0 when none.
gptr<void> Game_PickWeightedRecord6826(gptr<void> self, uint64_t sel, gptr<uint32_t> out, uint64_t ring)
{
    ::ga2::GuestFrame frame(0x30); // the original's frame: first at sp + 0, end at sp + 4, sum at sp + 8
    const uint32_t sp = frame.addr();
    const int32_t count = Game_SelectEntryRangeByThreshold(self, sel, gptr<uint32_t>(sp), gptr<uint32_t>(sp + 4u), gptr<int32_t>(sp + 8u), ring);
    if (count == 0)
        return gptr<void>(0u);
    int32_t r = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
    const int32_t a0 = r % 100;
    int32_t t1 = -1;
    if (count > 0)
    {
        if (a0 < static_cast<int32_t>(R(sp + 8u)))
        {
            r = static_cast<int32_t>(Axl_NextRandomFromGlobalState());
            t1 = r % count;
        }
    }
    int32_t a3 = static_cast<int32_t>(R(sp));
    const int32_t end = static_cast<int32_t>(R(sp + 4u));
    int32_t t0 = 0;
    if (!(a3 < end))
        return gptr<void>(0u);
    uint32_t rec = (static_cast<uint32_t>(a3) << 5) + field<uint32_t>(self, 0xC);
    for (;;)
    {
        const uint32_t flags = at<uint8_t>(rec + 0xF);
        bool next = false;
        if ((((flags ^ 1u) & 1u) == 0u) && (flags & 4u) != 0u)
            next = true;
        else if ((flags & 8u) != 0u)
            next = true;
        if (!next)
        {
            const bool picked = (flags & 2u) != 0u;
            bool pick = picked;
            if (!picked)
            {
                const uint32_t w = at<uint8_t>(rec + 0xD);
                if (t1 < t0)
                {
                    t0 = static_cast<int32_t>(static_cast<uint32_t>(t0) + w);
                    next = true;
                }
                else
                {
                    const int32_t v1 = static_cast<int32_t>(static_cast<uint32_t>(t0) + w);
                    if (!(t1 < v1))
                    {
                        t0 = v1;
                        next = true;
                    }
                    else
                        pick = true;
                }
            }
            if (pick)
            {
                at<uint32_t>(out.addr) = field<uint32_t>(self, 0);
                at<uint32_t>(rec + 0x14) = at<uint32_t>(rec + 0x14) + 1u;
                return gptr<void>(rec);
            }
        }
        a3 += 1;
        if (!(a3 < end))
            return gptr<void>(0u);
        rec += 0x20u;
    }
}

// orig zettai 0x00163260, mugen-2 0x00164d00; cluster C06810
// Scans the index vectors of the game object (vectors of word indices: begin at +4, end at +8 of the descriptors at +0x61c,
// +0x62c and +0x64c / +0x63c; the slot object of index i is the word at self + 0x174 + 4 * i) and sets the state word +0x618
// (result values 1 .. 8); returns 2 or 1 when it set the state in the scan, else the flag s5 (1 when the vector at +0x62c is
// exhausted without a blocking slot or the +0x63c scan finds no hit, else 0). See the comments on each stage.
int32_t Game_ScanSlotsSetState6810(gptr<void> self)
{
    const uint32_t s1 = self.addr;
    int32_t t0 = 0;
    int32_t s5 = 0;
    uint32_t v0 = 0, v1 = 0, a0 = 0, a1 = 0, a2 = 0, a3 = 0, s0 = 0, s2 = 0, s3 = 0, s4 = 0;
    float f1 = 0.0f;
    const float f20 = ::ga2::floatFromBits(0x3A83126Eu);

    // stage 1: the vector at +0x61c: the first slot object that is active (word +0x364 non-zero, count +0x1d0 positive) ends
    // the scan with state 4 when its word +0x168 equals the word +0x544; an inactive or missing one ends it with state 5 / 6
    a0 = R(s1 + 0x61Cu + 4u);
    v1 = R(s1 + 0x61Cu + 8u);
    if (count4(v1, a0) == 0)
        goto LA;
    a1 = a0;
    if (a1 == v1)
        goto LA;
    a3 = v1;
    a2 = s1 + 4u;
    for (;;)
    {
        v0 = R(a1);
        v0 <<= 2;
        v0 += a2;
        a0 = R(v0 + 0x170u);
        a1 += 4u;
        if (a0 != 0u)
        {
            if (R(a0 + 0x364u) != 0u)
            {
                if (static_cast<int32_t>(R(a0 + 0x1D0u)) > 0)
                    goto L1304;
            }
        }
        v1 = R(s1 + 0x544u);
        v0 = R(a0 + 0x168u); // a0 may be 0: the original reads the guest word at 0x168
        t0 = 1;
        if (v0 == v1)
        {
            W(s1 + 0x618u, 4u);
            return 2;
        }
    L1304:
        if (a0 == 0u)
        {
            a0 = R(a0 + 0x168u);
            goto L131C;
        }
        if (R(a0 + 0x364u) != 0u)
            goto L1330;
        a0 = R(a0 + 0x168u);
    L131C:
        v1 = 5u;
        if (a0 != 0u)
            v1 = 6u;
        W(s1 + 0x618u, v1);
        return 2;
    L1330:
        if (a1 != a3)
            continue;
        break;
    }
LA:
    // stage 2: the word +0x5fc and the float difference (+0x608) - (+0x604) (clamped at 0): state 7 when there is no time left
    // and no active slot was seen
    v0 = R(s1 + 0x5FCu);
    s3 = s1 + 0x64Cu;
    if (v0 != 0u)
    {
        f1 = F(s1 + 0x608u) - F(s1 + 0x604u);
        if (f1 < 0.0f)
            f1 = 0.0f;
        if (f1 <= 0.0f)
        {
            if (t0 == 0)
            {
                W(s1 + 0x618u, 7u);
                return 2;
            }
        }
    }
    // stage 3: the vector at +0x64c: the first active slot whose position (+0x180, +0x188) times 0.001 hits the grid cell 0x8000
    // ends the scan with state 8
    a0 = R(s3 + 8u);
    v1 = R(s3 + 4u);
    if (count4(a0, v1) == 0)
    {
        a1 = s1 + 0x62Cu;
        goto L1410;
    }
    s0 = v1;
    if (s0 == a0)
    {
        a1 = s1 + 0x62Cu;
        goto L1410;
    }
    s2 = s1 + 4u;
    s4 = 0x8000u;
    do
    {
        v0 = R(s0);
        v0 <<= 2;
        v0 += s2;
        v1 = R(v0 + 0x170u);
        s0 += 4u;
        if (v1 != 0u && R(v1 + 0x364u) != 0u)
        {
            v0 = v1 + 0x180u;
            const float px = F(v0) * f20;
            const float py = F(v0 + 8u) * f20;
            v0 = Game_HitTestGridCellOfWord510(self, px, py);
            if (v0 == s4)
            {
                W(s1 + 0x618u, 8u);
                return 2;
            }
        }
        v0 = R(s3 + 8u);
    } while (s0 != v0);
    a1 = s1 + 0x62Cu;
L1410:
    // stage 4: the vector at +0x62c: when every entry has a slot object that is inactive and a clear word at +0x2b4 + 4 * index
    // state 1 (s5 = 1); an empty vector asks Game_CountEntriesOfRange: not positive gives state 2 (s5 = 1)
    a0 = R(a1 + 8u);
    v1 = R(a1 + 4u);
    if (count4(a0, v1) == 0)
        goto L14B8;
    if (v1 == a0)
    {
        v0 = R(a1 + 8u);
        goto L1480;
    }
    s2 = s1 + 4u;
    a3 = a0;
    a2 = s2;
    for (;;)
    {
        v0 = R(v1);
        v0 <<= 2;
        a0 = v0 + s2;
        v0 = v0 + a2;
        v0 = R(v0 + 0x170u);
        if (v0 == 0u)
        {
            v0 = R(a0 + 0x2B0u);
            goto L1468;
        }
        v0 = R(v0 + 0x364u);
        if (v0 != 0u)
        {
            v0 = R(a1 + 8u);
            goto L1480;
        }
        v0 = R(a0 + 0x2B0u);
    L1468:
        if (v0 != 0u)
        {
            v0 = R(a1 + 8u);
            goto L1480;
        }
        v1 += 4u;
        if (v1 != a3)
            continue;
        break;
    }
    v0 = R(a1 + 8u);
L1480:
    s3 = s1 + 0x63Cu;
    if (v1 != v0)
        goto L14D4;
    s5 = 1;
    W(s1 + 0x618u, static_cast<uint32_t>(s5));
    goto L14D4;
L14B8:
    v0 = static_cast<uint32_t>(Game_CountEntriesOfRange(self));
    s3 = s1 + 0x63Cu;
    if (static_cast<int32_t>(v0) > 0)
        goto L14D4;
    v0 = 2u;
    s5 = 1;
    W(s1 + 0x618u, v0);
L14D4:
    // stage 5: the vector at +0x63c: the first active slot whose position hits the grid cell 0x8000 gives state 3 (returns 1)
    a0 = R(s3 + 8u);
    v1 = R(s3 + 4u);
    if (count4(a0, v1) == 0)
        return s5;
    s0 = v1;
    if (s0 == a0)
        return s5;
    s2 = s1 + 4u;
    s4 = 0x8000u;
    do
    {
        v0 = R(s0);
        v0 <<= 2;
        v0 += s2;
        v1 = R(v0 + 0x170u);
        s0 += 4u;
        if (v1 != 0u && R(v1 + 0x364u) != 0u)
        {
            v0 = v1 + 0x180u;
            const float px = F(v0) * f20;
            const float py = F(v0 + 8u) * f20;
            v0 = Game_HitTestGridCellOfWord510(self, px, py);
            if (v0 == s4)
            {
                W(s1 + 0x618u, 3u);
                return 1;
            }
        }
        v0 = R(s3 + 8u);
    } while (s0 != v0);
    return s5;
}

// orig mugen-1 0x0016d330, eigou-1 0x00170148, eigou-2 0x0016de50; cluster C01659
// The same scan as Game_ScanSlotsSetState6810 over the vectors of the game object at +0xaac (descriptors +0xaac, +0xabc, +0xacc,
// +0xadc; state word +0xaa8; +0xbb8 .. +0xbe8 and +0xbb4 on eigou-1), with slot objects that must have a non-zero word +0x3bc
// (+0x3ec) and a positive count +0x204 (+0x208); the hit position is (+0x190, +0x198) times 0.001 and Game_CountActiveSlots
// replaces Game_CountEntriesOfRange. On eigou-1 a missing slot object in the first stage is skipped instead of compared.
int32_t Game_ScanSlotsSetState1659(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kVecA = 0xBB8, kState = 0xBB4, kF1 = 0xBA0, kF0 = 0xB9C, kWordA = 0xB94, kVecB = 0xBE8, kVecC = 0xBC8,
                       kVecD = 0xBD8, kFlag = 0x3EC, kCount = 0x208, kCmp = 0x5FC, kTab3 = 0x30C;
#else
    constexpr uint32_t kVecA = 0xAAC, kState = 0xAA8, kF1 = 0xA94, kF0 = 0xA90, kWordA = 0xA88, kVecB = 0xADC, kVecC = 0xABC,
                       kVecD = 0xACC, kFlag = 0x3BC, kCount = 0x204, kCmp = 0x554, kTab3 = 0x2BC;
#endif
    const uint32_t s1 = self.addr;
    int32_t t0 = 0;
    int32_t s5 = 0;
    uint32_t v0 = 0, v1 = 0, a0 = 0, a1 = 0, a2 = 0, a3 = 0, s0 = 0, s2 = 0, s3 = 0, s4 = 0;
    float f1 = 0.0f;
    const float f20 = ::ga2::floatFromBits(0x3A83126Eu);

    // stage 1: the vector A (see Game_ScanSlotsSetState6810)
    a0 = R(s1 + kVecA + 4u);
    v1 = R(s1 + kVecA + 8u);
    if (count4(v1, a0) == 0)
        goto LA;
    a1 = a0;
    if (a1 == v1)
        goto LA;
    a3 = v1;
    a2 = s1 + 8u;
    for (;;)
    {
        v0 = R(a1);
        v0 <<= 2;
        v0 += a2;
        a0 = R(v0 + 0x170u);
        a1 += 4u;
#if GA2_DISC_IS(EIGOU_1)
        if (a0 == 0u)
            goto L1330;
#endif
        if (a0 != 0u)
        {
            if (R(a0 + kFlag) != 0u)
            {
                if (static_cast<int32_t>(R(a0 + kCount)) > 0)
                    goto L1304;
            }
        }
        v1 = R(s1 + kCmp);
        v0 = R(a0 + 0x168u); // a0 may be 0 (not on eigou-1): the original reads the guest word at 0x168
        t0 = 1;
        if (v0 == v1)
        {
            W(s1 + kState, 4u);
            return 2;
        }
    L1304:
        if (a0 == 0u)
        {
            a0 = R(a0 + 0x168u);
            goto L131C;
        }
        if (R(a0 + kFlag) == 0u)
        {
            a0 = R(a0 + 0x168u);
            goto L131C;
        }
        if (static_cast<int32_t>(R(a0 + kCount)) > 0)
            goto L1330;
        a0 = R(a0 + 0x168u);
    L131C:
        v1 = 5u;
        if (a0 != 0u)
            v1 = 6u;
        W(s1 + kState, v1);
        return 2;
    L1330:
        if (a1 != a3)
            continue;
        break;
    }
LA:
    // stage 2 (UNVERIFIED: t0 is still 0 here on every path, so the t0 != 0 side below cannot be reached on these discs)
    v0 = R(s1 + kWordA);
    s2 = s1 + kVecB;
    if (v0 != 0u)
    {
        f1 = F(s1 + kF1) - F(s1 + kF0);
        if (f1 < 0.0f)
            f1 = 0.0f;
        if (f1 <= 0.0f)
        {
            if (t0 == 0)
            {
                W(s1 + kState, 7u);
                return 2;
            }
        }
    }
    // stage 3: the vector B
    a0 = R(s2 + 8u);
    v1 = R(s2 + 4u);
    if (count4(a0, v1) == 0)
    {
        a2 = s1 + kVecC;
        goto LC;
    }
    s0 = v1;
    if (s0 == a0)
    {
        a2 = s1 + kVecC;
        goto LC;
    }
    s3 = s1 + 8u;
    s4 = 0x8000u;
    do
    {
        v0 = R(s0);
        v0 <<= 2;
        v0 += s3;
        v1 = R(v0 + 0x170u);
        s0 += 4u;
        if (v1 != 0u && R(v1 + kFlag) != 0u && static_cast<int32_t>(R(v1 + kCount)) > 0)
        {
            v0 = v1 + 0x190u;
            const float px = F(v0) * f20;
            const float py = F(v0 + 8u) * f20;
            v0 = Game_HitTestGridCellOfWord510(self, px, py);
            if (v0 == s4)
            {
                W(s1 + kState, 8u);
                return 2;
            }
        }
        v0 = R(s2 + 8u);
    } while (s0 != v0);
    a2 = s1 + kVecC;
LC:
    // stage 4: the vector C
    v1 = R(a2 + 8u);
    a0 = R(a2 + 4u);
    if (count4(v1, a0) == 0)
        goto LD;
    a1 = a0;
    if (a1 == v1)
    {
        v0 = R(a2 + 8u);
        goto L1394;
    }
    {
        const uint32_t t1 = v1;
        const uint32_t t0p = s1 + 8u;
        a3 = s1 + 0xCu;
        for (;;)
        {
            v0 = R(a1);
            v1 = v0 << 2;
            v0 = v1;
            v0 += t0p;
            a0 = R(v0 + 0x170u);
            v1 += a3;
            if (a0 == 0u)
            {
                v0 = R(v1 + kTab3 - 0xCu);
                goto L137C;
            }
            v0 = R(a0 + kFlag);
            if (v0 == 0u)
            {
                v0 = R(v1 + kTab3 - 0xCu);
                goto L137C;
            }
            v0 = R(a0 + kCount);
            if (static_cast<int32_t>(v0) > 0)
            {
                v0 = R(a2 + 8u);
                goto L1394;
            }
            v0 = R(v1 + kTab3 - 0xCu);
        L137C:
            if (v0 != 0u)
            {
                v0 = R(a2 + 8u);
                goto L1394;
            }
            a1 += 4u;
            if (a1 != t1)
                continue;
            break;
        }
    }
    v0 = R(a2 + 8u);
L1394:
    s2 = s1 + kVecD;
    if (a1 != v0)
        goto L13E4;
    s5 = 1;
    W(s1 + kState, static_cast<uint32_t>(s5));
    goto L13E4;
LD:
    v0 = static_cast<uint32_t>(Game_CountActiveSlots(self));
    s2 = s1 + kVecD;
    if (static_cast<int32_t>(v0) > 0)
        goto L13E4;
    v0 = 2u;
    s5 = 1;
    W(s1 + kState, v0);
L13E4:
    // stage 5: the vector D
    a0 = R(s2 + 8u);
    v1 = R(s2 + 4u);
    if (count4(a0, v1) == 0)
        return s5;
    s0 = v1;
    if (s0 == a0)
        return s5;
    s3 = s1 + 8u;
    s4 = 0x8000u;
    do
    {
        v0 = R(s0);
        v0 <<= 2;
        v0 += s3;
        v1 = R(v0 + 0x170u);
        s0 += 4u;
        if (v1 != 0u && R(v1 + kFlag) != 0u && static_cast<int32_t>(R(v1 + kCount)) > 0)
        {
            v0 = v1 + 0x190u;
            const float px = F(v0) * f20;
            const float py = F(v0 + 8u) * f20;
            v0 = Game_HitTestGridCellOfWord510(self, px, py);
            if (v0 == s4)
            {
                W(s1 + kState, 3u);
                return 1;
            }
        }
        v0 = R(s2 + 8u);
    } while (s0 != v0);
    return s5;
}
GA2_END_DISC_NS
