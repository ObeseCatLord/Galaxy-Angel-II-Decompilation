// Literal short standalone leaves assigned to milestone-b2.
#include "ga2gen.h"
#include "ga2/abi.h"
#include "ga2/field.h"
#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;
    R5900Context *entry(uint32_t pc)
    {
        auto *c = ::ga2::g_env.ctx;
        return c && c->pc == pc ? c : nullptr;
    }
    void setw(R5900Context &c, unsigned r, uint32_t v)
    {
        ::ga2::abi::setScalarReg(c.r[r], static_cast<int64_t>(static_cast<int32_t>(v)));
    }
    void set64(R5900Context &c, unsigned r, uint64_t v)
    {
        ::ga2::abi::setScalarReg(c.r[r], static_cast<int64_t>(v));
    }
    void branch(R5900Context &c, uint32_t pc)
    {
        c.branch_pc = pc;
        c.in_delay_slot = false;
    }
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x00181328, eigou-1 0x00185208, eigou-2 0x00181e48; cluster C01984
// Sets bit 0 of the resource-cache flags when enabled and clears it otherwise.
void Game_C01984(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 1u : old & ~1u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01984))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xfffffffeu);
        branch(*c, kAddr_Game_C01984 + (enabled ? 0x0cu : 0x20u));
    }
}

// orig mugen-1 0x00181360, eigou-1 0x00185240, eigou-2 0x00181e80; cluster C01986
// Sets or clears bit 1 of the resource-cache flags.
void Game_C01986(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 2u : old & ~2u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01986))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xfffffffdu);
        branch(*c, kAddr_Game_C01986 + (enabled ? 0x0cu : 0x20u));
    }
}
// orig mugen-1 0x00181398, eigou-1 0x00185278, eigou-2 0x00181eb8; cluster C01988
// Sets or clears bit 2 of the resource-cache flags.
void Game_C01988(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 4u : old & ~4u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01988))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xfffffffbu);
        branch(*c, kAddr_Game_C01988 + (enabled ? 0x0cu : 0x20u));
    }
}
// orig mugen-1 0x001813d0, eigou-1 0x001852b0, eigou-2 0x00181ef0; cluster C01990
// Sets or clears bit 3 of the resource-cache flags.
void Game_C01990(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 8u : old & ~8u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01990))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xfffffff7u);
        branch(*c, kAddr_Game_C01990 + (enabled ? 0x0cu : 0x20u));
    }
}
// orig mugen-1 0x00181408, eigou-1 0x001852e8, eigou-2 0x00181f28; cluster C01992
// Sets or clears bit 4 of the resource-cache flags.
void Game_C01992(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 0x10u : old & ~0x10u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01992))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xffffffefu);
        branch(*c, kAddr_Game_C01992 + (enabled ? 0x0cu : 0x20u));
    }
}
// orig mugen-1 0x00181440, eigou-1 0x00185320, eigou-2 0x00181f60; cluster C01994
// Sets or clears bit 5 of the resource-cache flags.
void Game_C01994(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 0x20u : old & ~0x20u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01994))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xffffffdfu);
        branch(*c, kAddr_Game_C01994 + (enabled ? 0x0cu : 0x20u));
    }
}
// orig mugen-1 0x00181478, eigou-1 0x00185358, eigou-2 0x00181f98; cluster C01996
// Sets or clears bit 6 of the resource-cache flags.
void Game_C01996(gptr<void> self, int64_t enabled)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t off = 0xc60;
#else
    constexpr uint32_t off = 0xb60;
#endif
    uint32_t old = field<uint32_t>(self, off), out = enabled ? old | 0x40u : old & ~0x40u;
    field<uint32_t>(self, off) = out;
    if (auto *c = entry(kAddr_Game_C01996))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xffffffbfu);
        branch(*c, kAddr_Game_C01996 + (enabled ? 0x0cu : 0x20u));
    }
}

#endif

// orig zettai 0x001d0df0, mugen-1 0x001e8900, mugen-2 0x001d2890, eigou-1 0x001f28b8, eigou-2 0x001e94e0; cluster C03296
// True only when the status word is zero and the object's first float is nonnegative.
uint32_t Game_C03296(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t flag = 0x1c0, flt = 0x1bc;
#else
    constexpr uint32_t flag = 0x1a8, flt = 0x1a4;
#endif
    uint32_t status = field<uint32_t>(self, flag);
    float x = 0.0f;
    uint32_t result = 0;
    auto *c = entry(kAddr_Game_C03296);
    if (status == 0)
    {
        x = field<float>(self, flt);
        result = x < 0.0f ? 1u : 0u;
    }
    if (c)
    {
        if (status == 0)
        {
            c->f[0] = 0.0f;
            c->f[1] = x;
            c->fcr31 = (x < 0.0f) ? (c->fcr31 | 0x800000u) : (c->fcr31 & ~0x800000u);
        }
        setw(*c, 2, result);
        if (status == 0)
            branch(*c, kAddr_Game_C03296 + 0x18u);
        else
            branch(*c, kAddr_Game_C03296 + 4u);
    }
    return result;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x001f41b0; cluster C03322
// Sets or clears bit 5 in the first word.
void Game_C03322(gptr<void> self, int64_t enabled)
{
    uint32_t old = field<uint32_t>(self, 0), out = enabled ? old | 0x20u : old & ~0x20u;
    field<uint32_t>(self, 0) = out;
    if (auto *c = entry(kAddr_Game_C03322))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xffffffdfu);
        branch(*c, kAddr_Game_C03322 + (enabled ? 0x0cu : 0x20u));
    }
}

#endif

// orig zettai 0x001da2c8, mugen-1 0x001f2968, mugen-2 0x001dbd70, eigou-1 0x001fcca0, eigou-2 0x001f3548; cluster C03502
// Initializes the AdvEffect record and stores its two incoming single-precision values.
void Game_C03502(gptr<void> self, uint32_t a1, uint32_t a2, uint32_t a3, float f12, float f13)
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t vt = 0x2d5e78;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t vt = 0x2f2690;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t vt = 0x2d79c0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t vt = 0x3008d0;
#else
    constexpr uint32_t vt = 0x2f3750;
#endif
    field<uint32_t>(self, 0x14) = a2;
    field<uint32_t>(self, 0) = a1;
    field<uint32_t>(self, 0x18) = vt;
    field<uint32_t>(self, 8) = a3;
    field<float>(self, 0xc) = f12;
    field<float>(self, 0x10) = f13;
    field<uint32_t>(self, 4) = 0;
    if (auto *c = entry(kAddr_Game_C03502))
    {
        setw(*c, 2, vt);
        branch(*c, kAddr_Game_C03502 + 0x20u);
    }
}

// orig zettai 0x001e1380, mugen-1 0x001f9960, mugen-2 0x001e2e28, eigou-1 0x002040f0, eigou-2 0x001fa540; cluster C03619
// Returns the indexed signed halfword, or -1 when the stored index is out of range.
int16_t Game_C03619(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t io = 0x9c, base = 0x65e;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t io = 0xc4, base = 0x686;
#else
    constexpr uint32_t io = 0x98, base = 0x65a;
#endif
    int32_t ix = field<int32_t>(self, io), count = field<int32_t>(self, io + 4);
    int16_t out = -1;
    uint32_t r3 = 0;
    uint32_t branchOff = 4;
    if (ix >= 0)
    {
        branchOff = 0x14;
        r3 = static_cast<uint32_t>(ix) << 1;
        if (ix < count)
        {
            uint32_t addr = self.addr + r3;
            r3 = addr;
            out = field<int16_t>(gptr<void>(addr), base);
        }
    }
    if (auto *c = entry(kAddr_Game_C03619))
    {
        setw(*c, 5, static_cast<uint32_t>(ix));
        setw(*c, 2, static_cast<uint16_t>(out));
        if (ix >= 0)
            setw(*c, 3, r3);
        branch(*c, kAddr_Game_C03619 + branchOff);
    }
    return out;
}

// orig zettai 0x001e3f90, mugen-1 0x001fc5b0, mugen-2 0x001e5a38, eigou-1 0x00206de8, eigou-2 0x001fd190; cluster C03656
// True for state values 1 and 4 through 6, following the unsigned range test.
uint32_t Game_C03656(gptr<void> self)
{
    int32_t value = field<int32_t>(self, 0x4c);
    uint32_t result = ((static_cast<uint32_t>(value) - 4u) < 3u || value == 1) ? 1u : 0u;
    if (auto *c = entry(kAddr_Game_C03656))
    {
        setw(*c, 4, static_cast<uint32_t>(value));
        setw(*c, 2, result);
        if (static_cast<uint32_t>(value - 4) < 3u)
            branch(*c, kAddr_Game_C03656 + 0x0cu);
        else
            branch(*c, kAddr_Game_C03656 + 0x18u);
        if (static_cast<uint32_t>(value - 4) >= 3u)
            setw(*c, 3, 1);
    }
    return result;
}

// orig zettai 0x00201ba8, mugen-1 0x0021b298, mugen-2 0x00203650, eigou-1 0x00227f50, eigou-2 0x0021c308; cluster C04120
// Sets or clears bit 0 at object offset 0x70.
void Game_C04120(gptr<void> self, int64_t enabled)
{
    uint32_t old = field<uint32_t>(self, 0x70), out = enabled ? old | 1u : old & ~1u;
    field<uint32_t>(self, 0x70) = out;
    if (auto *c = entry(kAddr_Game_C04120))
    {
        setw(*c, 2, out);
        if (!enabled)
            setw(*c, 3, 0xfffffffeu);
        branch(*c, kAddr_Game_C04120 + (enabled ? 0x0cu : 0x20u));
    }
}

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x001472d8, mugen-1 0x0014a110, mugen-2 0x00147b80, eigou-2 0x0014acd8; cluster C06751
// Swaps the two state words according to the object's current state flag.
void Game_C06751(gptr<void> self)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t test = 0x9c, lo = 0x80, hi = 0x84;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t test = 0x94, lo = 0x7c, hi = 0x80;
#else
    constexpr uint32_t test = 0x98, lo = 0x80, hi = 0x84;
#endif
    bool active = field<int32_t>(self, test) != 0;
    uint32_t out = active ? 3u : 2u;
    field<uint32_t>(self, lo) = active ? 3u : 0u;
    field<uint32_t>(self, hi) = active ? 0u : 2u;
    if (auto *c = entry(kAddr_Game_C06751))
    {
        setw(*c, 2, out);
        branch(*c, kAddr_Game_C06751 + (active ? 0x10u : 0x20u));
    }
}

#endif

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001bb548, eigou-1 0x001c0fb0, eigou-2 0x001bc0e0; cluster C02732
// Writes the global-model-dependent status word and returns its Boolean state.
uint32_t Game_C02732(gptr<void> self)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t global = 0x2f7b88;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t global = 0x2eab88;
#else
    constexpr uint32_t global = 0x2e9ad8;
#endif
    bool present = ::ga2::load<uint32_t>(global) != 0;
    uint32_t value = present ? 4u : 0xffffffffu;
    field<uint32_t>(self, 0x190) = value;
    if (auto *c = entry(kAddr_Game_C02732))
    {
        setw(*c, 3, value);
        setw(*c, 2, present ? 1u : 0u);
        branch(*c, kAddr_Game_C02732 + (present ? 0x24u : 0x18u));
    }
    return present ? 1u : 0u;
}

#endif

// orig zettai 0x001dbc88, mugen-1 0x001f4328, mugen-2 0x001dd730, eigou-1 0x001fe660, eigou-2 0x001f4f08; cluster C03525
// Returns whether the first float is negative or the second is less than the first.
uint32_t Game_C03525(gptr<void> self)
{
    float f1 = field<float>(self, 0x24), f0 = 0.0f;
    bool neg = f1 < 0.0f, second = false;
    if (!neg)
    {
        f0 = field<float>(self, 0x20);
        second = f0 < f1;
    }
    uint32_t out = (neg || second) ? 1u : 0u;
    if (auto *c = entry(kAddr_Game_C03525))
    {
        if (neg)
        {
            c->f[0] = 0.0f;
            c->f[1] = f1;
            c->fcr31 = (neg ? (c->fcr31 | 0x800000u) : (c->fcr31 & ~0x800000u));
            setw(*c, 2, 1);
            branch(*c, kAddr_Game_C03525 + 0x0cu);
        }
        else
        {
            c->f[0] = f0;
            c->f[1] = f1;
            c->fcr31 = (second ? (c->fcr31 | 0x800000u) : (c->fcr31 & ~0x800000u));
            setw(*c, 2, out);
            branch(*c, kAddr_Game_C03525 + 0x0cu);
        }
    }
    return out;
}

namespace
{
    template <uint32_t Limit, uint32_t Base> uint32_t testBit(gptr<void> self, int64_t input, uint32_t entryPc)
    {
        const int32_t add = static_cast<int32_t>(static_cast<uint32_t>(input) + 31u);
        const bool negative = input < 0;
        const uint32_t adjusted = static_cast<uint32_t>(negative ? add : static_cast<int32_t>(input));
        int32_t wordIndex = static_cast<int32_t>(adjusted) >> 5;
        uint32_t result = 0, r3 = static_cast<uint32_t>(wordIndex), r4 = static_cast<uint32_t>(add);
        const bool inRange = static_cast<uint64_t>(input) < Limit;
        if (inRange)
        {
            wordIndex = static_cast<int32_t>(adjusted) >> 5;
            const uint32_t scaled = static_cast<uint32_t>(wordIndex) << 2;
            r3 = static_cast<uint32_t>(self.addr + scaled);
            r4 = 1u << (static_cast<uint32_t>(input) & 31u);
            const uint32_t word = field<uint32_t>(gptr<void>(r3), Base);
            result = (word & r4) ? 1u : 0u;
        }
        if (auto *c = entry(entryPc))
        {
            set64(*c, 6, static_cast<uint64_t>(input));
            set64(*c, 7, self.addr);
            setw(*c, 2, result);
            setw(*c, 3, r3);
            setw(*c, 4, r4);
            setw(*c, 5, inRange ? 1u : 0u);
            branch(*c, entryPc + 0x20u);
        }
        return result;
    }
}
// orig zettai 0x00159ce8, mugen-1 0x001604e0, mugen-2 0x0015b788, eigou-1 0x001625d8, eigou-2 0x00160f58; cluster C01574
// Tests the indexed bit in the save/load word array; negative indices use floor division for word selection.
uint32_t Game_C01574(gptr<void> self, int64_t index)
{
#if GA2_DISC_IS(EIGOU_1)
    return testBit<0x80, 0x88>(self, index, kAddr_Game_C01574);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    return testBit<0x60, 0x48>(self, index, kAddr_Game_C01574);
#else
    return testBit<0x60, 0x28>(self, index, kAddr_Game_C01574);
#endif
}
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig mugen-1 0x001606a0, eigou-1 0x00162798, eigou-2 0x00161118; cluster C01578
// Tests the indexed bit in the larger save/load word array.
uint32_t Game_C01578(gptr<void> self, int64_t index)
{
#if GA2_DISC_IS(EIGOU_1)
    return testBit<0xb4, 0x98>(self, index, kAddr_Game_C01578);
#else
    return testBit<0xa0, 0x54>(self, index, kAddr_Game_C01578);
#endif
}

#endif

#if !GA2_DISC_IS(EIGOU_1)
// orig zettai 0x0015a390, mugen-1 0x00160d48, mugen-2 0x0015be30, eigou-2 0x001617c0; cluster C06797
// Selects a table entry from the encoded index and returns bit 1 of its byte.
uint32_t Game_C06797(gptr<void> self, int64_t index)
{
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr int64_t threshold = 8, sub = 0x2b;
    constexpr uint32_t disp = 0x7aac;
#else
    constexpr int64_t threshold = 6, sub = 0x2d;
    constexpr uint32_t disp = 0x761c;
#endif
    uint32_t raw = static_cast<uint32_t>(index - 0x33);
    uint32_t valid = raw < 6u;
    int64_t mapped = index;
    if (index >= threshold)
        mapped = valid ? static_cast<int32_t>(static_cast<uint32_t>(index) - static_cast<uint32_t>(sub)) : -1;
    uint32_t result = 0;
    uint32_t r3 = 0;
    if (mapped != -1)
    {
        uint32_t ix = static_cast<uint32_t>(mapped);
        r3 = self.addr + ix * 3u;
        uint32_t addr = (0x10000u + r3) - disp;
        uint8_t byte = field<uint8_t>(gptr<void>(addr), 0);
        result = (byte >> 1) & 1u;
    }
    if (auto *c = entry(kAddr_Game_C06797))
    {
        setw(*c, 2, result);
        setw(*c, 3, mapped == -1 ? 0xffffffffu : r3);
        setw(*c, 5, static_cast<uint32_t>(mapped));
        setw(*c, 6, static_cast<uint32_t>(index - sub));
        branch(*c, kAddr_Game_C06797 + 0x20u);
    }
    return result;
}

#endif

GA2_END_DISC_NS
