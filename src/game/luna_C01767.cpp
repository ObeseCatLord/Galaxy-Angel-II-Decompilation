// Translate C01767's two point-to-triangle-list searches and its ID-pair lookup.
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/fpu.h"
#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    constexpr float F(uint32_t bits) { return __builtin_bit_cast(float, bits); }
    constexpr float kThousandth = F(0x3a83126eu);
    static_assert(__builtin_bit_cast(uint32_t, kThousandth) == 0x3a83126eu);

    inline int32_t cellOf(int32_t v, int32_t size)
    {
        const uint32_t half = static_cast<uint32_t>(size) + (static_cast<uint32_t>(size) >> 31);
        const int32_t c = static_cast<int32_t>(static_cast<uint32_t>(v) + (static_cast<uint32_t>(static_cast<int32_t>(half) >> 1)));
        return (c < 0 ? static_cast<int32_t>(static_cast<uint32_t>(c) + 7u) : c) >> 3;
    }

    uint32_t testGridTriangle(uint32_t self, uint32_t payload, float x, float y)
    {
        constexpr uint32_t entry = kAddr_Game_PointInTriangle;
        constexpr uint32_t orientEntry = kAddr_Math_Orient2D;
        auto *ctx = ::ga2::g_env.ctx;
        const auto getLo = [](unsigned r) {
            return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[r]));
        };
        const auto setLo = [](unsigned r, uint64_t value) {
            ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[r], value);
        };
        const uint32_t oldSp = static_cast<uint32_t>(getLo(29));
        const uint32_t sp = oldSp - 0x40u;
        const uint64_t oldS0 = getLo(16), oldS1 = getLo(17), oldRa = getLo(31);
        const float oldF20 = ctx->f[20], oldF21 = ctx->f[21], oldF22 = ctx->f[22], oldF23 = ctx->f[23];
        const auto fpBits = [](float value) { uint32_t bits; std::memcpy(&bits, &value, 4); return bits; };
        const auto fpFromBits = [](uint32_t bits) { float value; std::memcpy(&value, &bits, 4); return value; };

        setLo(29, sp);
        ::ga2::at<uint64_t>(sp + 0x00u) = oldS0;
        setLo(16, self);
        ::ga2::at<uint64_t>(sp + 0x08u) = oldS1;
        setLo(17, payload);
        ::ga2::at<uint32_t>(sp + 0x30u) = fpBits(oldF23);
        ::ga2::at<uint32_t>(sp + 0x28u) = fpBits(oldF22);
        ::ga2::at<uint32_t>(sp + 0x20u) = fpBits(oldF21);
        ctx->f[21] = y;
        ::ga2::at<uint32_t>(sp + 0x18u) = fpBits(oldF20);
        ctx->f[20] = x;
        ::ga2::at<uint64_t>(sp + 0x10u) = oldRa;
        ctx->f[23] = 0.0f;

        const auto orientCall = [&](uint32_t jalOffset, uint32_t returnOffset,
                                    float argX0, float argY0, float argX1, float argY1) -> float {
            auto *live = ::ga2::g_env.ctx;
            setLo(4, self);
            live->f[12] = argX0;
            live->f[13] = argY0;
            live->f[14] = argX1;
            live->f[15] = argY1;
            live->f[16] = live->f[20];
            live->f[17] = live->f[21];
            setLo(31, entry + returnOffset);
            live->pc = orientEntry;
            live->branch_pc = entry + jalOffset;
            live->in_delay_slot = false;
            if (::ga2::g_env.runtime)
                ::ga2::abi::spin(8u); // generated JAL dispatch charge for C01772

            // C01772 is a eight-instruction leaf: preserve its exact scalar FP destinations and
            // arithmetic order while invoking the named native edge-function implementation.
            const float x0 = live->f[12], y0 = live->f[13];
            const float x1 = live->f[14], y1 = live->f[15];
            const float px = live->f[16], py = live->f[17];
            live->f[15] = y1 - y0; // SUB.S f15,f15,f13
            live->f[16] = x0 - px; // SUB.S f16,f12,f16
            live->f[0] = x1 - x0;  // SUB.S f0,f14,f12
            live->f[17] = py - y0; // SUB.S f17,f17,f13
            live->f[15] = live->f[15] * live->f[16];
            live->f[0] = live->f[0] * live->f[17];
            live->f[0] = Math_Orient2D(x0, y0, x1, y1, px, py); // JR delay-slot ADD.S result
            live->pc = entry + returnOffset;
            live->branch_pc = orientEntry + 0x18u; // C01772 JR with ADD.S f0,f0,f15 in its delay slot.
            live->in_delay_slot = false;
            return live->f[0];
        };

        const float edge0 = orientCall(0x48u, 0x50u,
            ::ga2::field<float>(gptr<void>(payload), 0x00u),
            ::ga2::field<float>(gptr<void>(payload), 0x08u),
            ::ga2::field<float>(gptr<void>(payload), 0x10u),
            ::ga2::field<float>(gptr<void>(payload), 0x18u));
        ctx = ::ga2::g_env.ctx;
        setLo(4, self);
        ctx->f[12] = ::ga2::field<float>(gptr<void>(payload), 0x10u);
        ctx->f[13] = ::ga2::field<float>(gptr<void>(payload), 0x18u);
        ctx->f[14] = ::ga2::field<float>(gptr<void>(payload), 0x20u);
        ctx->f[15] = ::ga2::field<float>(gptr<void>(payload), 0x28u);
        ctx->f[16] = ctx->f[20];
        ctx->f[17] = ctx->f[21];
        ctx->f[22] = edge0;
        const float edge1 = orientCall(0x6cu, 0x74u,
            ctx->f[12], ctx->f[13], ctx->f[14], ctx->f[15]);
        ctx = ::ga2::g_env.ctx;
        ctx->f[0] = ctx->f[22] * edge1;
        ctx->f[16] = ctx->f[20];
        ctx->f[17] = ctx->f[21];
        setLo(2, 0u);
        ctx->fcr31 = (ctx->f[0] < ctx->f[23])
            ? (ctx->fcr31 | 0x00800000u) : (ctx->fcr31 & ~0x00800000u);
        uint32_t result = 0u;
        if ((ctx->fcr31 & 0x00800000u) == 0u)
        {
            ctx->f[15] = ::ga2::field<float>(gptr<void>(payload), 0x08u);
            const float edge2 = orientCall(0x9cu, 0xa4u,
                ::ga2::field<float>(gptr<void>(payload), 0x20u),
                ::ga2::field<float>(gptr<void>(payload), 0x28u),
                ::ga2::field<float>(gptr<void>(payload), 0x00u),
                ::ga2::field<float>(gptr<void>(payload), 0x08u));
            ctx = ::ga2::g_env.ctx;
            ctx->f[0] = ctx->f[22] * edge2;
            ctx->fcr31 = (ctx->f[0] < ctx->f[23])
                ? (ctx->fcr31 | 0x00800000u) : (ctx->fcr31 & ~0x00800000u);
            result = (ctx->fcr31 & 0x00800000u) ? 0u : 1u;
        }
        setLo(2, result); // branch-delay result convention: v0 is zero or one.

        ctx = ::ga2::g_env.ctx;
        setLo(16, ::ga2::at<uint64_t>(sp + 0x00u));
        setLo(17, ::ga2::at<uint64_t>(sp + 0x08u));
        setLo(31, ::ga2::at<uint64_t>(sp + 0x10u));
        ctx->f[23] = fpFromBits(::ga2::at<uint32_t>(sp + 0x30u));
        ctx->f[22] = fpFromBits(::ga2::at<uint32_t>(sp + 0x28u));
        ctx->f[21] = fpFromBits(::ga2::at<uint32_t>(sp + 0x20u));
        ctx->f[20] = fpFromBits(::ga2::at<uint32_t>(sp + 0x18u));
        setLo(29, sp + 0x40u);
        ctx->pc = static_cast<uint32_t>(getLo(31));
        ctx->branch_pc = entry + 0xd4u; // C01771 JR; ADDIU sp,sp,0x40 is its delay slot.
        ctx->in_delay_slot = false;
        return result;
    }
}

// orig zettai 0x00166be8, mugen-1 0x00171548, mugen-2 0x00168688, eigou-1 0x00175218, eigou-2 0x00172068; cluster 1767
// Searches the grid lists for both points; on a differing payload word +0x3c, looks up and writes a three-float result.
uint32_t Game_ResolveGridTransition_C01767(gptr<void> self, gptr<float> out, gptr<float> pointA, gptr<float> pointB)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kColumns = 0x14;
    constexpr uint32_t kStride = 0x0c;
    constexpr uint32_t kPairTable = 0x20;
    constexpr uint32_t kRecords = 0x10;
#else
    constexpr uint32_t kColumns = 0x1c;
    constexpr uint32_t kStride = 0x14;
    constexpr uint32_t kPairTable = 0x28;
    constexpr uint32_t kRecords = 0x18;
#endif
    constexpr bool familyA = GA2_FAMILY_IS(A);
    constexpr uint32_t entry = kAddr_Game_ResolveGridTransition_C01767;
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::GuestFrame frame(0xb0);
    const uint32_t sp = frame.addr();
    const auto set = [ctx](unsigned i, uint32_t value) {
        ::ga2::abi::setScalarReg(ctx->r[i], uint64_t(int64_t(int32_t(value))));
    };
    const auto edge = [&](uint32_t target, uint32_t branch, uint32_t cycles) {
        ctx->pc = target;
        ctx->branch_pc = entry + branch;
        ctx->in_delay_slot = false;
        if (::ga2::g_env.runtime) ::ga2::abi::spin(cycles);
    };
    constexpr unsigned saved[] = {16, 17, 18, 19, 20, 21, 22, 23, 30, 31};
    for (unsigned i = 0; i < 10; ++i)
        ::ga2::store<uint64_t>(sp + 0x50u + i * 8u, _mm_cvtsi128_si64(ctx->r[saved[i]]));
    ::ga2::store<float>(sp + 0xa0u, ctx->f[20]);
    ::ga2::store<float>(sp + 0xa8u, ctx->f[21]);
    set(16, self.addr);
    set(familyA ? 18 : 20, pointB.addr);
    set(familyA ? 20 : 22, out.addr);
    set(familyA ? 21 : 19, sp + 0x10u);
    set(30, ~0u);
    ::ga2::store<uint32_t>(sp + 0x40u, ~0u);

    const auto find = [&](gptr<float> point, bool second) -> uint32_t {
        set(1, 0x3a83126eu);
        ctx->f[2] = kThousandth;
        ctx->f[1] = point[2];
        ctx->f[21] = point[0] * kThousandth;
        ctx->f[20] = point[2] * kThousandth;
        const int32_t x = ::ga2::cvtWS(ctx->f[21]), y = ::ga2::cvtWS(ctx->f[20]);
        ctx->f[0] = F(uint32_t(y));
        const int32_t sx = field<int32_t>(self, 4), sy = field<int32_t>(self, 8);
        int32_t cx = cellOf(x, sx), cy = cellOf(y, sy);
        const uint32_t roundedY = uint32_t(y) + uint32_t(sy / 2) + 7u;
        if (familyA)
        {
            set(6, second ? uint32_t(x) + uint32_t(sx / 2) + 7u : uint32_t(cy));
            if (!second)
            {
                set(8, sy / 2);
                set(9, uint32_t(sy) >> 31);
            }
        }
        else
        {
            const int32_t maxX = field<int32_t>(self, 0xc) - 1;
            const int32_t maxY = field<int32_t>(self, 0x10) - 1;
            if (cx >= maxX) cx = maxX;
            if (cy >= maxY) cy = maxY;
            set(5, cy < 0);
            if (cx < 0) cx = 0;
            if (cy < 0) cy = 0;
            set(6, roundedY);
            set(second ? 8 : 9, maxX);
            set(second ? 7 : 8, maxY);
        }
        const uint32_t offX = uint32_t(cx) << 2, offY = uint32_t(cy) << 3;
        const uint32_t col = field<uint32_t>(self, kColumns) + offX;
        set(17, offY);
        set(second ? (familyA ? 21 : 19) : (familyA ? 19 : 18), offX);
        set(second ? (familyA ? 7 : 9) : 10, col);
        const uint32_t slot = sp + (second ? 0x20u : 0u);
        if (second)
        {
            set(familyA ? 22 : 21, slot);
            set(23, slot + 0x10u);
        }
        uint32_t cell = ::ga2::load<uint32_t>(col) + offY;
        uint32_t head = ::ga2::load<uint32_t>(cell + 4u);
        uint32_t node = ::ga2::load<uint32_t>(head);
        set(3, node);
        set(4, cell);
        ::ga2::store<uint32_t>(slot, node);
        ::ga2::store<uint32_t>(slot + 0x10u, head);
        if (second)
        {
            set(familyA ? 4 : 5, head);
            if (familyA) set(5, cell);
            if (node != head) set(familyA ? 19 : 18, slot);
        }
        bool first = true;
        while (node != head)
        {
            if (!second)
            {
                set(2, head);
                set(3, node);
                set(5, ::ga2::load<uint32_t>(node + 8u));
                edge(entry + (familyA ? 0xf0u : 0x120u), familyA ? 0x130u : 0x160u, 32u);
            }
            set(4, self.addr);
            set(2, second ? node : head);
            if (second && !first)
                edge(entry + (familyA ? 0x240u : 0x290u), familyA ? 0x280u : 0x2d0u, 32u);
            const uint32_t payload = ::ga2::load<uint32_t>(node + 8u);
            set(5, payload);
            ctx->f[12] = ctx->f[21];
            ctx->f[13] = ctx->f[20];
            const uint32_t call = second ? (familyA ? 0x248u : 0x298u) : (familyA ? 0xf8u : 0x128u);
            set(31, entry + call + 8u);
            edge(kAddr_Game_PointInTriangle, call, 8u);
            if (testGridTriangle(self.addr, payload, ctx->f[12], ctx->f[13]))
            {
                set(2, node);
                if (second)
                    edge(entry + (familyA ? 0x170u : 0x190u), familyA ? 0x250u : 0x2a0u, 32u);
                const uint32_t id = ::ga2::load<uint32_t>(payload + 0x3cu);
                if (second)
                {
                    set(3, payload);
                    set(30, id);
                }
                else
                {
                    set(3, id);
                    ::ga2::store<uint32_t>(sp + 0x40u, id);
                    edge(entry + (familyA ? 0x138u : 0x168u), familyA ? 0x168u : 0x188u, 32u);
                }
                return id;
            }
            if (second) set(5, node);
            node = ::ga2::load<uint32_t>(node);
            cell = ::ga2::load<uint32_t>(field<uint32_t>(self, kColumns) + offX) + offY;
            head = ::ga2::load<uint32_t>(cell + 4u);
            ::ga2::store<uint32_t>(slot, node);
            ::ga2::store<uint32_t>(slot + 0x10u, head);
            set(4, second ? self.addr : node);
            set(3, second ? cell : node);
            first = false;
        }
        return ~0u;
    };
    const uint32_t a = find(pointA, false);
    set(3, a);
    const uint32_t b = a == ~0u ? ~0u : find(pointB, true);
    const uint32_t result = a != ~0u && b != ~0u;
    if (!result || a == b)
    {
        if (result) set(3, a);
        if (familyA)
        {
            ctx->f[0] = pointB[0];
            out[0] = ctx->f[0];
            ctx->f[1] = pointB[1];
            out[1] = ctx->f[1];
            ctx->f[0] = pointB[2];
            out[2] = ctx->f[0];
        }
        else
        {
            ctx->r[25] = ::ga2::load128(pointB.addr);
            ::ga2::store128(out.addr, ctx->r[25]);
        }
    }
    else
    {
        const int64_t product = int64_t(int32_t(a)) * field<int32_t>(self, kStride);
        ctx->lo = uint64_t(int64_t(int32_t(product)));
        ctx->hi = uint64_t(int64_t(int32_t(product >> 32)));
        const uint32_t index = uint32_t(product) + b;
        const uint32_t address = field<uint32_t>(self, kPairTable) + index;
        const uint32_t base = field<uint32_t>(self, kRecords);
        const uint32_t record = base + uint32_t(::ga2::load<uint8_t>(address)) * 0x40u;
        set(1, 0x447a0000u);
        set(3, record);
        set(4, address);
        set(5, index);
        set(6, base);
        ctx->f[2] = 1000.f;
        for (unsigned i = 0; i < 3; ++i)
        {
            ctx->f[i & 1] = ::ga2::load<float>(record + 0x30u + i * 4u) * ctx->f[2];
            out[i] = ctx->f[i & 1];
        }
    }
    for (unsigned i = 0; i < 10; ++i)
        ::ga2::abi::setScalarReg(ctx->r[saved[i]], ::ga2::load<uint64_t>(sp + 0x50u + i * 8u));
    ctx->f[20] = ::ga2::load<float>(sp + 0xa0u);
    ctx->f[21] = ::ga2::load<float>(sp + 0xa8u);
    ctx->branch_pc = entry + (familyA ? 0x35cu : 0x394u);
    ctx->pc = uint32_t(_mm_cvtsi128_si64(ctx->r[31]));
    ctx->in_delay_slot = false;
    set(2, result);
    return result;
}
GA2_END_DISC_NS
