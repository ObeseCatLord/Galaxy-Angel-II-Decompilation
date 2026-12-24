// Synthetic section path formatting and cache insertion.
#include "w_t115_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_strtod_env.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t fmt1[]={0x2dda70u,0x2fa520u,0x2df620u,0x3088d0u,0x2fb818u};
constexpr uint32_t fmt2[]={0x2ddaf8u,0x2fa5a8u,0x2df6a8u,0x308958u,0x2fb8a0u};
constexpr uint32_t slot1[]={0x2bcf00u,0x2d9400u,0x2bea00u,0x2e7480u,0x2da4a8u};
constexpr uint32_t slot2[]={0x2bcf10u,0x2d9410u,0x2bea10u,0x2e7490u,0x2da4b8u};
constexpr uint32_t tables[]={0x4e90f8u,0x506c78u,0x4ead78u,0x5154f8u,0x5080f8u};
void sections(bool guest, bool texture)
{
    Env env;
    if (!env.ok) return;
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t desc=0x00900000u, name=0x00910000u;
    t157test::seedStdio();
    const uint32_t slot=texture?slot2[GA2_DISC]:slot1[GA2_DISC];
    std::memcpy(mem(texture?fmt2[GA2_DISC]:fmt1[GA2_DISC]),texture?"slgtex%02d%02d00":"slginit%02d%02d00",texture?17u:18u);
    std::memcpy(mem(name),texture?"slgtex030400":"slginit030400",texture?13u:14u);
    std::memset(mem(tables[GA2_DISC]),0,0x140u);
    put32(desc,name);
    put32(tables[GA2_DISC],desc);
    put32(slot,0xffffffffu);
    if (texture)
        invoke<&Game_LoadTextureSection_C01249>(env,guest,kAddr_Game_LoadTextureSection_C01249,3ull,4ull);
    else
        invoke<&Game_LoadInitSection_C01243>(env,guest,kAddr_Game_LoadInitSection_C01243,3ull,4ull);
    GA2T_CHECK(get32(slot)==0u);
    GA2T_CHECK(get32(tables[GA2_DISC]+0x10u)==1u);
    GA2T_CHECK(!guest || env.preserved());
}
void roll(bool guest)
{
    Env env;
    if (!env.ok) return;
    env.prepare();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    constexpr uint32_t self=0x00900000u, path=0x00910000u, table=0x00920000u;
    constexpr uint32_t header=0x00920100u, entry=0x00920200u, data=0x00920300u;
    constexpr uint32_t block=0x00a00000u, reent=0x00500000u;
    constexpr char payload[]="[0]\r\nAA 1 L 100 5\r\n";
    std::memset(mem(self),0,0x100u);
    std::memset(mem(table),0,0x400u);
    std::memset(mem(block),0,0x40040u);
    ::t36test::seedHeap(kData_Heap_C00077,block,0x40000u);
    uint8_t *ctype=mem(kData_CtypeTable-1u);
    for (int c=9;c<=13;++c) ctype[1+c]=0x28;
    ctype[1+' ']=0x88;
    for (int c='0';c<='9';++c) ctype[1+c]=0x04;
    put32(kData_ReentVar,reent); put32(reent,0u);
    strtodenv::seedDivisionTables();
    std::memcpy(mem(path),"roll",5);
    std::memcpy(mem(data),payload,sizeof(payload));
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header);
    put32(kData_NamedTables+8u,entry);
    put32(kData_NamedTables+0xcu,data);
    put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u);
    put32(entry,path); put32(entry+8u,sizeof(payload)-1u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    constexpr uint32_t request=0x00930000u;
    std::memset(mem(request),0,0x200u);
    put32(kData_PathTableBase,0u);
    put32(kData_GlobalObjectPtr,0u);
    put32(kData_Flag1CC,0xffffffffu);
    put32(kData_Flag1D0,0xffffffffu);
    put32(kData_Hook_PathLoad_t216,0u);
    put32(kData_List_FreeLoads_t216,1u);
    put32(kData_List_FreeLoads_t216+4u,request);
    put32(kData_List_FreeLoads_t216+8u,request);
    put32(kData_List_DoneLoads_t216,0u);
    put32(kData_Obj_FileQueue_t237,0u);
    invoke<&Game_LoadRollText_C04198>(env,guest,kAddr_Game_LoadRollText_C04198,gptr<void>(self),gptr<const char>(path));
    const uint32_t sections=get32(self+4u);
    GA2T_CHECK(sections!=0u && get32(self+8u)-sections==0x10u);
    if (sections) {
        const uint32_t records=get32(sections+4u);
        GA2T_CHECK(records!=0u && get32(sections+8u)-records==0x2au);
        if (records) {
            GA2T_CHECK(*mem(records)=='A' && *mem(records+1u)=='A');
            GA2T_CHECK(*mem(records+0x24u)==1u && *mem(records+0x25u)==0u && *mem(records+0x26u)==100u);
        }
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW310Load()
{
    const int before=::ga2test::counters().failures;
    for (bool guest:{false,true}) for (bool texture:{false,true}) sections(guest,texture);
    for (bool guest:{false,true}) roll(guest);
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW310Load);
}
GA2_END_DISC_NS
