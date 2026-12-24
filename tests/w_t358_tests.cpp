// Synthetic scene collection and event command fixtures.
#include "ga2gen.h"
#include "w_t115_support.h"
#if GA2_DISC_IS(EIGOU_1)
#include "w_t44_idx_env.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t181_support.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t157_support.h"
#include "ga2/data_addr_wave_t205.h"
#endif
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x900000, object=0x910000, handles=0x920000, slots=0x930000;
constexpr uint32_t generations=0x940000, event=0x950000, config=0x960000, iface=0x970000;
constexpr uint32_t panel=0x980000, records=0x990000, framework=0x9a0000, output=0x9b0000;
constexpr uint32_t handleSlots[]{0x2b64c0,0x2d29c0,0x2b7fc0,0x2e0a40,0x2d3a40};
constexpr uint32_t eventSlots[]{0x2d4814,0x2f0e68,0x2d6314,0x2feff8,0x2f1f28};
constexpr uint32_t interfaceSlots[]{0x2d481c,0x2f0e60,0x2d631c,0x2feff0,0x2f1f20};
void boot358(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
}
void handles358()
{
    put32(handleSlots[GA2_DISC],handles);
    put32(handles+4,slots); put32(handles+8,slots+12); put32(handles+0x14,generations);
    put32(slots+4,object); put32(slots+8,panel);
}
void collection358(Env &e,bool guest)
{
    boot358(e);
    constexpr uint32_t offsets[]{0x58,0x5c,0x58,0x5c,0x5c};
    constexpr uint32_t strides[]{0xdc,0xe8,0xdc,0xec,0xe8};
    const uint32_t header=self+offsets[GA2_DISC], stride=strides[GA2_DISC];
    put32(header+4,records); put32(header+8,records+3*stride);
    // First and third rows match; the middle row rejects selector zero.
    put32(records+4,0); put32(records+8,0);
    put32(records+stride+4,1); put32(records+stride+8,2);
    put32(records+2*stride+4,0); put32(records+2*stride+8,0);
    put32(output,0xdeadbeef); put32(output+4,0xdeadbeef);
    const auto count=invoke<&C04111>(e,guest,kAddr_C04111,gptr<void>(self),int64_t(0),gptr<void>(output),int64_t(1));
    GA2T_CHECK(count==2 && get32(records)==1 && get32(records+stride)==0 && get32(records+2*stride)==1);
    GA2T_CHECK(get32(output)==records && get32(output+4)==0xdeadbeef);
    put32(header+8,records);
    GA2T_CHECK(invoke<&C04111>(e,guest,kAddr_C04111,gptr<void>(self),int64_t(0),gptr<void>(output),int64_t(0))==0);
    GA2T_CHECK(!guest || e.preserved());
}
void background358(Env &e,bool guest)
{
    boot358(e); handles358();
    put32(eventSlots[GA2_DISC],event); put32(event+0x14,1);
    put32(interfaceSlots[GA2_DISC],iface); put32(iface+4,2);
    put32(panel+0x48,0x255);
    put32(config,0xffffffff);
    auto run=[&](int64_t mode) {
        return invoke<&C03759>(e,guest,kAddr_C03759,0ull,0ull,0ull,mode,gptr<int32_t>(config));
    };
    GA2T_CHECK(run(0)==4 && get32(panel+0x48)==0x255);
    GA2T_CHECK(run(1)==0 && get32(panel+0x48)==0x55);
    GA2T_CHECK(!guest || e.preserved());
}
#if GA2_DISC_IS(EIGOU_1)
void reload358(Env &e,bool guest)
{
    boot358(e);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    t181test::seedDefaultHeap();
    constexpr uint32_t cache=0x5154f8, child=0x9c0000, db=0x9d0000, scene=0x9e0000;
    constexpr uint32_t owner=0xa40000, list=0xa50000, target=0xa60000;
    const auto str=[](uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); };
    std::memset(mem(cache),0,0x140);
    put32(cache,child); put32(child,0x306740); put32(cache+0x10,1);
    put32(kData_NamedTables+4,child+0x100); put32(kData_NamedTables+8,child+0x200);
    put32(kData_NamedTables+0xc,db); put32(kData_NamedTables+0x24,1);
    put32(child+0x104,1); str(db+0x100,"index"); str(list+8,"index");
    constexpr char contents[]="[S0]\n#0=1,0\n[D]\nK=fmt\n[A]\nK=fmt\n[B]\nK=fmt\n#0=missing\n";
    std::memcpy(mem(db),contents,sizeof(contents));
    put32(child+0x200,db+0x100); put32(child+0x204,0); put32(child+0x208,sizeof(contents)-1);
    put32(child+0x20c,0); put32(kData_Word_TextFd_t205,0xffffffff);
    str(0x308558,"S%d"); str(0x308598,"D"); str(0x308560,"A"); str(0x3085c0,"B");
    str(0x3083b8,"K"); str(0x3085a0,"missing"); str(0x3085b8,"K");
    // C01116 searches the texture ring until it returns to the sentinel.
    put32(kData_NodeList_7fb700,target+0x1c);
    put32(target+0x1c,kData_NodeList_7fb700);
    str(target+0x34,"missing"); put32(target+0x18,4);
    put32(0x2fe2e8,scene); put32(scene+0x1c,child+0x400);
    put32(owner+0x11c,list); put32(owner+0x104,0);
    put32(owner,panel); put32(panel+0x38,iface);
    // C01225 uses the secondary table pointer at object +0x10.
    put32(iface+0x10,records); put16(records+0x20,0); put32(records+0x24,stubAddress(0));
    invoke<&C01126>(e,guest,kAddr_C01126,gptr<void>(owner));
    GA2T_CHECK(get32(list+0x28)==1 && get32(list+0x34)!=0);
    if(get32(list+0x34)) {
        const uint32_t row=get32(list+0x34);
        GA2T_CHECK(get32(row+0x14c)==target && get32(target+0x18)==5);
    }
    GA2T_CHECK(get32(owner+0x10c)==0 && get32(owner+0x114)==0 && get32(owner+0x110)==1);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1)
        GA2T_CHECK(stubs().seen[0].a0==iface && stubs().seen[0].a1==4 && stubs().seen[0].a2==0);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
void command358(Env &e,bool guest)
{
    boot358(e); handles358();
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    put32(frameworks[GA2_DISC],framework); put32(framework+0x24,records);
    const auto run=[&](uint64_t mode,int64_t count) {
        return invoke<&C03779>(e,guest,kAddr_C03779,gptr<void>(self),0ull,mode,count,gptr<void>(config));
    };
    put32(self+0x2c,1);
    put32(config,250); put32(config+4,1); put32(config+8,0x1234);
    put32(object+0x58,records); put32(object+0x5c,8);
    GA2T_CHECK(run(0,1)==4 && get32(object+0x60)==0);
    GA2T_CHECK(run(0,3)==0 && get32(object+0x60)==1);
    GA2T_CHECK(get32(records)==1 && get32(records+4)==floatBitsOf(0.25f) && get32(records+8)==0x1234);
    put32(config+4,0); 
    GA2T_CHECK(run(0,2)==0 && get32(object+0x60)==1);
    put32(config+0xc,500); put32(config+0x10,12); put32(config+0x14,34);
    put32(config+0x18,75); put32(config+0x1c,56); put32(config+0x20,78);
    // A full record and the shorter default forms use different callees.
    for(uint32_t kind:{1u,3u}) {
        put32(object+0x60,0); put32(config+4,kind);
        GA2T_CHECK(run(0,7)==0 && get32(object+0x60)==1);
        GA2T_CHECK(get32(records)==kind && get32(records+8)==0x1234);
        GA2T_CHECK(get32(records+0x28)==floatBitsOf(0.5f));
    }
    for(uint32_t kind:{2u,4u,5u,6u,7u}) {
        put32(object+0x60,0); put32(config+4,kind);
        const int64_t count=kind==6 || kind==5 ? 4 : 3;
        GA2T_CHECK(run(0,count)==0 && get32(object+0x60)==1);
        GA2T_CHECK(get32(records)==kind && get32(records+0x28)==floatBitsOf(0.5f));
    }
    put32(object+0x60,0); put32(config+4,6);
    GA2T_CHECK(run(0,3)==0 && get32(object+0x60)==0);
    put32(config+4,7);
    // Kind seven still appends when the optional duration is absent.
    GA2T_CHECK(run(0,2)==0 && get32(object+0x60)==1);
    GA2T_CHECK(get32(records)==7 && get32(records+0x28)==floatBitsOf(1.0f));
    put32(object+0x60,0);
    GA2T_CHECK(run(0,3)==0 && get32(object+0x60)==1);
    GA2T_CHECK(get32(records+0x28)==floatBitsOf(0.5f));
    put32(self+0xf0,1); 
#if GA2_DISC_IS(EIGOU_1)
    put32(self+0x114,1);
#endif
    put32(config+4,8);
    GA2T_CHECK(run(2,2)==0 && get32(self+0x40)==0);
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW358Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) collection358(e,guest); }
        { Env e; if(e.ok) background358(e,guest); }
        { Env e; if(e.ok) command358(e,guest); }
#if GA2_DISC_IS(EIGOU_1)
        { Env e; if(e.ok) reload358(e,guest); }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW358Functions);
}
GA2_END_DISC_NS
