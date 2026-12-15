// Small common leaves with directly specified loads and stores.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t reg64(const R5900Context *ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[index]));
    }

    void finishLeaf(uint32_t entry)
    {
        R5900Context *const ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry; // JR's delay instruction is the only instruction in the body.
            ctx->pc = static_cast<uint32_t>(reg64(ctx, 31u));
            ctx->in_delay_slot = false;
        }
    }
}

// orig zettai 0x00289c70, mugen-2 0x0028b780; cluster C07274
// Loads the word at self+0x160 in the JR delay slot.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
uint32_t Game_GetWord160_C07274(::ga2::gptr<void> self)
{
    const uint32_t value = ::ga2::load<uint32_t>(self.addr + 0x160u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_GetWord160_C07274)
        ::ga2::abi::setScalarReg(ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    finishLeaf(kAddr_Game_GetWord160_C07274);
    return value;
}
#endif

// orig zettai 0x00289ef0, mugen-2 0x0028ba00; cluster C07275
// Stores the second argument at self+0x6f4 in the JR delay slot.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void Game_SetWord6F4_C07275(::ga2::gptr<void> self, uint32_t value)
{
    ::ga2::store<uint32_t>(self.addr + 0x6f4u, value);
    finishLeaf(kAddr_Game_SetWord6F4_C07275);
}
#endif

// orig zettai 0x0028e858, mugen-2 0x00290368; cluster C07279
// Loads the float at self+0xae8 into the return FPU register in the JR delay slot.
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
float Game_GetFloatAE8_C07279(::ga2::gptr<void> self)
{
    const float value = ::ga2::load<float>(self.addr + 0xae8u);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Game_GetFloatAE8_C07279)
        std::memcpy(&ctx->f[0], &value, sizeof(value));
    finishLeaf(kAddr_Game_GetFloatAE8_C07279);
    return value;
}
#endif
namespace
{
    uint32_t d5low(unsigned index)
    {
        return static_cast<uint32_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    uint64_t d5sign(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    void d5set(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    bool d5entered(uint32_t entry)
    {
        const auto *ctx = ::ga2::g_env.ctx;
        return ctx && ctx->pc == entry;
    }

    void d5return(uint32_t entry, uint32_t jrOffset, bool direct)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (direct && ctx)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->pc = d5low(31u);
            ctx->in_delay_slot = false;
        }
    }
}

// orig zettai 0x00261948, mugen-1 0x0027d550, mugen-2 0x002633f8, eigou-1 0x0028a2d0, eigou-2 0x0027e5c0; cluster C05553
// Decodes the listing's signed LEB128 value and returns the input pointer after its terminating byte.
::ga2::gptr<const uint8_t> Common_DecodeSleb128_C05553(::ga2::gptr<const uint8_t> src,
                                                       ::ga2::gptr<uint32_t> out)
{
    const uint32_t entry = kAddr_Common_DecodeSleb128_C05553;
    const bool direct = d5entered(entry);
    uint32_t cursor = direct ? d5low(4u) : src.addr;
    uint32_t output = direct ? d5low(5u) : out.addr;
    uint32_t shift = 0u;
    uint64_t accumulator = 0u;
    uint32_t byte = 0u;
    uint32_t part = 0u;

    for (;;)
    {
        byte = ::ga2::load<uint8_t>(cursor);
        cursor = static_cast<uint32_t>(cursor + 1u);
        part = static_cast<uint32_t>((byte & 0x7fu) << (shift & 0x1fu));
        const uint32_t continuation = byte & 0x80u;
        shift = static_cast<uint32_t>(shift + 7u);
        accumulator |= d5sign(part); // SLLV sign-extends its 32-bit result before the 64-bit OR.

        if (direct)
        {
            d5set(2u, d5sign(part));
            d5set(3u, continuation);
            d5set(4u, d5sign(cursor));
            d5set(6u, byte);
            d5set(7u, d5sign(shift));
            d5set(8u, accumulator);
        }

        if (continuation == 0u)
            break;
        if (direct)
        {
            auto *ctx = ::ga2::g_env.ctx;
            ctx->branch_pc = entry + 0x20u;
            ctx->pc = entry + 8u;
            ctx->in_delay_slot = false;
            if (::ga2::g_env.runtime)
                ::ga2::abi::spin(32u);
            ctx = ::ga2::g_env.ctx;
            // Resume with every register consumed by the loop reloaded from the live context.
            if (ctx)
            {
                cursor = d5low(4u);
                output = d5low(5u);
                byte = d5low(6u);
                shift = d5low(7u);
                part = d5low(2u);
                accumulator = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[8]));
            }
        }
    }

    if (shift < 32u && (byte & 0x40u) != 0u)
    {
        const uint32_t extension = 0xffffffffu << (shift & 0x1fu);
        accumulator |= d5sign(extension);
    }
    ::ga2::store<uint32_t>(output, static_cast<uint32_t>(accumulator));
    if (direct)
    {
        d5set(2u, d5sign(cursor)); // JR delay slot: daddu v0,a0,zero.
        d5set(3u, byte & 0x80u);
        d5set(4u, d5sign(cursor));
        d5set(6u, byte);
        d5set(7u, d5sign(shift));
        d5set(8u, accumulator);
    }
    d5return(entry, 0x50u, direct);
    return ::ga2::gptr<const uint8_t>(cursor);
}

// orig zettai 0x00207978, mugen-1 0x00221170, mugen-2 0x00209428, eigou-1 0x0022de70, eigou-2 0x002221e0; cluster C04215
// Appends one staffroll record using the listing's per-disc record stride and FPU stores.
void Game_AppendStaffrollAxlRecord_C04215(::ga2::gptr<void> self, uint64_t enabled,
                                          uint32_t payload, float f12, float f13,
                                          float f14, float f15, float f16,
                                          float f17, float f18)
{
    const uint32_t entry = kAddr_Game_AppendStaffrollAxlRecord_C04215;
    const bool direct = d5entered(entry);
    const uint64_t objectRaw = direct ? static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[4])) : self.addr;
    const uint64_t markerRaw = direct ? static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[5])) : enabled;
    const uint32_t object = static_cast<uint32_t>(objectRaw);
    const uint32_t marker = static_cast<uint32_t>(markerRaw);
    const uint32_t value = direct ? d5low(6u) : payload;
    uint32_t jrOffset = 0x5cu;
    if (direct)
    {
        if (markerRaw == 0u)
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            jrOffset = 4u;
#else
            jrOffset = 0u;
#endif
        }
        else
        {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            jrOffset = 0x18u;
#else
            jrOffset = 0x10u;
#endif
        }
    }
    if (direct)
    {
        f12 = ::ga2::g_env.ctx->f[12]; f13 = ::ga2::g_env.ctx->f[13];
        f14 = ::ga2::g_env.ctx->f[14]; f15 = ::ga2::g_env.ctx->f[15];
        f16 = ::ga2::g_env.ctx->f[16]; f17 = ::ga2::g_env.ctx->f[17];
        f18 = ::ga2::g_env.ctx->f[18];
        d5set(7u, objectRaw); // daddu a3,a0 preserves the full scalar register.
        if (GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
            d5set(8u, markerRaw); // daddu t0,a1 preserves the full scalar register.
    }

    if (markerRaw != 0u)
    {
        const uint32_t count = ::ga2::load<uint32_t>(object + 0x60u);
        const uint32_t capacity = ::ga2::load<uint32_t>(object + 0x5cu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        const uint32_t scaled8 = static_cast<uint32_t>(count << 3);
        if (direct) { d5set(2u, d5sign(count)); d5set(4u, d5sign(capacity)); d5set(3u, d5sign(scaled8)); }
        const uint32_t scaled7 = static_cast<uint32_t>(scaled8 - count);
        if (direct) d5set(5u, d5sign(scaled7)); // Branch delay slot also runs at capacity.
        if (count != capacity)
        {
            const uint32_t offset = static_cast<uint32_t>(scaled7 << 3);
            const uint32_t records = ::ga2::load<uint32_t>(object + 0x58u);
            const uint32_t record = static_cast<uint32_t>(records + offset);
            // Preserve the machine instruction store order for aliased record/global memory.
            ::ga2::store<uint32_t>(record + 8u, value);
            ::ga2::store<float>(record + 4u, f12);
            const uint32_t incremented = static_cast<uint32_t>(::ga2::load<uint32_t>(object + 0x60u) + 1u);
            ::ga2::store<float>(record + 0x28u, f13);
            ::ga2::store<uint32_t>(object + 0x60u, incremented);
            ::ga2::store<float>(records + offset + 0x34u, f16);
            ::ga2::store<uint32_t>(record, marker);
            ::ga2::store<float>(records + offset + 0x2cu, f14);
            ::ga2::store<float>(records + offset + 0x30u, f15);
            if (direct)
            {
                d5set(2u, d5sign(incremented)); d5set(3u, d5sign(record));
                d5set(4u, d5sign(records + offset)); d5set(5u, d5sign(records));
            }
        }
#else
        const uint32_t scaled64 = static_cast<uint32_t>(count << 6);
        if (direct) { d5set(2u, d5sign(count)); d5set(3u, d5sign(capacity)); d5set(8u, d5sign(scaled64)); }
        if (count != capacity)
        {
            const uint32_t records = ::ga2::load<uint32_t>(object + 0x58u);
            const uint32_t record = static_cast<uint32_t>(records + scaled64);
            ::ga2::store<uint32_t>(record + 8u, value);
            ::ga2::store<float>(record + 4u, f12);
            const uint32_t incremented = static_cast<uint32_t>(::ga2::load<uint32_t>(object + 0x60u) + 1u);
            ::ga2::store<float>(record + 0x28u, f13);
            const uint32_t side = static_cast<uint32_t>(records + scaled64);
            ::ga2::store<uint32_t>(object + 0x60u, incremented);
            ::ga2::store<float>(side + 0x3cu, f18);
            ::ga2::store<uint32_t>(record, marker);
            ::ga2::store<float>(side + 0x2cu, f14);
            ::ga2::store<float>(side + 0x30u, f15);
            ::ga2::store<float>(side + 0x34u, f16);
            ::ga2::store<float>(side + 0x38u, f17);
            if (direct)
            {
                d5set(2u, d5sign(records + scaled64)); d5set(3u, d5sign(incremented));
                d5set(4u, d5sign(record));
            }
        }
#endif
    }
    d5return(entry, jrOffset, direct);
}

GA2_END_DISC_NS
