// Scene flag collection and event commands.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "game/w_t104_singletons.h"
#include "ga2/fpu.h"
#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

uint64_t signedWord358(uint32_t value)
{
    return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
}

gptr<void> resolve358(gptr<void> owner)
{
    const auto table=t104::handleTable();
    return gptr<void>(HandleTable_GetValue(table,Game_GetTableWord14(owner,0)));
}

// The two singleton sizes vary independently by disc.
gptr<void> event358()
{
    const uint32_t slot=kData_Ptr_EventMode_t104;
    uint32_t object=load<uint32_t>(slot);
    if(!object) {
        constexpr uint32_t size=GA2_DISC_IS(EIGOU_1)?0x138u:GA2_FAMILY_IS(A)?0xf8u:0x100u;
        object=C00059(size).addr;
        AdvMode_CEventMode_CEventMode(gptr<void>(object));
        store<uint32_t>(slot,object);
    }
    return gptr<void>(object);
}

gptr<void> interface358()
{
    const uint32_t slot=kData_Ptr_InterfaceMgr_t104;
    uint32_t object=load<uint32_t>(slot);
    if(!object) {
        constexpr uint32_t size=GA2_DISC_IS(EIGOU_1)?0x4cu:0x48u;
        object=C00059(size).addr;
        AdvMode_CIntefaceMgr_CIntefaceMgr(gptr<void>(object));
        store<uint32_t>(slot,object);
    }
    return gptr<void>(object);
}

struct FloatSave358 {
    uint32_t address;
    ~FloatSave358() {
        ::ga2::g_env.ctx->f[20]=std::bit_cast<float>(load<uint32_t>(address));
    }
};

float ticks358(int32_t value)
{
    return ::ga2::fdivS(static_cast<float>(value),1000.0f);
}
}

#if GA2_DISC_IS(EIGOU_1)
// orig eigou-1 0x145140; cluster C01126
// Release the old entry nodes before reloading the selected section.
void C01126(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,31);
    const uint32_t list=load<uint32_t>(self.addr+0x11c);
    for(int32_t i=0;i<load<int32_t>(list+0x28);++i) {
        const uint32_t entry=load<uint32_t>(list+0x34)+static_cast<uint32_t>(i)*0x150;
        const uint32_t node=load<uint32_t>(entry+0x14c);
        if(node) {
            Common_ReleasePoolNode_C00195(signedWord358(node));
            store<uint32_t>(entry+0x14c,0);
        }
    }
    C01116(gptr<void>(load<uint32_t>(self.addr+0x11c)),signedWord358(load<uint32_t>(self.addr+0x104)));
    const int32_t count=load<int32_t>(load<uint32_t>(self.addr+0x11c)+0x28);
    store<uint32_t>(self.addr+0x10c,0);
    store<uint32_t>(self.addr+0x114,0);
    const int32_t pages=std::bit_cast<int32_t>(static_cast<uint32_t>(count)+5u)/6;
    store<int32_t>(self.addr+0x110,pages);
    Game_UpdateSelectionReferences_C01128(self);
    (void)Game_CallSlotObjectMethod_C01225(gptr<void>(load<uint32_t>(self.addr)),4,2,
                                          signedWord358(load<uint32_t>(self.addr+0x104)));
}
#endif

// orig zettai 0x2018e0, mugen-1 0x21afc8, mugen-2 0x203388, eigou-1 0x227c80, eigou-2 0x21c038; cluster C04111
// Visit the scene records, recording all masks and up to limit matching addresses.
uint32_t C04111(gptr<void> self,int64_t selector,gptr<void> output,int64_t limit)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    constexpr uint32_t offsets[]{0x58,0x5c,0x58,0x5c,0x5c};
    constexpr uint32_t strides[]{0xdc,0xe8,0xdc,0xec,0xe8};
    const uint32_t header=self.addr+offsets[GA2_DISC];
    uint32_t entry=load<uint32_t>(header+4);
    const uint32_t end=load<uint32_t>(header+8);
    uint32_t out=output.addr, count=0;
    while(entry!=end) {
        const uint32_t flags=Game_EvaluateSceneFlags_C04107(gptr<void>(entry),selector);
        store<uint32_t>(entry,flags);
        if(flags) {
            if(static_cast<int64_t>(static_cast<int32_t>(count))<limit)
                store<uint32_t>(out,entry);
            out+=4;
            ++count;
        }
        entry+=strides[GA2_DISC];
    }
    return count;
}

// orig zettai 0x1eb0f8, mugen-1 0x203938, mugen-2 0x1ecba0, eigou-1 0x20f440, eigou-2 0x2045a0; cluster C03759
// Change a background model and reset or set the associated interface bit.
uint32_t C03759(uint64_t,uint64_t,uint64_t,int64_t mode,gptr<int32_t> index)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20);
    w114::save(frame,0x28,31);
    if(mode!=1) return 4;
    const int32_t selected=load<int32_t>(index.addr);
    // Event allocations are 0xf8/0x100/0x138; interface allocations are 0x48/0x4c.
    (void)t104::handleTable();
    const auto event=resolve358(event358());
    if(selected<0) Game_DeleteBgModelAt_C03399(event,0);
    else Game_SetBackgroundModel_C03397(event,0,selected,0x6bd);
    const auto table=t104::handleTable();
    const uint32_t interfaceHandle=Game_GetTableWord4OrDefault(interface358(),0);
    const auto interface=gptr<void>(HandleTable_GetValue(table,interfaceHandle));
    Game_SetBit9OfWord48(interface,selected<0?0:1);
    return 0;
}

// orig zettai 0x1ecbe0, mugen-1 0x205c60, mugen-2 0x1ee698, eigou-1 0x211e48, eigou-2 0x2068c8; cluster C03779
// Apply a timed event record, or request a resource while mode two is active.
uint32_t C03779(gptr<void> self,uint64_t,uint64_t mode,int64_t count,gptr<void> config)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,31);
    store<uint32_t>(frame.addr()+0x38,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
    FloatSave358 restore{frame.addr()+0x38};
    if(count<2) return 4;
    const auto handles=t104::handleTable();
    const uint32_t object=HandleTable_GetValue(handles,load<uint32_t>(self.addr+0x2c));
    const float duration=ticks358(load<int32_t>(config.addr));
    ::ga2::g_env.ctx->f[20]=duration;
    const uint32_t kind=load<uint32_t>(config.addr+4);
    const auto word=[&](uint32_t offset) { return load<uint32_t>(config.addr+offset); };
    const auto scaled=[&](uint32_t offset) { return ticks358(load<int32_t>(config.addr+offset)); };
    if(mode==2) {
        if(kind!=1 && kind!=3 && !(GA2_DISC_IS(EIGOU_1) && kind==9)) return 0;
        const int32_t previous=load<int32_t>(self.addr+0x40);
        store<uint32_t>(self.addr+0x40,static_cast<uint32_t>(previous)+1u);
        (void)Game_RequestStaffRollResource_C04204(gptr<void>(object),static_cast<int32_t>(word(8)),
                                                   previous>0?3:2);
        return load<int32_t>(self.addr+0x40)>=3?5:0;
    }
    if(Game_DispatchEventKey_C03721(self)) return 2;
    if(mode!=0) return 0;
    constexpr uint32_t kindLimit=GA2_DISC_IS(EIGOU_1)?10u:8u;
    if(kind>=kindLimit) return 0;
    const auto append=[&](uint32_t payload,float x0,float x1=0,float x2=0,float x3=0,
                          float x4=0,float x5=0) {
        Game_AppendStaffrollAxlRecord_C04215(gptr<void>(object),kind,payload,duration,
                                             x0,x1,x2,x3,x4,x5);
    };
    const auto basic=[&](uint32_t payload) {
        Unknown_AppendEventRecord_C04216(gptr<void>(object),kind,payload,duration);
    };
    switch(kind) {
    case 0: basic(0); break;
    case 1: case 3:
    case 9: // Only eigou-1 routes index nine to this handler.
        if(kind==9 && !GA2_DISC_IS(EIGOU_1)) break;
        if(count<7) basic(word(8));
        else {
            const float tail0=count>=8?static_cast<float>(load<int32_t>(config.addr+0x1c)):0;
            const float tail1=count>=9?static_cast<float>(load<int32_t>(config.addr+0x20)):0;
            append(word(8),scaled(0xc),static_cast<float>(load<int32_t>(config.addr+0x10)),
                   static_cast<float>(load<int32_t>(config.addr+0x14)),
                   ::ga2::fdivS(static_cast<float>(load<int32_t>(config.addr+0x18)),100.0f),
                   tail0,tail1);
        }
        break;
    case 2: case 4:
        append(0,count>=3?scaled(0xc):load<float>(object+(GA2_FAMILY_IS(A)?0xa8:0xb8)));
        break;
    case 5: append(word(8),count>=4?scaled(0xc):1.0f); break;
    case 6: if(count>=4) append(word(8),scaled(0xc)); break;
    case 7: append(0,count>=3?scaled(0xc):1.0f); break;
    default: break;
    }
    return 0;
}
GA2_END_DISC_NS
