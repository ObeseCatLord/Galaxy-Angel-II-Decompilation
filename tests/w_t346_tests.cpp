// Synthetic entry and call-in coverage for scene records and effect dispatch.
#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, owner=0x910000, desc=0x920000, table=0x930000,
    slots=0x940000, generations=0x950000, object=0x960000, mode=0x970000,
    manager=0x980000, root=0x990000, group=0x9a0000, entry=0x9b0000,
    scene=0x9c0000, child=0x9d0000, node=0x9e0000;

void setup(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}

void eventResource(Env &e,bool guest)
{
    setup(e);
    constexpr uint32_t handles[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t iface[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
    constexpr uint32_t handle=0x10001;
    put32(handles[GA2_DISC],table);
    put32(iface[GA2_DISC],manager);
    put32(events[GA2_DISC],mode);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,generations);
    put32(generations+4,1); put32(slots+4,object);
    put32(mode+0x18,handle); put32(manager+0xc,handle);
#if GA2_FAMILY_IS(A)
    put32(object+0x80,17);
#else
    constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0xb0:0x90;
    constexpr uint32_t slot=GA2_DISC_IS(EIGOU_1)?5:3;
    put32(object+base+slot*8,17); put32(object+base+slot*8+4,23);
#endif
    auto run=[&](uint64_t key,uint64_t category) {
        invoke<&C03614>(e,guest,kAddr_C03614,0ull,key,0ull,category,0x12345678ull);
    };
    run(0x100000011ull,0x100000017ull);
    GA2T_CHECK(get32(handles[GA2_DISC])==table && get32(iface[GA2_DISC])==manager);
#if GA2_FAMILY_IS(A)
    GA2T_CHECK(get32(object+0x80)==17);
    // A missing key reaches the resource lookup; its empty tree returns no file.
    constexpr uint32_t databases[]{0x2d4820,0,0x2d6320,0,0};
    put32(databases[GA2_DISC],desc);
    put32(desc+8,node);
    run(18,23);
    GA2T_CHECK(get32(object+0x80)==17 && get32(databases[GA2_DISC])==desc);
#else
    GA2T_CHECK(get32(object+base+slot*8)==17 && get32(object+base+slot*8+4)==23);
#endif
    GA2T_CHECK(!guest || e.preserved());
}

#if !GA2_FAMILY_IS(A)
void sceneRecord(Env &e,bool guest)
{
    setup(e);
    constexpr uint32_t roots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t scenes[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0xae9c:GA2_DISC_IS(MUGEN_1)?0x9d89:0x9d8d;
    constexpr uint32_t enabled=GA2_DISC_IS(EIGOU_1)?0xd80:0xb94;
    constexpr uint32_t saved=GA2_DISC_IS(EIGOU_1)?0xc70:0xb04;
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    constexpr uint32_t childWords=GA2_DISC_IS(EIGOU_1)?0x769c:GA2_DISC_IS(MUGEN_1)?0x7324:0x7328;
    constexpr uint32_t words=GA2_DISC_IS(EIGOU_1)?0x30b788:GA2_DISC_IS(MUGEN_1)?0x2fd1a8:0x2fe5d8;
    put32(roots[GA2_DISC],owner); put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(kData_FindTablePtr,table); put32(owner+0x17c,node);
    put32(owner+saved,0xfeedbeef); put32(node+index,0); put32(node+0x170,1);
    put32(words+4,0); put32(child+childWords,0x80000055);
    auto run=[&](uint64_t value) { invoke<&C01941>(e,guest,kAddr_C01941,gptr<void>(self),value); };
    put32(self+index,0xffffffff); run(0x123456789abcdef0ull);
    GA2T_CHECK(get32(owner+saved)==0xfeedbeef);
    put32(self+index,0); put32(owner+enabled,1); run(0x123456789abcdef0ull);
    GA2T_CHECK(get32(owner+saved)==0xfeedbeef);
    *mem(child+gate)=1; run(0x123456789abcdef0ull);
    GA2T_CHECK(get32(owner+saved)==0x9abcdef0);
    put32(self+index,1); run(0xfedcba9876543210ull);
    GA2T_CHECK(get32(owner+saved+4)==0x76543210);
    GA2T_CHECK(!guest || e.preserved());
}

void groups(Env &e,bool guest)
{
    setup(e);
    constexpr uint32_t roots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t full[]{0,0x2fd158,0,0x30b738,0x2fe588};
    constexpr uint32_t enabled=GA2_DISC_IS(EIGOU_1)?0x5e0:0x540;
    constexpr uint32_t last=GA2_DISC_IS(EIGOU_1)?0x308:0x2b8;
    constexpr uint32_t active=GA2_DISC_IS(EIGOU_1)?0x3ec:0x3bc;
    constexpr uint32_t count=GA2_DISC_IS(EIGOU_1)?0x208:0x204;
    constexpr uint32_t present=GA2_DISC_IS(EIGOU_1)?0x214:0x208;
    constexpr uint32_t type=GA2_DISC_IS(EIGOU_1)?0x178:0x16c;
    put32(roots[GA2_DISC],root); put32(root+0x178,entry);
    put32(self+enabled,group); put32(self+last,0);
    put32(full[GA2_DISC],floatBitsOf(1.f));
    put32(group+0x50,1); put32(group+0x54,0); put32(group+0x194,0xffffffff);
    auto run=[&] { invoke<&C01660>(e,guest,kAddr_C01660,gptr<void>(self)); };
    run();
    GA2T_CHECK(get32(group+0xcc)==floatBitsOf(1.f));
    GA2T_CHECK(get32(group+0xf4)==floatBitsOf(1.f) && get32(group+0x11c)==floatBitsOf(1.f));
    put32(entry+present,1); run();
    GA2T_CHECK(get32(group+0xcc)==0 && get32(group+0xf4)==floatBitsOf(1.f));
    put32(entry+active,1); put32(entry+count,2); put32(entry+type,2);
    put32(group+0xcc,0x12345678); run();
    GA2T_CHECK(get32(group+0xcc)==0x12345678);
    // Active entries divide each present component by its corresponding scale.
    put32(entry+type,0);
    constexpr uint32_t numerators[]{GA2_DISC_IS(EIGOU_1)?0x208u:0x204u,
        GA2_DISC_IS(EIGOU_1)?0x21cu:0x210u,GA2_DISC_IS(EIGOU_1)?0x228u:0x21cu};
    constexpr uint32_t presence[]{GA2_DISC_IS(EIGOU_1)?0x214u:0x208u,
        GA2_DISC_IS(EIGOU_1)?0x220u:0x214u,GA2_DISC_IS(EIGOU_1)?0x22cu:0x220u};
    constexpr uint32_t scales[]{0x200u,GA2_DISC_IS(EIGOU_1)?0x218u:0x20cu,
        GA2_DISC_IS(EIGOU_1)?0x224u:0x218u};
    for (unsigned i=0;i<3;++i) {
        put32(entry+presence[i],1);
        put32(entry+numerators[i],i<2?2:3);
        put32(entry+scales[i],4);
    }
    // The zero scene index classifies as mode zero. Seed a different
    // mode and a clear bit so both writes are observable.
    put32(entry+0x170,0); put32(group+0x7c,3);
    put32(group+0x194,0); put32(group+0x19c,0);
    run();
    GA2T_CHECK(get32(group+0xcc)==floatBitsOf(0.5f));
    GA2T_CHECK(get32(group+0xf4)==floatBitsOf(0.5f) && get32(group+0x11c)==floatBitsOf(0.75f));
    GA2T_CHECK(get32(group+0x7c)==0 && (get32(group+0x19c)&1u));
    GA2T_CHECK(!guest || e.preserved());
}

void effects(Env &e,bool guest)
{
    setup(e);
    put32(owner+0x170,1);
    put32(desc,2); put32(desc+0x14,floatBitsOf(10.f)); put32(desc+0x18,floatBitsOf(1.f));
    put32(desc+0xb0,floatBitsOf(4.f));
    auto run=[&](float dt,float distance) {
        invoke<&C01926>(e,guest,kAddr_C01926,dt,distance,gptr<void>(desc),gptr<void>(owner));
    };
    run(1.5f,5.f); GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
    run(1.f,20.f); GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
    constexpr uint32_t counts[]{0,0x2e954c,0,0x2f75fc,0x2ea5fc};
    constexpr uint32_t slot=counts[GA2_DISC];
    for (unsigned mode:{1u,3u}) {
        put32(owner+0x170,mode);
        for (float distance:{0.5f,20.f}) {
            put32(slot,1); put32(slot+4,7);
            run(0.5f,distance);
            GA2T_CHECK(get32(slot)==(mode==3 ? 0u : 1u));
            GA2T_CHECK(get32(slot+4)==(mode==3 ? 0u : 7u));
            GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
        }
    }
    // Mode 7 doubles the scaled range here, but type 2 uses the raw limit.
    put32(owner+0x170,7);
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x360:0x340),node);
    put32(node+0x16c,GA2_DISC_IS(EIGOU_1)?0x14:0xa);
    put32(node+(GA2_DISC_IS(EIGOU_1)?0x7c0:0x6e0),floatBitsOf(448.f));
    run(0.5f,15.f);
    GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
    run(0.5f,10.f);
    GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.f));
    put32(desc+0xb0,floatBitsOf(2.5f));
    put32(owner+0x170,1);
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x220u:0x214u),1); run(1.f,5.f); GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x220u:0x214u),0); put32(desc,0); run(1.f,5.f);
    GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
    // A target along the owner's forward axis passes the angle test.
    constexpr uint32_t model=GA2_DISC_IS(EIGOU_1)?0x360u:0x340u;
    put32(owner+model,object);
    put32(object+0x190,floatBitsOf(1.f)); put32(object+0x19c,floatBitsOf(1.f));
    put32(owner+0x19c,floatBitsOf(1.f)); put32(owner+0x1a0,floatBitsOf(1.f));
    put32(desc,1); put32(desc+0xc,floatBitsOf(8.f)); put32(desc+0x10,0);
    put32(desc+0xb0,floatBitsOf(2.f)); run(0.5f,5.f);
    GA2T_CHECK(get32(desc+0xb0)==floatBitsOf(2.5f));
    // Use distinct length and direction values and a nonzero position difference in W.
    put32(object+0x190,floatBitsOf(4.f));
    put32(object+0x19c,floatBitsOf(2.f));
    put32(owner+0x1a4,floatBitsOf(0.25f));
    put32(owner+0x1ac,floatBitsOf(7.f));
    run(0.f,5.f);
    float vf4[4],vf5[4];
    _mm_storeu_ps(vf4,e.ctx.vu0_vf[4]);
    _mm_storeu_ps(vf5,e.ctx.vu0_vf[5]);
    GA2T_CHECK(vf4[0]==1.f && vf4[3]==0.f);
    GA2T_CHECK(vf5[0]==1.f && vf5[1]==0.25f && vf5[2]==0.f && vf5[3]==7.f);
    // With no facing angle, mode 1 falls through to the scene record claim.
    constexpr uint32_t roots[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
    constexpr uint32_t scenes[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    constexpr uint32_t gate=GA2_DISC_IS(EIGOU_1)?0xae9c:GA2_DISC_IS(MUGEN_1)?0x9d89:0x9d8d;
    constexpr uint32_t enabled=GA2_DISC_IS(EIGOU_1)?0xd80:0xb94;
    constexpr uint32_t saved=GA2_DISC_IS(EIGOU_1)?0xc70:0xb04;
    constexpr uint32_t index=GA2_DISC_IS(EIGOU_1)?0x760:0x680;
    constexpr uint32_t childWords=GA2_DISC_IS(EIGOU_1)?0x769c:GA2_DISC_IS(MUGEN_1)?0x7324:0x7328;
    constexpr uint32_t words=GA2_DISC_IS(EIGOU_1)?0x30b788:GA2_DISC_IS(MUGEN_1)?0x2fd1a8:0x2fe5d8;
    put32(roots[GA2_DISC],owner); put32(scenes[GA2_DISC],scene); put32(scene+0x1c,child);
    put32(kData_FindTablePtr,table); *mem(child+gate)=1;
    put32(owner+enabled,1); put32(owner+0x17c,node); put32(owner+index,0);
    put32(node+index,0); put32(node+0x170,1); put32(words+4,0); put32(child+childWords,0x80000055);
    put32(owner+(GA2_DISC_IS(EIGOU_1)?0x224:0x218),1);
    put32(desc,3); run(0.5f,5.f);
    GA2T_CHECK(get32(owner+saved)==0x1b);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
}
int runW346Functions()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) {
        { Env e; if(e.ok) eventResource(e,guest); }
#if !GA2_FAMILY_IS(A)
        { Env e; if(e.ok) sceneRecord(e,guest); }
        { Env e; if(e.ok) groups(e,guest); }
        { Env e; if(e.ok) effects(e,guest); }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW346Functions);
}
GA2_END_DISC_NS
