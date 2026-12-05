// The Axl library's pseudo-random generator (N1): a lagged generator with 521 words of state (an array of 0x20a words:
// a position counter, then 0x209 words), seeded from a 32-bit linear congruential sequence. Two forms: a generator in
// an object of the caller's (init and next), and the library's own global instance (next only; its state is part of the
// static state block).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;

    // The mixing pass shared by the three rounds of the seeding and by the refill of both generators:
    // 32 words xor the word 0x1e9 further on, then 489 words xor the word 32 back.
    void mixRound(gptr<uint32_t> st)
    {
        gptr<uint32_t> p = st + 1;
        for (int32_t i = 0x1f; i >= 0; --i)
        {
            *p = *p ^ p[0x1e9];
            p = p + 1;
        }
        p = st + 0x21;
        for (int32_t i = 0x1e8; i >= 0; --i)
        {
            *p = *p ^ p[-0x20];
            p = p + 1;
        }
    }
}

// orig zettai 0x00234c40, mugen-1 0x0024e6a0, mugen-2 0x002366f0, eigou-1 0x0025b3a0, eigou-2 0x0024f710; cluster 4813
// Seeds the generator at st (0x20a words) from a 32-bit seed.
void Rng_Init(gptr<uint32_t> st, uint32_t seed)
{
    uint32_t acc = 0;
    gptr<uint32_t> p = st + 1;
    for (int32_t w = 0; w < 0x11; ++w)
    {
        for (int32_t b = 0x1f; b >= 0; --b)
        {
            seed = seed * 0x5d588b65u + 1u;
            acc = (acc >> 1) | (seed & 0x80000000u);
        }
        *p = acc;
        p = p + 1;
    }
    p = st + 0x12;
    st[0x11] = (st[0x11] << 0x17) ^ (st[1] >> 9) ^ st[0x10];
    for (int32_t i = 0x1f7; i >= 0; --i)
    {
        *p = (p[-0x11] << 0x17) ^ (p[-0x10] >> 9) ^ p[-1];
        p = p + 1;
    }
    mixRound(st);
    mixRound(st);
    mixRound(st);
    st[0] = 0x208u;
}

// orig zettai 0x00234de8, mugen-1 0x0024e848, mugen-2 0x00236898, eigou-1 0x0025b548, eigou-2 0x0024f8b8; cluster 4814
// The next number of the generator at st: half of a state word (31 bits); the state is refilled after 0x208 numbers.
uint32_t Rng_Next(gptr<uint32_t> st)
{
    const uint32_t n = st[0];
    st[0] = n + 1u;
    if (0x208 < static_cast<int32_t>(n + 1u))
    {
        mixRound(st);
        st[0] = 0u;
    }
    return st[st[0] + 1u] >> 1;
}

// orig zettai 0x00234e78, mugen-1 0x0024e8d8, mugen-2 0x00236928, eigou-1 0x0025b5d8, eigou-2 0x0024f948; cluster 4815
// The next number of the library's own generator (state at +0x1da0 of the static state block): a whole state word.
uint32_t Rng_NextGlobal()
{
    const gptr<uint32_t> st(kData_AxlBss + 0x1da0u);
    st[0] = st[0] + 1u;
    if (0x208 < static_cast<int32_t>(st[0]))
    {
        mixRound(st);
        st[0] = 0u;
    }
    return st[st[0] + 1u];
}
GA2_END_DISC_NS
