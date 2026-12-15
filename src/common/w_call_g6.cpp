#include "ga2gen.h"

#include "ga2/data_addr_wave_t13.h"
#include "ga2/field.h"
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
