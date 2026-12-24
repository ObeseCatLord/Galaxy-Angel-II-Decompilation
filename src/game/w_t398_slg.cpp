// Scene transition selected by the current SLG state.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
// orig zettai 0x148148, mugen-1 0x14af38, mugen-2 0x1489b0, eigou-1 0x14c210, eigou-2 0x14bac0; cluster C01235
void CScene_Slg_vfn_2(::ga2::gptr<void> self)
{
    using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
    constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t managerSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t modes[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t holder=load<uint32_t>(load<uint32_t>(self.addr+8));
    if(load<uint32_t>(holder+(GA2_FAMILY_IS(A)?0x16c:0x170))!=6) return;
    const int32_t selection=load<int32_t>(holder+(GA2_FAMILY_IS(A)?0x160:0x164));
    uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    if(!scene) { scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(sceneSlots[GA2_DISC],scene); }
    const uint32_t child=load<uint32_t>(scene+0x1c);
    const int32_t mode=load<int32_t>(child+modes[GA2_DISC]);
    uint32_t action=0, argument=0;
    if(mode==0) {
        constexpr uint32_t destination=GA2_DISC_IS(EIGOU_2)?4:3;
        if(selection==1) { action=2; argument=destination; }
        else if(selection==2) {
#if !GA2_FAMILY_IS(A)
            if(Game_TestBit100(Game_AddressOf5C54(gptr<void>(child)),12)) {
                action=2; argument=destination;
            } else
#endif
                action=6;
        } else if(selection==3) action=1;
    } else if(mode==1 || mode==2) {
        if(selection==1 || (GA2_FAMILY_IS(A) && selection==2)) action=7;
        else if(selection==3 || (!GA2_FAMILY_IS(A) && selection==2)) { action=10; argument=1; }
    } else if(!GA2_FAMILY_IS(A) && mode==3) action=13;
    if(!action) return;
    const uint32_t object=load<uint32_t>(load<uint32_t>(managerSlots[GA2_DISC]));
    const uint32_t slot=load<uint32_t>(object+0x34)+0x10;
    const uint32_t adjusted=object+static_cast<int32_t>(load<int16_t>(slot));
    ::ga2::call<void(gptr<void>,uint64_t,uint64_t)>(load<uint32_t>(slot+4),gptr<void>(adjusted),action,argument);
}
GA2_END_DISC_NS
