#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "ga2/data_addr_wave_t422.h"
#include "ga2/data_addr_wave_t216.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace
{
using ::ga2::field;
using ::ga2::gptr;

constexpr uint32_t kSoundTestFramework = kData_Ptr_ChapterFramework_t422;
constexpr uint32_t kSoundTestScene = kData_Ptr_ChapterScene_t422;
constexpr uint32_t kSoundTestBgm = kData_Ptr_BgmMgr_t216;
}

// orig eigou-1 0x146328; cluster C01132
// Sound-test page input, track selection, playback, and Cg visibility update.
void COmakeSoundTest_vfn_2(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
    ::ga2::store<float>(frame.addr() + 0x20, ::ga2::g_env.ctx->f[20]);

    struct Restore {
        uint32_t sp;
        ~Restore() {
            auto *ctx = ::ga2::g_env.ctx;
            for (unsigned i=0; i<3; ++i)
                ::ga2::abi::setScalarReg(ctx->r[16+i], ::ga2::load<uint64_t>(sp+8*i));
            ::ga2::abi::setScalarReg(ctx->r[31], ::ga2::load<uint64_t>(sp+0x18));
            ctx->f[20] = ::ga2::load<float>(sp+0x20);
        }
    } restore{frame.addr()};

    if (field<uint32_t>(self, 0x08) == 0u)
        return;
    if (Cg_TestFlag4(gptr<void>(field<uint32_t>(self, 0x04)),
                     gptr<void>(field<uint32_t>(self, 0x14))) == 0u)
        return;

    uint32_t framework = ::ga2::load<uint32_t>(kSoundTestFramework);
    if (framework == 0u)
    {
        framework = C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        ::ga2::store<uint32_t>(kSoundTestFramework, framework);
    }
    const gptr<void> children = Common_ElementAddr50(gptr<void>(framework), 0);

    const int32_t selected = field<int32_t>(self, 0x48);
    const int32_t page = field<int32_t>(self, 0x4c);
    const int32_t count = field<int32_t>(self, 0x50);

    // The first selector moves one track left.  The listing's store in the
    // delay slot is unconditional, while the page clamp is conditional.
    if (Common_AnyChildVfn20ByIndex_C00363(children, 1) != 0 && selected >= 1)
    {
        (void)Common_C00842(0);
        const int32_t next = selected - 1;
        field<uint32_t>(self, 0x48) = static_cast<uint32_t>(next);
        if (next < page)
            field<uint32_t>(self, 0x4c) = static_cast<uint32_t>(next);
        (void)Game_UpdateCgFadeState_C01134(self);
    }
    else if (Common_AnyChildVfn20ByIndex_C00363(children, 2) != 0 && selected < count - 1)
    {
        (void)Common_C00842(0);
        const int32_t next = selected + 1;
        field<uint32_t>(self, 0x48) = static_cast<uint32_t>(next);
        if (page + 6 < next)
            field<uint32_t>(self, 0x4c) = static_cast<uint32_t>(selected - 5);
        (void)Game_UpdateCgFadeState_C01134(self);
    }
    else if (Common_AnyChildVfn10_C00347(children, 4) != 0 && selected > 0)
    {
        (void)Common_C00842(0);
        const int32_t nextPage = page - 7;
        field<uint32_t>(self, 0x48) = static_cast<uint32_t>(selected - 7);
        field<uint32_t>(self, 0x4c) = static_cast<uint32_t>(nextPage);
        if (nextPage < 0)
        {
            field<uint32_t>(self, 0x48) = 0u;
            field<uint32_t>(self, 0x4c) = 0u;
        }
        (void)Game_UpdateCgFadeState_C01134(self);
    }
    else if (Common_AnyChildVfn10_C00347(children, 8) != 0 && selected < count - 1)
    {
        (void)Common_C00842(0);
        const int32_t nextPage = page + 7;
        field<uint32_t>(self, 0x48) = static_cast<uint32_t>(selected + 7);
        field<uint32_t>(self, 0x4c) = static_cast<uint32_t>(nextPage);
        if (count <= page + 13)
        {
            field<uint32_t>(self, 0x48) = static_cast<uint32_t>(count - 1);
            field<uint32_t>(self, 0x4c) = static_cast<uint32_t>(count - 7);
        }
        (void)Game_UpdateCgFadeState_C01134(self);
    }

    if (Common_DispatchKeyToObjects_C00361(children, 5) == 0)
    {
        if (Common_AnyChildVfn10_C00347(children, 0x80) == 0)
        {
            if (Common_DispatchKeyToObjects_C00361(children, 6) != 0)
            {
                (void)Common_C00842(5);
                if (field<int32_t>(self, 0x44) != -1)
                {
                    Common_BgmMgrStop_C00705(gptr<void>(::ga2::load<uint32_t>(kSoundTestBgm)), 0.5f);
                    field<uint32_t>(self, 0x44) = 0xffffffffu;
                }
                Game_StoreThreeWords_C01224(gptr<void>(field<uint32_t>(self, 0x00)), 2, 6, 0);
            }
        }
        else if (field<int32_t>(self, 0x44) != -1)
        {
            Common_BgmMgrStop_C00705(gptr<void>(::ga2::load<uint32_t>(kSoundTestBgm)), 0.5f);
            field<uint32_t>(self, 0x44) = 0xffffffffu;
            (void)Game_UpdateCgFadeState_C01134(self);
        }
    }
    else
    {
        uint32_t scene = ::ga2::load<uint32_t>(kSoundTestScene);
        if (scene == 0u)
        {
            scene = C00059(0x20u).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            ::ga2::store<uint32_t>(kSoundTestScene, scene);
        }
        auto record = [&](uint32_t offset) {
            return field<uint32_t>(self, 0x58) + field<uint32_t>(self, offset) * 0x48u;
        };
        auto clip = [&]() { return ::ga2::load<int32_t>(record(0x48)); };
        const uint32_t sceneIndex = ::ga2::load<uint32_t>(scene + 0x1cu) + 8u;
        if (Game_C01578(gptr<void>(sceneIndex), clip()) != 0u)
        {
            if (field<int32_t>(self, 0x44) != -1)
                Common_BgmMgrStop_C00705(gptr<void>(::ga2::load<uint32_t>(kSoundTestBgm)), 0.0f);
            field<uint32_t>(self, 0x44) = field<uint32_t>(self, 0x48);
            ::ga2::g_env.ctx->f[20] = 0.f;
            (void)Game_SwitchBgmAtFullVolume_C00695(
                gptr<void>(::ga2::load<uint32_t>(kSoundTestBgm)), clip(), 1u, 0.5f, 0.0f);
            Common_SetTailVolumeBoth_C00701(
                gptr<void>(::ga2::load<uint32_t>(kSoundTestBgm)),
                ::ga2::load<int32_t>(record(0x44) + 0x44u), 0.0f);
        }
        (void)Game_UpdateCgFadeState_C01134(self);
    }

    const uint32_t manager = field<uint32_t>(self, 0x04);
    const uint32_t object = field<uint32_t>(self, 0x1c);
    if (Cg_TestVisible(gptr<void>(manager), gptr<void>(object)) == 0u)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[7], 0);
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[8], 0);
        (void)Cg_Start(0.0f, gptr<void>(manager), gptr<void>(object), 1);
    }
}
#endif
GA2_END_DISC_NS
