// t257: synthetic selection, slot state and numeric display cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_wave_t145.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t124.h"
#include "ga2/data_addr_wave_t227.h"
#include "w_t115_support.h"

#include <cstring>
#include <initializer_list>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj257=0x00910000u, voice257=0x00911000u, busy257=0x00912000u;

void seed257() {
    std::memset(mem(obj257),0,0x400u);
    // A full voice list makes the sound request return without starting a voice.
    put32(kData_Word_VoiceManager_t227,voice257);
    for(uint32_t i=0;i<24u;++i) put32(voice257+8u+4u*i,busy257);
    put32(busy257+8u,1);
}
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t flag257=0x24cu, index257=0x254u, count257=0x258u, cur257=0x25cu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
constexpr uint32_t flag257=0x1ecu, index257=0x1f4u, count257=0x1f8u, cur257=0x1fcu;
#else
constexpr uint32_t flag257=0x1e8u, index257=0x1f0u, count257=0x1f4u, cur257=0x1f8u;
#endif

// One child answers the key dispatches; a separate stub records the dialog callback.
void updateBranches257(Env &env,bool guest) {
    constexpr uint32_t children=0x00930000u, child=0x00931000u, vt=0x00932000u, keys=0x00933000u;
    constexpr uint32_t voiceEntry=0x00934000u, untouched=0xabcdef01u;
    auto setup=[&](uint32_t cur,uint32_t n,std::initializer_list<uint64_t> answers) {
        seed257(); env.prepare(); stubs().reset();
        // A free entry records the requested clip before the empty sound list rejects playback.
        put32(kData_Obj_SoundList_t227+4u,0u);
        std::memset(mem(voiceEntry),0,0x40u);
        put32(voice257+8u,voiceEntry); put32(voiceEntry+0x10u,untouched);
#if GA2_DISC_IS(EIGOU_1)
        put32(obj257+0x270u,17); put32(obj257+0x274u,23);
#endif
        std::memset(mem(children),0,0x100u);
        put32(obj257+flag257,1); put32(obj257+count257,cur); put32(obj257+cur257,n);
        put32(obj257+0x4cu,children);
        put32(obj257+flag257+0x14u,stubAddress(1));
        put32(obj257+flag257+0x18u,0x92345678u);
        put32(children,child); put32(children+0x48u,keys); put32(children+0x4cu,1);
        for(uint32_t i=0;i<9u;++i) put32(keys+4u*i,0x10000u+i);
        put32(child,vt); put32(vt+0x10u,0); put32(vt+0x14u,stubAddress(0));
        stubs().results[0].assign(answers);
    };
    auto run=[&] {
        invoke<&Game_UpdateCgSlotChange_C01529>(env,guest,kAddr_Game_UpdateCgSlotChange_C01529,gptr<void>(obj257));
    };
    auto keyAt=[](size_t i,uint32_t key) {
        return i<stubs().seen.size() && stubs().seen[i].stub==0u && stubs().seen[i].a1==0x10000u+key;
    };
    auto callbackAt=[](size_t i) {
        return i<stubs().seen.size() && stubs().seen[i].stub==1u && stubs().seen[i].a0==obj257 &&
               stubs().seen[i].a1==2u && stubs().seen[i].a2==0xffffffff92345678ull;
    };
    setup(0,3,{1,0,0}); run();
    GA2T_CHECK(get32(obj257+count257)==1u && stubs().seen.size()==4u);
    GA2T_CHECK(keyAt(0,4) && callbackAt(1) && keyAt(2,5) && keyAt(3,6));
    GA2T_CHECK(get32(voiceEntry+0x10u)==0u);
    setup(1,3,{0,1,0,0}); run();
    GA2T_CHECK(get32(obj257+count257)==0u && stubs().seen.size()==5u);
    GA2T_CHECK(keyAt(0,4) && keyAt(1,3) && callbackAt(2) && keyAt(3,5) && keyAt(4,6));
    setup(2,3,{1,0,0}); run();
    GA2T_CHECK(get32(obj257+count257)==2u && stubs().seen.size()==3u);
    GA2T_CHECK(keyAt(0,4) && keyAt(1,5) && keyAt(2,6));
    GA2T_CHECK(get32(voiceEntry+0x10u)==untouched);
    setup(0,3,{0,1,0,0}); run();
    GA2T_CHECK(get32(obj257+count257)==0u && stubs().seen.size()==4u);
    GA2T_CHECK(keyAt(0,4) && keyAt(1,3) && keyAt(2,5) && keyAt(3,6));
    setup(1,3,{0,0,1}); run();
    GA2T_CHECK((get32(obj257+flag257)&2u)!=0u && get32(obj257+count257)==1u);
    GA2T_CHECK(stubs().seen.size()==3u && keyAt(0,4) && keyAt(1,3) && keyAt(2,5));
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(voiceEntry+0x10u)==17u);
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    GA2T_CHECK(get32(voiceEntry+0x10u)==1u);
#else
    GA2T_CHECK(get32(voiceEntry+0x10u)==5u);
#endif
    setup(0,2,{0,0,1}); run();
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(voiceEntry+0x10u)==17u);
#else
    GA2T_CHECK(get32(voiceEntry+0x10u)==1u);
#endif
    setup(1,2,{0,0,1}); run();
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(voiceEntry+0x10u)==23u);
#else
    GA2T_CHECK(get32(voiceEntry+0x10u)==5u);
#endif
    setup(0,3,{0,0,1}); run();
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(voiceEntry+0x10u)==17u);
#else
    GA2T_CHECK(get32(voiceEntry+0x10u)==1u);
#endif
    setup(0,3,{0,0,0,1}); run();
    GA2T_CHECK((get32(obj257+flag257)&4u)!=0u && get32(obj257+count257)==1u);
    GA2T_CHECK(stubs().seen.size()==4u && keyAt(0,4) && keyAt(1,3) && keyAt(2,5) && keyAt(3,6));
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(get32(voiceEntry+0x10u)==23u);
#else
    GA2T_CHECK(get32(voiceEntry+0x10u)==5u);
#endif
    stubs().reset();
}

void cases257() {
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return;
    for(bool guest: {false,true}) {
        updateBranches257(env,guest);
        seed257(); env.prepare();
        put32(obj257+0x6cu,1);
        put32(obj257+0x74u,3);
        invoke<&Game_StartSlotAndNotify_C01517>(env,guest,kAddr_Game_StartSlotAndNotify_C01517,gptr<void>(obj257),uint64_t(0));
        GA2T_CHECK(get32(obj257+0x74u)==3u && get32(obj257+0x6cu)==1u);
        seed257(); env.prepare();
        invoke<&Game_StartSlotAndNotify_C01517>(env,guest,kAddr_Game_StartSlotAndNotify_C01517,gptr<void>(obj257),uint64_t(0));
        GA2T_CHECK((get32(obj257+0x6cu)&9u)==9u && get32(obj257+0x74u)==3u);
        seed257(); env.prepare();
        invoke<&Game_BeginCgSlotChange_C01530>(env,guest,kAddr_Game_BeginCgSlotChange_C01530,gptr<void>(obj257),int32_t(0),int32_t(3),uint64_t(0));
        GA2T_CHECK(get32(obj257+flag257)==1u && get32(obj257+cur257)==0u && get32(obj257+count257)==0xffffffffu);
#if GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        // Slot 2 does not participate in the change count. Slot 3 does.
        for (bool fourth : {false,true}) {
            seed257(); env.prepare();
            constexpr uint32_t cg=0x930000, desc=0x931000, parts=0x932000;
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t table=0x158u;
#else
            constexpr uint32_t table=0x128u;
#endif
            put32(obj257+table,cg); put32(cg+8,4);
            put32(cg+0x28,desc); put32(cg+0x2c,parts); put32(desc+0x14,4);
            for (uint32_t k=0;k<4;++k) {
                put32(desc+0x44+0x40*k,k);
                put32(parts+4*k,k<2 || k==(fourth?3u:2u) ? 0x933000+0x100*k : 0u);
            }
            invoke<&Game_BeginCgSlotChange_C01530>(env,guest,kAddr_Game_BeginCgSlotChange_C01530,gptr<void>(obj257),int32_t(0),int32_t(3),uint64_t(0));
            GA2T_CHECK(get32(obj257+cur257)==(fourth?3u:2u));
            GA2T_CHECK(get32(obj257+count257)==(fourth?2u:1u));
        }
#endif
        seed257(); env.prepare();
        put32(obj257+flag257,3);
        invoke<&Game_UpdateCgSlotChange_C01529>(env,guest,kAddr_Game_UpdateCgSlotChange_C01529,gptr<void>(obj257));
        GA2T_CHECK(get32(obj257+flag257)==2u);
        seed257(); env.prepare();
        put32(obj257+flag257,1);
        invoke<&Game_BeginCgSlotChange_C01530>(env,guest,kAddr_Game_BeginCgSlotChange_C01530,gptr<void>(obj257),int32_t(2),int32_t(3),uint64_t(0));
        GA2T_CHECK(get32(obj257+flag257)==1u && get32(obj257+index257)==0u);
        seed257(); env.prepare();
        put32(obj257+cur257,7);
        invoke<&Game_UpdateCgSlotChange_C01529>(env,guest,kAddr_Game_UpdateCgSlotChange_C01529,gptr<void>(obj257));
        GA2T_CHECK(get32(obj257+cur257)==7u);
        seed257(); env.prepare();
        invoke<&Game_UpdateSysMenu_C01511>(env,guest,kAddr_Game_UpdateSysMenu_C01511,gptr<void>(obj257));
        GA2T_CHECK(get32(obj257+0x6cu)==0u);
        seed257(); env.prepare();
        put32(obj257+0x6cu,3);
        invoke<&Game_UpdateSysMenu_C01511>(env,guest,kAddr_Game_UpdateSysMenu_C01511,gptr<void>(obj257));
        GA2T_CHECK(get32(obj257+0x6cu)==0x12u);
        seed257(); env.prepare();
        put32(obj257+0x6cu,0x10u);
        invoke<&Game_UpdateSysMenu_C01511>(env,guest,kAddr_Game_UpdateSysMenu_C01511,gptr<void>(obj257));
        GA2T_CHECK(get32(obj257+0x6cu)==0u);
        seed257(); env.prepare();
        constexpr uint32_t table=0x00920000u, iface=0x00922000u, slots=0x00923000u, gen=0x00924000u;
        constexpr uint32_t ra=0x00925000u, node=0x00926000u;
        put32(kData_Ptr_C00091_HandleTables_t145,table); put32(kData_Word_InterfaceMgr_t191,iface);
        put32(table+4u,slots); put32(table+8u,slots+8u); put32(table+0x14u,gen);
        put32(gen,0x20u); put32(gen+4u,0x21u); put32(slots,ra); put32(slots+4u,node);
        put32(obj257+0x24u,0x00200000u); put32(iface+0x1cu,0x00210001u);
        put32(ra+0x78u,1); put32(node+0xa8u,2); put32(node+0x198u,2);
        invoke<&Game_SetFlagsAndPlay_C03970>(env,guest,kAddr_Game_SetFlagsAndPlay_C03970,gptr<void>(obj257),uint32_t(0x12345678u));
#if GA2_FAMILY_IS(A)
        constexpr uint32_t stored=0x80u, nodeFlag=0xa8u;
#else
        constexpr uint32_t stored=0x84u, nodeFlag=0x198u;
#endif
        GA2T_CHECK(get32(obj257+4u)==0x60u && get32(obj257+stored)==0x12345678u);
        GA2T_CHECK(get32(ra+0x78u)==0u && get32(node+nodeFlag)==0u);
        seed257(); env.prepare();
        constexpr uint32_t hist=0x00927000u, child=0x00928000u;
        put32(kData_Ptr_HistoryMgr_t124,hist); put32(hist+4u,child);
        put32(child+0x18u,0); put32(hist+0x10u,4);
        put32(iface+0x14u,0x00200000u);
#if GA2_DISC_IS(EIGOU_1)
        put32(ra+0x1c4u,0x76543210u);
#else
        put32(ra+0x1acu,0x76543210u);
#endif
        const auto empty=invoke<&Game_BeginHistoryTransition_C03645>(env,guest,kAddr_Game_BeginHistoryTransition_C03645,gptr<void>(obj257));
        GA2T_CHECK(empty==0u && get32(obj257+0xecu)==0x76543210u && get32(obj257+0x9cu)==0u && get32(obj257+0xa0u)==4u);
        seed257(); env.prepare();
        put32(obj257+0x4cu,2);
        const auto result=invoke<&Game_BeginHistoryTransition_C03645>(env,guest,kAddr_Game_BeginHistoryTransition_C03645,gptr<void>(obj257));
        GA2T_CHECK(result==1u && get32(obj257+0x4cu)==2u);
        seed257(); env.prepare();
        put32(obj257+0x10u,voice257+0x200u);
        std::memset(mem(voice257+0x200u),0,0x80u);
        put32(voice257+0x218u,busy257+0x200u);
        put32(busy257+0x328u,0xdeadbeefu);
        invoke<&Game_ResetSlotsAndPlay_C03951>(env,guest,kAddr_Game_ResetSlotsAndPlay_C03951,gptr<void>(obj257));
        GA2T_CHECK(get32(busy257+0x328u)==0u && get32(busy257+0x324u)==1u);
        seed257(); env.prepare();
        constexpr uint32_t records=0x00929000u;
        std::memset(mem(records),0,0x100u);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t selected=0x10cu, total=0x110u, reset=0x114u;
        put32(obj257+0x11cu,records); put32(records+0x30u,1);
#else
        constexpr uint32_t selected=0xf8u, total=0xfcu, reset=0x100u;
        put32(obj257+0x108u,records); put32(records+0x10u,1);
#endif
        put32(obj257+total,6); put32(obj257+reset,9);
        invoke<&Game_RotateSelection_C01194>(env,guest,kAddr_Game_RotateSelection_C01194,gptr<void>(obj257),int64_t(1),uint64_t(0));
        GA2T_CHECK(get32(obj257+selected)==1u && get32(obj257+reset)==0u);
        env.prepare();
        invoke<&Game_RotateSelection_C01194>(env,guest,kAddr_Game_RotateSelection_C01194,gptr<void>(obj257),int64_t(-1),uint64_t(0));
        GA2T_CHECK(get32(obj257+selected)==0u);
#if !GA2_DISC_IS(EIGOU_1)
        seed257(); env.prepare();
        std::memset(mem(records),0,0x100u);
        put32(obj257+0x108u,records); put32(records+0x20u,1);
#if !GA2_DISC_IS(MUGEN_2)
        put32(obj257,ra); put32(ra+0x2cu,node); put32(node+0x10u,gen);
        put32(gen+0x20u,0); put32(gen+0x24u,stubAddress(0)); stubs().reset();
#endif
        invoke<&Game_RotateSixEntries_C06749>(env,guest,kAddr_Game_RotateSixEntries_C06749,gptr<void>(obj257),int64_t(1),uint64_t(0));
        GA2T_CHECK(get32(obj257+0xf4u)==1u && get32(obj257+0xfcu)==0u);
#if !GA2_DISC_IS(MUGEN_2)
        GA2T_CHECK(stubs().seen.size()==1u && stubs().seen[0].a1==5u && stubs().seen[0].a2==1u);
#endif
#endif
        seed257(); env.prepare();
        put32(obj257+0x50u,4);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t masked=0xa4u, mask=0xacu;
#else
        constexpr uint32_t masked=0x194u, mask=0x19cu;
#endif
        put32(obj257+masked,0xffffffffu); put32(obj257+mask,1);
        invoke<&Game_RotateMaskedSelection_C01483>(env,guest,kAddr_Game_RotateMaskedSelection_C01483,gptr<void>(obj257),uint64_t(1));
        GA2T_CHECK(get32(obj257+masked)==0u);
        seed257(); env.prepare();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t idx=0x15cu, val=0x148u, acc=0x16cu;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t idx=0x124u, val=0x110u, acc=0x134u;
#else
        constexpr uint32_t idx=0xd4u, val=0xc0u, acc=0xe4u;
#endif
        invoke<&Game_StepNumberDisplay_C01318>(env,guest,kAddr_Game_StepNumberDisplay_C01318,0.01f,gptr<void>(obj257),int64_t(0));
        GA2T_CHECK(get32(obj257+acc)==floatBitsOf(0.01f) && get32(obj257+idx)==0u);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t goal=0x110u, scale=0x164u, phase=0x168u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        constexpr uint32_t goal=0xdcu, scale=0x12cu, phase=0x130u;
#else
        constexpr uint32_t goal=0x94u, scale=0xdcu, phase=0xe0u;
#endif
        put32(obj257+scale,1); put32(obj257+goal,7); env.prepare();
        invoke<&Game_StepNumberDisplay_C01318>(env,guest,kAddr_Game_StepNumberDisplay_C01318,0.04f,gptr<void>(obj257),int64_t(0));
        GA2T_CHECK(get32(obj257+val)==1u && get32(obj257+phase)==1u && get32(obj257+acc)==0u);
        env.prepare();
        invoke<&Game_StepNumberDisplay_C01318>(env,guest,kAddr_Game_StepNumberDisplay_C01318,0.04f,gptr<void>(obj257),int64_t(1));
        GA2T_CHECK(get32(obj257+val)==7u && get32(obj257+idx)==1u && get32(obj257+phase)==5u);
        put32(obj257+idx,5); env.prepare();
        invoke<&Game_StepNumberDisplay_C01318>(env,guest,kAddr_Game_StepNumberDisplay_C01318,1.0f,gptr<void>(obj257),int64_t(1));
        GA2T_CHECK(get32(obj257+val)==7u && get32(obj257+idx)==5u);
#if !GA2_DISC_IS(EIGOU_1)
        seed257(); env.prepare();
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t mark=0x88u;
#else
        constexpr uint32_t mark=0x8cu;
#endif
        put32(obj257+mark,3);
        invoke<&Game_SkipMarkedEntries_C06750>(env,guest,kAddr_Game_SkipMarkedEntries_C06750,gptr<void>(obj257),int32_t(1));
        GA2T_CHECK(get32(obj257+mark)==3u);
        put32(obj257+mark,0u);
#if GA2_DISC_IS(MUGEN_2)
        constexpr uint32_t marks=0x78u;
#else
        constexpr uint32_t marks=0x7cu;
#endif
        put32(obj257+marks+4u,2u); env.prepare();
        invoke<&Game_SkipMarkedEntries_C06750>(env,guest,kAddr_Game_SkipMarkedEntries_C06750,gptr<void>(obj257),int32_t(1));
        GA2T_CHECK(get32(obj257+mark)==2u);
#endif
#if !GA2_DISC_IS(ZETTAI) && !GA2_DISC_IS(MUGEN_2)
        seed257(); env.prepare();
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t a=0x120u,b=0x124u,c=0x128u,d=0x12cu,x=0x1a0u,y=0x1a4u,z=0x10cu;
#else
        constexpr uint32_t a=0xecu,b=0xf0u,c=0xf4u,d=0xf8u,x=0x168u,y=0x16cu,z=0xd8u;
#endif
        put32(obj257+a,2); put32(obj257+b,1); put32(obj257+c,1); put32(obj257+d,2);
        put32(obj257+x,busy257); put32(obj257+y,busy257+0x100u); put32(obj257+z,9);
        put32(busy257+0x10u,0); put32(busy257+0x110u,0);
        invoke<&Game_ClearSelectionBits_C01330>(env,guest,kAddr_Game_ClearSelectionBits_C01330,gptr<void>(obj257));
        GA2T_CHECK(get32(busy257+0x10u)==0x40000000u && get32(busy257+0x110u)==0x40000000u && get32(obj257+z)==0u);
#endif
#if GA2_DISC_IS(MUGEN_2)
        seed257(); env.prepare();
        put32(obj257+0x108u,busy257); put32(busy257+16u+8u,31u);
        invoke<&Game_RotateSixEntries_C06749>(env,guest,kAddr_Game_RotateSixEntries_C06749,gptr<void>(obj257),int64_t(1),uint64_t(0));
        GA2T_CHECK(get32(obj257+0xf4u)==1u && get32(obj257+0xfcu)==6u);
#endif
    }
}
}
int runW257() {
    const int before=counters().failures;
    const ::ga2::Env saved=::ga2::g_env;
    cases257();
    ::ga2::g_env=saved;
    return counters().failures-before;
}
GA2T_REGISTER(runW257);
}
GA2_END_DISC_NS
