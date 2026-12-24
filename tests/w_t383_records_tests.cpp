// Synthetic cached index for the resource loader.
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
void records383(bool guest) {
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    constexpr uint32_t self=0x9d0000, strings=0x9e0000, node=0x9f0000, data=0xa00000, header=0xa10000, block=0xb00000;
    constexpr uint32_t basic[]{0x2cd964,0x2e9f88,0x2cf484,0x2f8078,0x2eb038};
    constexpr uint32_t kp[]{0x2e4380,0x301a50,0x2e6020,0x3100c0,0x302e80};
    constexpr uint32_t kb[]{0x2e4410,0x301ae0,0x2e60b0,0x310150,0x302f10};
    constexpr uint32_t kc[]{0x2e4378,0x301a48,0x2e6018,0x3100b8,0x302e78};
    constexpr uint32_t hook[]{0x2b64d0,0x2d29d0,0x2b7fd0,0x2e0a50,0x2d3a50};
    // The path-length rejection happens before the resource cache is read.
    std::memset(mem(strings),'x',256); *mem(strings+256)=0;
    std::memcpy(mem(strings+0x200),"q",2);
    const auto rejected=invoke<&C03224>(env,guest,kAddr_C03224,gptr<void>(self),
        gptr<const char>(strings+0x200),gptr<const char>(strings));
    GA2T_CHECK(rejected==0 && get32(self+0x14c)==0);
    env.prepare();
    seedHeap(kData_Obj_DefaultHeap,block,0x40000);
    put32(hook[GA2_DISC],0); put32(kData_Word_TextFd_t205,0xffffffffu);
    std::memset(mem(kData_NamedTables),0,0x140); put32(kData_NamedTables+4,header);
    put32(kData_NamedTables+8,node); put32(kData_NamedTables+0xc,data); put32(kData_NamedTables+0x24,1); put32(header+4,1);
    std::memcpy(mem(strings),"q",2); put32(node,strings); put32(node+4,0); put32(node+0xc,0);
    constexpr char contents[]="[BASIC]\nMAIN=q\nK0=q\nK1=q\nK2=q\nK3=q\nK4=q\nK5=q\n[CHAR]\n[PART]\n[OTHER]\n";
    put32(node+8,sizeof(contents)-1); std::memcpy(mem(data),contents,sizeof(contents));
    std::memcpy(mem(strings+0x20),"BASIC",6); std::memcpy(mem(strings+0x40),"CHAR",5);
    std::memcpy(mem(strings+0x60),"PART",5); std::memcpy(mem(strings+0x80),"OTHER",6);
    const uint32_t base=basic[GA2_DISC]; put32(base,strings+0x20); put32(base+0x14,strings+0x40);
    put32(base+0x20,strings+0x60); put32(base+0x24,strings+0x60); put32(base+0x28,strings+0x60);
    std::memcpy(mem(kp[GA2_DISC]),"MAIN",5); std::memcpy(mem(kc[GA2_DISC]),"CP",3);
    for(unsigned i=0;i<6;++i) { *mem(kb[GA2_DISC]+8*i)='K'; *mem(kb[GA2_DISC]+8*i+1)='0'+i; *mem(kb[GA2_DISC]+8*i+2)=0; }
    std::memcpy(mem(kb[GA2_DISC]+48),"PART",5); std::memcpy(mem(kb[GA2_DISC]+56),"OTHER",6);
    const auto result=invoke<&C03224>(env,guest,kAddr_C03224,gptr<void>(self),gptr<const char>(strings),gptr<const char>(0));
    GA2T_CHECK(result==1);
    GA2T_CHECK(get32(self+0x14c)!=0 && get32(self+0x150)!=0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW383Records() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) records383(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW383Records);
}
GA2_END_DISC_NS
