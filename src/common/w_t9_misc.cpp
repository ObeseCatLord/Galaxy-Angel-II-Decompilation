// Larger functions of the common library (wave t9): the seeding of the library's lagged-xor generator, the concatenation of
// a node tree's matrices, and the check of C00956 that the named-table blocks the program needs fit a limit. Names are
// descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/field.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
    namespace vu0 = ::ga2::vu0;
    using vu0::Vec;
    using vu0::XYZW;
    using vu0::bc;
    using vu0::lqc2;
    using vu0::sqc2;

    // The mixing pass of the seeding (the same code three times in the original): 32 words xor the word 489 further on, then
    // the 489 words from index 32 on xor the word 32 back.
    void mixRound(uint32_t state)
    {
        uint32_t a0 = state;
        for (int32_t a1 = 0x1f; a1 >= 0;)
        {
            uint32_t v1 = at<uint32_t>(a0);
            a1 = a1 - 1;
            const uint32_t v0 = at<uint32_t>(a0 + 0x7a4u);
            v1 = v1 ^ v0;
            at<uint32_t>(a0) = v1;
            a0 = a0 + 4u;
        }
        a0 = state + 0x80u;
        for (int32_t a1 = 0x1e8; a1 >= 0;)
        {
            uint32_t v1 = at<uint32_t>(a0);
            a1 = a1 - 1;
            const uint32_t v0 = at<uint32_t>(a0 - 0x80u);
            v1 = v1 ^ v0;
            at<uint32_t>(a0) = v1;
            a0 = a0 + 4u;
        }
    }

    // The search of the named table (entries of 0x40 bytes: word at +0, name at +0x10) for `name`: the entry's word, or -1.
    int32_t findNamed(gptr<const char> name)
    {
        if (!(at<int32_t>(kData_NamedTableCount_2bcaa4) > 0))
            return -1;
        uint32_t s0 = kData_NamedTableEntries_7ea410 + 0x10u;
        uint32_t s1 = kData_NamedTableEntries_7ea410;
        int32_t s2 = 0;
        for (;;)
        {
            const uint32_t entryName = s0;
            s0 = s0 + 0x40u;
            if (Libc_strcmp(gptr<const char>(entryName), name) == 0)
                return at<int32_t>(s1);
            s2 = s2 + 1;
            if (!(s2 < at<int32_t>(kData_NamedTableCount_2bcaa4)))
                return -1;
            s1 = s1 + 0x40u;
        }
    }

    // (r + 0x3ff, or r + 0x7fe when that is negative) >> 10, arithmetic.
    int32_t blocks(int32_t r)
    {
        int32_t v0 = static_cast<int32_t>(static_cast<uint32_t>(r) + 0x3ffu);
        if (v0 < 0)
            v0 = static_cast<int32_t>(static_cast<uint32_t>(r) + 0x7feu);
        return v0 >> 10;
    }
}

// orig zettai 0x00107588, mugen-1 0x001075e8, mugen-2 0x00107610, eigou-1 0x001075e8, eigou-2 0x001075e8; cluster C00143
// Seeds the library's lagged-xor generator (kData_RandomState: 521 words, kData_RandomIndex: the index word, see
// Common_RandomNextWord; the same algorithm as Rng_Init): 17 words from a 32-bit linear congruential sequence (x = x *
// 0x5d588b65 + 1, one bit per step taken from bit 31, 32 steps per word), the recurrence w[i] = (w[i-17] << 23) ^ (w[i-16]
// >> 9) ^ w[i-1] for the words 17 .. 520 (word 16 uses its own value in the place of w[-1]: (w[16] << 23) ^ (w[0] >> 9) ^ w[15]), three mixing rounds, and the index set to 0x208.
void Common_SeedRandomState(uint32_t seed)
{
    uint32_t v1 = seed;
    uint32_t a0 = 0u;
    uint32_t a2 = kData_RandomState;
    for (int32_t a3 = 0; a3 < 0x11;)
    {
        for (int32_t a1 = 0x1f; a1 >= 0;)
        {
            v1 = v1 * 0x5d588b65u;
            a0 = a0 >> 1;
            a1 = a1 - 1;
            v1 = v1 + 1u;
            a0 = a0 | (v1 & 0x80000000u);
        }
        a3 = a3 + 1;
        at<uint32_t>(a2) = a0;
        a2 = a2 + 4u;
    }
    {
        const uint32_t base = kData_RandomState;
        uint32_t v0 = at<uint32_t>(base + 0x40u);
        const uint32_t w0 = at<uint32_t>(base);
        const uint32_t a1 = at<uint32_t>(base + 0x3cu);
        v0 = v0 << 23;
        v0 = v0 ^ (w0 >> 9);
        v0 = v0 ^ a1;
        at<uint32_t>(base + 0x40u) = v0;
    }
    a2 = kData_RandomState + 0x44u;
    for (int32_t a3 = 0x1f7; a3 >= 0;)
    {
        uint32_t v0 = at<uint32_t>(a2 - 0x44u);
        a3 = a3 - 1;
        uint32_t v1b = at<uint32_t>(a2 - 0x40u);
        const uint32_t a0b = at<uint32_t>(a2 - 4u);
        v0 = v0 << 23;
        v1b = v1b >> 9;
        v0 = v0 ^ v1b;
        v0 = v0 ^ a0b;
        at<uint32_t>(a2) = v0;
        a2 = a2 + 4u;
    }
    mixRound(kData_RandomState);
    mixRound(kData_RandomState);
    mixRound(kData_RandomState);
    at<int32_t>(kData_RandomIndex) = 0x208;
}

// orig zettai 0x00125c30, mugen-1 0x00125e00, mugen-2 0x00125cb0, eigou-1 0x00125e00, eigou-2 0x00125e00; cluster C00648
// The same function as Axl_ConcatNodeMatrices (a copy in the common library): for the node and each following sibling (word
// +0x18), the world matrix (4 rows at +0x70) is the node's local matrix (+0x30) applied row by row to `parent`'s matrix
// (vmulax/vmadday/vmaddaz/vmaddw), then the node's first child (word +0x20) is handled with the node's world matrix as its
// parent. The VU0 registers are written back after each node's four rows and before its child is visited.
void Common_ConcatNodeMatrices(gptr<void> node, gptr<float> parent)
{
    uint32_t s0 = node.addr;
    const uint32_t s1 = parent.addr;
    for (;;)
    {
        const uint32_t out = s0 + 0x70u;
        const uint32_t local = s0 + 0x30u;
        const Vec vf4 = lqc2(s1 + 0x00), vf5 = lqc2(s1 + 0x10), vf6 = lqc2(s1 + 0x20), vf7 = lqc2(s1 + 0x30);
        Vec acc = vu0::acc();
        Vec vf9 = vu0::reg(9);
        Vec vf8 = vu0::reg(8);
        for (uint32_t row = 0; row < 4; ++row)
        {
            vf8 = lqc2(local + 0x10u * row);
            acc = vu0::mula<XYZW>(acc, vf4, bc<vu0::x>(vf8));
            acc = vu0::madda<XYZW>(acc, vf5, bc<vu0::y>(vf8));
            acc = vu0::madda<XYZW>(acc, vf6, bc<vu0::z>(vf8));
            vf9 = vu0::madd<XYZW>(vf9, acc, vf7, bc<vu0::w>(vf8));
            sqc2(out + 0x10u * row, vf9);
        }
        vu0::set(4, vf4);
        vu0::set(5, vf5);
        vu0::set(6, vf6);
        vu0::set(7, vf7);
        vu0::set(8, vf8);
        vu0::set(9, vf9);
        vu0::setAcc(acc);
        const uint32_t child = field<uint32_t>(gptr<void>(s0), 0x20);
        if (child != 0u)
            Common_ConcatNodeMatrices(gptr<void>(child), gptr<float>(out));
        const uint32_t next = field<uint32_t>(gptr<void>(s0), 0x18);
        s0 = next;
        if (next == 0u)
            break;
    }
}

// orig zettai 0x00137c90, mugen-1 0x001387d0, mugen-2 0x001384b8, eigou-1 0x00138930, eigou-2 0x001394d0; cluster C00956
// Counts, for the named table (the table Common_FindNamedEntry-style searches use: kData_NamedTableEntries_7ea410), how many
// of the names kData_Str_2bcca1 (only tested), kData_Str_2dc810, kData_Str_2bcdfc, kData_Str_2bccc0 (needs a word above 0)
// and each 0x30-byte name of the list at kData_Ptr_2bcea0 are present and how many 1024-byte blocks their words take;
// skipped when bit 1 of kData_Word_2bcaa0 is set. Returns 1 when the resulting block total is not above kData_Word_2bca94.
uint32_t Common_NamedBlocksFit()
{
    uint32_t s7 = 0u;
    int32_t fp = 0;
    uint32_t flag = 0u; // the original's stack word at sp + 0xc
    if ((at<uint32_t>(kData_Word_2bcaa0) & 2u) == 0u)
    {
        flag = 1u;
        fp = 1;
        const int32_t r1 = findNamed(gptr<const char>(kData_Str_2bcca1));
        s7 = (r1 >= 0) ? 1u : 0u;
        const int32_t r2 = findNamed(gptr<const char>(kData_Str_2dc810));
        if (r2 >= 0)
        {
            s7 = s7 + 1u;
            fp = blocks(r2) + 1;
        }
        const int32_t r3 = findNamed(gptr<const char>(kData_Str_2bcdfc));
        if (r3 >= 0)
        {
            s7 = s7 + 1u;
            fp = static_cast<int32_t>(static_cast<uint32_t>(fp) + static_cast<uint32_t>(blocks(r3)));
        }
        const int32_t r4 = findNamed(gptr<const char>(kData_Str_2bccc0));
        if (r4 > 0)
        {
            s7 = s7 + 1u;
            fp = static_cast<int32_t>(static_cast<uint32_t>(fp) + static_cast<uint32_t>(blocks(r4)));
        }
        if (at<int8_t>(at<uint32_t>(kData_Ptr_2bcea0)) != 0)
        {
            uint32_t s6 = 0u;
            uint32_t s5 = 0u;
            for (;;)
            {
                const uint32_t name = at<uint32_t>(kData_Ptr_2bcea0) + s5;
                const int32_t r = findNamed(gptr<const char>(name));
                if (r >= 0)
                {
                    s7 = s7 + 1u;
                    fp = static_cast<int32_t>(static_cast<uint32_t>(fp) + static_cast<uint32_t>(blocks(r)));
                }
                s6 = s6 + 0x30u;
                const int8_t more = at<int8_t>(s6 + at<uint32_t>(kData_Ptr_2bcea0));
                s5 = s5 + 0x30u;
                if (more == 0)
                    break;
            }
        }
    }
    uint32_t a2 = (at<uint32_t>(kData_Word_2bce78) + 0x3ffu) >> 10;
    const uint32_t w7c = at<uint32_t>(kData_Word_2bce7c);
    uint32_t a0 = w7c + 4u;
    uint32_t v1 = at<uint32_t>(kData_Word_2bce60) + 0x3ffu;
    uint32_t t0 = at<uint32_t>(kData_Word_2bce74) + 0x3ffu;
    a2 = a2 * w7c;
    v1 = v1 >> 10;
    const uint32_t v0 = flag + at<uint32_t>(kData_Word_2bcaac);
    const uint32_t a3 = s7 + at<uint32_t>(kData_Word_2bcaa8);
    int32_t a1 = static_cast<int32_t>(1u - v0);
    a0 = a0 - a3;
    t0 = t0 >> 10;
    if (a1 < 0)
        a1 = 0;
    a0 = a0 + 1u;
    v1 = v1 + 2u;
    a1 = static_cast<int32_t>(static_cast<uint32_t>(a1) + 1u);
    v1 = v1 + t0;
    const uint32_t sign0 = a0 >> 31;
    v1 = v1 + a2;
    const uint32_t sign1 = static_cast<uint32_t>(a1) >> 31;
    a0 = a0 + sign0;
    a1 = static_cast<int32_t>(static_cast<uint32_t>(a1) + sign1);
    v1 = v1 - static_cast<uint32_t>(fp);
    const int32_t h0 = static_cast<int32_t>(a0) >> 1;
    const int32_t h1 = a1 >> 1;
    v1 = v1 + static_cast<uint32_t>(h0);
    const int32_t limit = at<int32_t>(kData_Word_2bca94);
    v1 = v1 + static_cast<uint32_t>(h1);
    return (limit < static_cast<int32_t>(v1)) ? 0u : 1u;
}
GA2_END_DISC_NS
