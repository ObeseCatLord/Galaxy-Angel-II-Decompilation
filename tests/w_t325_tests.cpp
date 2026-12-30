// Synthetic t325 interface, resource slot and probe cases.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "w_t169_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t120.h"
#include "ga2/data_addr_wave_t157.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t186.h"
#include "ga2/data_addr_wave_t187.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t191.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t8.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0xa00000, mgr=0x910000, table=0x920000, slots=0x930000,
                   generations=0x940000, obj=0x950000, cg1=0x960000, cg2=0x970000,
                   req=0x980000, owner=0x990000;
void boot(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void interface325(bool guest) {
    Env env; if(!env.ok) return;
    boot(env);
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t managers[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    std::memset(mem(self),0,0xb0); std::memset(mem(table),0,0x40);
    std::memset(mem(mgr),0,0x20); std::memset(mem(obj),0,0x80);
    std::memset(mem(cg1),0,0x40); std::memset(mem(cg2),0,0x40);
    put32(handles[GA2_DISC],table); put32(managers[GA2_DISC],mgr);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(generations+4,0); put32(slots+4,obj); put32(mgr+8,1);
    put32(obj+0x48,owner); put32(obj+0x70,0xffffffffu); put32(obj+0x4c,cg1); put32(obj+0x50,cg2);
    put32(cg1+0x10,0x20000000); put32(cg2+0x10,0);
    invoke<&Game_UpdateInterfaceCg_C03371>(env,guest,kAddr_Game_UpdateInterfaceCg_C03371,gptr<void>(self));
    GA2T_CHECK(get32(obj+0x70)==0xffffffffu && get32(cg1+0x10)==0x20000000u && get32(cg2+0x10)==0u);
    put32(self+0x48,2); put32(self+0x94,1);
    invoke<&Game_UpdateInterfaceCg_C03371>(env,guest,kAddr_Game_UpdateInterfaceCg_C03371,gptr<void>(self));
    GA2T_CHECK(get32(obj+0x70)==0xffffffffu && get32(cg1+0x10)==0x20000000u && get32(cg2+0x10)==0u);
    constexpr uint32_t dbSlots[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    put32(dbSlots[GA2_DISC],0x9a0000u); put32(self+0x94,0); put32(self+0xa0,0xffffffffu);
    invoke<&Game_UpdateInterfaceCg_C03371>(env,guest,kAddr_Game_UpdateInterfaceCg_C03371,gptr<void>(self));
    GA2T_CHECK(get32(obj+0x6c)==0xffffffffu);
    GA2T_CHECK(get32(obj+0x70)==1 && !(get32(cg1+0x10)&0x20000000));
    GA2T_CHECK(get32(cg2+0x10)&0x20000000);
    GA2T_CHECK(!guest || env.preserved());
}
void slots325(bool guest) {
    Env env; if(!env.ok) return;
    boot(env);
    constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0xb0:GA2_FAMILY_IS(A)?0x80:0x90;
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?6:GA2_FAMILY_IS(A)?3:4;
    std::memset(mem(self),0,0x100);
    for(uint32_t i=0;i<count;++i) put32(self+base+8*i,0xffffffffu);
    put32(self+base,17); put32(self+base+4,23);
    put32(self+base+8,31); put32(self+base+12,29);
    // Only the source has the requested second word: move without a file request.
    invoke<&Game_SetAdvResourceSlot_C03418>(env,guest,kAddr_Game_SetAdvResourceSlot_C03418,
        gptr<void>(self),1,17u,23u,0ull);
    GA2T_CHECK(get32(self+base)==0xffffffffu && get32(self+base+4)==0);
    GA2T_CHECK(get32(self+base+8)==17 && get32(self+base+12)==23);
    // Matching second word is an immediate return.
    invoke<&Game_SetAdvResourceSlot_C03418>(env,guest,kAddr_Game_SetAdvResourceSlot_C03418,
        gptr<void>(self),1,17u,23u,0ull);
    GA2T_CHECK(get32(self+base+8)==17 && get32(self+base+12)==23);
    // A changed second word updates the value and requests a resource.
    constexpr uint32_t db=0x9a0000u, header=0x9a1000u, treeNode=0x9a2000u,
                       record=0x9a3000u, entries=0x9a4000u, cache=0x9a5000u;
    constexpr uint32_t dbGlobal[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
    constexpr uint32_t cacheGlobal[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
    constexpr uint32_t fmt[]{0x2e4d48,0x302418,0x2e69e8,0x310b90,0x303848};
    std::memset(mem(db),0,0x6000);
    t157test::seedStdio();
    put32(dbGlobal[GA2_DISC],db); put32(cacheGlobal[GA2_DISC],cache);
    put32(db+8,header); put32(header+4,treeNode);
    put32(treeNode+0x10,17); put32(treeNode+0x14,record);
    put32(record+0x144,entries); put32(record+0x148,entries+0x2c);
    put32(entries,17); std::memcpy(mem(entries+4),"test",5);
    constexpr uint32_t fileHeap=cache+0x100, file=cache+0x300;
    put32(cache,fileHeap);
    put32(fileHeap+0x78,file+0x88); put32(fileHeap+0x7c,file+0x88);
    put32(file+0x88,fileHeap+0x78); put32(file+0x8c,fileHeap+0x78);
    std::memcpy(mem(file),"adv/face/test",14);
    std::memcpy(mem(fmt[GA2_DISC]),"%s%s",5);
    std::memcpy(mem(Game_AddressOfData3232().addr),"adv/face/",10);
    // Matching the destination alone must still request the new resource.
    put32(self+base,31); put32(self+base+4,17);
    invoke<&Game_SetAdvResourceSlot_C03418>(env,guest,kAddr_Game_SetAdvResourceSlot_C03418,
        gptr<void>(self),0,17u,17u,1ull);
    GA2T_CHECK(get32(self+base)==17 && get32(self+base+4)==17);
    GA2T_CHECK(get32(self+base+8)==0xffffffffu && get32(self+base+12)==0);
    GA2T_CHECK((get32(file+0x90u)&2u)!=0u);
    put32(file+0x90u,0u);
    // Moving the same resource back must leave the cache alone.
    invoke<&Game_SetAdvResourceSlot_C03418>(env,guest,kAddr_Game_SetAdvResourceSlot_C03418,
        gptr<void>(self),1,17u,17u,1ull);
    GA2T_CHECK(get32(self+base+8)==17 && get32(self+base+12)==17);
    GA2T_CHECK(get32(file+0x90u)==0u);
    // Leave a valid cached filename in every scratch buffer. A spurious
    // request on a missing name would requeue this file.
    put32(record+0x148u,entries);
    put32(file+0x90u,0u);
    const uint32_t frame=get(env.ctx,29u)-(GA2_FAMILY_IS(A)?0x1d0u:0x1e0u);
    for(uint32_t off:{0u,0x80u,0x100u})
        std::memcpy(mem(frame+off),"adv/face/test",14);
    for(int32_t slot:{1,0,2}) {
        if(slot==2) put32(self+base,0xffffffffu);
        const uint32_t word=slot==1?0xffffffffu:42u;
        invoke<&Game_SetAdvResourceSlot_C03418>(env,guest,kAddr_Game_SetAdvResourceSlot_C03418,
            gptr<void>(self),slot,17u,word,1ull);
        GA2T_CHECK(get32(self+base+8u*slot)==17u);
        GA2T_CHECK(get32(self+base+8u*slot+4u)==word);
        GA2T_CHECK(get32(file+0x90u)==0u);
        if(slot==0) GA2T_CHECK(get32(self+base+8u)==0xffffffffu && !get32(self+base+12u));
    }
    GA2T_CHECK(!guest || env.preserved());
}
void scene325(bool guest) {
    ::t169test::World world;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    // The synthetic IOP answers the bind and version requests made by the real MC library.
    constexpr uint32_t packets=0x610000u, cmd=0x30000u, server=0x20000u;
    const uint32_t client=kData_Sif_McClient_t191;
    std::memset(mem(packets),0,0x400);
    put32(kData_Obj_SifRpcPackets_t175,7);
    put32(kData_Obj_SifRpcPackets_t175+4,packets);
    put32(kData_Obj_SifRpcPackets_t175+8,4);
    put32(kData_Word_SifCmdData_t157,cmd);
    put32(kData_Word_SifRpcInitialized_t187,1);
    put32(kData_Word_McSemaphore_t191,0xffffffffu);
    put32(kData_Word_ResultPending_t159,0);
    constexpr uint32_t thread[]{0x0025a468u,0x00274068u,0x0025bf18u,0x00280de8u,0x002750d8u};
    world.runtime.registerFunction(thread[GA2_DISC],[](uint8_t*,R5900Context *ctx,PS2Runtime*) { ctx->pc=0; });
    // Sound commands remain queued; no real IOP or playback is used.
    constexpr uint32_t send0=0x9c0000u,send1=0x9c2000u,rec0=0x9c4000u,rec1=0x9c6000u;
    std::memset(mem(send0),0,0x8000);
    put32(kData_Word_ScreamIndex_t200,0);
    put32(kData_Ptr_ScreamSend_t200,send0); put32(kData_Ptr_ScreamSend_t200+4,send1);
    put32(kData_Ptr_QueueSend_t186,send0); put32(kData_Ptr_QueueSend_t186+4,send1);
    put32(kData_Ptr_ScreamRecords_t200,rec0); put32(kData_Ptr_ScreamRecords_t200+4,rec1);
    put32(kData_Word_ScreamFree_t200,0x1000); put32(kData_Word_ScreamFree_t200+4,0x1000);
    put32(kData_Word_ScreamHold_t200,1); put32(kData_Word_ScreamPending_t200,0);
    put32(kData_Word_ScreamLoadPending_t190,0); put32(kData_Word_RpcPending_t159,0);
    seedHeap(kData_Heap_t181,0xb00000u,0x100000u);
    const uint32_t state=Axl_GetStateMember().addr;
    put32(state+8,640); put32(state+0xc,480);
    put32(state+0x18,640); put32(state+0x1c,480); put32(state+0x30,floatBitsOf(480.f));
    constexpr uint32_t fw[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t ca[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
    constexpr uint32_t cb[]{0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
    constexpr uint32_t pathAddr[]{0x2dd178,0x2f9998,0x2ded18,0x307c18,0x2facc8};
    constexpr uint32_t fields[]{0x2d3bf0,0x2f01f0,0x2d56f0,0x2fe2f0,0x2f12b0};
    constexpr uint32_t framework=0x9b0000u, records=0x9b1000u, cacheA=0x9b3000u, cacheB=0x9b5000u;
    put32(fw[GA2_DISC],framework); put32(framework+0x30,stubAddress(0));
    put32(framework+0x24,records); put32(framework+0x28,records+0x1000);
    put32(cacheA,0); put32(cacheB+4,0); put32(cacheB+8,0);
    put32(ca[GA2_DISC],cacheA); put32(cb[GA2_DISC],cacheB);
    std::memcpy(mem(pathAddr[GA2_DISC]),"dir/",5);
    // Directories drive the real file lookup's missing-resource path without a device.
    constexpr uint32_t bankName[]{0x2dd218,0x2f9a50,0x2dedb8,0x307cd0,0x2fad80};
    std::memcpy(mem(bankName[GA2_DISC]-0x10),"idx/",5);
    std::memcpy(mem(bankName[GA2_DISC]),"sfx/",5);
    put32(fields[GA2_DISC]+0x10,0); put32(fields[GA2_DISC]+0x14,stubAddress(0));
    constexpr uint32_t handles[]{0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    constexpr uint32_t objects[]{0x2d3d80u,0x2f0380u,0x2d5880u,0x2fe480u,0x2f1440u};
    put32(handles[GA2_DISC],owner); put32(objects[GA2_DISC],owner); put32(objects[GA2_DISC]+4,owner);
    put32(kData_Ptr_BgmMgr_t216,owner); put32(kData_Ptr_VoiceMgr_t216,owner);
    put32(kData_Vtbl_2d4038_t120+0x10,0); put32(kData_Vtbl_2d4038_t120+0x14,stubAddress(1));
    world.runtime.registerFunction(stubAddress(0),&stubHandler<0>);
    world.runtime.registerFunction(stubAddress(1),&stubHandler<1>);
    stubs().reset();
    constexpr uint32_t plugins[]{0x2cf840,0x2ebe40,0x2d1340,0x2f9f40,0x2ecf00};
    for(unsigned i=0;i<2;++i) {
        const uint32_t plugin=plugins[GA2_DISC]+0x80*i;
        put32(plugin,i+1);
        put32(plugin+0x14,stubAddress(1));
        put32(plugin+0x18,stubAddress(1));
    }
    unsigned binds=0,calls=0;
    static std::function<void(PS2Runtime&)> reply;
    reply=[&](PS2Runtime &rt) {
        const int id=static_cast<int32_t>(get32(client+8));
        if(id<=0) return;
        const auto *sema=rt.eeScheduler().semaphore(id);
        if(!sema || sema->waiters.size()!=1) return;
        if(!get32(client+0x24)) {
            std::memset(mem(packets),0,0x400);
            put32(client+0x24,server); ++binds;
        } else {
            put32(kData_Buf_McReceive_t191,0);
            put32(kData_Buf_McReceive_t191+4,0x20a);
            put32(kData_Buf_McReceive_t191+8,0x20e); ++calls;
        }
        put32(client+8,0); rt.eeScheduler().signalSemaphore(id,false);
    };
    world.runtime.registerFunction(::t169test::kWriterPc,[](uint8_t*,R5900Context *ctx,PS2Runtime *rt) {
        reply(*rt); ctx->pc=::t169test::kWriterPc;
    });
    world.run([&](R5900Context &ctx,PS2Runtime &rt) {
        if(guest) (void)::t169test::enter<&Game_InitGalaxyScene_C00986>(
            kAddr_Game_InitGalaxyScene_C00986,ctx,rt,{self});
        else { ::ga2::g_env.ctx=&ctx; Game_InitGalaxyScene_C00986(gptr<void>(self)); }
    },[](R5900Context&,PS2Runtime&){},2);
    reply=nullptr;
    GA2T_CHECK(binds==1 && calls==1);
    const uint32_t scene=get32(self+0x1c);
    GA2T_CHECK(scene!=0u && get32(self)!=0u);
    GA2T_CHECK(get32(records)!=0u);
    GA2T_CHECK(get32(records+0x44)==(GA2_FAMILY_IS(A)?0x22u:0x27u));
    const uint32_t words=get32(records+0x48);
    GA2T_CHECK(words!=0u);
    constexpr uint32_t source[]{0x2dd180,0x2f99a0,0x2ded20,0x307c20,0x2facd0};
    if(words) GA2T_CHECK(get32(words)==get32(source[GA2_DISC]));
    GA2T_CHECK(get32(self+0x14)!=0u && get32(self+0x18)!=0u);
}
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
void probe325(bool guest) {
    Env env; if(!env.ok) return;
    boot(env);
    constexpr uint32_t holder=GA2_DISC_IS(ZETTAI)?0x2cca6c:0x2ce58c;
    std::memset(mem(self),0,0x600); std::memset(mem(req),0,0x80);
    std::memset(mem(owner),0,0x300);
    put32(self+0x174,owner); put32(owner+0x278,floatBitsOf(2.f));
    put32(req+0x20,3); put32(holder,mgr); put32(mgr+0x448,4);
    GA2T_CHECK(invoke<&Game_ProbeSlotAndQueue_C06807>(env,guest,kAddr_Game_ProbeSlotAndQueue_C06807,
        gptr<void>(self),gptr<void>(req))==0);
    GA2T_CHECK(get32(req+0x20)==0);
    // Invalid holder mode rejects after scaling, with the minimum amount applied.
    put32(self+0x5f0,1); put32(holder,mgr); put32(mgr+0x448,4);
    GA2T_CHECK(invoke<&Game_ProbeSlotAndQueue_C06807>(env,guest,kAddr_Game_ProbeSlotAndQueue_C06807,
        gptr<void>(self),gptr<void>(req))==0);
    GA2T_CHECK(get32(req+0x20)==2);

    // A shot along the X axis meets a range-ten unit at the origin.
    std::memset(mem(mgr),0,0x600); std::memset(mem(obj),0,0x800);
    std::memset(mem(cg1),0,0x100); std::memset(mem(cg2),0,0x100);
    put32(GA2_DISC_IS(ZETTAI)?0x2b6640u:0x2b8140u,cg1);
    put32(cg1+0xc,table);
    put32(mgr+0x174,owner); put32(mgr+0x174+11*4,obj);
    put32(owner+0x364,1); put32(owner+0x1ec,1);
    put32(owner+0x1e4,100); put32(owner+0x1e8,14); put32(owner+0x298,floatBitsOf(0.5f));
    put32(obj+0x168,11); put32(obj+0x364,1); put32(obj+0x1d0,1);
    put32(obj+0x624,cg2); put32(obj+0x6a8,obj);
    put32(obj+0x680,floatBitsOf(2.f)); put32(obj+0x7ec,floatBitsOf(1.f));
    put32(req,floatBitsOf(-4.f)); put32(req+0x10,floatBitsOf(4.f));
    put32(req+0x28,20); put32(req+0x30,3);
    auto fire=[&]() {
        put32(obj+0x374,0); put32(obj+0x4b0,2);
        GA2T_CHECK(invoke<&Game_ProbeSlotAndQueue_C06807>(env,guest,kAddr_Game_ProbeSlotAndQueue_C06807,
            gptr<void>(self),gptr<void>(req))==obj);
        GA2T_CHECK(get32(req+0x38)==11 && get32(obj+0x374)==1 && get32(obj+0x4b0)==0);
    };
    fire(); GA2T_CHECK(get32(owner+0x1e8)==24);
    put32(owner+0x1e8,105); fire(); GA2T_CHECK(get32(owner+0x1e8)==100);
    put32(mgr+0x448,2); put32(mgr+0x544,1); put32(owner+0x1e8,14);
    fire(); GA2T_CHECK(get32(owner+0x1e8)==14);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW325Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        interface325(guest); slots325(guest);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        probe325(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW325Functions);
int runW325Scene() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) scene325(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW325Scene);
}
GA2_END_DISC_NS
