// t154: __ieee754_powf (C05491) bit for bit against a model written after fdlibm's e_powf.c (newlib form) with the
// listing's constants, the special values of the listing, and a closeness check against the host pow.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t154.h"
#include "ga2/fpu.h"
#include "w_t115_support.h"

#include <cmath>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;

    namespace
    {
        float F(uint32_t b) { return floatOf(b); }
        float SET(float f, uint32_t mask) { return F(floatBitsOf(f) & mask); }
        const float kBp[2] = {1.0f, 1.5f};
        const uint32_t kDpH[2] = {0u, 0x3F15C000u}, kDpL[2] = {0u, 0x35D1CFDCu};
        constexpr uint32_t kHuge = 0x7149F2CAu;

        float scalbModel(float v, int n) { return Libc_scalbnf(v, n); }

        float powModel(float x, float y)
        {
            const int32_t hx = static_cast<int32_t>(floatBitsOf(x)), hy = static_cast<int32_t>(floatBitsOf(y));
            const int32_t ix = hx & 0x7fffffff, iy = hy & 0x7fffffff;
            if (iy < 0x00800000)
                return 1.0f;
            int yisint = 0;
            if (hx < 0)
            {
                if (iy >= 0x4b800000)
                    yisint = 2;
                else if (iy >= 0x3f800000)
                {
                    const int k = (iy >> 23) - 0x7f;
                    const int32_t j = iy >> (23 - k);
                    if ((j << (23 - k)) == iy)
                        yisint = 2 - (j & 1);
                }
            }
            if (iy == 0x3f800000)
                return hy < 0 ? ::ga2::fdivS(1.0f, x) : x;
            if (hy == 0x40000000)
                return x * x;
            if (hy == 0x3f000000 && hx >= 0)
                return Libc_sqrtf(x);
            float z = std::fabs(x);
            if (ix < 0x00800000 || ix == 0x3f800000)
            {
                if (hy < 0)
                    z = ::ga2::fdivS(1.0f, z);
                if (hx < 0)
                {
                    if (((ix - 0x3f800000) | yisint) == 0)
                        z = ::ga2::fdivS(z - z, z - z);
                    else if (yisint == 1)
                        z = -z;
                }
                return z;
            }
            const int32_t sign = hx < 0 ? 0 : 1; // fdlibm's (hx>>31)+1
            if ((sign | yisint) == 0)
                return ::ga2::fdivS(x - x, x - x);
            float t1, t2;
            if (iy > 0x4d000000)
            {
                if (ix < 0x3f7ffff8)
                    return hy < 0 ? F(kHuge) : 0.0f;
                if (ix > 0x3f800007)
                    return hy > 0 ? F(kHuge) : 0.0f;
                const float t = x - 1.0f;
                const float w = (t * t) * (0.5f - t * (F(0x3eaaaaaa) - t * 0.25f));
                const float u = F(0x3fb8aa00) * t;
                const float v = t * F(0x36eca56f) - w * F(0x3fb8aa3a);
                t1 = SET(u + v, 0xfffff000u);
                t2 = v - (t1 - u);
            }
            else
            {
                int32_t n = (ix >> 23) - 0x7f;
                const int32_t j = ix & 0x007fffff;
                int32_t i = j | 0x3f800000;
                int k = 0;
                if (j > 0x1cc471)
                {
                    if (j <= 0x5db3d6)
                        k = 1;
                    else
                    {
                        n += 1;
                        i -= 0x00800000;
                    }
                }
                const float ax = F(static_cast<uint32_t>(i));
                const float u = ax - kBp[k];
                const float v = ::ga2::fdivS(1.0f, ax + kBp[k]);
                const float s = u * v;
                const float s_h = SET(s, 0xfffff000u);
                const float t_h0 = F(static_cast<uint32_t>(((i >> 1) | 0x20000000) + 0x00040000 + (k << 21)));
                const float t_l0 = ax - (t_h0 - kBp[k]);
                const float s_l = v * ((u - s_h * t_h0) - s_h * t_l0);
                float s2 = s * s;
                const uint32_t L[6] = {0x3f199999, 0x3edb6db7, 0x3eaaaaab, 0x3e8ba304, 0x3e6c3254, 0x3e53f142};
                float p = F(L[5]);
                for (int m = 4; m >= 0; --m)
                    p = s2 * p + F(L[m]);
                float r = (s2 * s2) * p;
                r += s_l * (s_h + s);
                s2 = s_h * s_h;
                const float t_h = SET((s2 + 3.0f) + r, 0xfffff000u);
                const float t_l = r - ((t_h - 3.0f) - s2);
                const float uu = s_h * t_h;
                const float vv = s_l * t_h + t_l * s;
                const float p_h = SET(uu + vv, 0xfffff000u);
                const float p_l = vv - (p_h - uu);
                const float z_h = F(0x3f763800) * p_h;
                const float z_l = F(0x369dc39f) * p_h + p_l * F(0x3f76384e) + F(kDpL[k]);
                const float t = static_cast<float>(n);
                t1 = SET(((z_h + z_l) + F(kDpH[k])) + t, 0xfffff000u);
                t2 = z_l - (((t1 - t) - F(kDpH[k])) - z_h);
            }
            const float sn = (sign | (yisint - 1)) == 0 ? -1.0f : 1.0f;
            const float y1 = SET(y, 0xfffff000u);
            const float p_l = (y - y1) * t1 + y * t2;
            float p_h = y1 * t1;
            float value = p_l + p_h;
            const int32_t jz = static_cast<int32_t>(floatBitsOf(value));
            const float over = (sn * F(0x7149f2c9)) * F(0x7149f2c9), under = (sn * F(0x0da2425f)) * F(0x0da2425f);
            if (jz > 0x43010000 || (jz == 0x43010000 && value - p_h < p_l + F(0x3338aa3b)))
                return over;
            if (jz <= 0 && ((jz & 0x7fffffff) > 0x42fc0000 || ((jz & 0x7fffffff) == 0x42fc0000 && p_l <= value - p_h)))
                return under;
            const int32_t i = jz & 0x7fffffff;
            int32_t n = 0;
            if (i > 0x3f000000)
            {
                const int32_t whole = jz + (0x00800000 >> ((i >> 23) - 0x7e));
                const int k = ((whole & 0x7fffffff) >> 23) - 0x7f;
                const float t = F(static_cast<uint32_t>(whole & ~(0x007fffff >> k)));
                n = ((whole & 0x007fffff) | 0x00800000) >> (23 - k);
                if (jz < 0)
                    n = -n;
                p_h -= t;
            }
            const float t = SET(n ? p_l + p_h : value, 0xfffff000u);
            const float u = t * F(0x3f317200);
            const float v = (p_l - (t - p_h)) * F(0x3f317217) + t * F(0x35bfbe8c);
            float zz = u + v;
            const float w = v - (zz - u);
            const float q = zz * zz;
            float p = q * F(0x3331bb4b) + F(0xb5ddea0e);
            p = q * p + F(0x388ab354);
            p = q * p + F(0xbb360b60);
            p = q * p + F(0x3e2aaaaa);
            const float c = zz - q * p;
            const float r = ::ga2::fdivS(zz * c, c - 2.0f) - (w + zz * w);
            zz = 1.0f - (r - zz);
            const int32_t packed = static_cast<int32_t>(floatBitsOf(zz) + (static_cast<uint32_t>(n) << 23));
            zz = (packed >> 23) <= 0 ? scalbModel(zz, n) : F(static_cast<uint32_t>(packed));
            return sn * zz;
        }
    }

    int runW154Powf()
    {
        const int before = counters().failures;
        R5900Context *const oldCtx = ::ga2::g_env.ctx;
        {
            Env env;
            GA2T_CHECK(env.ok);
            if (env.ok)
            {
                ::ga2::store<uint32_t>(kData_Flt_Powf_Huge_t154, kHuge);
                for (unsigned k = 0; k < 2u; ++k)
                {
                    ::ga2::store<uint32_t>(kData_Flt_Powf_Bp_t154 + 4u * k, floatBitsOf(kBp[k]));
                    ::ga2::store<uint32_t>(kData_Flt_Powf_DpH_t154 + 4u * k, kDpH[k]);
                    ::ga2::store<uint32_t>(kData_Flt_Powf_DpL_t154 + 4u * k, kDpL[k]);
                }
                const uint32_t values[] = {0x00000000u, 0x80000000u, 0x00000001u, 0x3F800000u, 0xBF800000u, 0x3F000000u,
                                           0xBF000000u, 0x40000000u, 0xC0000000u, 0x40400000u, 0xC0400000u, 0x40200000u,
                                           0x3F8E38E4u, 0x3FB504F3u, 0x3FDF0000u, 0x42C80000u, 0xC2C80000u, 0x4B7FFFFFu,
                                           0x4B800000u, 0x4D000000u, 0x4D000001u, 0x4E800000u, 0xCE800000u, 0x3F7FFFF0u,
                                           0x3F7FFFF7u, 0x3F7FFFFCu, 0x3F800004u, 0x3F800008u, 0x007FFFFFu, 0x7F000000u,
                                           0x42FC0000u, 0xC2FC0000u, 0x43010000u, 0x43000000u, 0x3EAAAAABu, 0x0DA24260u};
                unsigned runs = 0;
                for (const uint32_t xb : values)
                    for (const uint32_t yb : values)
                    {
                        const bool guest = (runs++ % 7u) == 0u;
                        env.prepare();
                        const float x = F(xb), y = F(yb);
                        float got;
                        if (guest)
                        {
                            (void)invoke<&Libc_ieee754_powf>(env, true, kAddr_Libc_ieee754_powf, x, y);
                            got = env.ctx.f[0];
                            GA2T_CHECK(env.ctx.pc == kReturn);
                        }
                        else
                        {
                            env.ctx.pc = 0x00400100u;
                            got = Libc_ieee754_powf(x, y);
                        }
                        GA2T_CHECK(floatBitsOf(got) == floatBitsOf(powModel(x, y)));
                    }
                // ordinary arguments are close to the host's pow
                for (const float x : {0.3f, 0.9f, 1.25f, 1.6f, 1.9f, 2.0f, 7.5f, 123.0f})
                    for (const float y : {-3.25f, -0.75f, 0.3f, 1.7f, 4.0f, 9.5f})
                    {
                        env.prepare();
                        env.ctx.pc = 0x00400100u;
                        const float got = Libc_ieee754_powf(x, y), want = std::pow(x, y);
                        GA2T_CHECK(std::fabs(got - want) <= 1e-5f * std::fabs(want));
                    }
                env.prepare();
                env.ctx.pc = 0x00400100u;
                GA2T_CHECK(floatBitsOf(Libc_ieee754_powf(-2.0f, 3.0f)) == floatBitsOf(-8.0f));
                GA2T_CHECK(floatBitsOf(Libc_ieee754_powf(5.0f, 0.0f)) == 0x3F800000u);
                GA2T_CHECK(floatBitsOf(Libc_ieee754_powf(9.0f, 0.5f)) == floatBitsOf(3.0f));
                GA2T_CHECK(floatBitsOf(Libc_ieee754_powf(4.0f, -1.0f)) == floatBitsOf(0.25f));
            }
        }
        ::ga2::g_env.ctx = oldCtx;
        return counters().failures - before;
    }
    GA2T_REGISTER(runW154Powf);
}
GA2_END_DISC_NS
