// Crest PC unit update and animation dispatch.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_FAMILY_IS(A)
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
uint32_t slot405(uint32_t table,uint32_t offset)
{
    return load<uint32_t>(table)+offset;
}
gptr<void> adjusted405(uint32_t object,uint32_t entry)
{
    return gptr<void>(object+static_cast<uint32_t>(static_cast<int32_t>(load<int16_t>(entry))));
}
void animation405(uint32_t self,uint64_t value)
{
    const uint32_t object=load<uint32_t>(self+0x624);
    const uint32_t entry=slot405(object,0x28);
    ::ga2::call<void(gptr<void>,uint64_t)>(load<uint32_t>(entry+4),adjusted405(object,entry),value);
}
uint64_t animationReady405(uint32_t self)
{
    const uint32_t object=load<uint32_t>(self+0x624);
    const uint32_t entry=slot405(object,0x38);
    return ::ga2::call<uint64_t(gptr<void>)>(load<uint32_t>(entry+4),adjusted405(object,entry));
}
}
// orig zettai 0x1743f8, mugen-2 0x175e98; cluster C06863
// Dispatch the active crest unit and update its animation state.
void CUnitCrestPC_vfn_4(::ga2::gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,31);
    const uint32_t object=self.addr;
    if(load<uint32_t>(object+0x2f0)!=1) return;
    const uint32_t state=load<uint32_t>(object+0x2f4);
    switch(state) {
    case 0: Game_SelectNearbyUnit_C06887(self,dt); break;
    case 1: Game_UpdateBoundarySteering_C06888(self,dt); break;
    case 2: case 3: case 5: {
        const uint32_t entry=load<uint32_t>(object+8)+(state==2?0x40u:state==3?0x48u:0x50u);
        ::ga2::call<void(gptr<void>,float)>(load<uint32_t>(entry+4),adjusted405(object,entry),dt);
        break;
    }
    case 4: Game_UnitRetarget_C06858(self,dt); break;
    case 6: C01960(self,dt); break;
    case 7: C01961(self,dt); break;
    default: break;
    }
    if(load<int32_t>(object+0x1dc)<=0) return;
    const uint32_t current=load<uint32_t>(object+0x2f4);
    if(current!=2 && current!=3 && current!=5) {
        if(current==0 && load<uint32_t>(object+0x1f4) && load<float>(object+0x36c)!=0.f) return;
        if(load<uint32_t>(object+0x970)==2) {
            store<uint32_t>(object+0x970,3); animation405(object,3);
            (void)Game_CreateVoiceObject_C01866(gptr<void>(0x1b),object+0x180,self);
        }
        if(load<uint32_t>(object+0x970)==1 && animationReady405(object)==0) {
            store<uint32_t>(object+0x970,2); animation405(object,2);
            Game_QueueTreesOfKind9D_C01878(object);
        }
    }
    if(load<uint32_t>(object+0x970)==3 && animationReady405(object)!=1) {
        store<uint32_t>(object+0x970,0); animation405(object,0);
        Game_QueueTreesOfKind9D_C01878(object);
    }
}
#endif
GA2_END_DISC_NS
