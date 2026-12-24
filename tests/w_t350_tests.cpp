// Synthetic scene handoff and construction cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t210.h"
#include "ga2/data_addr_wave_t234.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x9d0000, scene=0x910000, child=0x920000, part=0x930000,
    fixed=0x940000, list=0x950000, manager=0x960000, blend=0x970000;
constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void boot350(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void handoff350(bool guest)
{
    Env e; if(!e.ok) return;
    boot350(e);
#if !GA2_FAMILY_IS(A)
    put32(kData_Word_SaveLoadScene_t210,0);
    put32(kData_Word_SaveLoadList_t210,0);
    invoke<&Game_ReleaseSaveLoadToScene_C01356>(e,guest,kAddr_Game_ReleaseSaveLoadToScene_C01356);
    GA2T_CHECK(get32(kData_Word_SaveLoadScene_t210)==0);
    GA2T_CHECK(get32(kData_Word_SaveLoadList_t210)==0);
    // Delete an allocated empty list even when there is no save/load scene.
    seedHeap(kData_Obj_DefaultHeap,0xb00000,0x40000);
    const uint32_t empty=C00059(0x20).addr;
    put32(empty,empty); put32(empty+4,empty);
    put32(kData_Word_SaveLoadList_t210,empty);
    invoke<&Game_ReleaseSaveLoadToScene_C01356>(e,guest,kAddr_Game_ReleaseSaveLoadToScene_C01356);
    GA2T_CHECK(get32(kData_Word_SaveLoadList_t210)==0);
#else
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(child+0x1c,3);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t bytes=0x8b44;
#else
    constexpr uint32_t bytes=0x8b4c;
#endif
    *mem(child+bytes)=0xe1;
    invoke<&Game_CopySceneByte_C06733>(e,guest,kAddr_Game_CopySceneByte_C06733,gptr<void>(self));
    GA2T_CHECK(get32(self+0x3c)==0xe1);
    put32(child+0x1c,0); *mem(child+bytes)=0x42;
    invoke<&Game_CopySceneByte_C06733>(e,guest,kAddr_Game_CopySceneByte_C06733,gptr<void>(self));
    GA2T_CHECK(get32(self+0x3c)==0x42);
#endif
    GA2T_CHECK(!guest || e.preserved());
}
void restart350(bool guest)
{
    Env e; if(!e.ok) return;
    boot350(e);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t idx=0x88,count=0x7c,mode=0x68,items=0x80,constant=0x84,clear=0x4c,other=0x6c,blendSlot=0x2b68f4;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t idx=0x88,count=0x7c,mode=0x68,items=0x80,constant=0x84,clear=0x50,other=0x6c,blendSlot=0x2b83f4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t idx=0xac,count=0xa0,mode=0x88,items=0xa4,constant=0xa8,clear=0x70,other=0x8c,blendSlot=0x2e0e74;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t idx=0xc4,count=0xb8,mode=0xa0,items=0xbc,constant=0xc0,clear=0x88,other=0xa4,blendSlot=0x2d3e74;
#else
    constexpr uint32_t idx=0xc4,count=0xb8,mode=0xa0,items=0xbc,constant=0xc0,clear=0x88,other=0xa4,blendSlot=0x2d2df4;
#endif
    put32(self+count,3); put32(self+items,list); put32(list,part);
    put32(self+constant,fixed); put32(blendSlot,blend);
    put32(self+clear,17); put32(self+other,19);
    invoke<&Game_RestartVisiblePart_C01022>(e,guest,kAddr_Game_RestartVisiblePart_C01022,gptr<void>(self));
    GA2T_CHECK(get32(self+mode)==(GA2_DISC_IS(MUGEN_2)?2u:1u));
    GA2T_CHECK(get32(self+idx)==0 && get32(self+clear)==0 && get32(self+other)==0);
    GA2T_CHECK((get32(part+0x10)&0x20000000u)!=0 && (get32(fixed+0x10)&0x20000000u)!=0);
    GA2T_CHECK(!guest || e.preserved());
}
void construct350(bool guest)
{
    Env e; if(!e.ok) return;
    boot350(e);
    seedHeap(kData_Obj_DefaultHeap,0xb00000,0x40000);
    constexpr uint32_t handles=0x980000,slots=0x982000,tags=0x982100,free=0x982200;
    put32(handles+4,slots); put32(handles+8,slots+0x10);
    put32(handles+0x14,tags); put32(handles+0x18,tags+0x10);
    put32(handles+0x20,free); put32(handles+0x24,free);
    put32(handles+0x28,free+0x10); put32(handles+0x2c,free+0x20);
    for(uint32_t i=0;i<4;++i) put32(free+4*i,i);
    put32(kData_Ptr_HandleTables_t105,handles); put32(kData_Word_NoSlotHandle_t175,0x0badc0de);
    constexpr uint32_t idx[]{0x2deca0,0x2fb9b8,0x2e0948,0x309d68,0x2fcdd0};
    constexpr uint32_t strings[]{0x2bcfa4,0x2d94bc,0x2beac0,0x2e755c,0x2da560};
    constexpr uint32_t hook[]{0x2b64d0,0x2d29d0,0x2b7fd0,0x2e0a50,0x2d3a50};
    constexpr uint32_t node=0x990000,header=0x991000,data=0x992000,paths=0x993000,base=0x994000,pool=0xa10000;
    auto str=[](uint32_t a,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(a)),s); };
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    put32(hook[GA2_DISC],0); put32(kData_Word_TextFd_t205,0xffffffffu);
    std::memset(mem(kData_NamedTables),0,0x140);
    put32(kData_NamedTables+4,header); put32(kData_NamedTables+8,node);
    put32(kData_NamedTables+0xc,data); put32(kData_NamedTables+0x24,1);
    put32(header+4,1); str(idx[GA2_DISC],"scene");
    constexpr const char content[]="[BASE]\nBASEDIR=base\n[PARTS]\n#0=one\n#1=two\n";
    str(data,content); put32(node,idx[GA2_DISC]); put32(node+8,sizeof(content)-1);
    put32(strings[GA2_DISC],paths); put32(strings[GA2_DISC]+4,paths+0x10);
    put32(strings[GA2_DISC]+8,paths+0x20);
    str(paths,"BASE"); str(paths+0x10,"BASEDIR"); str(paths+0x20,"PARTS");
    put32(kData_NodeList_7fb700,base+0x1c);
    put32(base+0x1c,base+0x100+0x1c); put32(base+0x100+0x1c,kData_NodeList_7fb700);
    str(base+0x34,"one"); str(base+0x134,"two");
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),pool,0x400,0x118);
    put32(self+0x48,manager); put32(manager,manager); put32(manager+4,manager);
    put32(kData_Word_FontRefs_t173,1);
    invoke<&Game_ConstructSceneParts_C01533>(e,guest,kAddr_Game_ConstructSceneParts_C01533,
        gptr<void>(self),3u,manager,0x12345678u);
    GA2T_CHECK(get32(self+0x34)==3 && get32(self+0x4c)==0x12345678);
    GA2T_CHECK(get32(self+8)==kData_Vtbl_SysDialogA_t234);
    GA2T_CHECK(get32(self+0x24)==kData_Vtbl_SysDialogB_t234 && get32(self+0x2c)==kData_Vtbl_SysDialogC_t234);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(self+0x250)==0xffffffffu && get32(self+0x254)==0xffffffffu);
    GA2T_CHECK(get32(self+0x268)==4 && get32(self+0x270)==1 && get32(self+0x274)==5);
#elif GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(self+0x1ec)==0xffffffffu && get32(self+0x1f0)==0xffffffffu);
#else
    GA2T_CHECK(get32(self+0x1f0)==0xffffffffu && get32(self+0x1f4)==0xffffffffu);
#endif
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t partOff=0x60;
#elif GA2_FAMILY_IS(A)
    constexpr uint32_t partOff=0x5c;
#else
    constexpr uint32_t partOff=0x60;
#endif
    GA2T_CHECK(get32(self+partOff)==base && get32(self+partOff+4)==base+0x100);
    GA2T_CHECK(get32(kData_Word_FontRefs_t173)==2 && (!guest || e.preserved()));
}
}
int runW350Scene()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { handoff350(guest); restart350(guest); construct350(guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW350Scene);
}
GA2_END_DISC_NS
