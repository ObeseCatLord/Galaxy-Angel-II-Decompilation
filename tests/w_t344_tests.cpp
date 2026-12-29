// Synthetic scene stack, list transition and cursor checks.
#include "ga2gen.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x940000u, system=0x950000u, slot=0x960000u;
void scene344(bool guest) {
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(object,0);
    env.prepare();
    invoke<&C01150>(env,guest,kAddr_C01150,0.5f,gptr<void>(object));
    GA2T_CHECK(get32(object)==0);
    put32(object,8);
    put32(object+0x18,0);
#if GA2_DISC_IS(EIGOU_1)
    put32(object+0x48,0x970000);
    put32(0x970000+0x50,floatBitsOf(-1.f));
#else
#if GA2_DISC_IS(EIGOU_2)
    put32(object+0x38,0x970000);
#else
    put32(object+0x3c,0x970000);
#endif
    put32(0x970000+0x38,floatBitsOf(-1.f));
#endif
    put32(object+4,0x971000);
    env.prepare();
    invoke<&C01150>(env,guest,kAddr_C01150,0.5f,gptr<void>(object));
    GA2T_CHECK(get32(object)==8 && get32(object+0x18)==0);
    GA2T_CHECK(!guest || env.preserved());
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t stack=0x14, command=0x20, array=0x30;
#else
    constexpr uint32_t stack=0x10, command=0x1c, array=0x2c;
#endif
    const uint32_t child=0x972000, table=0x973000;
    // Scene transitions use separate virtual slots for readiness, activation,
    // visibility and updates. All must be callable on both the original and native paths.
    for(uint32_t offset:{0x10u,0x20u,0x28u,0x30u,0x38u})
        vtableSlot(child,table,offset,0,stubAddress(0));
    put32(child+0x10,table);
    put32(object,8);
    put32(object+stack,0);
#if GA2_DISC_IS(EIGOU_1)
    put32(object+0x1c,1);
    put32(object+0x24,0x55);
#else
    put32(object+0x18,1);
#endif
    put32(object+command,0);
    put32(object+array,child);
    put32(child+8,1);
    stubs().reset();
    env.prepare();
    invoke<&C01150>(env,guest,kAddr_C01150,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(object+stack)==1 && (get32(object)&2u)!=0);
    GA2T_CHECK(stubs().seen.size()==3);
    if(stubs().seen.size()==3) {
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t callbackArg=0x55;
#else
        constexpr uint32_t callbackArg=0;
#endif
        GA2T_CHECK(stubs().seen[0].a0==child && stubs().seen[0].a1==1 && stubs().seen[0].a2==callbackArg);
        GA2T_CHECK(stubs().seen[1].a0==child && stubs().seen[1].a1==child);
        GA2T_CHECK(stubs().seen[2].a0==child && stubs().seen[2].f12==floatBitsOf(0.25f));
    }
    GA2T_CHECK(!guest || env.preserved());

    // Complete a pending scene change after the child accepts notification.
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t index=0x28, previous=0x2c, config=0x48, bias=0x18;
#else
    constexpr uint32_t index=0x24, previous=0x28, bias=0;
#if GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t config=0x38;
#else
    constexpr uint32_t config=0x3c;
#endif
#if GA2_DISC_IS(EIGOU_2)
    put32(object+0x34,0x974000);
    put32(object+config,0x970000);
#else
    put32(object+0x38,0x974000);
#endif
#endif
    put32(0x974000+0x10,table);
    put32(object,0xau);
    // Stack position one selects page zero. Page one must stay visible.
    put32(object+stack,1);
    put32(object+0xc,0);
    put32(object+array+4,0x975000);
    put32(0x975000+0x10,table);
    put32(0x975000+8,1);
    put32(object+stack+4,1);
    put32(object+index,0);
    put32(object+previous,0);
    put32(child+0xc,0);
    put32(child+8,1);
    put32(0x970000+bias+0x28,11);
    put32(0x970000+bias+0x2c,12);
    put32(0x970000+0x10,21);
    put32(0x970000+0x14,22);
    put32(0x970000+bias+0x3c,floatBitsOf(10.f));
    stubs().reset();
    stubs().results[0]={1};
    env.prepare();
#if GA2_DISC_IS(EIGOU_1)
    env.ctx.r[6]=_mm_cvtsi64_si128(0x966070);
#endif
    invoke<&C01150>(env,guest,kAddr_C01150,0.25f,gptr<void>(object));
    GA2T_CHECK((get32(object)&3u)==0);
    GA2T_CHECK(get32(0x970000+bias+0x30)==11 && get32(0x970000+bias+0x34)==12);
    GA2T_CHECK(get32(0x970000+bias+0x28)==21 && get32(0x970000+bias+0x2c)==22);
    GA2T_CHECK(!stubs().seen.empty() && stubs().seen[0].a0==child);
#if GA2_DISC_IS(EIGOU_1)
    GA2T_CHECK(!stubs().seen.empty() && stubs().seen[0].a1==child);
    GA2T_CHECK(!stubs().seen.empty() && stubs().seen[0].a2==0x966070u);
#endif
    GA2T_CHECK(get32(child+8)==0);
    GA2T_CHECK(get32(0x975000+8)==1);
    GA2T_CHECK(stubs().seen.size()>=3 && stubs().seen[1].a1==child && stubs().seen[1].a2==1);
    GA2T_CHECK(stubs().seen.size()>=3 && stubs().seen[2].a1==child && stubs().seen[2].a2==11);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
    GA2T_CHECK(get32(0x974000+8)==1);
#else
    GA2T_CHECK(get32(0x974000+8)==0);
#endif
    GA2T_CHECK(!guest || env.preserved());

    // Popping page one resumes page zero and retires the page we left.
    put32(object,8);
    put32(object+stack,1);
    put32(object+8,0);
    put32(object+0xc,1);
    put32(object+8+stack,2);
    put32(child+8,1);
    put32(0x975000+8,1);
    stubs().reset();
    env.prepare();
    invoke<&C01150>(env,guest,kAddr_C01150,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(object+stack)==0 && get32(object+index)==1 && get32(object+previous)==0);
    GA2T_CHECK(get32(child+8)==1 && get32(0x975000+8)==0);
    GA2T_CHECK(stubs().seen.size()>=2 && stubs().seen[0].a0==child && stubs().seen[0].a1==2 &&
               stubs().seen[1].a0==0x975000 && stubs().seen[1].a1==0x975000);

    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t sceneSlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t status[]={0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
    constexpr uint32_t request[]={0x8b48,0x9d94,0x8b50,0xaea8,0x9d98};
    constexpr uint32_t result[]={0x2bcfb4,0x2d94f8,0x2bead0,0x2e7598,0x2da5a0};
    put32(sceneSlots[GA2_DISC],0x980000);
    put32(0x98001c,0x990000);
    constexpr uint32_t resultOffset[]={4,0xc,0xc,0xc,0x10};
    constexpr uint32_t expectedRequest[]={0x10001,0x1234,0x90001,0x1234,0x1234};
    put32(0x990000+resultOffset[GA2_DISC],73);
    put32(object,8);
    put32(object+4,0x971000);
    put32(object+0x48,0x970000);
#if !GA2_DISC_IS(EIGOU_1)
#if GA2_DISC_IS(EIGOU_2)
    put32(object+0x38,0x970000);
#else
    put32(object+0x3c,0x970000);
#endif
    put32(object+0x18,10);
#if GA2_DISC_IS(MUGEN_1)
    put32(object+0x48,0x1234);
#elif GA2_DISC_IS(EIGOU_2)
    put32(object+0x44,0x1234);
#endif
#else
    put32(object+0x1c,9);
    put32(object+0x54,0x1234);
#endif
    env.prepare();
    invoke<&C01150>(env,guest,kAddr_C01150,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(0x990000+status[GA2_DISC])==2);
    GA2T_CHECK(get32(0x990000+request[GA2_DISC])==expectedRequest[GA2_DISC]);
    GA2T_CHECK(get32(result[GA2_DISC])==73);
    GA2T_CHECK((get32(object)&6u)==6u);
    GA2T_CHECK(!guest || env.preserved());

    constexpr uint32_t pending=GA2_DISC_IS(EIGOU_1)?0x1c:0x18;
    GA2T_CHECK(get32(object+pending)==0);
    // A new command with a nonzero action replaces the previous request.
    put32(object+pending,GA2_DISC_IS(EIGOU_1)?9:10);
    put32(object,8);
#if GA2_DISC_IS(EIGOU_1)
    put32(object+0x24,0x4567);
#else
    put32(object+0x20,0x4567);
#endif
    env.prepare();
    invoke<&C01150>(env,guest,kAddr_C01150,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(0x990000+status[GA2_DISC])==1);
    GA2T_CHECK(get32(0x990000+request[GA2_DISC])==0x4567);
    GA2T_CHECK(!guest || env.preserved());
}
void lists344(bool guest) {
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
#if GA2_FAMILY_IS(A)
    invoke<&C06941>(env,guest,kAddr_C06941,0.25f,gptr<void>(object));
#else
    invoke<&C02310>(env,guest,kAddr_C02310,0.25f,gptr<void>(object));
#endif
    GA2T_CHECK((get32(object+0x7c)&1u)==0);
    GA2T_CHECK(get32(object+0xa0)==0);
    GA2T_CHECK(!guest || env.preserved());
    constexpr uint32_t sysSlot[]={
#if GA2_FAMILY_IS(A)
        0x2cca6c,0,0x2ce58c,0,0
#else
        0,0x2e8fbc,0,0x2f7070,0x2ea06c
#endif
    };
#if GA2_FAMILY_IS(A)
    constexpr uint32_t holder=0x514, active=0x364, count=0x1d0;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t holder=0x5c4, active=0x3ec, count=0x208;
#else
    constexpr uint32_t holder=0x524, active=0x3bc, count=0x204;
#endif
    put32(sysSlot[GA2_DISC],system);
    put32(system+holder,slot);
    put32(slot+0x28,0x980000);
    put32(0x980000+active,1);
    put32(0x980000+count,1);
    put32(object+0x60+0x34,1);
    env.prepare();
#if GA2_FAMILY_IS(A)
    invoke<&C06941>(env,guest,kAddr_C06941,0.25f,gptr<void>(object));
#else
    invoke<&C02310>(env,guest,kAddr_C02310,0.25f,gptr<void>(object));
#endif
    GA2T_CHECK(get32(object+0x60+0x40)==0x980000);
    GA2T_CHECK(get32(object+0x60+0x2c)==2 && get32(object+0x60+0x30)==1);
    GA2T_CHECK(!guest || env.preserved());

    // A running transition times the indexed entry from the list beginning.
    // The adjacent entries distinguish index zero from an erroneous +4 base.
    constexpr uint32_t list=0x981000, first=0x982000, second=0x983000, desc=0x984000;
    const uint32_t s=object+0x60;
    put32(s+4,list);
    put32(s+8,list+8);
    put32(list,first);
    put32(list+4,second);
    put32(first+8,4);
    put32(second+8,4);
    put32(first+0x28,desc);
    put32(second+0x28,desc);
    put16(desc+0xe,60);
    put32(s+0x10,1);
    put32(s+0x2c,3);
    put32(s+0x30,3);
    put32(s+0x38,floatBitsOf(0.125f));
    env.prepare();
#if GA2_FAMILY_IS(A)
    invoke<&C06941>(env,guest,kAddr_C06941,0.25f,gptr<void>(object));
#else
    invoke<&C02310>(env,guest,kAddr_C02310,0.25f,gptr<void>(object));
#endif
    GA2T_CHECK(get32(second+0x30)==floatBitsOf(0.375f));
    GA2T_CHECK((get32(second+0x10)&0x800u)!=0 && (get32(first+0x10)&0x800u)==0);
    GA2T_CHECK(!guest || env.preserved());
#if !GA2_FAMILY_IS(A)
    // Enter the selection state with a record that just became unavailable.
    put32(s+0x2c,5);
    put32(s+0x30,4);
    put32(s+0x3c,7);
    put32(0x980000+active,0);
    env.prepare();
    invoke<&C02310>(env,guest,kAddr_C02310,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(s+0x30)==5 && get32(s+0x2c)==1);
    GA2T_CHECK(get32(s+0x3c)==0 && get32(s+0x38)==floatBitsOf(0.25f));
    GA2T_CHECK((get32(s+0x1c)&1u)!=0);
    GA2T_CHECK(!guest || env.preserved());
    // A ready, idle selection reapplies time even without a key press.
    constexpr uint32_t framework[]={0,0x2f01e4,0,0x2fe2e4,0x2f12a4};
    put32(framework[GA2_DISC],0x970000);
    put32(0x970024,0x971000);
    put32(0x980000+active,1);
    put32(s+0x2c,5);
    put32(second+0x10,0);
    put32(second+0x30,0);
    env.prepare();
    invoke<&C02310>(env,guest,kAddr_C02310,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(second+0x30)==floatBitsOf(0.25f));
    GA2T_CHECK((get32(second+0x10)&0x800u)!=0);
    GA2T_CHECK(!guest || env.preserved());
#endif
}
#if GA2_FAMILY_IS(A)
void cursor344(bool guest) {
    Env env;
    if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t sysSlot[]={0x2cca6c,0,0x2ce58c,0,0};
    constexpr uint32_t fwSlot[]={0x2d3be4,0,0x2d56e4,0,0};
    put32(sysSlot[GA2_DISC],system);
    put32(fwSlot[GA2_DISC],0x970000);
    put32(system+0x174,slot);
    put32(0x970000+4,0x971000);
    put32(object+0x140,floatBitsOf(700.f));
    put32(object+0x144,floatBitsOf(-40.f));
    env.prepare();
    invoke<&C07023>(env,guest,kAddr_C07023,0.25f,gptr<void>(object));
    GA2T_CHECK(get32(object+0x13c)==slot);
    GA2T_CHECK(get32(object+0x140)==floatBitsOf(608.f));
    GA2T_CHECK(get32(object+0x144)==floatBitsOf(-32.f));
    for(uint32_t off:{0u,0x24u,0x4cu,0x70u,0x94u,0xb8u})
        GA2T_CHECK((get32(object+0x60+off+0x1c)&1u)==1);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW344Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        scene344(guest); lists344(guest);
#if GA2_FAMILY_IS(A)
        cursor344(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW344Functions);
}
GA2_END_DISC_NS
