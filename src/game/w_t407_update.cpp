// Advance the dialog choice cursor and process interface input.
#include "ga2gen.h"
#include "ga2/assert_trap.h"
#include "ga2/bits.h"
#include "ga2/data_addr_wave_t104.h"
#include "ga2/fpu.h"
#include "common/w_t114_frame.h"
#include "w_t104_singletons.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t framework407[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
constexpr uint32_t post407[]{0x2cdb80,0x2ea1b0,0x2cf6a0,0x2f82b0,0x2eb260};
constexpr uint32_t dividePrev407[]{0x1dfce0,0x1f8290,0x1e1788,0x202880,0x1f8e70};
constexpr uint32_t divideNext407[]{0x1dfd54,0x1f8304,0x1e17fc,0x2028f4,0x1f8ee4};
gptr<void> interface407(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto manager=t104::interfaceMgr();
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord4OrDefault(manager,index)));
}
gptr<void> event407(uint32_t index)
{
    const auto table=t104::handleTable();
    const auto manager=t104::eventMode();
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord14(manager,index)));
}
}
// orig zettai 0x1dfad8, mugen-1 0x1f8088, mugen-2 0x1e1580, eigou-1 0x202678, eigou-2 0x1f8c68; cluster C03595
void C03595(gptr<void> self,float dt)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t selected=0xc4, count=0xc8, position=0x694, target=0x698, previous=0x69c, elapsed=0x6a0;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t selected=0x9c, count=0xa0, position=0x66c, target=0x670, previous=0x674, elapsed=0x678;
#else
    constexpr uint32_t selected=0x98, count=0x9c, position=0x668, target=0x66c, previous=0x670, elapsed=0x674;
#endif
    uint32_t tail=0, tailObject=0, toggle=0;
    {
        ::ga2::GuestFrame frame(0x40);
        w114::save(frame,0x00,16); w114::save(frame,0x08,17);
        w114::save(frame,0x10,18); w114::save(frame,0x18,19);
        w114::save(frame,0x20,20); w114::save(frame,0x28,31);
        store<float>(frame.addr()+0x30,::ga2::g_env.ctx->f[20]);
        ::ga2::g_env.ctx->f[20]=dt;
        uint32_t framework=load<uint32_t>(framework407[GA2_DISC]);
        if(!framework) {
            framework=C00059(0xc8).addr;
            CFramework_Init_C00296(gptr<void>(framework));
            store<uint32_t>(framework407[GA2_DISC],framework);
        }
        const auto input=Common_ElementAddr50(gptr<void>(framework),0);
        constexpr uint32_t limitBits=0x3e2aaaaa;
        const float limit=::ga2::floatFromBits(limitBits);
        if ((load<uint32_t>(self.addr+0x48)&8u) && load<float>(self.addr+elapsed)!=limit) {
            float time=load<float>(self.addr+elapsed)+dt;
            store<float>(self.addr+elapsed,time);
            if (limit<=time) { time=limit; store<uint32_t>(self.addr+elapsed,limitBits); }
            const float blend=Cg_SampleCurve(::ga2::fdivS(load<float>(self.addr+elapsed),limit),6);
            const float a=load<float>(self.addr+target)*blend;
            const float b=load<float>(self.addr+previous)*(1.f-blend);
            store<float>(self.addr+position,a+b);
        }
        const int32_t state=load<int32_t>(self.addr+0x4c);
        if(state==1) {
            if(Game_IsWord1A8SetAndFloat1A4Negative(interface407(4))) store<uint32_t>(self.addr+0x4c,3);
        } else if(state==4) {
            if(Game_C03296(interface407(4))) {
                const uint32_t flags=load<uint32_t>(self.addr+0x48);
                store<uint32_t>(self.addr+0x4c,0);
                store<uint32_t>(self.addr+0x48,flags|0x20u);
            }
        } else if(state==3 && !Game_GetBit0OfWord48Dup(gptr<void>(load<uint32_t>(post407[GA2_DISC])))) {
            const int32_t oldSelection=load<int32_t>(self.addr+selected);
            int32_t direction=0;
            if(Common_AnyChildVfn20ByIndex_C00363(input,1)) direction=-1;
            else if(Common_AnyChildVfn20ByIndex_C00363(input,2)) direction=1;
            if(direction) {
                const int32_t current=load<int32_t>(self.addr+selected);
                const int32_t total=load<int32_t>(self.addr+count);
                if(current<0) {
                    const int32_t next=direction<0?static_cast<int32_t>(static_cast<uint32_t>(total)-1u):0;
                    store<int32_t>(self.addr+selected,next);
                    if(next>=0) {
                        const int32_t y=static_cast<int32_t>(((static_cast<uint32_t>(next)*2u-static_cast<uint32_t>(total))<<4)+0x99u);
                        store<uint32_t>(self.addr+elapsed,limitBits);
                        store<float>(self.addr+position,static_cast<float>(y));
                        store<float>(self.addr+target,static_cast<float>(y));
                        store<float>(self.addr+previous,static_cast<float>(y));
                    }
                } else {
                    const int32_t numerator=direction<0?static_cast<int32_t>(static_cast<uint32_t>(current)+static_cast<uint32_t>(total)-1u)
                                                         :static_cast<int32_t>(static_cast<uint32_t>(current)+1u);
                    const uint32_t brk=direction<0?dividePrev407[GA2_DISC]:divideNext407[GA2_DISC];
                    if(total==0) trap::breakAt(brk,brk-4);
                    const int32_t next=total==0?numerator:(numerator==INT32_MIN && total==-1)?0:numerator%total;
                    store<int32_t>(self.addr+selected,next);
                    if(next>=0) {
                        const int32_t y=static_cast<int32_t>(((static_cast<uint32_t>(next)*2u-static_cast<uint32_t>(total))<<4)+0x99u);
                        const float oldTarget=load<float>(self.addr+target);
                        store<uint32_t>(self.addr+elapsed,0);
                        store<float>(self.addr+previous,oldTarget);
                        store<float>(self.addr+target,static_cast<float>(y));
                    }
                }
            }
            if(oldSelection!=load<int32_t>(self.addr+selected)) (void)Common_C00842(0);
            if(!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,8)) {
                Common_ActivateAllSlots(gptr<void>(load<uint32_t>(kData_Ptr_ActivateSlotMgr_t104)));
                uint32_t entry=9;
#if GA2_DISC_IS(EIGOU_1)
                constexpr uint32_t sceneSlot=0x2fe2e8;
                uint32_t scene=load<uint32_t>(sceneSlot);
                if(!scene) {
                    scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene));
                    store<uint32_t>(sceneSlot,scene);
                }
                const auto values=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c)));
                if(Game_GetIndexedWord(values,0x33)) entry=10;
#endif
                tailObject=interface407(entry).addr; tail=1;
            } else if(load<int32_t>(self.addr+selected)>=0 && Common_DispatchKeyToObjects_C00361(input,5)) {
                Game_StepEffectTimer(interface407(4),0.25f);
                const uint32_t flags=load<uint32_t>(self.addr+0x48);
                store<uint32_t>(self.addr+0x4c,4); store<uint32_t>(self.addr+0x48,flags|0x80u);
                Game_ReleaseFlaggedSlots_C04142(event407(3)); tail=2;
            } else if(!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,0x11)) {
                if(Game_BeginHistoryTransition_C03645(interface407(5))) tail=3;
            } else if(!Game_GetBit0OfWord48B(self) && Common_DispatchKeyToObjects_C00361(input,0xe)) {
                toggle=((load<uint32_t>(self.addr+0x48)>>1)&1u)^1u; tail=4;
            }
        }
        ::ga2::g_env.ctx->f[20]=load<float>(frame.addr()+0x30);
    }
    if(tail==1) Game_StartSlotAndNotify_C01517(gptr<void>(tailObject),1);
    else if(tail==2) (void)Common_C00842(1);
    else if(tail==3) C03611(self);
    else if(tail==4) C03591(self,toggle);
}
GA2_END_DISC_NS
