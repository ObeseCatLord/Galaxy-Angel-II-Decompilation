// Standalone Wave C4 common leaves translated from the five original listings.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <bit>

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t readReg(const R5900Context *ctx, unsigned n)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[n]));
    }
    void writeReg(R5900Context *ctx, unsigned n, uint64_t value)
    {
        ::ga2::abi::setScalarReg(ctx->r[n], value);
    }
    uint64_t sx32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
    void finish(uint32_t entry, uint32_t jrOffset)
    {
        auto *const ctx = ::ga2::g_env.ctx;
        if (ctx && ctx->pc == entry)
        {
            ctx->branch_pc = entry + jrOffset;
            ctx->pc = static_cast<uint32_t>(readReg(ctx, 31));
            ctx->in_delay_slot = false;
        }
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDeviceTable = 0x007e9360u;
    constexpr uint32_t kDeviceBits = 0x002b6858u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kDeviceTable = 0x00506ea0u;
    constexpr uint32_t kDeviceBits = 0x002d2d58u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDeviceTable = 0x007eafe0u;
    constexpr uint32_t kDeviceBits = 0x002b8358u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDeviceTable = 0x00515720u;
    constexpr uint32_t kDeviceBits = 0x002e0dd8u;
#else
    constexpr uint32_t kDeviceTable = 0x00508320u;
    constexpr uint32_t kDeviceBits = 0x002d3dd8u;
#endif
}

// orig: C00337, C00338, C00339. The source word is sign-extended by LW, then NOR/AND use 64-bit GPRs.
uint32_t CDeviceController_vfn_5(::ga2::gptr<void> self, uint64_t mask)
{
    const uint32_t scaled = static_cast<uint32_t>(::ga2::field<int32_t>(self, 4)) << 2;
    const uint32_t slot = kDeviceTable + scaled;
    const uint64_t word = sx32(::ga2::load<uint32_t>(slot));
    const uint64_t result = (~word) & mask;
    const uint32_t answer = result != 0;
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_CDeviceController_vfn_5)
    {
        writeReg(ctx, 3, sx32(scaled));
        writeReg(ctx, 2, answer);
    }
    finish(kAddr_CDeviceController_vfn_5, 0x1cu);
    return answer;
}

uint32_t CDeviceController_vfn_6(::ga2::gptr<void> self, uint64_t mask)
{
    const uint32_t scaled = static_cast<uint32_t>(::ga2::field<int32_t>(self, 4)) << 2;
    const uint32_t slot = kDeviceTable + scaled + 0x10u;
    const uint64_t word = sx32(::ga2::load<uint32_t>(slot));
    const uint32_t answer = (((~word) & mask) != 0);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_CDeviceController_vfn_6)
    {
        writeReg(ctx, 3, sx32(scaled));
        writeReg(ctx, 2, answer);
    }
    finish(kAddr_CDeviceController_vfn_6, 0x1cu);
    return answer;
}

uint32_t CDeviceController_vfn_7(::ga2::gptr<void> self, uint64_t mask)
{
    const uint32_t scaled = static_cast<uint32_t>(::ga2::field<int32_t>(self, 4)) << 2;
    const uint32_t slot = kDeviceTable + scaled + 0x20u;
    const uint64_t word = sx32(::ga2::load<uint32_t>(slot));
    const uint32_t answer = (((~word) & mask) != 0);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_CDeviceController_vfn_7)
    {
        writeReg(ctx, 3, sx32(scaled));
        writeReg(ctx, 2, answer);
    }
    finish(kAddr_CDeviceController_vfn_7, 0x1cu);
    return answer;
}

void CDeviceController_vfn_9(::ga2::gptr<void> self, uint64_t mask)
{
    const uint32_t scaled = static_cast<uint32_t>(::ga2::field<int32_t>(self, 4)) << 2;
    const uint32_t address = kDeviceBits + scaled;
    const uint64_t inverted = ~mask;
    const uint64_t old = sx32(::ga2::load<uint32_t>(address));
    const uint64_t value = old & inverted;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_CDeviceController_vfn_9)
    {
        writeReg(ctx, 1, sx32(kDeviceBits));
        writeReg(ctx, 2, sx32(address));
        writeReg(ctx, 3, value);
        writeReg(ctx, 5, inverted);
    }
    finish(kAddr_CDeviceController_vfn_9, 0x20u);
}

void CDeviceController_vfn_10(::ga2::gptr<void> self, uint64_t mask)
{
    const uint32_t scaled = static_cast<uint32_t>(::ga2::field<int32_t>(self, 4)) << 2;
    const uint32_t address = kDeviceBits + scaled;
    const uint64_t old = sx32(::ga2::load<uint32_t>(address));
    const uint64_t value = old | mask;
    ::ga2::store<uint32_t>(address, static_cast<uint32_t>(value));
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_CDeviceController_vfn_10)
    {
        writeReg(ctx, 1, sx32(kDeviceBits));
        writeReg(ctx, 3, sx32(address));
        writeReg(ctx, 2, value);
    }
    finish(kAddr_CDeviceController_vfn_10, 0x1cu);
}

// orig C00124: two words copied to self+0x40; loop temporaries are caller-visible at JR.
void Common_CopyTwoWords_C00124(::ga2::gptr<void> self, ::ga2::gptr<const uint32_t> source)
{
    auto *ctx = ::ga2::g_env.ctx;
    if (!ctx || ctx->pc != kAddr_Common_CopyTwoWords_C00124)
    {
        for (uint32_t i = 0; i != 2; ++i)
        {
            const uint32_t value = ::ga2::load<uint32_t>(source.addr + i * 4u);
            ::ga2::store<uint32_t>(self.addr + 0x40u + i * 4u, value);
        }
        return;
    }

    // First loop pass through the taken BNEZ delay-slot store.
    const uint64_t originalSource = readReg(ctx, 5);
    const uint32_t dstBase = self.addr + 0x40u;
    const uint32_t first = ::ga2::load<uint32_t>(source.addr);
    ::ga2::store<uint32_t>(dstBase, first);
    writeReg(ctx, 8, originalSource); // t0 = a1
    writeReg(ctx, 7, sx32(dstBase)); // a3 = a0 + 0x40
    writeReg(ctx, 6, 1u);             // a2 = 1
    writeReg(ctx, 2, sx32(dstBase)); // v0 = a3 + 0
    writeReg(ctx, 3, sx32(source.addr));
    writeReg(ctx, 4, sx32(first));    // a0 = lw(source)
    writeReg(ctx, 5, 1u);             // a1 = sltiu(a2, 2)
    ctx->branch_pc = kAddr_Common_CopyTwoWords_C00124 + 0x28u;
    ctx->pc = kAddr_Common_CopyTwoWords_C00124 + 0x10u;
    ctx->in_delay_slot = false;
    if (::ga2::g_env.runtime)
        ::ga2::abi::spin(32u);

    // The checkpoint may have replaced the context or changed live loop operands.
    ctx = ::ga2::g_env.ctx;
    if (!ctx)
        return;
    const uint32_t liveSource = static_cast<uint32_t>(readReg(ctx, 8));
    const uint32_t liveDestination = static_cast<uint32_t>(readReg(ctx, 7));
    const uint32_t offset = static_cast<uint32_t>(readReg(ctx, 6)) << 2;
    const uint32_t second = ::ga2::load<uint32_t>(liveSource + offset);
    ::ga2::store<uint32_t>(liveDestination + offset, second);
    writeReg(ctx, 6, 2u);
    writeReg(ctx, 2, sx32(liveDestination + offset));
    writeReg(ctx, 3, sx32(liveSource + offset));
    writeReg(ctx, 4, sx32(second));
    writeReg(ctx, 5, 0u);
    ctx->branch_pc = kAddr_Common_CopyTwoWords_C00124 + 0x28u;
    ctx->pc = static_cast<uint32_t>(readReg(ctx, 31));
    ctx->in_delay_slot = false;
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig C00957; absent from Zettai and Mugen-2.
void Common_InitSoundGlobals_C00957(uint32_t arg)
{
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t argSlot = 0x00508884u, flagSlot = 0x002d8f88u, countSlot = 0x002d8f84u;
    constexpr uint32_t stateA = 0x002d8f9cu, stateB = 0x002d8f98u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t argSlot = 0x00517104u, flagSlot = 0x002e7008u, countSlot = 0x002e7004u;
    constexpr uint32_t stateA = 0x002e701cu, stateB = 0x002e7018u;
#else
    constexpr uint32_t argSlot = 0x00509d04u, flagSlot = 0x002da008u, countSlot = 0x002da004u;
    constexpr uint32_t stateA = 0x002da01cu, stateB = 0x002da018u;
#endif
    ::ga2::store<uint32_t>(argSlot, arg);
    ::ga2::store<uint32_t>(flagSlot, 0x43u);
    ::ga2::store<uint32_t>(countSlot, 7u);
    ::ga2::store<uint32_t>(stateA, 0xffffffffu);
    ::ga2::store<uint32_t>(stateB, 0xffffffffu);
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Common_InitSoundGlobals_C00957)
    {
        writeReg(ctx, 10, 0xffffffffffffffffull);
        writeReg(ctx, 8, 0x00510000u);
        writeReg(ctx, 9, 0x002e0000u);
        writeReg(ctx, 6, 0x43u);
        writeReg(ctx, 7, 0x002e0000u);
        writeReg(ctx, 2, 7u);
        writeReg(ctx, 3, 0x002e0000u);
        writeReg(ctx, 5, 0x002e0000u);
    }
    finish(kAddr_Common_InitSoundGlobals_C00957, 0x30u);
}
#endif

// orig C00606. State 0/1 enables two signed-word to single-precision conversions.
uint32_t Common_SetFloatPairIfState0Or1_C00606(uint64_t, ::ga2::gptr<void> self, int32_t first, int32_t second)
{
    const uint32_t stateWord = self.addr ? ::ga2::load<uint32_t>(self.addr + 8u) : 0u;
    const uint64_t state = sx32(stateWord); // LW sign-extends before XOR and SLTU.
    const bool accepted = self.addr && stateWord < 2u;
    const float f1 = static_cast<float>(first);
    const float f0 = static_cast<float>(second);
    if (accepted)
    {
        ::ga2::store<float>(self.addr + 0x44u, f1);
        ::ga2::store<float>(self.addr + 0x48u, f0);
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Common_SetFloatPairIfState0Or1_C00606)
    {
        if (!self.addr)
            writeReg(ctx, 2, 0u);
        else
        {
            const uint64_t v1 = state ^ 1u;
            const uint32_t a0 = state != 0u && v1 != 0u;
            writeReg(ctx, 2, accepted ? 1u : 0u);
            writeReg(ctx, 3, v1);
            writeReg(ctx, 4, a0);
            if (accepted)
            {
                ctx->f[1] = f1;
                ctx->f[0] = f0;
            }
        }
    }
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Common_SetFloatPairIfState0Or1_C00606)
    {
        ctx->pc = static_cast<uint32_t>(readReg(ctx, 31));
        ctx->in_delay_slot = false;
        ctx->branch_pc = !self.addr ? kAddr_Common_SetFloatPairIfState0Or1_C00606
                                    : kAddr_Common_SetFloatPairIfState0Or1_C00606 + 0x1cu;
    }
    return accepted ? 1u : 0u;
}

// orig C00622. All saves are restored or confined to the dead 0x40-byte frame.
void Common_SaveRestoreTemps_C00622()
{
    if (auto *const ctx = ::ga2::g_env.ctx; ctx && ctx->pc == kAddr_Common_SaveRestoreTemps_C00622)
    {
        const uint32_t sp = static_cast<uint32_t>(readReg(ctx, 29));
        const uint32_t frame = sp - 0x40u;
        ::ga2::store<uint32_t>(frame + 0x24u, std::bit_cast<uint32_t>(ctx->f[19]));
        ::ga2::store<uint64_t>(frame + 0x28u, readReg(ctx, 9));
        ::ga2::store<uint64_t>(frame + 0x30u, readReg(ctx, 10));
        ::ga2::store<uint64_t>(frame + 0x38u, readReg(ctx, 11));
        for (unsigned i = 0; i != 7; ++i)
            ::ga2::store<uint32_t>(frame + 8u + i * 4u, std::bit_cast<uint32_t>(ctx->f[12u + i]));
        writeReg(ctx, 29, sx32(frame));
        writeReg(ctx, 29, sx32(sp));
    }
    finish(kAddr_Common_SaveRestoreTemps_C00622, 0x30u);
}

GA2_END_DISC_NS
