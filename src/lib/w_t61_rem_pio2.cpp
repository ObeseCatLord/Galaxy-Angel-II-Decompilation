// t61: the double precision large-argument reducer of the program's math library (newlib / fdlibm k_rem_pio2.c,
// __kernel_rem_pio2; mugen-1, eigou-1 and eigou-2 only). Doubles travel as 64 bit integers (soft float): every operation
// goes through the libgcc routines in the order of the listing, the conversions through Libgcc_floatsidf / Libgcc_dptoli.
// The original keeps its working arrays (iq, f, fq, q) in its own stack frame and nothing else reads them, so they are
// host arrays here (sized with slack: the original has 20 entries each and no bounds check either); the constant
// tables init_jk and PIo2 are read from guest memory.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t61.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    constexpr uint64_t kTwoM24 = 0x3e70000000000000ull; // 2^-24 (twon24; the listing builds it from 0xF9C0 << 46)
    constexpr uint64_t kTwo24 = 0x4170000000000000ull;  // 2^24 (0x82E0 << 47)
    constexpr uint64_t kEighth = 0x3fc0000000000000ull; // 0.125 (0xFF00 << 46)
    constexpr uint64_t kEight = 0x4020000000000000ull;  // 8.0 (0x8040 << 47)
    constexpr uint64_t kOne = 0x3ff0000000000000ull;    // 1.0 (0xFFC0 << 46)
    constexpr uint64_t kHalf = 0x3fe0000000000000ull;   // 0.5 (0xFF80 << 46)
    constexpr uint64_t kZero = 0ull;

    // (double)v: the argument register holds the sign-extended word
    uint64_t toDouble(int32_t v) { return Libgcc_floatsidf(static_cast<uint64_t>(static_cast<int64_t>(v))); }

    // fw + x[0..jx] * f[jx+i ..] summed in the listing's order: add(fw, mul(x[j], f[jx + i - j]))
    uint64_t dotXF(gptr<uint64_t> x, const uint64_t *f, int32_t jx, int32_t i)
    {
        uint64_t fw = kZero;
        for (int32_t j = 0; j <= jx; ++j)
            fw = Libgcc_adddf3(fw, Libgcc_muldf3(x[j], f[jx + i - j]));
        return fw;
    }
}

// orig mugen-1 0x00279458, eigou-1 0x002861d8, eigou-2 0x0027a4c8; cluster C05495
// __kernel_rem_pio2 (SDK symbol database match: __kernel_rem_pio2; fdlibm k_rem_pio2.c): reduces the argument given as nx
// 24-bit chunks x[0..nx-1] with the exponent e0 of x[0] modulo pi/2 using the table ipio2 of 2/pi in 24-bit chunks; the
// result is y[0] (prec 0), y[0..1] (prec 1 and 2) or y[0..2] (prec 3), a larger or negative prec writes nothing; the
// return value is n & 7. init_jk[prec] terms of PIo2 and ipio2 are used. The original's own stack words: jx = nx - 1,
// jv = (e0 - 3) / 24 clamped at 0, q0 = e0 - 24 * (jv + 1), n, ih (the sign/half flag of the remainder), jz (the number of
// 24-bit terms kept, grown when the leading terms cancel). Shift counts are used modulo 32 as srav/sllv do.
int32_t Libc_kernel_rem_pio2(gptr<uint64_t> x, gptr<uint64_t> y, int32_t e0, int32_t nx, int32_t prec, gptr<int32_t> ipio2)
{
    // The original's own frame: Libgcc_dptoli builds its frame below the live sp, as under the original's frame.
    ::ga2::GuestFrame frame(0x2C0u);

    // UNVERIFIED: iq is addressed below its first element by the "no. of terms needed" scan when all of iq[0..jk-1] are zero
    // (the original then reads the stack below its frame, whatever is there); the slack below is non zero so that the scan
    // ends. No test (and no caller: x[0] is a non zero chunk) reaches it.
    int32_t iqStore[48];
    for (int32_t &v : iqStore)
        v = 1;
    int32_t *const iq = iqStore + 8;
    for (int32_t i = 0; i < 40; ++i)
        iq[i] = 0;
    uint64_t f[40] = {};
    uint64_t fq[40] = {};
    uint64_t q[40] = {};

    const int32_t jk = at<int32_t>(kData_Tbl_InitJkDouble + (static_cast<uint32_t>(prec) << 2));
    const int32_t jx = nx - 1;
    int32_t jv = (e0 - 3) / 24;
    if (jv < 0)
        jv = 0;
    int32_t q0 = e0 - 24 * (jv + 1);

    // f[0..jx+jk]: ipio2[jv-jx ..], zero below the table
    const int32_t m = jx + jk;
    if (m >= 0)
    {
        int32_t j = jv - jx;
        for (int32_t i = 0; i <= m; ++i, ++j)
            f[i] = (j < 0) ? kZero : toDouble(ipio2[j]);
    }

    // q[0..jk]
    if (jk >= 0)
    {
        for (int32_t i = 0;;)
        {
            q[i] = dotXF(x, f, jx, i);
            ++i;
            if (jk < i)
                break;
        }
    }

    int32_t jz = jk;
    int32_t n = 0;
    int32_t ih = 0;
    uint64_t z = kZero;
    for (;;) // recompute
    {
        // distill q[] into iq[] reversingly
        z = q[jz];
        if (jz > 0)
        {
            int32_t i = 0;
            for (int32_t j = jz; j > 0; --j, ++i)
            {
                const uint64_t fw = toDouble(Libgcc_dptoli(Libgcc_muldf3(z, kTwoM24)));
                iq[i] = Libgcc_dptoli(Libgcc_subdf3(z, Libgcc_muldf3(fw, kTwo24)));
                z = Libgcc_adddf3(q[j - 1], fw);
            }
        }

        // compute n
        z = Libc_scalbn_C05503(z, static_cast<int64_t>(q0));
        z = Libgcc_subdf3(z, Libgcc_muldf3(Libc_floor(Libgcc_muldf3(z, kEighth)), kEight)); // trim off integer >= 8
        n = Libgcc_dptoli(z);
        z = Libgcc_subdf3(z, toDouble(n));
        if (q0 > 0) // need iq[jz-1] to determine n
        {
            const uint32_t s = static_cast<uint32_t>(24 - q0) & 31u;
            const int32_t i = iq[jz - 1] >> s;
            n += i;
            iq[jz - 1] = iq[jz - 1] - static_cast<int32_t>(static_cast<uint32_t>(i) << s);
            ih = iq[jz - 1] >> (static_cast<uint32_t>(23 - q0) & 31u);
        }
        else if (q0 == 0)
            ih = iq[jz - 1] >> 23;
        else
            ih = (Libgcc_cmpdf2(z, kHalf) < 0) ? 0 : 2;

        if (ih > 0) // q > 0.5
        {
            n += 1;
            int32_t carry = 0;
            for (int32_t i = 0; i < jz; ++i) // compute 1-q
            {
                const int32_t j = iq[i];
                if (carry == 0)
                {
                    if (j != 0)
                    {
                        carry = 1;
                        iq[i] = 0x1000000 - j;
                    }
                }
                else
                    iq[i] = 0xffffff - j;
            }
            if (q0 > 0) // rare case: chance is 1 in 12
            {
                if (q0 == 1)
                    iq[jz - 1] &= 0x7fffff;
                else if (q0 == 2)
                    iq[jz - 1] &= 0x3fffff;
            }
            if (ih == 2)
            {
                z = Libgcc_subdf3(kOne, z);
                if (carry != 0)
                    z = Libgcc_subdf3(z, Libc_scalbn_C05503(kOne, static_cast<int64_t>(q0)));
            }
        }

        // check if recomputation is needed
        if (Libgcc_cmpdf2(z, kZero) == 0)
        {
            int32_t j = 0;
            for (int32_t i = jz - 1; i >= jk; --i)
                j |= iq[i];
            if (j == 0) // need recomputation
            {
                int32_t k = 1; // k = no. of terms needed
                while (iq[jk - k] == 0)
                    ++k;
                for (int32_t i = jz + 1; i <= jz + k; ++i) // add q[jz+1] to q[jz+k]
                {
                    f[jx + i] = toDouble(ipio2[jv + i]);
                    q[i] = dotXF(x, f, jx, i);
                }
                jz += k;
                continue;
            }
        }
        break;
    }

    // chop off zero terms
    if (Libgcc_cmpdf2(z, kZero) == 0)
    {
        jz -= 1;
        q0 -= 24;
        while (iq[jz] == 0)
        {
            jz--;
            q0 -= 24;
        }
    }
    else // break z into 24-bit if necessary
    {
        z = Libc_scalbn_C05503(z, static_cast<int64_t>(-q0));
        if (Libgcc_cmpdf2(z, kTwo24) >= 0)
        {
            q0 += 24;
            const uint64_t fw = toDouble(Libgcc_dptoli(Libgcc_muldf3(z, kTwoM24)));
            iq[jz] = Libgcc_dptoli(Libgcc_subdf3(z, Libgcc_muldf3(fw, kTwo24)));
            jz += 1;
            iq[jz] = Libgcc_dptoli(fw);
        }
        else
            iq[jz] = Libgcc_dptoli(z);
    }

    // convert integer "bit" chunk to floating-point value
    uint64_t fw = Libc_scalbn_C05503(kOne, static_cast<int64_t>(q0));
    for (int32_t i = jz; i >= 0; --i)
    {
        q[i] = Libgcc_muldf3(fw, toDouble(iq[i]));
        fw = Libgcc_muldf3(fw, kTwoM24);
    }

    // compute PIo2[0,...,jp]*q[jz,...,0]
    for (int32_t i = jz; i >= 0; --i)
    {
        fw = kZero;
        if (jk >= 0 && jz - i >= 0)
        {
            int32_t k = 0;
            do
            {
                fw = Libgcc_adddf3(fw, Libgcc_muldf3(at<uint64_t>(kData_Tbl_PIo2Double + 8u * static_cast<uint32_t>(k)), q[i + k]));
                ++k;
            } while (!(jk < k) && !(jz - i < k));
        }
        fq[jz - i] = fw;
    }

    // compress fq[] into y[]
    if (prec >= 3)
    {
        if (prec == 3) // painful
        {
            for (int32_t i = jz; i > 0; --i)
            {
                fw = Libgcc_adddf3(fq[i - 1], fq[i]);
                fq[i] = Libgcc_adddf3(fq[i], Libgcc_subdf3(fq[i - 1], fw));
                fq[i - 1] = fw;
            }
            for (int32_t i = jz; i > 1; --i)
            {
                fw = Libgcc_adddf3(fq[i - 1], fq[i]);
                fq[i] = Libgcc_adddf3(fq[i], Libgcc_subdf3(fq[i - 1], fw));
                fq[i - 1] = fw;
            }
            fw = kZero;
            for (int32_t i = jz; i >= 2; --i)
                fw = Libgcc_adddf3(fw, fq[i]);
            if (ih == 0)
            {
                y[2] = fw;
                y[0] = fq[0];
                y[1] = fq[1];
            }
            else
            {
                y[0] = Libgcc_subdf3(kZero, fq[0]);
                y[1] = Libgcc_subdf3(kZero, fq[1]);
                y[2] = Libgcc_subdf3(kZero, fw);
            }
        }
    }
    else if (prec > 0) // prec 1 and 2
    {
        fw = kZero;
        for (int32_t i = jz; i >= 0; --i)
            fw = Libgcc_adddf3(fw, fq[i]);
        y[0] = fw;
        if (ih != 0)
            y[0] = Libgcc_subdf3(kZero, fw);
        const uint64_t fw1 = Libgcc_subdf3(fq[0], fw);
        fw = fw1;
        for (int32_t i = 1; i <= jz; ++i)
            fw = Libgcc_adddf3(fw, fq[i]);
        y[1] = fw;
        if (ih != 0)
            y[1] = Libgcc_subdf3(kZero, fw);
    }
    else if (prec == 0)
    {
        fw = kZero;
        for (int32_t i = jz; i >= 0; --i)
            fw = Libgcc_adddf3(fw, fq[i]);
        y[0] = fw;
        if (ih != 0)
            y[0] = Libgcc_subdf3(kZero, fw);
    }
    return n & 7;
}
#endif
GA2_END_DISC_NS
