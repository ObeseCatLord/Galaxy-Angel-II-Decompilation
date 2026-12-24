#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t238.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x1dd650, mugen-1 0x1f5cd8, mugen-2 0x1df0f8, eigou-1 0x200128, eigou-2 0x1f68b8; cluster C03568
// Clear four text rates, then apply each packed text entry.
void C03568(gptr<void> self,gptr<void> entries)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,19); w114::save(frame,0x30,31);
    for (uint32_t i=0;i<4;++i)
        Game_SetRateOrClear1C08(0.0f,gptr<void>(load<uint32_t>(self.addr+0x50+i*0xa0)));
    uint32_t entry=entries.addr+4;
    for (int32_t i=0;i<load<int32_t>(entries.addr);++i) {
        const uint64_t slot=load<uint8_t>(entry);
        const int32_t kind=load<uint8_t>(entry+1);
        const uint32_t color=load<uint32_t>(entry+4);
        const float first=load<float>(entry+8), second=load<float>(entry+0xc);
#if GA2_DISC_IS(EIGOU_1)
        C03556(first,second,0.0f,self,slot,kind,gptr<const char>(entry+0x10),color,0,-1,-1,0,0);
#else
        C07208(first,second,self,slot,kind,gptr<const char>(entry+0x10),color,0,-1,-1,0,0);
#endif
        entry+=(static_cast<uint32_t>(load<uint16_t>(entry+2))+0x13u)&~3u;
    }
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x17b208, mugen-2 0x17cca8; cluster C06874
// Initialize the OCSharp-specific table pointers and per-instance words.
void C06874(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10);
    w114::save(frame,0,16); w114::save(frame,8,31);
    C06872(self);
    store<uint32_t>(self.addr+8,kData_Vtbl_OCSharpA_t238);
    store<uint32_t>(self.addr+0x24,kData_Vtbl_OCSharpB_t238);
    store<uint32_t>(self.addr+0x2c,kData_Vtbl_OCSharpC_t238);
    store<uint32_t>(self.addr+0x9b0,0); store<uint32_t>(self.addr+0x9b4,0);
    const uint32_t index=load<uint32_t>(kData_Word_SharpIndex_t216);
    const uint32_t game=load<uint32_t>(kData_Ptr_Game_t238);
    store<uint32_t>(self.addr+0x9bc,0);
    const uint32_t array=load<uint32_t>(game+0x800);
    store<uint32_t>(self.addr+0x9c0,0); store<uint32_t>(self.addr+0x9c4,0);
    store<uint32_t>(self.addr+0x9b8,array+index*0x7cu);
    store<uint32_t>(self.addr+0x9dc,0); store<uint32_t>(self.addr+0x9e0,0); store<uint32_t>(self.addr+0x9e4,0);
    for (int32_t i=4;i>=0;--i) store<uint32_t>(self.addr+0x9c8+4u*static_cast<uint32_t>(i),0);
    store<uint32_t>(self.addr+0x9ec,0); store<uint32_t>(self.addr+0x9f0,0);
    store<uint32_t>(self.addr+0x9f4,0); store<uint32_t>(self.addr+0x9f8,0); store<uint32_t>(self.addr+0x9e8,0);
}
#endif

// orig zettai 0x1f5310, mugen-1 0x20e750, mugen-2 0x1f6dc8, eigou-1 0x21ad78, eigou-2 0x20f4b0; cluster C03926
// Find the first empty render slot and initialize it from the handle.
int32_t C03926(gptr<void> self,uint32_t handle)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0x10,16); w114::save(frame,0x18,17);
    w114::save(frame,0x20,18); w114::save(frame,0x28,19); w114::save(frame,0x30,31);
    store<uint32_t>(frame.addr(),handle);
    for (uint32_t i=0;i<16;++i) {
        const uint32_t target=self.addr+0x18+4*i;
        if (load<uint32_t>(target)) continue;
        uint32_t table=load<uint32_t>(kData_Word_RaHandleTable_t238);
        if (!table) {
            table=C00059(0x144c).addr;
            Common_InitRaHandleTables_C00077(gptr<void>(table));
            store<uint32_t>(kData_Word_RaHandleTable_t238,table);
        }
        const uint32_t source=HandleTable_GetValue(gptr<void>(table),load<uint32_t>(frame.addr()));
        const auto object=C00059(0x130);
        Game_InitRamblingRender_C03912(object,load<uint32_t>(source+0x74),load<uint32_t>(frame.addr()));
        store<uint32_t>(target,object.addr);
        return static_cast<int32_t>(i);
    }
    return -1;
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x214258; cluster C03826
// Decode one of the five paired scene flags into an output value.
uint32_t C03826(uint64_t a0,uint64_t a1,uint64_t a2,uint64_t count,gptr<const uint32_t> index,gptr<uint32_t> out)
{
    (void)a0; (void)a1; (void)a2;
    ::ga2::GuestFrame frame(0x30);
    for (unsigned i=0;i<5;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x28,31);
    if (count!=1) return 4;
    const uint32_t selected=load<uint32_t>(index.addr);
    if (selected>=5) return 4;
    uint32_t scene=load<uint32_t>(0x2fe2e8);
    if (!scene) {
        scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(0x2fe2e8,scene);
    }
    const uint32_t flags=load<uint32_t>(load<uint32_t>(scene+0x1c)+0xc);
    uint32_t result=0;
    if (flags&(0x400000u<<selected)) result=(flags&(0x8000000u<<selected))?2u:1u;
    store<uint32_t>(out.addr,result);
    return 0;
}
#endif
GA2_END_DISC_NS
