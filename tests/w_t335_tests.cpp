// Synthetic scene, model and event slot cases for t335.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t11.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t314.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000u, scene=0x910000u, child=0x920000u,
    values=0x940000u, event=0x950000u, handles=0x960000u, db=0x970000u,
    reader=0x980000u, record=0x990000u;
constexpr uint32_t sceneSlots[]{0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t eventSlots[]{0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
constexpr uint32_t handleSlots[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
constexpr uint32_t dbSlots[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
void boot335(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void request335(bool guest) {
    Env env; if(!env.ok) return;
    boot335(env);
    std::memset(mem(scene),0,0x40u);
    std::memset(mem(child),0,0x12000u);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,child);
    put32(kData_Ptr_HandleTables_t105,handles); put32(eventSlots[GA2_DISC],event);
    put32(event+0x24u,0u); put32(dbSlots[GA2_DISC],db); put32(db+0x150u,reader);
    put16(values,0x8123u); put16(values+2u,0xfedcu); put16(values+4u,7u);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t offset=0x134u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t offset=0x13cu;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t offset=0x1b3cu;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t offset=0x1808u;
#else
    constexpr uint32_t offset=0x1804u;
#endif
    constexpr uint32_t half=GA2_DISC_IS(EIGOU_1)?0x5c80u:0x5c40u;
    invoke<&Game_RequestEventModeResource_C03976>(env,guest,kAddr_Game_RequestEventModeResource_C03976,
        gptr<const int16_t>(values));
    GA2T_CHECK(get16(child+offset+half)==0x8123u && get16(child+offset+half+2u)==0xfedcu);
    GA2T_CHECK(get32(eventSlots[GA2_DISC])==event && get32(kData_Ptr_HandleTables_t105)==handles);
#if GA2_DISC_IS(EIGOU_1)
    // A negative signed resource ID returns after updating the halfwords.
    put32(eventSlots[GA2_DISC],0u); put32(kData_Ptr_HandleTables_t105,0u);
    put16(values,12u); put16(values+4u,0xffffu);
    invoke<&Game_RequestEventModeResource_C03976>(env,guest,kAddr_Game_RequestEventModeResource_C03976,
        gptr<const int16_t>(values));
    GA2T_CHECK(get16(child+offset+half)==12u);
    GA2T_CHECK(get32(eventSlots[GA2_DISC])==0u && get32(kData_Ptr_HandleTables_t105)==0u);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
uint64_t callbackWords335[5]{};
void capture335(unsigned, R5900Context *ctx) {
    for(unsigned i=0;i<4u;++i) callbackWords335[i]=get(*ctx,8u+i);
    // The ninth argument is at the callback's current stack pointer.
    callbackWords335[4]=get32(static_cast<uint32_t>(get(*ctx,29u)));
}
void events335(bool guest) {
    Env env; if(!env.ok) return;
    boot335(env);
    std::memset(mem(self),0,0x180u); std::memset(mem(record),0,0x40u);
    put32(self+0x10u,record); put32(self+0x14u,1u);
    put32(self+0x1cu,0x00123456u); put32(self+0x20u,0x1234u); put32(self+0x144u,stubAddress(0)); put32(self+0x148u,0xabcdu);
    put32(record,0xffffffffu); put32(record+8u,0x11223344u);
    put32(record+0xcu,0x0000809au);
#if GA2_DISC_IS(EIGOU_1)
    put32(record+0x14u,0x81234567u); put32(record+0x18u,0x12345678u);
    static_cast<unsigned char *>(mem(record+0x1eu))[0]=0xabu;
#else
    put32(record+0x18u,0x81234567u); put32(record+0x1cu,0x12345678u);
#endif
    stubs().effect=capture335;
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x14u)==2u && stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) {
        const auto &s=stubs().seen[0];
        GA2T_CHECK(s.a0==self && s.a1==0u && s.a2==0x00123456u && s.a3==0x1234u);
        GA2T_CHECK(callbackWords335[4]==0xabcdu);
        GA2T_CHECK(callbackWords335[0]==0x11223344u);
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(callbackWords335[1]==0xabu && callbackWords335[3]==0x12345678u);
#else
        GA2T_CHECK(callbackWords335[1]==0x9au && callbackWords335[3]==0x12345678u);
#endif
        GA2T_CHECK(callbackWords335[2]==0xffffffff81234567ull);
    }
    stubs().reset();
    // Negative record IDs mark the slot as timed without playing a sound.
    put32(self+0x14u,3u); put32(self+0x1cu,0xffffff5au);
    put32(self+0x3cu,0xffffffffu); put32(self+0xb8u,9u); put32(kData_Word_2cdc60,42u);
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x14u)==4u && (get32(self+0x18u)&1u)!=0u);
    GA2T_CHECK(get32(self+0x34u)==9u && get32(self+0xb8u)==10u && get32(self+0x38u)==42u);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t flag=0x20u;
#else
    constexpr uint32_t flag=0x0fu;
#endif
    GA2T_CHECK((static_cast<unsigned char *>(mem(record+flag))[0]&4u)!=0u);
    GA2T_CHECK(get32(self+0xbcu)==0x1234u && get32(self+0xc0u)==0xffffffffu);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) {
        const auto &s=stubs().seen[0];
        GA2T_CHECK(s.a1==1u && s.a2==0xffffffffffffff5aull && s.a3==0x1234u);
    }
    stubs().reset();
    put32(self+0x2cu,0xdecafu); put32(self+0x30u,floatBitsOf(1.75f));
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x14u)==4u && get32(self+0x30u)==floatBitsOf(2.0f));
    GA2T_CHECK(stubs().seen.empty());
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+0x14u)==0u && get32(self+0x10u)==0u && get32(self+0x18u)==0u);
    GA2T_CHECK(get32(self+0x20u)==0x1234u && get32(self+0x2cu)==0u && get32(self+0x1cu)==0x15au);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) GA2T_CHECK(stubs().seen[0].a1==2u && stubs().seen[0].a2==0xffffffffffffff5aull);
    // A nonnegative ID takes the sound path. An inactive bank returns no voice.
    stubs().reset();
    constexpr uint32_t soundMgr=0xa80000u;
    std::memset(mem(soundMgr),0,0x200u); std::memset(mem(child),0,0x12000u);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,child);
    put32(kData_SlotMgr_2b68e0,soundMgr);
    put32(record,5u); put32(record+4u,1u);
    put32(self+0x10u,record); put32(self+0x14u,3u); put32(self+0x18u,0u);
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x14u)==4u && get32(self+0x18u)==0u && get32(self+0x2cu)==0u);
    // Sound completion requires strictly more than two serial ticks.
    put32(self+0x30u,0u); put32(self+0x38u,10u); put32(self+0x2cu,0u);
    put32(kData_SlotMgr_2b68e0,0u); put32(kData_Word_2cdc60,12u);
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x14u)==4u);
    put32(kData_Word_2cdc60,13u);
    invoke<&Game_UpdateEventSlots_C01813>(env,guest,kAddr_Game_UpdateEventSlots_C01813,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+0x14u)==0u);
    GA2T_CHECK(!guest || env.preserved());
}
#if GA2_FAMILY_IS(A)
void claim335(bool guest) {
    Env env; if(!env.ok) return;
    boot335(env);
    std::memset(mem(self),0,0x720u); std::memset(mem(child),0,0x12000u);
    std::memset(mem(db),0,0x40u);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,child);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t gate=0x8b40u, table=0x2dff48u, words=0x5c54u;
#else
    constexpr uint32_t gate=0x8b48u, table=0x2e1be8u, words=0x5c5cu;
#endif
    put32(kData_FindTablePtr,db);
    auto run=[&](int64_t index,uint64_t value) {
        invoke<&Game_ClaimSceneRecord_C06812>(env,guest,kAddr_Game_ClaimSceneRecord_C06812,
            gptr<void>(self),index,value);
    };
    run(1,0x1234567887654321ull); GA2T_CHECK(get32(self+0x674u)==0u);
    put32(self+0x6f0u,1u);
    run(-1,7u); run(1,7u); GA2T_CHECK(get32(self+0x674u)==0u);
    static_cast<unsigned char *>(mem(child+gate))[0]=1u;
    put32(table+4u,0u); put32(child+words,0x12345678u);
    run(1,0x1234567887654321ull);
    GA2T_CHECK(get32(self+0x674u)==0x87654321u);
    run(0,19u); GA2T_CHECK(get32(self+0x670u)==19u);
    run(6,23u); GA2T_CHECK(get32(self+0x688u)==23u);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void model335(bool guest,bool valid) {
    Env env; if(!env.ok) return;
    boot335(env);
    constexpr uint32_t heap=0xb00000u, table=0x9a0000u, src=0x9b0000u, clump=0x9c0000u,
        framework=0x9d0000u, head=0x9e0000u, pool=0xa00000u, mgr=0xa10000u,
        handles=0xa20000u, slots=0xa30000u, generations=0xa40000u, obj=0xa50000u,
        cg1=0xa60000u, cg2=0xa70000u;
    constexpr uint32_t managers[]{0x2d481cu,0x2f0e60u,0x2d631cu,0x2feff0u,0x2f1f20u};
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
    std::memset(mem(self),0,0x100u); std::memset(mem(table),0,0xa0u);
    std::memset(mem(src),0,0x10u); std::memset(mem(clump),0,0x40u);
    std::memset(mem(mgr),0,0x50u); std::memset(mem(handles),0,0x40u);
    std::memset(mem(obj),0,0x80u); std::memset(mem(cg1),0,0x40u); std::memset(mem(cg2),0,0x40u);
    put32(handleSlots[GA2_DISC],handles); put32(managers[GA2_DISC],mgr);
    put32(handles+4u,slots); put32(handles+8u,slots+8u); put32(handles+0x14u,generations);
    put32(generations+4u,0u); put32(slots+4u,obj); put32(mgr+8u,1u);
    put32(obj+0x70u,1u); put32(obj+0x4cu,cg1); put32(obj+0x50u,cg2);
    put32(cg1+0x10u,0x20000000u); put32(cg2+0x10u,0x20000000u);
    put32(kData_Count03359,valid?1u:0u); put32(kData_Table03359,table);
    put32(table+0x90u,src); put32(src+4u,clump);
    put32(singleton[GA2_DISC],framework); put32(framework+0x2cu,0x80000077u);
    put32(framework+0x30u,stubAddress(0)); stubs().results[0]={0u};
    put32(self+0x4cu,head); put32(head,head); put32(head+4u,head);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),pool,0x400,0x80);
    invoke<&Game_SetBackgroundModel_C03397>(env,guest,kAddr_Game_SetBackgroundModel_C03397,
        gptr<void>(self),2ull,int64_t(0),0x12345678u);
    GA2T_CHECK(get32(self+0x94u)==0u && get32(obj+0x70u)==1u);
    invoke<&Game_SetBackgroundModel_C03397>(env,guest,kAddr_Game_SetBackgroundModel_C03397,
        gptr<void>(self),0ull,int64_t(0),0x12345678u);
    const uint32_t model=get32(self+0x94u);
    GA2T_CHECK((model!=0u)==valid);
    if(model) {
        GA2T_CHECK(get32(model+0x54u)==0u && ((get32(model+0x58u)!=0u)==valid));
        const uint32_t node=get32(model+0x68u);
        GA2T_CHECK(node!=0u);
        if(node) GA2T_CHECK(get32(node+0x0cu)==0x12345678u && get32(node+0x7cu)==model && get32(head)==node);
    }
    GA2T_CHECK(get32(obj+0x70u)==0xffffffffu && get32(cg1+0x10u)==0x20000000u && get32(cg2+0x10u)==0u);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW335Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        request335(guest); events335(guest);
#if GA2_FAMILY_IS(A)
        claim335(guest);
#endif
        model335(guest,false); model335(guest,true);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW335Functions);
}
GA2_END_DISC_NS
