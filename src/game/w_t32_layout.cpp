// Layout calculations and the DMA tag builder from wave t32.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t32.h"
#include "ga2/ee.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint32_t add32(uint32_t a, uint32_t b) { return a + b; }
    uint32_t mulLo(uint32_t a, uint32_t b) { return a * b; }
    uint32_t align64(uint32_t value)
    {
        return static_cast<uint32_t>(static_cast<int32_t>(value) >> 6) << 6;
    }
    uint32_t round64(uint32_t value, uint32_t positiveDelta, uint32_t negativeDelta)
    {
        const uint32_t trial = add32(value, positiveDelta);
        const uint32_t chosen = static_cast<int32_t>(trial) < 0 ? add32(value, negativeDelta) : trial;
        return align64(chosen);
    }
}

// orig zettai 0x00243750, mugen-1 0x0025d350, mugen-2 0x00245200, eigou-1 0x0026a058, eigou-2 0x0025e3c0; cluster C05012
// Recomputes the static object's aligned layout fields using the listing's 32-bit MIPS arithmetic and signed wrap checks.
int32_t Game_RebuildStaticLayout_C05012(int32_t input)
{
    const gptr<void> object(kData_Obj_2cfa28);
    const uint32_t v0 = field<uint32_t>(object, 0x1c4);
    const uint32_t v1 = field<uint32_t>(object, 0x1c8);
    // Eigou 1 shifts only the alignment, multiplier and row fields by one word.
    constexpr unsigned shift = GA2_DISC_IS(EIGOU_1) ? 4u : 0u;
    const uint32_t t3 = field<uint32_t>(object, 0x60 + shift);
    const uint32_t t0Field = field<uint32_t>(object, 0x1c0);
    const uint32_t t2Field = field<uint32_t>(object, 0x1b4);

    const uint32_t first = mulLo(v0 >> 4, v1);
    const uint32_t second = mulLo(v0, v1);
    uint32_t a2 = add32(static_cast<uint32_t>(input), 0x3fu);
    const uint32_t a0 = add32(static_cast<uint32_t>(input), 0x7eu);
    if (static_cast<int32_t>(a2) < 0)
        a2 = a0;
    a2 = align64(a2);

    uint32_t a1 = mulLo(first >> 4, t3);
    uint32_t a0calc = ((second << 3) + second) >> 1;
    uint32_t t1 = t0Field << 4;
    uint32_t t0 = t0Field << 10;
    uint32_t t2 = t2Field << 1;

    field<uint32_t>(object, 0) = 1u;
    field<uint32_t>(object, 0x54 + shift) = a2;
    field<uint32_t>(object, 0x58 + shift) = a2;
    field<uint32_t>(object, 0x5c + shift) = a2;

    a1 = (a2 + (a1 << 10));
    const uint32_t row0 = round64(a1, 0x3fu, 0x7eu);
    t1 = add32(row0, t1);
    field<uint32_t>(object, 0x78 + shift) = row0;

    const uint32_t row1 = round64(t1, 0x4fu, 0x8eu);
    a0calc = add32(row1, a0calc);
    field<uint32_t>(object, 0x50) = row1;

    const uint32_t row2 = round64(a0calc, 0x283fu, 0x287eu);
    t0 = add32(row2, t0);
    field<uint32_t>(object, 0x7c + shift) = row2;

    const uint32_t row3 = round64(t0, 0x3fu, 0x7eu);
    t2 = add32(row3, t2);
    field<uint32_t>(object, 0x80 + shift) = row3;

    const uint32_t row4 = round64(t2, 0x3fu, 0x7eu);
    const uint32_t result = round64(row4, 0x4fu, 0x8eu);
    field<uint32_t>(object, 0x84 + shift) = row4;
    if (auto *ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_RebuildStaticLayout_C05012)
    {
        const auto set = [&](unsigned reg, uint32_t v) {
            ::ga2::abi::setScalarReg(ctx->r[reg], static_cast<int32_t>(v));
        };
        // MULT1 holds the full area. The second MULT overwrites the first HI/LO pair.
        const int64_t area = int64_t(int32_t(v0)) * int32_t(v1);
        const int64_t scaled = int64_t(first >> 4) * int32_t(t3);
        ctx->lo1 = static_cast<int32_t>(area);
        ctx->hi1 = static_cast<int32_t>(area >> 32);
        ctx->lo = static_cast<int32_t>(scaled);
        ctx->hi = static_cast<int32_t>(scaled >> 32);
        set(3, row4);
        set(4, static_cast<int32_t>(row4 + 0x4fu) < 0);
        set(5, row4 + 0x8eu);
        set(6, a2);
        set(7, object.addr);
        set(8, t0 + 0x7eu);
        set(9, t1 + 0x8eu);
        set(10, t2 + 0x7eu);
        set(11, t3);
        ctx->branch_pc = kAddr_Game_RebuildStaticLayout_C05012 + 0x130u;
        ctx->in_delay_slot = false;
    }
    field<uint32_t>(gptr<void>(row4), 0) = result;
    return static_cast<int32_t>(result);
}

// orig zettai 0x00246290, mugen-1 0x0025fe90, mugen-2 0x00247d40, eigou-1 0x0026cbd0, eigou-2 0x00260f00; cluster C05081
// Builds a sequence of IPU DMA tags, writes the three hardware registers through ga2::store, and starts the channel.
int32_t Game_BuildIpuDma_C05081(gptr<void> self)
{
    const int32_t count = field<int32_t>(self, 8);
    field<uint32_t>(self, 0x44) = 1u;
    field<uint32_t>(self, 0x0c) = 0u;
    field<uint32_t>(self, 0x10) = 0u;
    field<uint32_t>(self, 0x14) = 0u;
    uint32_t index = 0u;
    const uint32_t src = field<uint32_t>(self, 0);
    const uint32_t dst = field<uint32_t>(self, 4);
    if (count > 0)
    {
        do
        {
            const uint32_t sourceTag = (src + (index << 10)) & 0x0fffffffu;
            const uint32_t tag = dst + (index << 4);
            Dma_PackTagAddrIdQwc(gptr<uint64_t>(tag), sourceTag, 3u, 0x40u);
            index += 1u;
        } while (static_cast<int32_t>(index) < count);
    }
    const uint32_t endTag = dst + (index << 4);
    Dma_PackTagAddrIdQwc(gptr<uint64_t>(endTag), dst & 0x0fffffffu, 2u, 0u);
    ::ga2::store<uint32_t>(0x1000b420u, 0u);
    ::ga2::store<uint32_t>(0x1000b410u, src & 0x0fffffffu);
    ::ga2::store<uint32_t>(0x1000b430u, dst & 0x0fffffffu);
    Dma_WriteToIpuChcr(5u);
    return 1;
}

GA2_END_DISC_NS
