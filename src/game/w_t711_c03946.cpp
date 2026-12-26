#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1f7fb0, mugen-1 0x211560, mugen-2 0x1f9a58, eigou-1 0x21dbf8, eigou-2 0x2122c0; cluster C03946
uint32_t C03946(gptr<void> self,gptr<const int32_t> command)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x20,16);
    w114::save(frame,0x28,17);
    w114::save(frame,0x30,18);
    w114::save(frame,0x38,31);
    const int32_t key=load<int32_t>(command.addr);
    if(key<0){
        Game_ReleaseSceneInterfaceHandles_C03931(self);
        return 1;
    }
    if(load<int32_t>(self.addr+0x74)!=key){
        Game_ReleaseSceneInterfaceHandles_C03931(self);
        C03930(self,load<int32_t>(command.addr),1,load<int32_t>(command.addr+8));
    }
    C03940(self,load<int32_t>(command.addr+4),1);
    if(load<int32_t>(command.addr+8)!=0)return 1;
    const auto flags=load<uint32_t>(self.addr+4);
    if(flags&1)return 1;
    store<uint32_t>(self.addr+4,flags|1u);
    constexpr uint32_t slots[]={0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t indices[]={0x2e5d50,0x303498,0x2e79f0,0x311cd8,0x304918};
    uint32_t table=load<uint32_t>(slots[GA2_DISC]);
    for(unsigned i=0;i<5;++i)
        store<int32_t>(frame.addr()+4*i,load<int32_t>(indices[GA2_DISC]+4*i));
    if(!table){
        table=C00059(0x144c).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(table));
        store<uint32_t>(slots[GA2_DISC],table);
    }
    Common_SetBit0OfIndexedWords(gptr<void>(table),1,gptr<int32_t>(frame.addr()),5);
    for(unsigned i=0;i<2;++i)
        Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+8)),gptr<void>(load<uint32_t>(self.addr+0x6c+4*i)),0);
    Game_UpdateCgDisplayFromFlags_C03936(self);
    Game_StoreReturnValue_C04183(gptr<void>(load<uint32_t>(self.addr+0x18)));
    return 1;
}
GA2_END_DISC_NS
