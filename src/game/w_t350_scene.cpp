// Scene handoff, selection and construction.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/data_addr_wave_t234.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t scene350[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t galaxy350()
{
    const uint32_t slot=scene350[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x157380, eigou-1 0x159388, eigou-2 0x158210; cluster C01356
// Transfer the save/load scene word, release the scene, then delete the list.
void Game_ReleaseSaveLoadToScene_C01356()
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19); w114::save(frame,0x20,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t sourceWord=0x10a4, destination=0xaea4;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sourceWord=0xe38, destination=0x9d90;
#else
    constexpr uint32_t sourceWord=0xe3c, destination=0x9d94;
#endif
    const uint32_t sceneSlot=kData_Word_SaveLoadScene_t210;
    const uint32_t source=load<uint32_t>(sceneSlot);
    // UNVERIFIED: the active scene path requires a complete save/load scene.
    if(source) {
        const uint32_t child=load<uint32_t>(galaxy350()+0x1c);
        const uint32_t offset=load<uint32_t>(child+0x1c);
        store<uint32_t>(destination+offset,load<uint32_t>(source+sourceWord));
        Game_ReleaseSaveLoadScene_C01343(gptr<void>(source));
        (void)C00060(gptr<void>(source));
        store<uint32_t>(sceneSlot,0);
    }
    const uint32_t listSlot=kData_Word_SaveLoadList_t210;
    const uint32_t list=load<uint32_t>(listSlot);
    if(list) {
        Common_DeleteCgNodeList_C00578(gptr<void>(list),3);
        store<uint32_t>(listSlot,0);
    }
}
#endif

#if GA2_FAMILY_IS(A)
// orig zettai 0x13ee70, mugen-2 0x13fa20; cluster C06733
// Copy the scene's indexed byte into the caller's record.
void Game_CopySceneByte_C06733(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t bytes=0x8b44;
#else
    constexpr uint32_t bytes=0x8b4c;
#endif
    const uint32_t child=load<uint32_t>(galaxy350()+0x1c);
    store<uint32_t>(self.addr+0x3c,load<uint8_t>(child+bytes));
}
#endif

// orig zettai 0x13c708, mugen-1 0x13d918, mugen-2 0x13d2b8, eigou-1 0x13d568, eigou-2 0x13e748; cluster C01022
// Restart the visible part when the signed count is positive, otherwise finish.
void Game_RestartVisiblePart_C01022(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t count=0x7c, mode=0x68, index=0x88;
#elif GA2_DISC_IS(EIGOU_1)
    // The block at 0x13d5b0 follows the return and has no incoming branch here.
    constexpr uint32_t count=0xa0, mode=0x88, index=0xac;
#else
    constexpr uint32_t count=0xb8, mode=0xa0, index=0xc4;
#endif
    if(static_cast<int32_t>(load<uint32_t>(self.addr+count))>0) {
        store<uint32_t>(self.addr+mode,GA2_DISC_IS(MUGEN_2)?2u:1u);
        store<uint32_t>(self.addr+index,0xffffffffu);
        Game_AdvanceVisiblePart_C01009(self);
        return;
    }
    {
        ::ga2::GuestFrame frame(0x10);
        w114::save(frame,0,31);
        C01012(self);
    }
}

// orig zettai 0x1590e0, mugen-1 0x15f568, mugen-2 0x15ab78, eigou-1 0x1615c8, eigou-2 0x15ff98; cluster C01533
// Construct the task and initialize the scene parts after releasing this frame.
void Game_ConstructSceneParts_C01533(gptr<void> self,uint32_t group,uint32_t first,uint32_t second)
{
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17);
        w114::save(frame,0x10,18); w114::save(frame,0x18,31);
        (void)Common_ConstructTaskBase_C00086(self,group,0);
        const uint32_t p=self.addr;
        store<uint32_t>(p+0x48,first); store<uint32_t>(p+0x4c,second);
        store<uint32_t>(p+8,kData_Vtbl_SysDialogA_t234);
        store<uint32_t>(p+0x24,kData_Vtbl_SysDialogB_t234);
        store<uint32_t>(p+0x2c,kData_Vtbl_SysDialogC_t234);
#if GA2_DISC_IS(EIGOU_1)
        store<uint32_t>(p+0x254,0xffffffffu);
        store<uint32_t>(p+0x268,4); store<uint32_t>(p+0x270,1); store<uint32_t>(p+0x274,5);
        store<uint32_t>(p+0x248,0); store<uint32_t>(p+0x24c,0);
        store<uint32_t>(p+0x250,0xffffffffu); store<uint32_t>(p+0x258,0);
        store<uint32_t>(p+0x260,0); store<uint32_t>(p+0x264,0); store<uint32_t>(p+0x26c,0);
#elif GA2_FAMILY_IS(A)
        store<uint32_t>(p+0x1f0,0xffffffffu);
        store<uint32_t>(p+0x1e4,0); store<uint32_t>(p+0x1e8,0);
        store<uint32_t>(p+0x1ec,0xffffffffu); store<uint32_t>(p+0x1f4,0);
        store<uint32_t>(p+0x1fc,0); store<uint32_t>(p+0x200,0);
#else
        store<uint32_t>(p+0x1f4,0xffffffffu);
        store<uint32_t>(p+0x1e8,0); store<uint32_t>(p+0x1ec,0);
        store<uint32_t>(p+0x1f0,0xffffffffu); store<uint32_t>(p+0x1f8,0);
        store<uint32_t>(p+0x200,0); store<uint32_t>(p+0x204,0);
#endif
    }
    Game_InitSceneParts_C01525(self);
}
GA2_END_DISC_NS
