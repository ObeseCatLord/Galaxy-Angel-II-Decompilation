// t216: the two lazy creators of the sound managers, and the IOP module loader of the start-up. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sxm216(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
}

// orig zettai 0x00126b40, mugen-1 0x00126d10, mugen-2 0x00126bc0, eigou-1 0x00126e80, eigou-2 0x00126d10; cluster C00654
// Creates the voice manager when the global pointer is null. The object is larger on eigou-1. Frame 0x20: s0 at +0, s1
// at +8, ra at +0x10.
void Common_CreateVoiceMgrOnce_C00654()
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSize = 0x1f0u;
#else
    constexpr uint32_t kSize = 0x1c8u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[17], kData_Ptr_VoiceMgr_t216);
    if (load<uint32_t>(kData_Ptr_VoiceMgr_t216) != 0u)
    {
        ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(frame.addr() + 8u));
        return;
    }
    const gptr<void> object = [&] {
        ::ga2::abi::DirectCallScope call(kAddr_C00059, uint64_t{kSize});
        ::ga2::abi::setScalarReg(ctx->r[31], kAddr_Common_CreateVoiceMgrOnce_C00654 + 0x28u);
        return C00059(kSize);
    }();
    ::ga2::abi::setScalarReg(ctx->r[16], object.addr);
    {
        ::ga2::abi::DirectCallScope call(kAddr_Common_VoiceMgrReset_C00656, object);
        ::ga2::abi::setScalarReg(ctx->r[31], kAddr_Common_CreateVoiceMgrOnce_C00654 + 0x34u);
        (void)Common_VoiceMgrReset_C00656(object);
    }
    store<uint32_t>(kData_Ptr_VoiceMgr_t216, object.addr);
    ::ga2::abi::setScalarReg(ctx->r[16], load<uint64_t>(frame.addr()));
    ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(frame.addr() + 8u));
}

// orig zettai 0x001281a0, mugen-1 0x001286b8, mugen-2 0x00128548, eigou-1 0x00128818, eigou-2 0x001286b8; cluster C00689
// Creates the BGM manager when the global pointer is null. The object's size differs per disc family. Frame 0x20: as
// above.
void Common_CreateBgmMgrOnce_C00689()
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kSize = 0x7898u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSize = 0x83d8u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSize = 0xd8d8u;
#else
    constexpr uint32_t kSize = 0xabd8u;
#endif
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x10u, w114::kRa);
    auto *ctx = ::ga2::g_env.ctx;
    ::ga2::abi::setScalarReg(ctx->r[17], kData_Ptr_BgmMgr_t216);
    if (load<uint32_t>(kData_Ptr_BgmMgr_t216) != 0u)
    {
        ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(frame.addr() + 8u));
        return;
    }
    const gptr<void> object = [&] {
        ::ga2::abi::DirectCallScope call(kAddr_C00059, uint64_t{kSize});
        ::ga2::abi::setScalarReg(ctx->r[31], kAddr_Common_CreateBgmMgrOnce_C00689 + 0x28u);
        return C00059(kSize);
    }();
    ::ga2::abi::setScalarReg(ctx->r[16], object.addr);
    {
        ::ga2::abi::DirectCallScope call(kAddr_Common_BgmMgrReset_C00691, object);
        ::ga2::abi::setScalarReg(ctx->r[31], kAddr_Common_CreateBgmMgrOnce_C00689 + 0x34u);
        Common_BgmMgrReset_C00691(object);
    }
    store<uint32_t>(kData_Ptr_BgmMgr_t216, object.addr);
    ::ga2::abi::setScalarReg(ctx->r[16], load<uint64_t>(frame.addr()));
    ::ga2::abi::setScalarReg(ctx->r[17], load<uint64_t>(frame.addr() + 8u));
}

// orig zettai 0x00122ac8, mugen-1 0x00122ce0, mugen-2 0x00122b48, eigou-1 0x00122ce0, eigou-2 0x00122ce0; cluster C00624
// Brings the IOP up: with `loadFirst` the module of the medium (`media` zero or not) is loaded until it succeeds; with
// `reboot` the IOP is rebooted with the medium's image and waited for; then the services are reset and nine modules
// loaded, each until it succeeds. Tail call into the IOP heap set-up, whose result it returns. Frame 0x40: s0..s6 at
// +0..+0x30, ra at +0x38.
int32_t Common_LoadIopModules_C00624(uint64_t reboot, uint64_t media, uint64_t loadFirst)
{
    {
        ::ga2::GuestFrame frame(0x40u);
        for (uint32_t i = 0; i < 7u; ++i)
            w114::save(frame, 8u * i, w114::kS0 + i);
        w114::save(frame, 0x38u, w114::kRa);
        const uint32_t which = media != 0u ? 1u : 0u;
        (void)sceSifInitRpc_C05861();
        (void)sceCdInit(0);
        if (loadFirst != 0u)
        {
            while (Sce_SifLoadModule_C05949(gptr<const char>(load<uint32_t>(kData_Table_IopFirstModule_t216 + which * 4u)), 0,
                                            gptr<const void>(0u)) < 0)
            {
            }
        }
        if (reboot != 0u)
        {
            // both loops wait for the IOP: a checkpoint per turn (the loops have 5 and 4 instructions)
            while (sceSifRebootIop(gptr<const char>(load<uint32_t>(kData_Table_IopImage_t216 + which * 4u))) == 0)
                ::ga2::abi::spin(5u);
            while (sceSifSyncIop() == 0)
                ::ga2::abi::spin(4u);
        }
        (void)sceSifInitRpc_C05861();
        (void)sceSifLoadFileReset();
        (void)sceFsReset();
        (void)sceCdInit(0);
        (void)sceCdMmode(2);
        uint32_t path = kData_Table_IopModules_t216 + which * 4u;
        for (uint32_t row = 0; row < 9u; ++row, path += 0x10u)
        {
            const uint32_t args = kData_Table_IopModules_t216 + row * 0x10u;
            while (Sce_SifLoadModule_C05949(gptr<const char>(load<uint32_t>(path)),
                                            static_cast<int64_t>(sxm216(load<uint32_t>(args + 8u))),
                                            gptr<const void>(load<uint32_t>(args + 0xcu))) < 0)
            {
            }
        }
    }
    return sceSifInitIopHeap();
}
GA2_END_DISC_NS
