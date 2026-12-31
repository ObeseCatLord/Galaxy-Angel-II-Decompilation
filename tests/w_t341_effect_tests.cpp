// Synthetic collision effect gates, timers and VU direction checks.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/vu0.h"
#include "w_t181_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
#if GA2_FAMILY_IS(A)
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x910000, info=0x920000, link=0x930000;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t counters=0x2ccfc4;
#else
constexpr uint32_t counters=0x2ceae4;
#endif
void putFloat(uint32_t addr,float value) { put32(addr,floatBitsOf(value)); }
void effect341(bool guest)
{
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    auto run=[&](float delta,float value) {
        invoke<&Game_AdvanceCollisionEffect_C06844>(env,guest,kAddr_Game_AdvanceCollisionEffect_C06844,
            delta,value,gptr<void>(info),gptr<void>(self));
    };
    put32(self+0x1e0,1); put32(self+0x1dc,0);
    put32(info,2); putFloat(info+0x80,4.f);
    run(1.f,0.f);
    GA2T_CHECK(get32(info+0x80)==floatBitsOf(4.f));
    put32(self+0x1dc,1);
    putFloat(info+0x14,2.f); putFloat(info+0x18,-2.f);
    for(uint32_t state:{1u,2u,3u,4u,5u}) {
        put32(self+0x16c,state);
        putFloat(info+0x80,4.f);
        run(1.5f,0.f);
        GA2T_CHECK(get32(info+0x80)==floatBitsOf(2.5f));
        run(1.f,3.f);
        GA2T_CHECK(get32(info+0x80)==floatBitsOf(2.5f));
    }
    put32(self+0x16c,3); put32(counters,7); put32(counters+4,8);
    run(1.f,-3.f);
    GA2T_CHECK(get32(counters)==0 && get32(counters+4)==0);
    put32(info,3); put32(self+0x5ec,2);
    run(1.f,0.f);
    put32(self+0x5ec,3); put32(self+0x168,0);
    run(1.f,0.f); // no selected action; equal scene words avoid a queue request
    put32(info,0); run(1.f,0.f);
    // A unit direction along x, with a deliberately rejected value range.
    put32(info,1); put32(self+0x2fc,link);
    putFloat(link+0x180,2.f); putFloat(self+0x180,0.f);
    putFloat(self+0x190,1.f); putFloat(info+0x10,0.f);
    putFloat(info+0x14,2.f); putFloat(info+0x18,1.f);
    putFloat(info+0x80,0.f);
    run(1.f,0.f);
    GA2T_CHECK(get32(info+0x80)==0);
    GA2T_CHECK(::ga2::vu0::lane<::ga2::vu0::x>(env.ctx.vu0_vf[4])==1.f);
    // The direction passes and the timer advances without creating a task.
    putFloat(info+0x18,-1.f); putFloat(info+0xc,5.f);
    put32(self+0x16c,1);
    run(0.5f,0.f);
    GA2T_CHECK(get32(info+0x80)==floatBitsOf(0.5f));
    put32(self+0x16c,2);
    run(0.25f,0.f);
    GA2T_CHECK(get32(info+0x80)==floatBitsOf(0.75f));
    // The second dispatch also rejects a direction outside the cone.
    put32(info,3); put32(self+0x168,1);
    putFloat(self+0x190,-1.f);
    run(1.f,0.f);
    GA2T_CHECK(get32(info+0x80)==floatBitsOf(0.75f));
    GA2T_CHECK(::ga2::vu0::lane<::ga2::vu0::x>(env.ctx.vu0_vf[4])==-1.f);
    GA2T_CHECK(!guest || env.preserved());
}
// One synthetic model description, shared by the three clones in the state-four effect.
void seedModelSet341(uint32_t game)
{
    constexpr uint32_t pool=0x700000, slots=0x702000, tags=0x702100, freeSlots=0x702200;
    constexpr uint32_t table=0x600000, desc=0x601000, motion=0x603000, clump=0x609000;
    constexpr uint32_t frames=0x60a000, materials=0x60b000, atomics=0x60c000, keys=0x60d000, elements=0x60e000, state=0x60f000;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t handles=0x2b64c0, noSlot=0x4e67c8, wordA=0x2cf7a4, wordB=0x2cf78c;
#else
    constexpr uint32_t handles=0x2b7fc0, noSlot=0x4e8448, wordA=0x2d12a4, wordB=0x2d128c;
#endif
    put32(handles,pool); put32(noSlot,0x0badc0de);
    put32(pool+4,slots); put32(pool+8,slots+0x10);
    put32(pool+0x14,tags); put32(pool+0x18,tags+0x10);
    put32(pool+0x20,freeSlots); put32(pool+0x24,freeSlots);
    put32(pool+0x28,freeSlots+0x10); put32(pool+0x2c,freeSlots+0x20);
    for(uint32_t i=0;i<4;++i) put32(freeSlots+4*i,i);
    put32(wordA,0x21); put32(wordB,0x31);
    AxlFixedMemPool_Init(gptr<void>(game+0x5c0),0xc00000,110*0x400,0x400);
    AxlFixedMemPool_Init(gptr<void>(game+0x5d8),0xd00000,220*0x800,0x800);
    put32(game+0x5b4,table);
    for(uint32_t i=0;i<32;++i) {
        put32(table+4*i,desc); // all three selected slots use this description
    }
    put32(desc+0xc,clump); put32(desc+0x1c,motion);
    put32(motion+0x10,0x5f544d41); put32(motion+0x14,1); put32(motion+0x20,100);
    put32(clump+4,frames); put32(clump+8,1); put32(clump+0x10,materials);
    put32(clump+0x14,1); put32(clump+0x18,atomics); put32(clump+0x1c,1); put32(clump+0x20,state);
    put32(frames,1); put32(frames+0x1c,2); put32(materials,0xaa01);
    put32(materials+0x50,elements+0x10); put32(materials+0x54,elements+0x10);
    put32(materials+0x58,1); put32(elements+0x10,materials+0x50);
    put32(keys,1); put32(keys+4,0xaa01); put32(atomics+0x10,keys); put32(atomics+0x14,keys+4);
}

// The counter effect needs only a heap and a draw list; leave the model queue empty.
void counterEffect341(bool guest,uint32_t state)
{
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    t181test::seedDefaultHeap();
    constexpr uint32_t system=0x940000, manager=0x950000, list=0x951000,
        sentinel=0x952000, records=0x953000, queue=0x954000;
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t rootSlot=0x2cca6c, managerSlot=0x2b6640, queueTable=0x2ccb30;
#else
    constexpr uint32_t rootSlot=0x2ce58c, managerSlot=0x2b8140, queueTable=0x2ce650;
#endif
    put32(rootSlot,system); put32(system+0x448,0);
    put32(managerSlot,manager); put32(manager+4,list); put32(manager+0xc,records);
    put32(records,queue);
    put32(list+0x2c,sentinel); put32(sentinel,sentinel); put32(sentinel+4,sentinel);
    put32(queueTable+3*6*8,0); put32(queueTable+3*6*8+4,0);
    put32(info,3); putFloat(info+0x14,2.f); putFloat(info+0x18,-2.f);
    put32(self+0x168,state); put32(self+0x5ec,0); putFloat(self+0x1a8,1.f);
    put32(self+0x2fc,link); put32(self+0x1dc,100); putFloat(self+0x280,1.f);
    put32(info+0x28,3);
    if(state==3) {
        // The trail variant passes 2 in t0 and clears t1, selecting the scaled cost.
        seedModelSet341(system);
        put32(0x600000+4*0x34,0x601000);

        put32(counters,1); put32(info,2); put32(info+4,0x238c); put32(info+8,0x935000);
        put32(info+0x8c,7); putFloat(self+0x280,2.f);
        put32(self+0x16c,3); put32(queueTable+2*6*8,0); put32(queueTable+2*6*8+4,0);
        invoke<&Game_AdvanceCollisionEffect_C06844>(env,guest,kAddr_Game_AdvanceCollisionEffect_C06844,
            0.5f,0.f,gptr<void>(info),gptr<void>(self));
        GA2T_CHECK(get32(self+0x1dc)==94 && get32(counters)==2);
        const uint32_t task=get32(0x702000+3*4)+0x60; // first recycled handle
        GA2T_CHECK(task>0x60 && get32(task+0xec)==2 && get32(task+0xf0)==0);
        GA2T_CHECK(!guest || env.preserved());
        return;
    }
    invoke<&Game_AdvanceCollisionEffect_C06844>(env,guest,kAddr_Game_AdvanceCollisionEffect_C06844,
        0.5f,0.f,gptr<void>(info),gptr<void>(self));
    if(state==4) {
        // A nonzero +0x1a8 skips both constructors and the queue.
        GA2T_CHECK(get32(sentinel+4)==sentinel && get32(self+0x338)==0);
        // Zero selects the model constructor instead of the unequal branch.
        seedModelSet341(system);
        putFloat(self+0x1a8,0.f);
        put32(info+4,0x23f0); put32(info+8,0x935000);
        put32(info+0x1c,0x1234);
        invoke<&Game_AdvanceCollisionEffect_C06844>(env,guest,kAddr_Game_AdvanceCollisionEffect_C06844,
            0.5f,0.f,gptr<void>(info),gptr<void>(self));
        const uint32_t modelNode=get32(sentinel+4);
        const uint32_t modelRecord=get32(modelNode+8);
        const uint32_t modelObject=get32(modelRecord+0x24);
        GA2T_CHECK(modelNode!=sentinel && modelRecord!=0 && modelObject!=0);
        if(modelObject) {
            GA2T_CHECK(get32(modelObject+0x64)!=0 && get32(modelObject+0x68)!=0 && get32(modelObject+0x6c)!=0);
            GA2T_CHECK(get32(modelObject+0x74)==info && get32(modelObject+0xe0)==0x1234);
        }
        GA2T_CHECK(!guest || env.preserved());
        return;
    }
    const uint32_t node=get32(sentinel+4);
    const uint32_t record=get32(node+8);
    const uint32_t object=get32(record+0x24);
    GA2T_CHECK(node!=sentinel && record!=0 && object!=0);
    if(object) {
        GA2T_CHECK(get32(object+0x68)==self && get32(object+0x6c)==link);
        GA2T_CHECK(get32(object+0x70)==info);
        GA2T_CHECK(get32(self+0x338)==1 && get32(self+0x1dc)==97);
    }
    GA2T_CHECK(!guest || env.preserved());
}

#endif
}
int runW341Effect() {
    const int before=::ga2test::counters().failures;
#if GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) {
        effect341(guest);
        counterEffect341(guest,2);
        counterEffect341(guest,3);
        counterEffect341(guest,4);
    }
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW341Effect);
}
GA2_END_DISC_NS
