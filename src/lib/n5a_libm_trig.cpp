// The argument reduction and the three trigonometric functions of the program's math library (N5, group a): newlib's
// k_rem_pio2f.c (__kernel_rem_pio2f), e_rem_pio2f.c (__ieee754_rem_pio2f) and s_sinf.c / s_cosf.c / s_tanf.c (fdlibm
// float versions). Constants are written as the bit patterns the original loads. The original keeps its working arrays
// (iq, f, fq, q, the tx triple, the y pair of sinf/cosf/tanf) in its own stack frame; nothing else reads them, so they
// are host arrays here. The functions that sinf/cosf/tanf/rem_pio2f call are called by name, except that the reduction
// helpers work on host arrays through a shared template (the same code as the exported guest-pointer entry points).
#include "ga2gen.h"

#include "ga2/bits.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/field.h"
#include "ga2/fpu.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::bitsOfFloat;
    using ::ga2::cvtWS;
    using ::ga2::floatFromBits;
    using ::ga2::gptr;

    constexpr float F(uint32_t bits) { return std::bit_cast<float>(bits); }

    constexpr float kTwoN8 = F(0x3b800000u); // 2^-8
    constexpr float kTwo8 = F(0x43800000u);  // 2^8

    float piO2(int32_t k) { return at<float>(kData_PIo2 + 4u * static_cast<uint32_t>(k)); }

    // __kernel_rem_pio2f: x[0..nx-1] the 24-bit chunks of the scaled argument, e0 the exponent of x[0], prec the
    // precision code (0..3; init_jk[prec] terms), ipio2 the table of 2/pi in 8-bit chunks. y gets the reduced argument
    // (1 value for prec 0, 2 for prec 1 and 2, 3 for prec 3). Returns n & 7. XP, YP and IP are host or guest pointers.
    template <class XP, class YP, class IP>
    int32_t kernelRemPio2f(XP x, YP y, int32_t e0, int32_t nx, int32_t prec, IP ipio2)
    {
        int32_t iq[32] = {};
        float f[32] = {};
        float fq[32] = {};
        float q[32] = {};

        const int32_t jk = at<int32_t>(kData_InitJk + 4u * static_cast<uint32_t>(prec)); // init_jk[prec]
        const int32_t jp = jk;
        const int32_t jx = nx - 1;
        int32_t jv = e0 - 3;
        if (jv < 0)
            jv = e0 + 4; // (e0 - 3) / 8 rounded toward zero: the original adds 7 to a negative numerator
        jv >>= 3;
        if (jv < 0)
            jv = 0;
        int32_t q0 = (e0 - static_cast<int32_t>(static_cast<uint32_t>(jv) << 3)) - 8; // e0 - 8 * (jv + 1)

        // f[0..jx+jk] = ipio2[jv-jx ..], zero below the table
        {
            const int32_t m = jx + jk;
            if (m >= 0)
            {
                int32_t j = jv - jx;
                for (int32_t i = 0; i <= m; ++i, ++j)
                    f[i] = (j < 0) ? 0.0f : static_cast<float>(ipio2[j]);
            }
        }
        // q[0..jk]
        if (jk >= 0)
        {
            for (int32_t i = 0; i <= jk; ++i)
            {
                float fw = 0.0f;
                for (int32_t j = 0; j <= jx; ++j)
                    fw = fw + x[j] * f[jx + i - j];
                q[i] = fw;
            }
        }

        int32_t jz = jk;
        float z;
        int32_t n;
        int32_t ih;
        for (;;) // "recompute"
        {
            // distill q[] into iq[] reversingly
            z = q[jz];
            {
                int32_t i = 0;
                for (int32_t j = jz; j > 0; ++i, --j)
                {
                    const float fw = static_cast<float>(cvtWS(z * kTwoN8));
                    iq[i] = cvtWS(z - fw * kTwo8);
                    z = q[j - 1] + fw;
                }
            }
            // compute n
            z = Libc_scalbnf(z, q0);
            z = z - Libc_floorf(z * F(0x3e000000u)) * F(0x41000000u); // trim off integer >= 8
            n = cvtWS(z);
            z = z - static_cast<float>(n);
            ih = 0;
            if (q0 > 0)
            {
                // need iq[jz-1] to determine n
                const int32_t sh = (8 - q0) & 31;
                const int32_t v = iq[jz - 1];
                const int32_t i = v >> sh;
                n = n + i;
                const int32_t nv = v - static_cast<int32_t>(static_cast<uint32_t>(i) << sh);
                iq[jz - 1] = nv;
                ih = nv >> ((7 - q0) & 31);
            }
            else if (q0 == 0)
                ih = iq[jz - 1] >> 8;
            else if (F(0x3f000000u) <= z) // 0.5
                ih = 2;

            int32_t carry = 0;
            if (ih > 0)
            {
                // q > 0.5
                n = n + 1;
                for (int32_t i = 0; i < jz; ++i)
                {
                    const int32_t j = iq[i];
                    if (carry == 0)
                    {
                        if (j != 0)
                        {
                            carry = 1;
                            iq[i] = 0x100 - j;
                        }
                    }
                    else
                        iq[i] = 0xff - j;
                }
                if (q0 > 0)
                {
                    if (q0 == 1)
                        iq[jz - 1] = iq[jz - 1] & 0x7f;
                    else if (q0 == 2)
                        iq[jz - 1] = iq[jz - 1] & 0x3f;
                }
                if (ih == 2)
                {
                    z = 1.0f - z;
                    if (carry != 0)
                        z = z - Libc_scalbnf(1.0f, q0);
                }
            }

            // check if recomputation is needed
            if (z == 0.0f)
            {
                int32_t j = 0;
                for (int32_t i = jz - 1; !(i < jk); --i)
                    j |= iq[i];
                if (j == 0)
                {
                    // UNVERIFIED: the recomputation path is taken for about one argument in 2^20; no test of the program saw it
                    // need recomputation: k = number of terms needed
                    int32_t k = 1;
                    while (iq[jk - k] == 0)
                        ++k;
                    for (int32_t i = jz + 1; i <= jz + k; ++i)
                    {
                        f[jx + i] = static_cast<float>(ipio2[jv + i]);
                        float fw = 0.0f;
                        for (int32_t jj = 0; jj <= jx; ++jj)
                            fw = fw + x[jj] * f[jx + i - jj];
                        q[i] = fw;
                    }
                    jz = jz + k;
                    continue;
                }
            }
            break;
        }

        // chop off zero terms, or break z into 8-bit pieces
        if (z == 0.0f)
        {
            // UNVERIFIED: chopping zero terms needs z == 0 after the reduction (a whole number of quarter turns)
            jz = jz - 1;
            q0 = q0 - 8;
            while (iq[jz] == 0)
            {
                jz = jz - 1;
                q0 = q0 - 8;
            }
        }
        else
        {
            z = Libc_scalbnf(z, -q0);
            if (kTwo8 <= z)
            {
                const float fw = static_cast<float>(cvtWS(z * kTwoN8));
                iq[jz] = cvtWS(z - fw * kTwo8);
                jz = jz + 1;
                q0 = q0 + 8;
                iq[jz] = cvtWS(fw);
            }
            else
                iq[jz] = cvtWS(z);
        }

        // convert integer "bit" chunk to floating-point value
        {
            float zz = Libc_scalbnf(1.0f, q0);
            for (int32_t i = jz; i >= 0; --i)
            {
                q[i] = zz * static_cast<float>(iq[i]);
                zz = zz * kTwoN8;
            }
        }

        // compute PIo2[0..jp] * q[jz..0]
        for (int32_t i = jz; i >= 0; --i)
        {
            float fw = 0.0f;
            for (int32_t k = 0; k <= jp && k <= jz - i; ++k)
                fw = fw + piO2(k) * q[i + k];
            fq[jz - i] = fw;
        }

        // compress fq[] into y[]
        if (prec == 0)
        {
            float fw = 0.0f;
            for (int32_t i = jz; i >= 0; --i)
                fw = fw + fq[i];
            y[0] = (ih == 0) ? fw : -fw;
        }
        else if (prec == 1 || prec == 2)
        {
            float fw = 0.0f;
            for (int32_t i = jz; i >= 0; --i)
                fw = fw + fq[i];
            y[0] = (ih == 0) ? fw : -fw;
            fw = fq[0] - fw;
            for (int32_t i = 1; i <= jz; ++i)
                fw = fw + fq[i];
            y[1] = (ih == 0) ? fw : -fw;
        }
        else if (prec == 3)
        {
            // UNVERIFIED: the game calls the kernel with prec 2 only (from __ieee754_rem_pio2f)
            for (int32_t i = jz; i > 0; --i)
            {
                const float fw = fq[i - 1] + fq[i];
                fq[i] = fq[i] + (fq[i - 1] - fw);
                fq[i - 1] = fw;
            }
            for (int32_t i = jz; i > 1; --i)
            {
                const float fw = fq[i - 1] + fq[i];
                fq[i] = fq[i] + (fq[i - 1] - fw);
                fq[i - 1] = fw;
            }
            float fw = 0.0f;
            for (int32_t i = jz; i >= 2; --i)
                fw = fw + fq[i];
            if (ih == 0)
            {
                y[2] = fw;
                y[0] = fq[0];
                y[1] = fq[1];
            }
            else
            {
                y[2] = -fw;
                y[0] = -fq[0];
                y[1] = -fq[1];
            }
        }
        return n & 7;
    }

    // __ieee754_rem_pio2f on a host y pair: returns n with x = n * pi/2 + y[0] + y[1].
    int32_t remPio2f(float x, float *y)
    {
        const int32_t hx = static_cast<int32_t>(bitsOfFloat(x));
        const int32_t ix = hx & 0x7fffffff;
        if (!(0x3f490fd8 < ix))
        {
            // |x| ~<= pi/4: no reduction
            y[0] = x;
            y[1] = 0.0f;
            return 0;
        }
        if (ix < 0x4016cbe4)
        {
            // |x| < 3pi/4: n = +-1
            if (hx > 0)
            {
                float z = x - F(0x3fc90f80u); // pio2_1
                float tail;
                float y0;
                if ((ix & static_cast<int32_t>(0xfffffff0u)) == 0x3fc90fd0)
                {
                    // near pi/2: three constants
                    tail = F(0x2e85a308u); // pio2_2t
                    z = z - F(0x373543ffu); // pio2_2
                    y0 = z - tail;
                }
                else
                {
                    tail = F(0x37354442u); // pio2_1t
                    y0 = z - tail;
                }
                y[0] = y0;
                y[1] = (z - y0) - tail;
                return 1;
            }
            float z = x + F(0x3fc90f80u);
            float tail;
            float y0;
            if ((ix & static_cast<int32_t>(0xfffffff0u)) == 0x3fc90fd0)
            {
                tail = F(0x2e85a308u);
                z = z + F(0x373543ffu);
                y0 = z + tail;
            }
            else
            {
                tail = F(0x37354442u);
                y0 = z + tail;
            }
            y[0] = y0;
            y[1] = (z - y0) + tail;
            return -1;
        }
        if (!(0x43490f80 < ix))
        {
            // |x| ~<= 2^7 * (pi/2): medium size
            const float t = Libc_fabsf(x);
            float fn0 = t * F(0x3f22f984u); // invpio2
            fn0 = fn0 + F(0x3f000000u);
            const int32_t n = cvtWS(fn0);
            const float fn = static_cast<float>(n);
            float r = t - fn * F(0x3fc90f80u); // pio2_1
            float w = fn * F(0x37354442u);     // pio2_1t: first round, good to 40 bit
            float y0;
            bool quick = false;
            if (n < 0x20)
            {
                const int32_t tab = at<int32_t>(kData_Npio2Hw + 4u * static_cast<uint32_t>(n - 1)); // npio2_hw[n-1]
                if ((ix & static_cast<int32_t>(0xffffff00u)) != tab)
                    quick = true;
            }
            if (quick)
                y0 = r - w; // quick check: no cancellation
            else
            {
                const int32_t j = ix >> 23;
                y0 = r - w;
                int32_t i = j - static_cast<int32_t>((bitsOfFloat(y0) >> 23) & 0xff);
                if (!(i < 9))
                {
                    // second iteration needed, good to 57 bits
                    const float t2 = r;
                    w = fn * F(0x373543ffu); // pio2_2
                    r = t2 - w;
                    w = fn * F(0x2e85a308u) - ((t2 - r) - w); // pio2_2t
                    y0 = r - w;
                    i = j - static_cast<int32_t>((bitsOfFloat(y0) >> 23) & 0xff);
                    if (!(i < 0x1a))
                    {
                        // third iteration, 74 bits
                        const float t3 = r;
                        w = fn * F(0x2e85a300u); // pio2_3
                        r = t3 - w;
                        w = fn * F(0x248d3131u) - ((t3 - r) - w); // pio2_3t
                        y0 = r - w;
                    }
                }
            }
            const float y1 = (r - y0) - w;
            if (hx >= 0)
            {
                y[0] = y0;
                y[1] = y1;
                return n;
            }
            y[0] = -y0;
            y[1] = -y1;
            return -n;
        }

        // all other (large) arguments: scale x to [2^7, 2^8) and split it into three 24-bit chunks
        const int32_t e0 = (ix >> 23) - 0x86;
        float z = floatFromBits(static_cast<uint32_t>(ix) - (static_cast<uint32_t>(e0) << 23));
        float txbuf[8] = {1.0f, 1.0f, 1.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f};
        float *tx = txbuf + 4; // tx[-4..-1] read by the original only if tx[0] were zero (never: z >= 2^7); UNVERIFIED
        for (int32_t i = 0; i < 2; ++i)
        {
            tx[i] = static_cast<float>(cvtWS(z));
            z = (z - tx[i]) * kTwo8;
        }
        tx[2] = z;
        int32_t nx = 3;
        if (tx[2] == 0.0f)
        {
            int32_t idx = 2;
            float v;
            do
            {
                --idx;
                v = tx[idx];
                --nx;
            } while (v == 0.0f);
        }
        const int32_t n = kernelRemPio2f(tx, y, e0, nx, 2, gptr<int32_t>(kData_TwoOverPi));
        if (hx >= 0)
            return n;
        const float y0 = y[0];
        const float y1 = y[1];
        y[0] = -y0;
        y[1] = -y1;
        return -n;
    }
}

// orig zettai 0x0025ec48, mugen-1 0x0027a330, mugen-2 0x002606f8, eigou-1 0x002870b0, eigou-2 0x0027b3a0; cluster 5498
// __kernel_rem_pio2f (SDK symbol database match): fdlibm's argument reduction of a large x given as nx 24-bit chunks
// x[0..nx-1] with exponent e0; y receives the reduced argument (two floats for prec 1 and 2), ipio2 is the table of 2/pi
// in 8-bit chunks; returns n & 7 (v0 is set by every path, also for a prec the switch does not handle).
int32_t Libc_kernel_rem_pio2f(gptr<float> x, gptr<float> y, int32_t e0, int32_t nx, int32_t prec, gptr<int32_t> ipio2)
{
    return kernelRemPio2f(x, y, e0, nx, prec, ipio2);
}

// orig zettai 0x0025e678, mugen-1 0x00278d00, mugen-2 0x00260128, eigou-1 0x00285a80, eigou-2 0x00279d70; cluster 5492
// __ieee754_rem_pio2f (SDK symbol database match): reduces x to y[0] + y[1] in [-pi/4, pi/4] and returns the quadrant
// count n (negative for a negative x). |x| <= pi/4: y = (x, 0), 0; |x| < 3pi/4: n = +-1 with one or two correction
// constants; |x| <= 2^7 pi/2: n from x * 2/pi, up to three rounds of subtraction; larger: the kernel on three chunks.
int32_t Libc_ieee754_rem_pio2f(float x, gptr<float> y)
{
    float h[2];
    const int32_t n = remPio2f(x, h);
    y[0] = h[0];
    y[1] = h[1];
    return n;
}

// orig zettai 0x0025d6e8, mugen-1 0x00277548, mugen-2 0x0025f198, eigou-1 0x002842c8, eigou-2 0x002785b8; cluster 5481
// sinf (SDK symbol database match: sinf): |x| <= pi/4 -> kernel sine; else reduce and pick sin/cos/-sin/-cos by n & 3.
float Libc_sinf(float x)
{
    const int32_t ix = static_cast<int32_t>(bitsOfFloat(x) & 0x7fffffffu);
    if (!(0x3f490fd8 < ix))
        return Libc_kernel_sinf(x, 0.0f, 0);
    float y[2];
    const int32_t n = remPio2f(x, y);
    switch (n & 3)
    {
    case 0:
        return Libc_kernel_sinf(y[0], y[1], 1);
    case 1:
        return Libc_kernel_cosf(y[0], y[1]);
    case 2:
        return -Libc_kernel_sinf(y[0], y[1], 1);
    default:
        return -Libc_kernel_cosf(y[0], y[1]);
    }
}

// orig zettai 0x0025d558, mugen-1 0x002773b8, mugen-2 0x0025f008, eigou-1 0x00284138, eigou-2 0x00278428; cluster 5478
// cosf (SDK symbol database match: cosf): |x| <= pi/4 -> kernel cosine; else reduce and pick cos/-sin/-cos/sin by n & 3.
float Libc_cosf(float x)
{
    const int32_t ix = static_cast<int32_t>(bitsOfFloat(x) & 0x7fffffffu);
    if (!(0x3f490fd8 < ix))
        return Libc_kernel_cosf(x, 0.0f);
    float y[2];
    const int32_t n = remPio2f(x, y);
    switch (n & 3)
    {
    case 0:
        return Libc_kernel_cosf(y[0], y[1]);
    case 1:
        return -Libc_kernel_sinf(y[0], y[1], 1);
    case 2:
        return -Libc_kernel_cosf(y[0], y[1]);
    default:
        return Libc_kernel_sinf(y[0], y[1], 1);
    }
}

// orig zettai 0x0025d7d0, mugen-1 0x00277630, mugen-2 0x0025f280, eigou-1 0x002843b0, eigou-2 0x002786a0; cluster 5482
// tanf (SDK symbol database match: tanf): |x| <= 0x3f490fda (just above pi/4) -> kernel tangent (iy = 1); else reduce and
// call the kernel with iy = 1 - 2 * (n & 1) (tan for even n, -1/tan for odd n).
float Libc_tanf(float x)
{
    const int32_t ix = static_cast<int32_t>(bitsOfFloat(x) & 0x7fffffffu);
    if (!(0x3f490fda < ix))
        return Libc_kernel_tanf(x, 0.0f, 1);
    float y[2];
    const int32_t n = remPio2f(x, y);
    return Libc_kernel_tanf(y[0], y[1], 1 - ((n & 1) << 1));
}
GA2_END_DISC_NS
