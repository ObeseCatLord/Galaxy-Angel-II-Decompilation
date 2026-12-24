// Event sound command on eigou-1.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x20fbd8; cluster C03763
// Start an event sound, cancel the voice request, or poll the active slot.
uint32_t C03763(gptr<void> self,uint64_t unused,int64_t poll,int64_t count,gptr<uint32_t> args)
{
    (void)unused;
    ::ga2::GuestFrame frame(0x50);
    for(unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,31);
    if(static_cast<uint32_t>(count)-2u>=3u) return 4;
    if(Game_DispatchEventKey_C03721(self)) return 2;
    const int32_t sound=load<int32_t>(args.addr);
    const int32_t entry=load<int32_t>(args.addr+4);
    int32_t volume=100;
    if(count>=3) {
        const int32_t requested=load<int32_t>(args.addr+8);
        volume=requested<0?0:requested>200?200:requested;
    }
    const uint32_t wait=count>=4?(load<uint32_t>(args.addr+12)!=0):1u;
    const int64_t flag=sound<0?static_cast<int64_t>(sound):static_cast<int64_t>(static_cast<uint32_t>(sound)&0xffffu);
    constexpr uint32_t managerSlot=0x2e0e60, sceneSlot=0x2fe2e8;
    if(!poll) {
        uint32_t scene=load<uint32_t>(sceneSlot);
        if(!scene) {
            scene=C00059(0x20).addr;
            Game_InitGalaxyScene_C00986(gptr<void>(scene));
            store<uint32_t>(sceneSlot,scene);
        }
        const uint32_t flags=load<uint32_t>(scene+0x1c);
        if(entry>=0 && Game_TestBytes4And3(gptr<void>(flags+0xae98),flag)) {
            const uint32_t manager=load<uint32_t>(managerSlot);
            const uint32_t handle=Common_PlaySoundOnFreeStream_C00652(gptr<void>(manager),entry,volume*0x3fff/200,0,0);
            store<uint32_t>(self.addr+0x10c,handle);
            if(wait) {
                store<uint32_t>(self.addr+0x12c,0);
                store<uint32_t>(self.addr+0x110,0);
                return 1;
            }
            store<uint32_t>(self.addr+0x12c,1);
            return 0;
        }
        store<uint32_t>(self.addr+0x10c,0);
        Common_RequestVoice_C00664(gptr<void>(load<uint32_t>(managerSlot)),0,4,0xf5c,0,0,1);
        return 0;
    }
    if(Common_IsSlotFlagSet(gptr<void>(load<uint32_t>(managerSlot)),load<int32_t>(self.addr+0x10c))) return 1;
    return 1.f<load<float>(self.addr+0x110)?0u:1u;
}
#endif
GA2_END_DISC_NS
