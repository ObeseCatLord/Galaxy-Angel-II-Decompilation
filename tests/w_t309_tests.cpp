// Synthetic file, index, texture and bank fixtures for t309.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t9.h"
#include "../src/common/w_t309_sizes.h"
#include "w_t115_support.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0xb00000u, path=0xb01000u, name=0xb02000u,
    header=0xb03000u, entry=0xb04000u, data=0xb05000u,
    record=0xb06000u, bits=0xb07000u, block=0xc00000u;
constexpr uint32_t heaps[]{0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
constexpr uint32_t ms[]{0x2b64d8u,0x2d29d8u,0x2b7fd8u,0x2e0a58u,0x2d3a58u};
void setup309(Env &env) {
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    std::memset(mem(obj),0,0x10000u);
    std::memset(mem(kData_NamedTables),0,8u*0x28u);
    put32(kData_PathTableBase,0u);
    put32(kData_FcacheEnabled_4e90e8,0u);
    put32(ms[GA2_DISC],0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(kData_Hook_PathLoad_t216,0u);
    put32(kData_Ptr_FileStream_t237,0u);
    put32(kData_GlobalObjectPtr,0u);
    put32(kData_Flag1CC,0xffffffffu);
    put32(kData_Flag1D0,0xffffffffu);
    put32(kData_List_FreeLoads_t216,1u);
    put32(kData_List_FreeLoads_t216+4u,record);
    put32(kData_List_FreeLoads_t216+8u,record);
    put32(kData_List_DoneLoads_t216,0u);
    ::t36test::seedHeap(heaps[GA2_DISC],block,0x40000u);
}
void named309(uint32_t size) {
    std::memcpy(mem(path),"model",6u);
    std::memcpy(mem(name),"model",6u);
    put32(kData_NamedTables+4u,header);
    put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+12u,data);
    put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u);
    put32(entry,name);
    put32(entry+4u,0u);
    put32(entry+8u,size);
    put32(entry+12u,0u);
}
void files309(bool guest) {
    Env env;
    if(!env.ok) return;
    setup309(env);
    std::memcpy(mem(path),"dir/",5u);
    GA2T_CHECK(invoke<&C04478>(env,guest,kAddr_C04478,gptr<const char>(path))==0u);
    // A zero-byte archived script must not allocate using its nonzero archive offset.
    std::memcpy(mem(path),"scene.asb",10u);
    std::memcpy(mem(name),"scene.asb",10u);
    put32(kData_PathTableBase,entry); put32(kData_PathTableCount,1u);
    put32(entry,0u); put32(entry+4u,name); put32(entry+8u,128u); put32(entry+16u,0u);
    GA2T_CHECK(invoke<&C04478>(env,guest,kAddr_C04478,gptr<const char>(path))==0u);
    put32(kData_PathTableBase,0u); put32(kData_PathTableCount,0u);
    named309(5u);
    std::memcpy(mem(data),"abcde",5u);
    const uint32_t p=static_cast<uint32_t>(invoke<&C04478>(env,guest,kAddr_C04478,gptr<const char>(path)));
    GA2T_CHECK(p>=block && p<block+0x40000u && (p&63u)==0u);
    if(p>=block && p<block+0x40000u) GA2T_CHECK(std::memcmp(mem(p),"abcde",5u)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void index309(bool guest) {
    Env env;
    if(!env.ok) return;
    setup309(env);
    constexpr uint32_t slots[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    (void)slots;
    put32(obj,3u);
    std::memcpy(mem(path),"missing",8u);
    GA2T_CHECK(invoke<&C00225>(env,guest,kAddr_C00225,gptr<uint32_t>(obj),
        gptr<const char>(path),gptr<void>(0u),0ull,0ull)==0u);
    GA2T_CHECK(get32(obj)==0xffffffffu);
    put32(header,name);
    std::memcpy(mem(name),"model",6u);
    std::memcpy(mem(path),"model",6u);
    put32(kData_NamedTables,header);
    put32(kData_NamedTables+0x10u,2u);
    GA2T_CHECK(invoke<&C00225>(env,guest,kAddr_C00225,gptr<uint32_t>(obj),
        gptr<const char>(path),gptr<void>(0u),0ull,0ull)==1u);
    GA2T_CHECK(get32(obj)==0u && get32(kData_NamedTables+0x10u)==3u);
    GA2T_CHECK(!guest || env.preserved());
}
void texture309(bool guest) {
    Env env;
    if(!env.ok) return;
    setup309(env);
    const uint32_t head=kData_NodeList_7fb700;
    put32(head,head);
    std::memcpy(mem(path),"dir/",5u);
    std::memcpy(mem(name),"tex",4u);
    GA2T_CHECK(invoke<&C00522>(env,guest,kAddr_C00522,gptr<const char>(path),gptr<const char>(name))==0u);
    put32(head,obj+0x1cu);
    put32(obj+0x1cu,head);
    put32(obj+0x18u,7u);
    std::memcpy(mem(obj+0x34u),"tex",4u);
    GA2T_CHECK(invoke<&C00522>(env,guest,kAddr_C00522,gptr<const char>(path),gptr<const char>(name))==obj);
    GA2T_CHECK(get32(obj+0x18u)==8u);
    GA2T_CHECK(!guest || env.preserved());
}
void textureAlloc309(bool guest) {
    Env env;
    if(!env.ok) return;
    setup309(env);
    named309(65u);
    put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
    put32(kData_Word_CgAllocator_t173,record);
    put32(record,obj);
    put32(record+4u,stubAddress(0));
    // A declined allocation must leave the texture list unchanged.
    GA2T_CHECK(invoke<&C00522>(env,guest,kAddr_C00522,gptr<const char>(path),gptr<const char>(name))==0u);
    GA2T_CHECK(stubs().seen.size()==1u);
    if(stubs().seen.size()==1u) {
        const auto &call=stubs().seen.front();
        GA2T_CHECK(call.stub==0u && call.a0==obj);
        GA2T_CHECK(call.a1==128u && call.a2==64u);
    }
    GA2T_CHECK(get32(kData_NodeList_7fb700)==kData_NodeList_7fb700);
    GA2T_CHECK(!guest || env.preserved());
}
void bank309(bool guest) {
    Env env;
    if(!env.ok) return;
    setup309(env);
    const auto run=[&](uint64_t arg,uint32_t index) {
        (void)invoke<&C00784>(env,guest,kAddr_C00784,gptr<void>(obj),arg,index);
    };
    run(1u,33u);
    GA2T_CHECK(get32(obj)==0u);
    put32(obj,2u);
    put32(obj+0xcu,3u);
    put32(obj+0x10u,0u);
    put32(obj+0x14u,bits);
    run(1u,33u);
    GA2T_CHECK(get32(bits+4u)==2u && get32(obj+0x10u)==1u && get32(obj)==2u);
    run(0u,0u);
    GA2T_CHECK(get32(bits)==0u && get32(obj+0x10u)==2u);
    run(1u,2u);
    GA2T_CHECK(get32(bits)==4u && get32(obj+0x10u)==3u && get32(obj)==3u);
    GA2T_CHECK(!guest || env.preserved());
}
void model309(bool guest) {
    Env env;
    if(!env.ok) return;
    setup309(env);
    t157test::seedStdio();
    named309(0x20u);
    // An END chunk has no textures and is rejected by the clump loader.
    put32(data,0x20444e45u);
    constexpr uint32_t singleton[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
    put32(singleton[GA2_DISC],header+0x100u);
    GA2T_CHECK(invoke<&C00510>(env,guest,kAddr_C00510,gptr<uint32_t>(obj),gptr<const char>(path))==1u);
    GA2T_CHECK(get32(obj)>=block && get32(obj)<block+0x40000u);
    GA2T_CHECK(get32(obj+4u)==0u);
    GA2T_CHECK(get32(kData_List_DoneLoads_t216)==0u && get32(record+4u)==6u);
    GA2T_CHECK(get32(kData_List_FreeLoads_t216)==1u && get32(kData_List_FreeLoads_t216+4u)==record);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW309Functions() {
    const int before=counters().failures;
    GA2T_CHECK(::t309::movieBytes(1,1)==0x33100u);
    GA2T_CHECK(::t309::movieBytes(16,16)==0x33900u);
    GA2T_CHECK(::t309::movieBytes(640,480)==0x2b0880u);
    for(bool guest : {false,true}) {
        files309(guest);
        index309(guest);
        texture309(guest);
        textureAlloc309(guest);
        bank309(guest);
        model309(guest);
    }
    return counters().failures-before;
}
GA2T_REGISTER(runW309Functions);
}
GA2_END_DISC_NS
