// Kung Fu unit construction and scene settings / staff roll selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t231.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace {
constexpr uint32_t sceneSlot363[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t handles363[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};

uint32_t scene363()
{
    const uint32_t slot=sceneSlot363[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
uint32_t handlesTable363()
{
    const uint32_t slot=handles363[GA2_DISC];
    uint32_t table=load<uint32_t>(slot);
    if(!table) {
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slot,table);
    }
    return table;
}
}

// orig zettai 0x179d38, mugen-1 0x184a30, mugen-2 0x17b7d8, eigou-1 0x188950, eigou-2 0x185550; cluster C02058
// Construct the unit and clear its two trailing words.
void CUnitOCKungFu_CUnitOCKungFu(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
#if GA2_FAMILY_IS(A)
    C06872(self);
#else
    CUnitOldCrest_CUnitOldCrest(self);
#endif
    store<uint32_t>(self.addr+0x24,kData_Vtbl_UnitOCKungFuSecond_t231);
    store<uint32_t>(self.addr+0x2c,kData_Vtbl_UnitOCKungFuThird_t231);
    store<uint32_t>(self.addr+8,kData_Vtbl_UnitOCKungFu_t231);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t tail=0x9b0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t tail=0xba0;
#else
    constexpr uint32_t tail=0xaa0;
#endif
    store<uint32_t>(self.addr+tail,0);
    store<uint32_t>(self.addr+tail+4,0);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x207d18, eigou-1 0x214088, eigou-2 0x208a78; cluster C03824
// Test the indexed bit in the scene settings word when enabled.
int32_t Game_TestSceneFlag_C03824(uint64_t unused0,uint64_t unused1,uint64_t unused2,
                                 int64_t enabled,gptr<int32_t> index,gptr<uint32_t> out)
{
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,31);
    if(enabled!=1) return 4;
    const uint32_t bit=(static_cast<uint32_t>(load<int32_t>(index.addr))-1u)&31u;
    const uint32_t settings=load<uint32_t>(scene363()+0x1c);
    constexpr uint32_t offset=GA2_DISC_IS(EIGOU_2)?0x10u:0xcu;
    store<uint32_t>(out.addr,(load<uint32_t>(settings+offset)>>bit)&1u);
    return 0;
}
#endif

// orig zettai 0x1ef4e8, mugen-1 0x2085b8, mugen-2 0x1f0fa0, eigou-1 0x214be0, eigou-2 0x209318; cluster C03840
// Configure the resolved node and test its state for index one.
int32_t Game_CheckStaffRollNode_C03840(gptr<void> self,uint64_t unused,int64_t mode,
                                      int64_t enabled,gptr<int32_t> index)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    if(enabled!=1) return 4;
    const int32_t selection=load<int32_t>(index.addr);
    const uint32_t node=HandleTable_GetValue(gptr<void>(handlesTable363()),load<uint32_t>(self.addr+0x2c));
    if(mode==0) Game_ConfigureStaffRoll_C04208(gptr<void>(node),selection);
    if(selection!=1) return 0;
    return Game_IsAdvNodeStateOne_C04209(gptr<void>(node))==0 ? 1 : 0;
}

// orig zettai 0x1f85f0, mugen-1 0x211ba8, mugen-2 0x1fa098, eigou-1 0x21e240, eigou-2 0x212908; cluster C03961
// Clear the scene's material words.
void Game_ClearSceneMaterialWords_C03961()
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t scene=scene363();
    const auto words=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c)));
    constexpr int32_t first=GA2_FAMILY_IS(A)?0x19:0x1e;
    constexpr int32_t end=GA2_FAMILY_IS(A)?0x1e:0x24;
    for(int32_t i=first;i<end;++i) Game_SetWordAt(words,i,0);
}
GA2_END_DISC_NS
