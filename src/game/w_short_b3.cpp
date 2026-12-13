#include "ga2gen.h"
#include "ga2/field.h"
#include "ga2/fpu.h"
#include "runtime/ga2_abi.h"
#include <cstdint>
#include <bit>

GA2_BEGIN_DISC_NS
namespace
{
    auto *shortCtx(uint32_t entry)
    {
        auto *c = ::ga2::g_env.ctx;
        return c && c->pc == entry ? c : nullptr;
    }
    template <class C> void putReg(C *c, unsigned n, uint32_t v)
    {
        if (c)
            ::ga2::abi::setScalarReg(c->r[n], static_cast<int32_t>(v));
    }
    uint32_t saddr(uint32_t p, int32_t o)
    {
        return p + static_cast<uint32_t>(o);
    }
    template <class C> void retAt(C *c, uint32_t entry, uint32_t off)
    {
        if (c)
        {
            c->branch_pc = entry + off;
            c->in_delay_slot = false;
        }
    }
}

// orig zettai 0x155350, mugen-1 0x159268, mugen-2 0x155c48, eigou-1 0x15b230, eigou-2 0x15a0d8; cluster C01411
// Circular cursor normalization, preserving both signed comparisons and the branch-delay store.
void ShortB3_C01411(::ga2::gptr<void> self)
{
    auto *c = shortCtx(kAddr_ShortB3_C01411);
    const uint32_t a0 = self.addr;
    int32_t v1 = ::ga2::load<int32_t>(saddr(a0, 0x1c)), a1 = ::ga2::load<int32_t>(saddr(a0, 0x18));
    int32_t v0 = (int32_t)((uint32_t)v1 + 0x18u);
    bool first = a1 < v0;
    int32_t a2 = (int32_t)((uint32_t)a1 - 0x17u);
    bool less = a1 < v1;
    if (c)
    {
        putReg(c, 3, less);
        putReg(c, 5, a1);
        putReg(c, 2, first);
        putReg(c, 6, a2);
    }
    if (!first)
    {
        ::ga2::store<int32_t>(saddr(a0, 0x1c), a2);
        retAt(c, kAddr_ShortB3_C01411, 0x1c);
        return;
    }
    if (less)
        ::ga2::store<int32_t>(saddr(a0, 0x1c), a1);
    retAt(c, kAddr_ShortB3_C01411, less ? 0x28 : 0x14);
}

// orig eigou-1 0x162ee0; cluster C01598
// UNVERIFIED on other discs: this entry exists only on Eigou 1.
#if GA2_DISC_IS(EIGOU_1)
int32_t ShortB3_C01598(::ga2::gptr<void> base, int32_t index)
{
    auto *c = shortCtx(kAddr_ShortB3_C01598);
    uint32_t a0 = base.addr;
    int32_t a1 = index;
    int32_t v0 = a1 < 8;
    int32_t v1 = v0 ? a1 : -1;
    int32_t olda0 = a0;
    a1 = (int32_t)a0;
    int32_t calc = (int32_t)((uint32_t)v1 * 3u);
    int32_t a0x = (int32_t)((uint32_t)calc);
    int32_t out = 0;
    bool valid = v1 != -1;
    if (valid)
        out = ::ga2::load<int8_t>(0x10000u + (uint32_t)a0x + (uint32_t)a1 - 0x6cbbu);
    if (c)
    {
        putReg(c, 6, -1);
        putReg(c, 2, v0);
        putReg(c, 3, v1);
        putReg(c, 5, olda0);
        putReg(c, 4, (uint32_t)a0x);
        putReg(c, 3, valid ? (uint32_t)a0 + (uint32_t)a0x : 0xffffffffu);
        putReg(c, 2, (uint32_t)out);
        retAt(c, kAddr_ShortB3_C01598, 0x1c);
    }
    return out;
}
#endif
// orig eigou-1 0x162f20; cluster C01599
#if GA2_DISC_IS(EIGOU_1)
int32_t ShortB3_C01599(::ga2::gptr<void> base, int32_t index)
{
    auto *c = shortCtx(kAddr_ShortB3_C01599);
    uint32_t a0 = base.addr;
    int32_t in = index;
    int32_t v0 = in < 8, v1 = v0 ? in : -1, a1 = (int32_t)a0;
    uint32_t a0x = (uint32_t)v1 * 3u;
    int32_t out = v1 == -1 ? 0 : ::ga2::load<int8_t>(0x10000u + a0x + (uint32_t)a1 - 0x6cbau);
    if (c)
    {
        putReg(c, 6, -1);
        putReg(c, 2, v0);
        putReg(c, 3, v1);
        putReg(c, 5, a1);
        putReg(c, 4, a0x);
        putReg(c, 3, v1 == -1 ? 0xffffffffu : a0 + (uint32_t)a0x);
        putReg(c, 2, out);
        retAt(c, kAddr_ShortB3_C01599, 0x1c);
    }
    return out;
}
#endif

// orig zettai 0x188990, mugen-1 0x195fc8, mugen-2 0x18a430, eigou-1 0x19b678, eigou-2 0x196b28; cluster C02270
void ShortB3_C02270(::ga2::gptr<void> self, uint64_t enabled)
{
    auto *c = shortCtx(kAddr_ShortB3_C02270);
    uint32_t a0 = self.addr;
    uint32_t v1 = a0 + 0x60;
    if (enabled)
    {
        v1 = ::ga2::load<uint32_t>(v1);
        ::ga2::store<uint32_t>(v1 + 0xfc, 1);
        ::ga2::store<uint32_t>(v1 + 0xf8, 0);
        putReg(c, 2, 1);
        retAt(c, kAddr_ShortB3_C02270, 0x14);
    }
    else
    {
        v1 = ::ga2::load<uint32_t>(v1);
        ::ga2::store<uint32_t>(v1 + 0xf8, 0xff000000u);
        ::ga2::store<uint32_t>(v1 + 0xfc, 0);
        putReg(c, 2, 0xff000000u);
        retAt(c, kAddr_ShortB3_C02270, 0x2c);
    }
    putReg(c, 3, v1);
}

// orig zettai 0x1abea0, mugen-1 0x1ba178, mugen-2 0x1ad940, eigou-1 0x1bfbe0, eigou-2 0x1bad10; cluster C02713
void ShortB3_C02713()
{
    auto *c = shortCtx(kAddr_ShortB3_C02713);
    uint32_t flag, flt;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    flag = GA2_DISC_IS(ZETTAI) ? 0x7eb7acu : 0x7ed43cu;
    flt = GA2_DISC_IS(ZETTAI) ? 0x2cd5d0u : 0x2cf0f0u;
#else
    flag = GA2_DISC_IS(MUGEN_1) ? 0x50925cu : GA2_DISC_IS(EIGOU_1) ? 0x517ae4u : 0x50a6dcu;
    flt = GA2_DISC_IS(MUGEN_1) ? 0x2e9a98u : GA2_DISC_IS(EIGOU_1) ? 0x2f7b48u : 0x2eab48u;
#endif
    uint32_t v1 = ::ga2::load<uint32_t>(flag);
    uint32_t v0 = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2) ? 0x2d0000u : 0x2f0000u;
    if (c)
    {
        putReg(c, 3, flag);
        putReg(c, 4, 1);
        putReg(c, 2, v0);
    }
    if (v1 != 1)
    {
        ::ga2::store<uint32_t>(flag, 1);
        ::ga2::store<uint32_t>(flt, 0x3fc90fdau);
        if (c)
        {
            putReg(c, 1, 0x3fc90fda);
            c->f[0] = std::bit_cast<float>(0x3fc90fdau);
        }
    }
    retAt(c, kAddr_ShortB3_C02713, 0x10);
}

// orig zettai 0x1bdda0, mugen-1 0x1c0f88, mugen-2 0x1bf840, eigou-1 0x1c8200, eigou-2 0x1c1b20; cluster C02880
uint64_t ShortB3_C02880()
{
    auto *c = shortCtx(kAddr_ShortB3_C02880);
    uint32_t glob;
#if GA2_DISC_IS(ZETTAI)
    glob = 0x2cca6c;
#elif GA2_DISC_IS(MUGEN_1)
    glob = 0x2e8fbc;
#elif GA2_DISC_IS(MUGEN_2)
    glob = 0x2ce58c;
#elif GA2_DISC_IS(EIGOU_1)
    glob = 0x2f7070;
#else
    glob = 0x2ea06c;
#endif
    uint32_t obj = ::ga2::load<uint32_t>(glob);
    int off = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x524 : GA2_DISC_IS(EIGOU_1) ? 0x5c4 : 0x514;
    uint32_t target = ::ga2::load<uint32_t>(obj + off);
    ::ga2::store<uint32_t>(target + 0x30, 1);
    putReg(c, 5, 1);
    putReg(c, 4, obj);
    putReg(c, 2, 0);
    putReg(c, 3, target);
    retAt(c, kAddr_ShortB3_C02880, 0x14);
    return 0;
}

// orig zettai 0x1be450, mugen-1 0x1c1620, mugen-2 0x1bfef0, eigou-1 0x1c8898, eigou-2 0x1c21b8; cluster C02903
uint64_t ShortB3_C02903()
{
    auto *c = shortCtx(kAddr_ShortB3_C02903);
    uint32_t glob;
#if GA2_DISC_IS(ZETTAI)
    glob = 0x2cca6c;
#elif GA2_DISC_IS(MUGEN_1)
    glob = 0x2e8fbc;
#elif GA2_DISC_IS(MUGEN_2)
    glob = 0x2ce58c;
#elif GA2_DISC_IS(EIGOU_1)
    glob = 0x2f7070;
#else
    glob = 0x2ea06c;
#endif
    uint32_t obj = ::ga2::load<uint32_t>(glob);
    int o = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0xb98 : GA2_DISC_IS(EIGOU_1) ? 0xd84 : 0x6f4;
    ::ga2::store<uint32_t>(obj + o, 1);
    ::ga2::store<uint32_t>(obj + o - 4, 1);
    putReg(c, 4, 1);
    putReg(c, 3, obj);
    putReg(c, 2, 0);
    retAt(c, kAddr_ShortB3_C02903, 0x14);
    return 0;
}

// orig mugen-1 0x1d0bd8, eigou-1 0x1d8320, eigou-2 0x1d1770; cluster C03084
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void ShortB3_C03084(float scale, ::ga2::gptr<void> dst, ::ga2::gptr<void> src)
{
    auto *c = shortCtx(kAddr_ShortB3_C03084);
    const uint32_t d = dst.addr, s = src.addr;
    float f0 = ::ga2::load<float>(s);
    float f4 = ::ga2::load<float>(d + 0x20);
    float f1 = ::ga2::load<float>(d);
    f0 = f0 * f4;
    float f2 = ::ga2::load<float>(d + 4);
    float f3 = ::ga2::load<float>(d + 8);
    f0 = f0 * scale;
    f1 = f1 + f0;
    ::ga2::store<float>(d, f1);
    f0 = ::ga2::load<float>(s + 4);
    f0 = f0 * f4;
    f0 = f0 * scale;
    f2 = f2 + f0;
    ::ga2::store<float>(d + 4, f2);
    f0 = ::ga2::load<float>(s + 8);
    f0 = f0 * f4;
    f0 = f0 * scale;
    f3 = f3 + f0;
    ::ga2::store<float>(d + 8, f3);
    if (c)
    {
        c->f[0] = f0;
        c->f[1] = f1;
        c->f[2] = f2;
        c->f[3] = f3;
        c->f[4] = f4;
    }
    retAt(c, kAddr_ShortB3_C03084, 0x48);
}
#endif

// orig mugen-1 0x1ea1f8, eigou-1 0x1f41e8, eigou-2 0x1eadd8; cluster C03324
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void ShortB3_C03324(::ga2::gptr<void> table, uint64_t index, ::ga2::gptr<void> out0, ::ga2::gptr<void> out1)
{
    auto *c = shortCtx(kAddr_ShortB3_C03324);
    uint32_t idx = (uint32_t)index, off = idx << 3, row = table.addr + off;
    bool ok = idx < 4;
    if (c)
    {
        putReg(c, 2, off);
        putReg(c, 5, ok);
        putReg(c, 3, row);
        putReg(c, 4, row);
    }
    if (ok)
    {
        uint32_t first = ::ga2::load<uint32_t>(row + 0x20);
        ::ga2::store<uint32_t>(out0.addr, first);
        if (c)
            putReg(c, 2, first);
        uint32_t next = ::ga2::load<uint32_t>(row + 0x24);
        ::ga2::store<uint32_t>(out1.addr, next);
        if (c)
            putReg(c, 3, next);
        retAt(c, kAddr_ShortB3_C03324, 0x2c);
    }
    else
    {
        ::ga2::store<uint32_t>(out0.addr, 0);
        ::ga2::store<uint32_t>(out1.addr, 0);
        retAt(c, kAddr_ShortB3_C03324, 0x18);
    }
}
#endif

// orig zettai 0x1da2f0, mugen-1 0x1f2990, mugen-2 0x1dbd98, eigou-1 0x1fccc8, eigou-2 0x1f3570; cluster C03503
void ShortB3_C03503(::ga2::gptr<void> dst, uint32_t word0, uint32_t word1, uint32_t word2, uint32_t word3, float f0,
                    float f1)
{
    auto *c = shortCtx(kAddr_ShortB3_C03503);
    uint32_t p = dst.addr;
    uint32_t value;
#if GA2_DISC_IS(ZETTAI)
    value = 0x2d5e40;
#elif GA2_DISC_IS(MUGEN_1)
    value = 0x2f2658;
#elif GA2_DISC_IS(MUGEN_2)
    value = 0x2d7988;
#elif GA2_DISC_IS(EIGOU_1)
    value = 0x300898;
#else
    value = 0x2f3718;
#endif
    ::ga2::store<uint32_t>(p, word0);
    ::ga2::store<uint32_t>(p + 8, word3);
    ::ga2::store<float>(p + 0xc, f0);
    ::ga2::store<float>(p + 0x10, f1);
    ::ga2::store<uint32_t>(p + 0x14, word2);
    ::ga2::store<uint32_t>(p + 0x18, value);
    ::ga2::store<uint32_t>(p + 0x1c, word1);
    ::ga2::store<uint32_t>(p + 0x20, 0xffffffff);
    ::ga2::store<uint32_t>(p + 0x24, 0);
    ::ga2::store<uint32_t>(p + 4, 0);
    putReg(c, 2, value);
    putReg(c, 3, 0xffffffff);
    retAt(c, kAddr_ShortB3_C03503, 0x30);
}

// orig zettai 0x1edd20, mugen-1 0x206ce8, mugen-2 0x1ef7d8, eigou-1 0x212ea0, eigou-2 0x207950; cluster C03797
uint32_t ShortB3_C03797(::ga2::gptr<void> self)
{
    auto *c = shortCtx(kAddr_ShortB3_C03797);
    uint32_t off = GA2_DISC_IS(EIGOU_1) ? 0x48 : 0x44;
    float a = ::ga2::load<float>(self.addr + off);
    bool c1 = 0.0f < a;
    float f0 = a;
    bool cond = c1;
    uint32_t result = 1;
    if (!c1)
    {
        f0 = ::ga2::load<float>(self.addr + (GA2_DISC_IS(EIGOU_1) ? 0x54 : 0x50));
        cond = (0.0f < f0);
        result = cond ? 1 : 0;
    }
    if (c)
    {
        c->f[1] = 0.0f;
        c->f[0] = f0;
        c->fcr31 = (c->fcr31 & ~0x00800000u) | (cond ? 0x00800000u : 0);
        putReg(c, 2, result);
        retAt(c, kAddr_ShortB3_C03797, c1 ? 0x0c : 0x1c);
    }
    return result;
}

// orig eigou-1 0x214848; cluster C03832 (the only retail occurrence)
#if GA2_DISC_IS(EIGOU_1)
uint32_t ShortB3_C03832(::ga2::gptr<void> self, uint64_t unused1, uint64_t unused2, uint32_t mode,
                        ::ga2::gptr<int32_t> value)
{
    auto *c = shortCtx(kAddr_ShortB3_C03832);
    uint32_t out = 4;
    putReg(c, 3, 1);
    putReg(c, 2, 4);
    if (mode == 1)
    {
        int32_t input = ::ga2::load<int32_t>(value.addr);
        float converted = static_cast<float>(input);
        float result = ::ga2::fdivS(converted, 1000.0f);
        ::ga2::store<float>(self.addr + 0x120, result);
        out = 0;
        if (c)
        {
            putReg(c, 1, 0x447a0000);
            c->f[0] = result;
            c->f[1] = 1000.0f;
        }
        putReg(c, 2, 0);
    }
    retAt(c, kAddr_ShortB3_C03832, 0x4);
    return out;
}
#endif

// orig zettai 0x1f2d38, mugen-1 0x20c160, mugen-2 0x1f47f0, eigou-1 0x218788, eigou-2 0x20cec0; cluster C03896
void ShortB3_C03896(float x, float y, float z, float w, ::ga2::gptr<void> base, uint32_t index)
{
    auto *c = shortCtx(kAddr_ShortB3_C03896);
    uint32_t a1 = (index << 4) + 0x10u, p = base.addr + a1;
    ::ga2::store<float>(p + 0xc, x);
    ::ga2::store<float>(p + 0x10, y);
    ::ga2::store<float>(p + 0x14, z);
    ::ga2::store<float>(p + 0x18, w);
    putReg(c, 5, a1);
    putReg(c, 6, p);
    putReg(c, 2, p);
    putReg(c, 3, p);
    putReg(c, 4, p);
    retAt(c, kAddr_ShortB3_C03896, 0x24);
}

// orig zettai 0x1fc1a8, mugen-1 0x215758, mugen-2 0x1fdc50, eigou-1 0x2220d0, eigou-2 0x2164b8; cluster C04011
uint32_t ShortB3_C04011(::ga2::gptr<void> self)
{
    auto *c = shortCtx(kAddr_ShortB3_C04011);
    uint32_t a0 = ::ga2::load<uint16_t>(self.addr + 0xa), v1 = 2, v0 = 1;
    bool less3 = a0 < 3;
    uint32_t branch = 0x2c;
    if (a0 == 2)
    {
        branch = 0x0c;
    }
    else if (less3)
    {
        v1 = 1;
        v0 = 0;
        branch = 0x20;
        if (a0 != 1)
        {
            v0 = 3;
            branch = 0x2c;
        }
    }
    else
    {
        v1 = 3;
        v0 = 2;
        branch = 0x14;
        if (a0 != 3)
        {
            v0 = 3;
            branch = 0x2c;
        }
    }
    putReg(c, 4, a0);
    putReg(c, 3, v1);
    putReg(c, 5, less3);
    putReg(c, 2, v0);
    retAt(c, kAddr_ShortB3_C04011, branch);
    return v0;
}

// orig zettai 0x200728, mugen-1 0x219dc8, mugen-2 0x2021d0, eigou-1 0x2269c8, eigou-2 0x21ae38; cluster C04098
void ShortB3_C04098(::ga2::gptr<void> self)
{
    auto *c = shortCtx(kAddr_ShortB3_C04098);
    uint32_t p = self.addr;
    int32_t v1 = ::ga2::load<int32_t>(p + 0x4c), a1 = ::ga2::load<int32_t>(p + 0x50),
            v0 = (int32_t)((uint32_t)v1 + 0x14u), a2 = (int32_t)((uint32_t)a1 - 0x13u);
    bool first = a1 < v0, less = a1 < v1;
    putReg(c, 3, less);
    putReg(c, 5, a1);
    putReg(c, 2, first);
    putReg(c, 6, a2);
    if (!first)
    {
        ::ga2::store<int32_t>(p + 0x4c, a2);
        retAt(c, kAddr_ShortB3_C04098, 0x1c);
    }
    else
    {
        if (less)
            ::ga2::store<int32_t>(p + 0x4c, a1);
        retAt(c, kAddr_ShortB3_C04098, less ? 0x28 : 0x14);
    }
}

// orig zettai 0x1ffdd8, mugen-1 0x219478, mugen-2 0x201880, eigou-1 0x226078, eigou-2 0x21a4e8; cluster C04089
void ShortB3_C04089(::ga2::gptr<void> self, int64_t delta)
{
    auto *c = shortCtx(kAddr_ShortB3_C04089);
    const uint32_t p = self.addr;
    const int32_t index = ::ga2::load<int32_t>(p + 0x50);
    const uint32_t base = ::ga2::load<uint32_t>(p + 0x58), row = base + ((uint32_t)index << 5);
    const int32_t mode = ::ga2::load<int32_t>(row + 4);
    uint32_t v0 = (uint32_t)index << 5, v1 = (uint32_t)mode, a0 = p, a1 = (uint32_t)delta, a2 = row, a3 = base,
             branch = 0x14;
    if (mode < 0)
    {
        v0 = 1;
    }
    else if (mode < 2)
    {
        int32_t cur = (int32_t)((uint32_t)::ga2::load<int32_t>(row + 0x10) + (uint32_t)delta);
        ::ga2::store<int32_t>(row + 0x10, cur);
        // Reload after the write because the selected row may overlap the index.
        a0 = base + (::ga2::load<uint32_t>(p + 0x50) << 5);
        cur = ::ga2::load<int32_t>(a0 + 0x10);
        v1 = (uint32_t)cur;
        int32_t lower = ::ga2::load<int32_t>(a0 + 0x14), upper = ::ga2::load<int32_t>(a0 + 0x18);
        a1 = (uint32_t)lower;
        if (cur < lower)
        {
            v0 = (uint32_t)upper;
            ::ga2::store<int32_t>(a0 + 0x10, upper);
            branch = 0x60;
        }
        else if (upper < cur)
        {
            v0 = 1;
            ::ga2::store<int32_t>(a0 + 0x10, lower);
            branch = 0x74;
        }
        else
        {
            v0 = 0;
            branch = 0x58;
        }
    }
    else if (mode == 2)
    {
        v0 = 2;
        if (delta != 0)
        {
            v0 = ::ga2::load<uint32_t>(row + 0x10) == 0 ? 1u : 0u;
            ::ga2::store<uint32_t>(row + 0x10, v0);
        }
    }
    else
    {
        v0 = 2;
    }
    if (c)
    {
        putReg(c, 2, v0);
        putReg(c, 3, v1);
        putReg(c, 4, a0);
        if (mode == 0 || mode == 1)
            putReg(c, 5, a1);
        putReg(c, 6, a2);
        putReg(c, 7, a3);
        retAt(c, kAddr_ShortB3_C04089, branch);
    }
}

// orig zettai 0x15a3e0, mugen-1 0x160d98, mugen-2 0x15be80, eigou-2 0x161810; cluster C06798
#if !GA2_DISC_IS(EIGOU_1)
uint32_t ShortB3_C06798(uint32_t tableBase, int32_t selector)
{
    auto *c = shortCtx(kAddr_ShortB3_C06798);
    uint32_t v0 = (uint32_t)selector - 0x33u,
             a2 = (uint32_t)selector - (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x2bu : 0x2du);
    bool small = selector < (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 8 : 6);
    uint32_t norm = small ? (uint32_t)selector : 0xffffffffu;
    if (!small && v0 < 6u)
        norm = a2;
    uint32_t ret = 0;
    bool valid = norm != 0xffffffffu;
    uint32_t addr = 0;
    if (valid)
    {
        addr = 0x10000u + tableBase + norm * 3u - (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x7aacu : 0x761cu);
        ret = (::ga2::load<uint8_t>(addr) >> 2) & 1u;
    }
    if (c)
    {
        putReg(c, 2, ret);
        putReg(c, 3, valid ? tableBase + norm * 3u : 0xffffffffu);
        putReg(c, 5, norm);
        putReg(c, 6, a2);
        retAt(c, kAddr_ShortB3_C06798, 0x20);
    }
    return ret;
}
#endif
// orig zettai 0x15a430, mugen-1 0x160de8, mugen-2 0x15bed0, eigou-2 0x161860; cluster C06799
#if !GA2_DISC_IS(EIGOU_1)
uint32_t ShortB3_C06799(uint32_t tableBase, int32_t selector)
{
    auto *c = shortCtx(kAddr_ShortB3_C06799);
    uint32_t sub = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x2bu : 0x2du,
             lim = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 8 : 6, v0 = (uint32_t)selector - 0x33u,
             norm = selector < lim ? (uint32_t)selector : 0xffffffffu;
    if (selector >= lim && v0 < 6u)
        norm = (uint32_t)selector - sub;
    uint32_t ret = 0, addr = 0;
    if (norm != 0xffffffffu)
    {
        addr = 0x10000u + tableBase + norm * 3u - (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x7aacu : 0x761cu);
        ret = (::ga2::load<uint8_t>(addr) >> 3) & 1u;
    }
    if (c)
    {
        putReg(c, 2, ret);
        putReg(c, 3, norm == 0xffffffffu ? 0xffffffffu : tableBase + norm * 3u);
        putReg(c, 5, norm);
        putReg(c, 6, selector - sub);
        retAt(c, kAddr_ShortB3_C06799, 0x20);
    }
    return ret;
}
#endif
// orig zettai 0x15a480, mugen-1 0x160e38, mugen-2 0x15bf20, eigou-2 0x1618b0; cluster C06800
#if !GA2_DISC_IS(EIGOU_1)
uint32_t ShortB3_C06800(uint32_t tableBase, int32_t selector)
{
    auto *c = shortCtx(kAddr_ShortB3_C06800);
    uint32_t sub = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x2bu : 0x2du,
             lim = GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 8 : 6, v0 = (uint32_t)selector - 0x33u,
             norm = selector < lim ? (uint32_t)selector : 0xffffffffu;
    if (selector >= lim && v0 < 6u)
        norm = (uint32_t)selector - sub;
    uint32_t ret = 0, addr = 0;
    if (norm != 0xffffffffu)
    {
        addr = 0x10000u + tableBase + norm * 3u - (GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2) ? 0x7aacu : 0x761cu);
        ret = (::ga2::load<uint8_t>(addr) >> 4) & 1u;
    }
    if (c)
    {
        putReg(c, 2, ret);
        putReg(c, 3, norm == 0xffffffffu ? 0xffffffffu : tableBase + norm * 3u);
        putReg(c, 5, norm);
        putReg(c, 6, selector - sub);
        retAt(c, kAddr_ShortB3_C06800, 0x20);
    }
    return ret;
}
#endif
GA2_END_DISC_NS
