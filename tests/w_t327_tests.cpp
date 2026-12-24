// Synthetic CG panel and file record fixtures for t327.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t327.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00900000u, path=0x00910000u, name=0x00911000u,
    entry=0x00920000u, header=0x00930000u, data=0x00940000u,
    buffer=0x00950000u, block=0x00960000u, desc=0x00970000u, heap=0x00b00000u;
void setup327(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000u);
    put32(kData_PathTableBase,0u); put32(kData_FcacheEnabled_4e90e8,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(kData_Ptr_FileStream_t237,0u); put32(kData_GlobalObjectPtr,0u);
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u); put32(entry,path); put32(entry+4u,0u);
    put32(entry+8u,0x28u); put32(entry+0xcu,0u);
    std::memcpy(mem(path),"panel",6u); std::memcpy(mem(name),"long panel name",16u);
    put32(data+0xcu,0x89abcdefu);
    put32(data+0x18u,static_cast<uint32_t>(-5)); put32(data+0x1cu,7u);
    put32(data+0x20u,15u); put32(data+0x24u,37u);
    put32(kData_AllocatorPtr327,desc); put32(desc,heap); put32(desc+4u,stubAddress(0));
    stubs().results[0]={buffer,buffer,0u};
    put32(kData_Pool327+0u,block); put32(kData_Pool327+4u,0x80u);
    put32(kData_Pool327+8u,1u); put32(kData_Pool327+0xcu,1u);
    put32(kData_Pool327+0x10u,block); put32(block,0u);
}
void panels327(Env &env,bool guest) {
    setup327(env);
    auto r=invoke<&C00534>(env,guest,kAddr_C00534,gptr<const char>(path),gptr<const char>(name),1ull,42u);
    GA2T_CHECK(r==block);
    GA2T_CHECK(get32(block+8u)==1u && get32(block+0xcu)==42u && get32(block+0x10u)==0x60000000u);
    GA2T_CHECK(get32(block+0x14u)==0u && *mem(block+0x27u)==0u && get32(block+0x28u)==buffer);
    GA2T_CHECK(std::memcmp(mem(block+0x18u),"long panel name",15u)==0);
    GA2T_CHECK(get32(block+0x34u)==0xffffffffu && get32(block+0x38u)==0x89abcdefu);
    GA2T_CHECK(get32(block+0x3cu)==floatBitsOf(-5.f) && get32(block+0x40u)==floatBitsOf(7.f));
    GA2T_CHECK(get32(block+0x4cu)==floatBitsOf(20.f) && get32(block+0x44u)==floatBitsOf(10.f));
    GA2T_CHECK(get32(block+0x50u)==floatBitsOf(30.f) && get32(block+0x48u)==floatBitsOf(15.f));
    GA2T_CHECK(get32(block+0x60u)==floatBitsOf(1.f) && get32(block+0x64u)==floatBitsOf(1.f));
    for(uint32_t off:{0x54u,0x58u,0x5cu,0x68u,0x6cu,0x78u,0x7cu}) GA2T_CHECK(get32(block+off)==0u);
    GA2T_CHECK(get32(buffer)==1u && get32(kData_Pool327+0xcu)==0u);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0==heap && stubs().seen[0].a1==64u && stubs().seen[0].a2==64u);
    GA2T_CHECK(invoke<&C00534>(env,guest,kAddr_C00534,gptr<const char>(path),gptr<const char>(name),0ull,0u)==0u);
    // Reuse the pool block and force the allocation to fail.
    put32(kData_Pool327+0xcu,1u); put32(kData_Pool327+0x10u,block);
    GA2T_CHECK(invoke<&C00534>(env,guest,kAddr_C00534,gptr<const char>(path),gptr<const char>(name),0ull,0u)==block);
    GA2T_CHECK(get32(block+0x10u)==0x40000000u);
    put32(kData_Pool327+0xcu,1u); put32(kData_Pool327+0x10u,block); put32(block,0u);
    GA2T_CHECK(invoke<&C00534>(env,guest,kAddr_C00534,gptr<const char>(path),gptr<const char>(name),0ull,0u)==0u);
    GA2T_CHECK(get32(kData_Pool327+0xcu)==1u && get32(kData_Pool327+0x10u)==block);
    std::memcpy(mem(path),"dir/",5u);
    GA2T_CHECK(invoke<&C00534>(env,guest,kAddr_C00534,gptr<const char>(path),gptr<const char>(name),0ull,0u)==0u);
    GA2T_CHECK(get32(kData_Pool327+0xcu)==1u && (!guest || env.preserved()));
}
void files327(Env &env,bool guest) {
    setup327(env);
    GA2T_CHECK(invoke<&C00564>(env,guest,kAddr_C00564,gptr<const char>(path))==buffer);
    GA2T_CHECK(get32(buffer+0xcu)==0x89abcdefu && get32(buffer+0x18u)==static_cast<uint32_t>(-5));
    // A null allocator result is returned without reading.
    stubs().results[0]={buffer,0u};
    GA2T_CHECK(invoke<&C00564>(env,guest,kAddr_C00564,gptr<const char>(path))==0u);
    std::memcpy(mem(path),"dir/",5u);
    GA2T_CHECK(invoke<&C00564>(env,guest,kAddr_C00564,gptr<const char>(path))==0u);
    GA2T_CHECK(stubs().seen.size()==2u && (!guest || env.preserved()));
}
void records327(Env &env,bool guest) {
    setup327(env);
    GA2T_CHECK(invoke<&C04480>(env,guest,kAddr_C04480,gptr<void>(self),gptr<const char>(path))==1u);
    constexpr uint32_t vt[]{0x21c160u,0x235b50u,0x21dc10u,0x242850u,0x236bc0u};
    GA2T_CHECK(get32(self)==vt[GA2_DISC] && get32(self+0xcu)==1u && get32(self+0x10u)!=0u);
    GA2T_CHECK(get32(self+0x14u)==static_cast<uint32_t>(pattern(20u)) && get32(self+0x18u)==0u && get32(self+0x1cu)==0xffffffffu);
    if(get32(self+0x10u)) GA2T_CHECK(get32(get32(self+0x10u)+0xcu)==0x89abcdefu);
    put32(data+8u,3u);
    GA2T_CHECK(invoke<&C00677>(env,guest,kAddr_C00677,gptr<void>(self+0x40u),gptr<const char>(path))==1u);
    const uint32_t p=get32(self+0x44u);
    GA2T_CHECK(p!=0u && get32(self+0x48u)==3u && get32(self+0x4cu)==16u);
    if(p) GA2T_CHECK(get32(self+0x40u)==get32(p+4u));
    std::memcpy(mem(path),"dir/",5u);
    GA2T_CHECK(invoke<&C04480>(env,guest,kAddr_C04480,gptr<void>(self),gptr<const char>(path))==0u);
    GA2T_CHECK(get32(self+0x10u)==0u && (!guest || env.preserved()));
}
}
int runW327Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        { Env e; if(e.ok) panels327(e,guest); }
        { Env e; if(e.ok) files327(e,guest); }
        { Env e; if(e.ok) records327(e,guest); }
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW327Functions);
}
GA2_END_DISC_NS
