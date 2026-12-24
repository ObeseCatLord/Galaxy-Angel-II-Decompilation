// Scene initialization, unit construction and overlay selection for t393.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t234.h"
#include "ga2/data_addr_wave_t238.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
namespace {
uint32_t sceneSettings393(uint32_t scene)
{
    if (!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(0x2fe2e8u,scene);
    }
    return load<uint32_t>(scene+0x1c)+0xae98u;
}
}
// orig eigou-1 0x149dc8; cluster C01152
// Initialize the scene fields and apply the stored sound settings.
void C01152(gptr<void> self)
{
    uint32_t settings;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
        const uint32_t scene=load<uint32_t>(0x2fe2e8u);
        store<uint32_t>(self.addr+0xc,0);
        store<uint32_t>(self.addr+4,0x2fef18u);
        store<uint32_t>(self.addr+8,0);
        store<uint32_t>(0x2e759cu,0);
        settings=sceneSettings393(scene);
    }
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
}
// orig eigou-1 0x15de20; cluster C01455
// Initialize the tutorial scene fields and apply the stored sound settings.
void C01455(gptr<void> self)
{
    uint32_t settings;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
        const uint32_t scene=load<uint32_t>(0x2fe2e8u);
        store<uint32_t>(self.addr+4,0x2ff3e0u);
        store<uint32_t>(self.addr+0xc,0);
        store<uint32_t>(self.addr+8,0);
        store<uint32_t>(0x2e759cu,0);
        settings=sceneSettings393(scene);
    }
    Game_ApplySoundSettings_C01559(gptr<const uint8_t>(settings));
}
#endif
#if GA2_FAMILY_IS(A)
// orig zettai 0x17c7b8, mugen-2 0x17e258; cluster C06877
// Construct the OCLucky unit and select its indexed record.
void C06877(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    C06872(self);
    store<uint32_t>(self.addr+8,kData_Vtbl_OCLuckyA_t238);
    store<uint32_t>(self.addr+0x24,kData_Vtbl_OCLuckyB_t238);
    store<uint32_t>(self.addr+0x2c,kData_Vtbl_OCLuckyC_t238);
    store<uint32_t>(self.addr+0x9b0,0);
    store<uint32_t>(self.addr+0x9b4,0);
    const uint32_t index=load<uint32_t>(kData_Word_LuckyIndex_t216);
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t234);
    store<uint32_t>(self.addr+0x9b8,0);
    const uint32_t base=load<uint32_t>(game+0x800);
    const uint32_t offset=((index<<5)-index)<<2;
    store<uint32_t>(self.addr+0x9bc,base+offset);
}
#endif
// orig zettai 0x1bf628, mugen-1 0x1c3090, mugen-2 0x1c10c8, eigou-1 0x1ca630, eigou-2 0x1c3c28; cluster C02965
// Replace the selected overlay when the target belongs to the active unit.
uint64_t C02965(gptr<void> self, int64_t index, uint64_t arg2, uint64_t arg3)
{
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<(GA2_FAMILY_IS(A)?4u:5u);++i) w114::save(frame,8*i,16+i);
    w114::save(frame,GA2_FAMILY_IS(A)?0x20:0x28,31);
    const uint32_t target=static_cast<uint32_t>(GA2_FAMILY_IS(A)?arg2:arg3);
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t234);
    constexpr uint32_t selected=GA2_DISC_IS(EIGOU_1)?0x5fcu:GA2_FAMILY_IS(A)?0x544u:0x554u;
    if (load<uint32_t>(target+0x168)!=load<uint32_t>(game+selected)) return 0;
    if (load<uint32_t>(self.addr+4)) Game_DropQueueAndSetBankSource_C02959(self);
    const uint32_t owner=load<uint32_t>(self.addr+(static_cast<uint32_t>(index)<<2));
    const uint32_t overlay=Game_CreatePartOverlay_C02950(gptr<void>(owner),target).addr;
    store<uint32_t>(self.addr+4,overlay);
#if !GA2_FAMILY_IS(A)
    if (static_cast<int64_t>(arg2)>=0) C01941(gptr<void>(target),arg2);
#endif
    (void)Game_SetFlagAndRunHandlers_C01664(gptr<void>(load<uint32_t>(kData_Ptr_Game_t234)),0x20u);
    return static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(self.addr+4)));
}
GA2_END_DISC_NS
