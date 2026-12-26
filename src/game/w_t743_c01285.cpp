// orig zettai 0x14c6a0, mugen-1 0x14fbe8, mugen-2 0x14cf08, eigou-1 0x151458, eigou-2 0x150800; cluster C01285
// Build the selector chart from an indexed section or randomized scene defaults, then attach its fade task.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/fpu.h"
#include "ga2/bits.h"
#include <initializer_list>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
using ::ga2::types::CIdxRead;
namespace {
struct Layout743 {
    uint32_t source,dest,path,scene,choice,mode,taskTable,finalTable,fade;
};
constexpr Layout743 layouts743[]={
    {0x2b645c,0x2bcf2c,0x2ddda8,0x2d3be8,0x8b48,0x8b4c,0x2d4920,0x2d48c8,0x2b68f4},
    {0x2d295c,0x2d942c,0x2fa898,0x2f01e8,0x9d94,0x9d9c,0x2f0f70,0x2f0f18,0x2d2df4},
    {0x2b7f5c,0x2bea2c,0x2df958,0x2d56e8,0x8b50,0x8b54,0x2d6420,0x2d63c8,0x2b83f4},
    {0x2e09dc,0x2e74c8,0x308ca8,0x2fe2e8,0xaea8,0xaeb0,0x2ff100,0x2ff0a8,0x2e0e74},
    {0x2d39dc,0x2da4d4,0x2fbba8,0x2f12a8,0x9d98,0x9da0,0x2f2030,0x2f1fd8,0x2d3e74}
};
constexpr auto d743=layouts743[GA2_DISC];
uint32_t context743()
{
    uint32_t scene=load<uint32_t>(d743.scene);
    if(!scene) {
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(d743.scene,scene);
    }
    return load<uint32_t>(scene+0x1cu);
}
int32_t clamp743(int32_t n) {return n<0?0:n>5?5:n;}
}
void C01285(gptr<void> self,uint32_t flags)
{
    constexpr bool small=GA2_FAMILY_IS(A);
    constexpr bool e1=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t size=small?0x190:0x1c0, save=size-0x50, capacity=small?5:6;
    constexpr uint32_t bytes=small?0xe40:e1?0x980:0xe70;
    constexpr uint32_t state=small?0x158:e1?0x190:0x180;
    constexpr uint32_t ids=small?0xe0:e1?0x100:0xf0;
    ::ga2::GuestFrame frame(size);
    for(unsigned i=0;i<8;++i) w114::save(frame,save+8*i,16+i);
    w114::save(frame,save+0x40,30); w114::save(frame,save+0x48,31);
    const uint32_t sp=frame.addr(), locals=sp+save-0x10;
    store<uint32_t>(locals,self.addr);
    store<uint32_t>(d743.dest,load<uint32_t>(d743.source));
    store<uint32_t>(locals+4,0);
    (void)C00225(gptr<uint32_t>(sp),gptr<const char>(d743.path),gptr<void>(0),1,0);
    (void)Common_RefFontTexture_C00275();
    const auto list=C00059(8);
    store<uint32_t>(locals+8,0);
    Common_ListInit(list);
    store<uint32_t>(self.addr+8,list.addr);
    const gptr<CIdxRead> reader(sp+0x10);
    CIdxRead_CIdxRead(gptr<void>(reader.addr));
    (void)C00234(gptr<void>(reader.addr),gptr<const char>(d743.path+0x10),0);
    const auto task=C00059(bytes);
    const uint32_t p=task.addr;
    (void)Common_ConstructTaskBase_C00086(task,0,0);
    store<uint32_t>(p+0x2c,d743.taskTable+0x28);
    store<uint32_t>(p+8,d743.taskTable);
    store<uint32_t>(p+0x24,d743.taskTable+0x40);
    store<uint32_t>(p+0x48,list.addr);
    store<float>(p+state+0x24,-1.0f);
    store<uint32_t>(p+state+0x30,0xffffffffu);
    for(uint32_t off:{0u,4u,8u,0x18u,0x1cu,0x20u,0x2cu,0x34u})store<uint32_t>(p+state+off,0);
    store<uint32_t>(p+(small?0xe34:e1?0x96c:0xe68),0);
    C01276(task,reader);
    const uint32_t temp=sp+(small?0xd0:0xf0);
    int32_t wanted=-1;
    if(!(flags&2u)) {
        const auto chart=Game_AddressOf5C54(gptr<void>(context743()));
        const uint32_t ctx=context743();
        const int32_t packed=load<int32_t>(ctx+d743.choice);
        uint32_t suffix=load<uint32_t>(ctx+d743.mode)?0:Game_GetIndexedWord(chart,capacity*4);
        for(;;) {
            (void)Libc_sprintf_C05663(gptr<char>(temp+0x20),gptr<const char>(d743.path+0x40),
                packed>>16,packed&0xffffu,static_cast<int32_t>(suffix),0,0,0,0,0,0,0,0,0,0,0);
            if(CIdxRead_OpenSection(reader,gptr<const char>(temp+0x20)))break;
            if(!suffix){ flags|=2u; break; }
            suffix=0;
        }
        if(!(flags&2u)) {
            const uint32_t row=temp+0x40;
            for(uint32_t i=0;i<capacity;++i) {
                if(!CIdxRead_GetIntsFromIdx(reader,i,gptr<int32_t>(row),capacity-1)) break;
                const uint32_t id=load<uint32_t>(row);
                store<uint32_t>(sp+0x30+i*4,id);
                for(uint32_t j=1;j<capacity-1;++j)
                    store<uint32_t>(sp+0x50+j*0x20+i*4,load<uint32_t>(row+j*4));
                store<int32_t>(sp+0x50+i*4,clamp743(static_cast<int32_t>(Game_GetIndexedWord(chart,id-1))));
                store<uint32_t>(locals+8,i+1);
            }
            wanted=CIdxRead_GetIntFromKey(reader,gptr<const char>(e1?0x308bb8:d743.path+0x58),0);
            if(wanted<0 && load<uint32_t>(context743()+d743.mode)==0) {
                const uint32_t id=Game_GetIndexedWord(chart,capacity*4);
                if(id-1u<capacity) wanted=static_cast<int32_t>(id);
            }
            store<int32_t>(locals+4,CIdxRead_GetIntFromKey(reader,gptr<const char>(d743.path+(e1?0x58:0x60)),0));
            CIdxRead_CloseSection(reader);
        }
    }
    if(flags&2u) {
        const auto chart=Game_AddressOf5C54(gptr<void>(context743()));
        for(uint32_t i=0;i<capacity;++i) store<uint32_t>(temp+i*4,load<uint32_t>(d743.path+0x28+i*4));
        for(uint32_t i=0;i<capacity;++i) {
            const uint32_t id=load<uint32_t>(temp+i*4);
            store<uint32_t>(sp+0x30+i*4,id);
            const int32_t choice=clamp743(static_cast<int32_t>(Axl_NextRandomFromGlobalState())%6);
            store<int32_t>(sp+0x50+i*4,choice);
            for(uint32_t off:{0x70u,0x90u,0xb0u})store<uint32_t>(sp+off+i*4,0);
            if(!small) store<uint32_t>(sp+0xd0+i*4,id==2u);
            Game_SetWordAt(chart,id-1u,choice);
        }
        wanted=load<int32_t>(temp);
        store<uint32_t>(locals+8,capacity);
    }
    const uint32_t count=load<uint32_t>(locals+8);
    Game_BuildSpokeChart_C01278(task,sp+0x30,sp+0x70,sp+0x50,sp+0x90,sp+0xb0,small?count:sp+0xd0,small?0:count);
    if(wanted>=0) {
        const int32_t n=load<int32_t>(p+state+4);
        for(int32_t i=0;i<n;++i) {
            if(load<int32_t>(p+ids+4u*i)!=wanted)continue;
            const float tau=::ga2::floatFromBits(0x40c90fdau);
            float angle=::ga2::fdivS(static_cast<float>(-i)*tau,static_cast<float>(n));
            store<int32_t>(p+state+0x1c,i);
            store<uint32_t>(p+state+0x18,0);
            while(angle<0.0f) angle+=tau;
            while(angle>tau) angle-=tau;
            store<float>(p+state+8,angle); store<float>(p+state+0x14,1.0f);
            store<float>(p+state+0xc,angle); store<float>(p+state+0x10,angle);
#if GA2_FAMILY_IS(A)
            Game_RefreshSlotDisplay_C06762(task);
#elif GA2_DISC_IS(EIGOU_1)
            Game_RefreshEntryReference_C01279(task);
#else
            Game_LoadAxisScalesForSlot_C07287(task);
#endif
            break;
        }
        const int32_t duration=load<int32_t>(locals+4);
        if(duration>0) {
            store<int32_t>(p+state+0x30,wanted);
            store<int32_t>(p+state+0x34,duration);
        }
    }
    store<uint32_t>(p+state,flags&1u);
    store<uint32_t>(self.addr+0xc,load<uint32_t>(p+0x30));
    CIdxRead_Delete_C00251(gptr<void>(reader.addr),2);
    const auto finalTask=C00059(0x54);
    store<uint64_t>(locals-0x10,load<uint64_t>(d743.path+(e1?0x68:0x70)));
    (void)Common_ConstructTaskBase_C00086(finalTask,1,0);
    store<uint32_t>(finalTask.addr+8,d743.finalTable);
    store<uint32_t>(finalTask.addr+0x24,d743.finalTable+0x40);
    store<uint32_t>(finalTask.addr+0x2c,d743.finalTable+0x28);
    store<uint32_t>(finalTask.addr+0x48,self.addr);
    store<uint64_t>(finalTask.addr+0x4c,load<uint64_t>(locals-0x10));
    store<uint32_t>(self.addr+0x10,load<uint32_t>(finalTask.addr+0x30));
    Common_InitFade(gptr<void>(load<uint32_t>(d743.fade)));
    Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(sp),2);
}
GA2_END_DISC_NS
