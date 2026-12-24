// Text box manager update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/assert_trap.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x16c6d8, mugen-1 0x1770d0, mugen-2 0x16e178, eigou-1 0x17ad90, eigou-2 0x177bf0; cluster C01882
// Update the selected text box and its staged fade.
void C01882(float dt, ::ga2::gptr<void> self)
{
    using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x20,ctx->f[20]);
    struct Restore { uint32_t slot; R5900Context *ctx; ~Restore(){ctx->f[20]=load<float>(slot);} } restore{frame.addr()+0x20,ctx};
    ctx->f[20]=dt;
    store<float>(self.addr+0x184,dt);
    if (load<uint32_t>(self.addr+0x188)) { store<uint32_t>(self.addr+0x184,0); return; }
    if (!load<uint32_t>(self.addr+0x168)) return;
    constexpr uint32_t frameworkSlots[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t gameSlots[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t settings[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
    constexpr uint32_t tables[]{0x2e05b0,0x2fd8b8,0x2e2250,0x30bee8,0x2fece8};
    if (load<uint32_t>(self.addr+0x174)) {
        uint32_t framework=load<uint32_t>(frameworkSlots[GA2_DISC]);
        if (!framework) {
            framework=C00059(0xc8).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(frameworkSlots[GA2_DISC],framework);
        }
        const auto controls=Common_ElementAddr50(gptr<void>(framework),0);
        const auto key=[&](int32_t index) {
            return Game_GetIndexIfWord71C(gptr<void>(load<uint32_t>(gameSlots[GA2_DISC])),index);
        };
        int direction=0;
        if (Common_AnyChildVfn20ByIndex_C00363(controls,key(2))) direction=1;
        else if (Common_AnyChildVfn20ByIndex_C00363(controls,key(1))) direction=-1;
        if (direction) {
            const int32_t count=load<int32_t>(self.addr+0x178);
            const uint32_t current=load<uint32_t>(self.addr+0x17c);
            const uint32_t numerator=direction>0 ? current+1u : current+static_cast<uint32_t>(count)-1u;
            if (!count) {
                const uint32_t branch=direction>0 ? 0xbcu : 0x100u;
                trap::breakAt(kAddr_C01882+branch+4,kAddr_C01882+branch);
            }
            const int32_t signedValue=static_cast<int32_t>(numerator);
            const int32_t remainder=count ? static_cast<int32_t>(static_cast<int64_t>(signedValue)%static_cast<int64_t>(count)) : signedValue;
            store<int32_t>(self.addr+0x17c,remainder);
            (void)Common_C00842(0);
        }
    }
    uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlots[GA2_DISC],scene);
    }
    const uint32_t data=load<uint32_t>(scene+0x1c);
    uint32_t setting=load<uint8_t>(data+settings[GA2_DISC]);
    if (GA2_DISC_IS(EIGOU_1) && setting>=3) setting=2;
    const float value=load<float>(tables[GA2_DISC]+4*setting);
    Game_SetFloat1C18IfNotNegative(gptr<void>(load<uint32_t>(self.addr+0x164)),value);
    Game_StepStagedFade(ctx->f[20],gptr<void>(load<uint32_t>(self.addr+0x164)));
}
GA2_END_DISC_NS
