// Synthetic event and scene fixtures for t384.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_wave_t103.h"
#include "ga2/data_addr_wave_t227.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void navigation384(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t self=0xa00000,table=0xa10000,record=0xa20000,scene=0xa30000,flags=0xa40000,dest=0xa50000;
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t ptr=GA2_DISC_IS(EIGOU_1)?0x11c:0x108;
    constexpr uint32_t current=GA2_DISC_IS(EIGOU_1)?0x118:0x104;
    constexpr uint32_t target=GA2_DISC_IS(EIGOU_1)?0x120:0x10c;
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,flags);
    put32(self+ptr,table); put32(self+target,dest);
    put32(table+(GA2_DISC_IS(EIGOU_1)?0x28:8),1);
    put32(table+(GA2_DISC_IS(EIGOU_1)?0x34:0x14),record);
    put16(record+4,2); put16(record+6,1); put32(record+12,1);
    put32(flags+(GA2_DISC_IS(ZETTAI)?8:GA2_DISC_IS(EIGOU_2)?0x14:0x10),2);
    std::memcpy(mem(table+(GA2_DISC_IS(EIGOU_1)?0x38:0x68)),"scene",6);
    std::memcpy(mem(record+(GA2_DISC_IS(EIGOU_1)?0x4c:0x48)),"entry",6);
    put32(self+current,0xffffffffu);
    GA2T_CHECK(invoke<&C01124>(env,guest,kAddr_C01124,gptr<void>(self),int64_t(1))==1);
    GA2T_CHECK(get32(self+current)==1 && get32(dest)==1);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(dest+0x24)),"entry")==0);
    put32(self+current,0); put16(record+4,0); put16(record+6,0);
    GA2T_CHECK(invoke<&C01124>(env,guest,kAddr_C01124,gptr<void>(self),int64_t(1))==0);
    GA2T_CHECK(!guest || env.preserved());
}
void summary384(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t out=0xa00000,table=0xa10000,slots=0xa11000,gen=0xa12000,node=0xa20000,
        iface=0xa30000,event=0xa40000,scene=0xa50000,flags=0xa60000,bgm=0xa80000;
    constexpr uint32_t tables[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
    constexpr uint32_t ifaces[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
    constexpr uint32_t events[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t bgms[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
    put32(tables[GA2_DISC],table); put32(ifaces[GA2_DISC],iface); put32(events[GA2_DISC],event);
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,flags); put32(bgms[GA2_DISC],bgm);
    put32(table+4,slots); put32(table+8,slots+8); put32(table+0x14,gen);
    put32(slots+4,node); put32(iface+4,1); put32(event+0x14,1); put32(event+0x18,1); put32(event+0x24,1);
    constexpr uint32_t tail=GA2_DISC_IS(ZETTAI)?0x7840:GA2_DISC_IS(MUGEN_2)?0x8380:GA2_DISC_IS(EIGOU_1)?0xd880:0xab80;
    put32(bgm+tail,0xffffffffu);
    constexpr uint32_t text=GA2_FAMILY_IS(A)?0xd3:GA2_DISC_IS(EIGOU_1)?0xff:0xd7;
    std::memcpy(mem(node+text),"hello",6);
    put16(node+0x6c,0xffff); put32(node+0x48,0x200);
    invoke<&C03977>(env,guest,kAddr_C03977,gptr<void>(out));
    constexpr uint32_t len=GA2_FAMILY_IS(A)?0x3c:GA2_DISC_IS(EIGOU_1)?0x7c:0x48;
    GA2T_CHECK(get16(out+len)==5 && get16(out+len+2)==1);
    GA2T_CHECK(std::strcmp(reinterpret_cast<char *>(mem(out+len+4)),"hello")==0);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void timer384(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t self=0xa00000;
    constexpr uint32_t timer=GA2_DISC_IS(EIGOU_1)?0x10c:0xd8;
    put32(self+timer,floatBitsOf(0.5f));
    invoke<&C01319>(env,guest,kAddr_C01319,gptr<void>(self),0.5f);
    GA2T_CHECK(get32(self+timer)==floatBitsOf(1.f) && get32(self)==0);
    constexpr uint32_t scene=0xa10000,flags=0xa20000,voice=0xa50000,busy=0xa51000;
    constexpr uint32_t scenes[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    constexpr uint32_t indexed=GA2_DISC_IS(EIGOU_1)?0x769c:GA2_DISC_IS(MUGEN_1)?0x7324:0x7328;
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,flags);
    put32(flags+indexed+0x19*4,1);
    put32(kData_Word_VoiceManager_t227,voice); put32(busy+8,1);
    for(uint32_t i=0;i<24;++i) put32(voice+8+4*i,busy);
    constexpr uint32_t desired=GA2_DISC_IS(EIGOU_1)?0x120:0xec;
    constexpr uint32_t previous=GA2_DISC_IS(EIGOU_1)?0x128:0xf4;
    constexpr uint32_t first=GA2_DISC_IS(EIGOU_1)?0x153c:GA2_DISC_IS(MUGEN_1)?0x1204:0x1208;
    constexpr uint32_t second=GA2_DISC_IS(EIGOU_1)?0x183c:GA2_DISC_IS(MUGEN_1)?0x1504:0x1508;
    constexpr uint32_t slot=3;
    put32(self+previous+8,slot);
    put32(flags+indexed+0x24*4,1);
    put32(flags+first+4*(slot-1),0xaaaa5555);
    put32(flags+second+4*(slot-1),0xbbbb6666);
    put32(self+desired,3); put32(self+desired+4,2);
    put32(self+previous,0); put32(self+previous+4,0xffffffffu);
    invoke<&C01319>(env,guest,kAddr_C01319,gptr<void>(self),0.25f);
    GA2T_CHECK(get32(self+timer)==floatBitsOf(1.25f) && get32(self)==5);
    GA2T_CHECK(get32(self+(GA2_DISC_IS(EIGOU_1)?0x140:0x108))==1);
    GA2T_CHECK(get32(self+previous)==3 && get32(self+previous+4)==2);
    GA2T_CHECK(get32(flags+first+4*slot)==3 && get32(flags+second+4*slot)==2);
    GA2T_CHECK(get32(flags+first+4*(slot-1))==0xaaaa5555);
    GA2T_CHECK(get32(flags+second+4*(slot-1))==0xbbbb6666);
    for(uint32_t record : {first,second}) {
        GA2T_CHECK(get16(flags+record+0x180+2*slot)==1);
        GA2T_CHECK(get16(flags+record+0x240+2*slot)==1);
    }
    GA2T_CHECK(!guest || env.preserved());
}
#endif
#if GA2_DISC_IS(EIGOU_1)
void event384(bool guest)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    constexpr uint32_t self=0xa00000,args=0xa10000,framework=0xa20000,child=0xa30000,manager=0xa40000;
    put32(0x2fe2e4,framework); put32(framework+0x24,child); put32(0x2e0e60,manager);
    put32(args,0); put32(args+4,1); put32(self+0x10c,0);
    auto run=[&](int64_t poll,int64_t count) {
        return invoke<&C03763>(env,guest,kAddr_C03763,gptr<void>(self),uint64_t(0),poll,count,gptr<uint32_t>(args));
    };
    GA2T_CHECK(run(0,1)==4 && run(0,5)==4);
    constexpr uint32_t scene=0xa50000,flags=0xa60000;
    put32(0x2fe2e8,scene); put32(scene+0x1c,flags);
    *mem(flags+0xae9c)=1;
    put32(args,1); put32(args+4,1); put32(args+8,250); put32(args+12,0);
    GA2T_CHECK(run(0,4)==0 && get32(self+0x12c)==1 && get32(self+0x10c)==0);
    put32(args+12,1); put32(self+0x110,floatBitsOf(2.f));
    GA2T_CHECK(run(0,4)==1 && get32(self+0x12c)==0 && get32(self+0x110)==0);
    put32(self+0x110,floatBitsOf(1.f));
    GA2T_CHECK(run(1,2)==1);
    put32(self+0x110,floatBitsOf(2.f));
    GA2T_CHECK(run(1,2)==0);
    GA2T_CHECK(!guest || env.preserved());
}
#endif
}
int runW384Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { navigation384(guest); summary384(guest); }
#if !GA2_FAMILY_IS(A)
    for(bool guest:{false,true}) timer384(guest);
#endif
#if GA2_DISC_IS(EIGOU_1)
    for(bool guest:{false,true}) event384(guest);
#endif
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW384Functions);
}
GA2_END_DISC_NS
