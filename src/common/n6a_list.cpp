// A packed-bit state update, a record pool and an angle wrapper of the common layer (N6, group A), the two accessors next to
// them, a small float setter and getters. Names are descriptive (no symbols). C00537, C00739, C00746, C00796, C00800 and
// C00833 were in group A's list too; group B translated them (n6b_small.cpp), and the calls below use B's names.
#include "ga2gen.h"

#include "ga2/data_addr_n6_a.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x0012f1a8, mugen-1 0x0012fa20, mugen-2 0x0012f868, eigou-1 0x0012fb80, eigou-2 0x0012fa20; cluster 821
// Clears bit 3 and bits 5-7 of the entry's flags word (+0), then sets its state word (+8): 5 when `value` is 0; else
// value is stored at +4 and the state is 3 when the packed key at +0x10 tests set (Common_TestFlagByPackedIndex, C00833 of group b), else 4.
// Returns the state. The original tests the whole 64-bit register `value`.
int32_t Common_UpdateStateFromPackedBit(uint32_t value, gptr<void> entry)
{
    field<uint32_t>(entry, 0) = field<uint32_t>(entry, 0) & 0xfffffff7u;
    field<uint32_t>(entry, 0) = field<uint32_t>(entry, 0) & 0xffffff1fu;
    int32_t state;
    if (value == 0u)
    {
        state = 5;
    }
    else
    {
        field<uint32_t>(entry, 4) = value;
        state = Common_TestFlagByPackedIndex(field<int32_t>(entry, 0x10)) != 0 ? 3 : 4;
    }
    field<int32_t>(entry, 8) = state;
    return state;
}

// orig zettai 0x0012dbd0, mugen-1 0x0012e448, mugen-2 0x0012e290, eigou-1 0x0012e5a8, eigou-2 0x0012e448; cluster 803
// Takes a record from a pool: when the manager (`mgr`, word +4) is set and the source count (+0x18 of kData_PoolLists_2ba178)
// is not 0, the first source node moves to the target list (head +0xc) and the record it names (word +8) is initialised
// (+0x10 = v, +0x14 = a3, +0x18 = t0, +0x1c = t1, +0x20 = t2, the other words 0) and stored through `out`; returns 1.
// Otherwise a non-zero word at `out` is cleared and the result is 0.
// UNVERIFIED: the source list empty with a non-zero count (the original then reads the word at address 8 and writes
// through it; the same loads and stores are made here).
int32_t Common_PoolAcquireEntry(gptr<void> mgr, gptr<void> out, uint32_t v, uint32_t a3, uint32_t t0, uint32_t t1, uint32_t t2)
{
    const uint32_t t5 = kData_PoolLists_2ba178;
    const uint32_t t6 = out.addr;
    if (field<uint32_t>(mgr, 4) != 0u && at<uint32_t>(t5 + 0x18u) != 0u)
    {
        const uint32_t t3 = at<uint32_t>(t5);
        const uint32_t t4 = at<uint32_t>(t3 + 8u);
        if (t3 != 0u)
        {
            const uint32_t a1 = at<uint32_t>(t3 + 4u);
            const uint32_t a0 = t5 + 0x18u;
            const uint32_t a2 = t5 + 0xcu;
            uint32_t v0 = at<uint32_t>(a0);
            at<uint32_t>(a1) = at<uint32_t>(t3);
            v0 = v0 - 1u;
            const uint32_t next = at<uint32_t>(t3);
            const uint32_t prev = at<uint32_t>(t3 + 4u);
            at<uint32_t>(a0) = v0;
            at<uint32_t>(next + 4u) = prev;
            const uint32_t first = at<uint32_t>(t5 + 0xcu);
            at<uint32_t>(t3 + 4u) = a2;
            at<uint32_t>(t3) = first;
            const uint32_t head = at<uint32_t>(a2);
            at<uint32_t>(head + 4u) = t3;
            at<uint32_t>(a2) = t3;
        }
        at<uint32_t>(t4) = 0u;
        at<uint32_t>(t6) = t4;
        at<uint32_t>(t4 + 4u) = 0u;
        at<uint32_t>(t4 + 0x10u) = v;
        at<uint32_t>(t4 + 8u) = 0u;
        at<uint32_t>(t4 + 0x14u) = a3;
        at<uint32_t>(t4 + 0x18u) = t0;
        at<uint32_t>(t4 + 0x1cu) = t1;
        at<uint32_t>(t4 + 0x20u) = t2;
        at<uint32_t>(t4 + 0x24u) = 0u;
        return 1;
    }
    if (at<uint32_t>(t6) != 0u)
        at<uint32_t>(t6) = 0u;
    return 0;
}

// orig zettai 0x0012f350, mugen-1 0x0012fbc8, mugen-2 0x0012fa10, eigou-1 0x0012fd28, eigou-2 0x0012fbc8; cluster 826
// Clears the word at `out`; unless `a1` is -1 (then the result is -1), brings the angle (degrees, 0x168 = 360) into
// [0, 360) by repeated addition/subtraction and calls Common_PoolAcquireEntry on the manager object of
// kData_VectorPtr_2b6950 with out, a1, a2, the angle, t0, t1. The original tests the whole 64-bit register a1.
int32_t Common_AcquireEntryAngle(gptr<void> out, int32_t a1, uint32_t a2, int32_t angle, uint32_t t0, uint32_t t1)
{
    field<uint32_t>(out, 0) = 0u;
    if (a1 == -1)
        return -1;
    int32_t a = angle;
    if (a < 0)
    {
        do
        {
            a = a + 0x168;
        } while (a < 0);
    }
    else
    {
        while (!(a < 0x168))
            a = a - 0x168;
    }
    const uint32_t mgr = at<uint32_t>(kData_VectorPtr_2b6950);
    return Common_PoolAcquireEntry(gptr<void>(mgr), out, static_cast<uint32_t>(a1), a2, static_cast<uint32_t>(a), t0, t1);
}

// orig zettai 0x00122338, mugen-1 0x00122550, mugen-2 0x001223b8, eigou-1 0x00122550, eigou-2 0x00122550; cluster 607
// Method (self unused): when `obj` is not null and its state word (+8) is below 2, stores the two floats at +0x48 (b) and
// +0x44 (a) and returns 1; else 0.
int32_t Common_SetPairIfStateBelow2(gptr<void> self, gptr<void> obj, float a, float b)
{
    if (obj.addr != 0u && field<uint32_t>(obj, 8) < 2u)
    {
        field<float>(obj, 0x48) = b;
        field<float>(obj, 0x44) = a;
        return 1;
    }
    return 0;
}

// orig zettai 0x001276b8, mugen-1 0x001278b8, mugen-2 0x00127748, eigou-1 0x00127a00, eigou-2 0x001278b8; cluster 682
// The halfword at +2 as a float divided by 60.0 (a frame count as seconds).
float Common_GetU16At2Div60(gptr<void> obj)
{
    const float value = static_cast<float>(static_cast<int32_t>(field<uint16_t>(obj, 2)));
    return ::ga2::fdivS(value, 60.0f);
}

// orig zettai 0x00132870, mugen-1 0x00133208, mugen-2 0x00132f30, eigou-1 0x00133368, eigou-2 0x00133208; cluster 914
// The word at +0x20.
uint32_t Common_GetWord20(gptr<void> obj)
{
    return field<uint32_t>(obj, 0x20);
}

// orig zettai 0x0012f6d0, mugen-1 0x0012ff48, mugen-2 0x0012fd90, eigou-1 0x001300a8, eigou-2 0x0012ff48; cluster 834
// The word at +0x10 of the object named by the word at +0, or -1 when that word is 0.
int32_t Common_GetWord10OfWord0OrMinus1(gptr<void> obj)
{
    const uint32_t inner = field<uint32_t>(obj, 0);
    if (inner == 0u)
        return -1;
    return at<int32_t>(inner + 0x10u);
}
GA2_END_DISC_NS
