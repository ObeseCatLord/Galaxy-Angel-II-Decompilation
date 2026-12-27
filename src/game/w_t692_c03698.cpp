#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
struct C03698DiscData {
    uint32_t sizes[10];
    uint32_t frameworkSlot;
    uint32_t globalValueTask;
    uint32_t sceneSize;
};
constexpr C03698DiscData kC03698Data[5] = {
    {{0x394u,0x1b4u,0x64u,0x680u,0x60u,0xf0u,0x78u,0xd4u,0x150u,0x64u},0x2d3be4u,0x7eb958u,0x204u},
    {{0x474u,0x1b4u,0x60u,0x68cu,0x60u,0xf0u,0x78u,0xd4u,0x46cu,0x64u},0x2f01e4u,0x509478u,0x208u},
    {{0x394u,0x1b4u,0x64u,0x680u,0x60u,0xf0u,0x78u,0xd4u,0x150u,0x64u},0x2d56e4u,0x7ed5e8u,0x204u},
    {{0x474u,0x1ccu,0x60u,0x6b4u,0x60u,0xf0u,0x78u,0xd4u,0x46cu,0x64u},0x2fe2e4u,0x517d08u,0x278u},
    {{0x474u,0x1b4u,0x60u,0x68cu,0x60u,0xf0u,0x78u,0xd4u,0x46cu,0x64u},0x2f12a4u,0x50a8f8u,0x208u}
};
constexpr uint32_t kChildFields[10] = {0x08u,0x14u,0x0cu,0x04u,0x10u,0x18u,0x20u,0x24u,0x1cu,GA2_DISC_IS(EIGOU_1)?0x34u:0x30u};

void constructSmall(gptr<void> self, uint32_t group, uint32_t which)
{
    switch (which) {
    case 0: C03341(self,group); break;
    case 1: C03293(self,group); break;
    case 2: Game_ConstructFaceWindow_C03575(self,group); break;
    case 3: Game_ConstructEventParticleTask_C03601(self,group); break;
    case 4: Game_ConstructGuideWindow_C03331(self,group); break;
    case 5: Game_ConstructEventLogTask_C03652(self,group); break;
    case 6: Game_ConstructRamblingInfo_C03667(self,group); break;
    case 7: C04155(self,group); break;
    case 8: C01479(self,0x12u); break;
    default: Common_ConstructValueTask_C03677(self,group); break;
    }
}

gptr<void> ensureFramework(const C03698DiscData &d)
{
    uint32_t framework=load<uint32_t>(d.frameworkSlot);
    if(framework==0u) {
        framework=C00059(0xc8u).addr;
        CFramework_Init_C00296(gptr<void>(framework));
        store<uint32_t>(d.frameworkSlot,framework);
    }
    return gptr<void>(framework);
}
}

// orig zettai 0x1e5f48, mugen-1 0x1fe628, mugen-2 0x1e79f0,
// eigou-1 0x208e60, eigou-2 0x1ff208; cluster C03698
// Construct the scene's owned windows, event tasks, menu and scene parts.
void C03698(gptr<void> self, uint32_t group, uint32_t mode)
{
    const auto &d=kC03698Data[GA2_DISC];
#if GA2_DISC_IS(EIGOU_2)
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kS5);
    w114::save(frame,0x30u,w114::kRa);
#else
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0); w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2); w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kS4); w114::save(frame,0x28u,w114::kRa);
#endif

    for(uint32_t i=0;i<10u;++i) {
        const auto child=C00059(d.sizes[i]);
        constructSmall(child,group,i);
        store<uint32_t>(self.addr+kChildFields[i],load<uint32_t>(child.addr+0x30u));
    }

    const auto element = [&]() {
        return Common_ElementAddr50(ensureFramework(d),0).addr;
    };
    const auto addMenu = [&](uint32_t message, uint32_t offset) {
        const auto menu = C00059(0x80u);
        Game_ConstructSystemMenu_C01513(menu,message,0x11u,group,element());
        store<uint32_t>(self.addr+offset,load<uint32_t>(menu.addr+0x30u));
    };
#if GA2_DISC_IS(EIGOU_2)
    addMenu(mode==1u ? 3u : (mode==5u ? 4u : 0u),0x28u);
#else
    addMenu(0u,0x28u);
#endif
#if GA2_DISC_IS(EIGOU_1)
    addMenu(3u,0x2cu);
#endif
    const auto scene=C00059(d.sceneSize);
    Game_ConstructSceneParts_C01533(scene,0x11u,group,element());
    constexpr uint32_t sceneOffset=GA2_DISC_IS(EIGOU_1)?0x30u:0x2cu;
    store<uint32_t>(self.addr+sceneOffset,load<uint32_t>(scene.addr+0x30u));
    C01527(scene,0u);
    store<uint32_t>(self.addr+sceneOffset+8u,load<uint32_t>(d.globalValueTask));
}
GA2_END_DISC_NS
