#include <bit>
#include "ga2gen.h"

#include "ga2/data_addr_wave_t13.h"
#include "ga2/field.h"
#include "ga2/ee.h"
#include "runtime/ee_scheduler.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

void Game_SetWordMember_C01697(::ga2::gptr<void> self, uint32_t value);
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
void Game_StoreWordAndMaybeClear_C03197(::ga2::gptr<void> self, int64_t value);
#endif

namespace
{
    uint64_t scalar(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    uint32_t low32(uint64_t value) { return static_cast<uint32_t>(value); }

    void set64(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    void set32(unsigned index, uint32_t value)
    {
        set64(index, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }

    bool hasEntryContext(uint32_t entry)
    {
        return ::ga2::g_env.ctx && ::ga2::g_env.ctx->pc == entry;
    }

    uint32_t beginFrame(uint32_t entry, uint32_t savedRaOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->pc = entry;
        const uint32_t frameSp = low32(scalar(29u)) - 0x10u;
        set32(29u, frameSp);
        ::ga2::at<uint64_t>(frameSp + savedRaOffset) = scalar(31u);
        return frameSp;
    }

    void finishFrame(uint32_t entry, uint32_t frameSp, uint32_t savedRaOffset, uint32_t jrOffset)
    {
        auto *ctx = ::ga2::g_env.ctx;
        set64(31u, ::ga2::at<uint64_t>(frameSp + savedRaOffset));
        const uint32_t returnPc = low32(scalar(31u));
        set32(29u, frameSp + 0x10u);
        ctx->branch_pc = entry + jrOffset;
        ctx->in_delay_slot = false;
        ctx->pc = returnPc;
    }

    template <class Fn>
    void dispatchCall(uint32_t entry, uint32_t callOffset, uint32_t returnOffset, uint32_t target, Fn &&call)
    {
        auto *ctx = ::ga2::g_env.ctx;
        if (!ctx || ctx->pc != entry || !::ga2::g_env.runtime)
        {
            call();
            return;
        }

        auto &scheduler = ::ga2::g_env.runtime->eeScheduler();
        const uint64_t epoch = scheduler.fiberEpoch();
        set32(31u, entry + returnOffset); // JAL link (PC + 8)
        ctx->pc = target;
        ctx->branch_pc = entry + callOffset;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        call(); // Arguments are read from the resumed context by the caller's lambda.

        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + returnOffset;
        if (scheduler.fiberEpoch() != epoch && !scheduler.fiberVirtualPass(ctx))
        {
            scheduler.fiberRearmResumeThrow();
            throw EeDispatcherTransfer{};
        }
    }

    uint64_t setGameWord(uint32_t entry, uint32_t value)
    {
        const bool guest = hasEntryContext(entry);
        uint32_t frameSp = 0;
        if (guest)
        {
            frameSp = beginFrame(entry, 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            set32(2u, 0x002d0000u); // lui v0,0x2d
#else
            set32(2u, 0x002f0000u); // lui v0,0x2f
#endif
            set32(4u, ::ga2::at<uint32_t>(kData_GamePtr_2cca6c));
            set64(5u, value); // delay slot of JAL
        }
        if (guest)
            dispatchCall(entry, 0x10u, 0x18u, kAddr_Game_SetWordMember_C01697, [] {
                Game_SetWordMember_C01697(::ga2::gptr<void>(low32(scalar(4u))), static_cast<uint32_t>(scalar(5u)));
            });
        else
            Game_SetWordMember_C01697(::ga2::gptr<void>(::ga2::at<uint32_t>(kData_GamePtr_2cca6c)), static_cast<uint32_t>(value));
        if (guest)
        {
            auto *ctx = ::ga2::g_env.ctx;
            set64(2u, 0u); // daddu v0,zero,zero after the call
            finishFrame(entry, frameSp, 0u, 0x20u);
            (void)ctx;
        }
        return 0u;
    }

    // C01907 already performs the stores and VU calculations. Preserve the scalar
    // and quadword register effects visible when it returns to these callers.
    void setChildMatrix()
    {
        auto *ctx = ::ga2::g_env.ctx;
        const uint32_t child = low32(scalar(4u)), source = low32(scalar(5u));
        constexpr bool early = GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2);
        constexpr uint32_t matrix = early ? 0x1a0u : 0x1b0u;
        constexpr uint32_t parentMatrix = early ? 0x710u : GA2_DISC_IS(EIGOU_1) ? 0x870u : 0x780u;
        const auto word = [&](uint32_t offset) { return ::ga2::load<uint32_t>(child + offset); };
        const uint32_t first = word(early ? 0x234u : 0x244u);
        set32(2u, first);
        if (first) return;
        const uint32_t second = word(early ? 0x238u : 0x264u);
        set32(2u, second);
        set32(3u, child + matrix);
        if (second) return;

        for (unsigned row = 0; row < 4; ++row)
            ctx->r[8u + row] = ::ga2::load128(source + 16u * row);
        const uint32_t parent = word(early ? 0x198u : 0x19cu);
        Game_SetMatrixWithParent(::ga2::gptr<void>(child), ::ga2::gptr<void>(source), ctx->f[12]);
        set32(2u, parent ? parent + parentMatrix : 0u);
        const uint32_t saved = matrix + 0x40u;
        if constexpr (early)
        {
            for (unsigned i = 0; i < 4; ++i)
                ctx->f[i] = std::bit_cast<float>(word(saved + i * 4u));
            if (parent)
            {
                ctx->f[2] = ctx->f[1];
                ctx->f[1] = ctx->f[0];
                ctx->f[0] = std::bit_cast<float>(word(saved + 8u));
            }
        }
        else
        {
            set32(5u, child + saved);
            set32(6u, child + matrix + 0x30u);
            ctx->r[25] = ::ga2::load128(child + saved);
            if (parent)
            {
                ctx->f[1] = std::bit_cast<float>(word(saved + 4u));
                ctx->f[0] = std::bit_cast<float>(word(saved + 8u));
            }
        }
    }

    void setMatrixFromMember(::ga2::gptr<void> self, uint32_t pointerOffset, uint32_t sourceOffset,
                             uint32_t entry)
    {
        const bool guest = hasEntryContext(entry);
        uint32_t frameSp = 0;
        if (guest)
        {
            frameSp = beginFrame(entry, 0u);
            set32(5u, self.addr + sourceOffset); // addiu a1,a0,sourceOffset
            const uint32_t child = ::ga2::field<uint32_t>(self, pointerOffset);
            set32(2u, child); // lw v0, pointerOffset(a0)
            set64(4u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(child)))); // delay slot: daddu a0,v0,zero
        }

        const uint32_t child = ::ga2::field<uint32_t>(self, pointerOffset);
        if (child != 0u)
        {
            if (guest)
                ::ga2::g_env.ctx->f[12] = 0.0f; // mtc1 zero,f12 after the taken branch fallthrough
            if (guest)
                dispatchCall(entry, 0x1cu, 0x24u, kAddr_Game_SetMatrixWithParent, setChildMatrix);
            else
                Game_SetMatrixWithParent(::ga2::gptr<void>(child), ::ga2::gptr<void>(self.addr + sourceOffset), 0.0f);
        }

        if (guest)
            finishFrame(entry, frameSp, 0u, 0x28u);
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    void setCacheFlagWithNestedCall(::ga2::gptr<void> self, uint32_t entry, bool clear, uint32_t callOffset,
                                    uint32_t returnOffset, uint32_t jrOffset)
    {
        const bool guest = hasEntryContext(entry);
        uint32_t frameSp = 0;
        if (guest)
        {
            frameSp = beginFrame(entry, 0u);
            set32(5u, clear ? 1u : 0u);
            if (!clear)
                set64(2u, 1u);
            set32(3u, 0x002f0000u); // lui v1,0x2f
            ::ga2::field<uint32_t>(self, 8u) = clear ? 0u : 1u;
            const uint32_t root = ::ga2::at<uint32_t>(kData_GamePtr_2cca6c);
            set32(2u, root); // lw v0,global
            set32(4u, ::ga2::at<uint32_t>(root + 0x160u)); // JAL delay-slot lw a0,0x160(v0)
        }
        else
        {
            ::ga2::field<uint32_t>(self, 8u) = clear ? 0u : 1u;
        }

        if (guest)
            dispatchCall(entry, callOffset, returnOffset, kAddr_Game_StoreWordAndMaybeClear_C03197, [] {
                Game_StoreWordAndMaybeClear_C03197(::ga2::gptr<void>(low32(scalar(4u))),
                                                   static_cast<int64_t>(scalar(5u)));
            });
        else
        {
            const uint32_t root = ::ga2::at<uint32_t>(kData_GamePtr_2cca6c);
            Game_StoreWordAndMaybeClear_C03197(::ga2::gptr<void>(::ga2::at<uint32_t>(root + 0x160u)), clear ? 1 : 0);
        }
        if (guest)
            finishFrame(entry, frameSp, 0u, jrOffset);
    }
#endif
}

// orig zettai 0x001bd568, mugen-1 0x001c0888, mugen-2 0x001bf008, eigou-1 0x001c7ae0, eigou-2 0x001c1420; cluster C02859
// Calls C01697 with the global game pointer and value zero, then returns the 64-bit zero written to v0.
uint64_t Game_SetCacheWordZero_C02859()
{
    return setGameWord(kAddr_Game_SetCacheWordZero_C02859, 0u);
}

// orig zettai 0x001bd590, mugen-1 0x001c08b0, mugen-2 0x001bf030, eigou-1 0x001c7b08, eigou-2 0x001c1448; cluster C02860
// Calls C01697 with the global game pointer and value one, then returns the 64-bit zero written to v0.
uint64_t Game_SetCacheWordOne_C02860()
{
    return setGameWord(kAddr_Game_SetCacheWordOne_C02860, 1u);
}

// orig zettai 0x001794a8, mugen-1 0x001841a0, mugen-2 0x0017af48, eigou-1 0x001880c0, eigou-2 0x00184cc0; cluster C02042
// If +0x5c is nonzero, calls C01907(target, self+0x70, 0.0f); the branch delay slot sets a0 even for zero.
void Game_SetMatrixFromMember5C_C02042(::ga2::gptr<void> self)
{
    setMatrixFromMember(self, 0x5cu, 0x70u, kAddr_Game_SetMatrixFromMember5C_C02042);
}

// orig zettai 0x001c8368, mugen-1 0x001cca10, mugen-2 0x001c9e08, eigou-1 0x001d4090, eigou-2 0x001cd5a8; cluster C03055
// If +0x58 is nonzero, calls C01907(target, self+0x60, 0.0f); the branch delay slot sets a0 even for zero.
void Game_SetMatrixFromMember58_C03055(::ga2::gptr<void> self)
{
    setMatrixFromMember(self, 0x58u, 0x60u, kAddr_Game_SetMatrixFromMember58_C03055);
}

// orig zettai 0x002904e0, mugen-1 0x001b8db0, mugen-2 0x00291ff0, eigou-1 0x001be818, eigou-2 0x001b9948; cluster C02704
// Stores one at self+8. Zettai/Mugen-2 return directly; the other discs call C03197 with value zero.
void CSLGCameraViewManager_vfn_6_C02704(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::field<uint32_t>(self, 8u) = 1u;
    if (hasEntryContext(kAddr_CSLGCameraViewManager_vfn_6_C02704))
    {
        set32(2u, 1u);
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = kAddr_CSLGCameraViewManager_vfn_6_C02704 + 4u;
        ctx->in_delay_slot = false;
        ctx->pc = low32(scalar(31u));
    }
#else
    setCacheFlagWithNestedCall(self, kAddr_CSLGCameraViewManager_vfn_6_C02704, false, 0x1cu, 0x24u, 0x28u);
#endif
}

// orig zettai 0x002904f0, mugen-1 0x001b8de0, mugen-2 0x00292000, eigou-1 0x001be848, eigou-2 0x001b9978; cluster C02705
// Stores zero at self+8. Zettai/Mugen-2 return directly; the other discs call C03197 with value one.
void CSLGCameraViewManager_vfn_7_C02705(::ga2::gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::field<uint32_t>(self, 8u) = 0u;
    if (hasEntryContext(kAddr_CSLGCameraViewManager_vfn_7_C02705))
    {
        auto *ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = kAddr_CSLGCameraViewManager_vfn_7_C02705;
        ctx->in_delay_slot = false;
        ctx->pc = low32(scalar(31u));
    }
#else
    setCacheFlagWithNestedCall(self, kAddr_CSLGCameraViewManager_vfn_7_C02705, true, 0x18u, 0x20u, 0x24u);
#endif
}

GA2_END_DISC_NS
