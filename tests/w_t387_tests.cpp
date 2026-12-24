// Synthetic direction gates, effect dispatch and settings index cases.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
void setup387(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare(); e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
#if !GA2_FAMILY_IS(A)
void direction387(bool guest) {
    Env e; if(!e.ok) return; setup387(e);
    constexpr uint32_t owner=0x940000,config=0x950000,source=0x960000,target=0x970000;
    put32(config+4,target); put32(owner+0x190,floatBitsOf(4.f));
    put32(target+0x20,floatBitsOf(-3.f));
    put32(config+0x10,floatBitsOf(-2.f));
    invoke<&C02160>(e,guest,kAddr_C02160,gptr<void>(owner),gptr<void>(owner),gptr<void>(config),gptr<void>(source));
    GA2T_CHECK(get32(config+0x10)==floatBitsOf(-2.f));
    put32(source+0xc,floatBitsOf(8.f)); put32(source+0x10,floatBitsOf(2.f));
    e.prepare(); invoke<&C02162>(e,guest,kAddr_C02162,5.f,0.5f,gptr<void>(owner),gptr<void>(owner),gptr<void>(config),gptr<void>(source));
    GA2T_CHECK(get32(config+0x10)==floatBitsOf(-2.f));
    put32(config+0x10,floatBitsOf(3.f)); e.prepare();
    invoke<&C02162>(e,guest,kAddr_C02162,5.f,0.5f,gptr<void>(owner),gptr<void>(owner),gptr<void>(config),gptr<void>(source));
    GA2T_CHECK(get32(config+0x10)==floatBitsOf(2.5f));
    e.prepare(); invoke<&C02162>(e,guest,kAddr_C02162,9.f,0.5f,gptr<void>(owner),gptr<void>(owner),gptr<void>(config),gptr<void>(source));
    GA2T_CHECK(get32(config+0x10)==floatBitsOf(2.5f));
    // The lower and upper limits both enter the countdown path.
    put32(config+4,0); put32(config+0x10,floatBitsOf(-2.f)); e.prepare();
    invoke<&C02162>(e,guest,kAddr_C02162,2.f,0.5f,gptr<void>(owner),gptr<void>(owner),gptr<void>(config),gptr<void>(source));
    GA2T_CHECK(get32(config+0x10)==floatBitsOf(-2.5f));
    put32(config+0x10,floatBitsOf(1.f)); e.prepare();
    invoke<&C02162>(e,guest,kAddr_C02162,8.f,0.5f,gptr<void>(owner),gptr<void>(owner),gptr<void>(config),gptr<void>(source));
    GA2T_CHECK(get32(config+0x10)==floatBitsOf(0.5f));
    GA2T_CHECK(!guest || e.preserved());
}
void dispatch387(bool guest) {
    Env e; if(!e.ok) return; setup387(e);
    constexpr uint32_t self=0x940000,entries=0x950000,sentinel=0x960000,manager=0x970000,root=0x980000,slots=0x990000,queue=0x9a0000;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t list=0x3c0, system=0x2f7070, queueSlot=0x2e0bc0, table=0x2f7130, index=0x4f0;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t list=0x390, system=0x2e8fbc, queueSlot=0x2d2b40, table=0x2e9080, index=0x450;
#else
    constexpr uint32_t list=0x390, system=0x2ea06c, queueSlot=0x2d3bc0, table=0x2ea130, index=0x450;
#endif
    put32(self+list+4,entries); put32(self+list+8,entries); put32(entries,sentinel); put32(sentinel,3);
    put32(system,manager); put32(manager+index,0); put32(queueSlot,root); put32(root+0xc,slots); put32(slots,queue);
    put32(table+0x90,0); put32(table+0x94,0);
    invoke<&C01921>(e,guest,kAddr_C01921,gptr<void>(self),0ull);
    GA2T_CHECK(get32(self+list+4)==entries && get32(self+list+8)==entries);
    GA2T_CHECK(!guest || e.preserved());
}
#endif
void settings387(bool guest) {
    Env e; if(!e.ok) return; setup387(e);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    constexpr uint32_t paths[]{0x2e5cc8,0x303410,0x2e7968,0x311c50,0x304890};
    constexpr uint32_t values[]{0x2cdb38,0x2ea168,0x2cf658,0x2f8268,0x2eb218};
    constexpr uint32_t palette[]{0x2e5338,0x302a10,0x2e6fd8,0x311190,0x303e40};
    constexpr uint32_t hook[]{0x2b64d0,0x2d29d0,0x2b7fd0,0x2e0a50,0x2d3a50};
    constexpr uint32_t node=0x970000,data=0x980000,header=0x990000,block=0xb00000;
    const uint32_t path=paths[GA2_DISC], out=values[GA2_DISC];
    seedHeap(kData_Obj_DefaultHeap,block,0x40000); put32(hook[GA2_DISC],0); put32(kData_Word_TextFd_t205,0xffffffffu);
    std::memset(mem(kData_NamedTables),0,0x140); put32(kData_NamedTables+4,header);
    put32(kData_NamedTables+8,node); put32(kData_NamedTables+0xc,data); put32(kData_NamedTables+0x24,1); put32(header+4,1);
    std::memcpy(mem(path),"q",2); put32(node,path); put32(node+4,0); put32(node+0xc,0);
    const char *labels[]{"SEC1","RATE","SEC2","X","Y","SEC3","U","V"};
    const uint32_t offsets[]{0x18,0x20,0x28,0x38,0x40,0x48,0x50,0x58};
    for(unsigned i=0;i<8;++i) std::memcpy(mem(path+offsets[i]),labels[i],std::strlen(labels[i])+1);
    std::memcpy(mem(palette[GA2_DISC]),"PAL",4);
    constexpr char text[]="[SEC1]\nRATE=75\n[SEC2]\nX=1.5\nY=2.5\n[SEC3]\nU=3.5\nV=4.5\n[PAL]\n#0=255,128,0\n#1=255,128,0\n#2=255,128,0\n#3=255,128,0\n#10=255,128,0\n#11=255,128,0\n#12=255,128,0\n#13=255,128,0\n#20=255,128,0\n#21=255,128,0\n#22=255,128,0\n#23=255,128,0\n";
    std::memcpy(mem(data),text,sizeof(text)); put32(node+8,sizeof(text)-1);
    for(unsigned i=0;i<5;++i) put32(out+4*i,floatBitsOf(9.f));
    invoke<&C03933>(e,guest,kAddr_C03933);
    GA2T_CHECK(get32(out)==floatBitsOf(1.5f) && get32(out+4)==floatBitsOf(2.5f));
    GA2T_CHECK(get32(out+8)==floatBitsOf(75.f*floatOf(0x3c23d70a)));
    GA2T_CHECK(get32(out+0xc)==floatBitsOf(3.5f) && get32(out+0x10)==floatBitsOf(4.5f));
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW387Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
#if !GA2_FAMILY_IS(A)
        direction387(guest); dispatch387(guest);
#endif
        settings387(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW387Functions);
}
GA2_END_DISC_NS
