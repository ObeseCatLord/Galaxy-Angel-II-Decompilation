// Read a staff roll from the named file table, parse it and leave the request queue untouched.
#include "ga2gen.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_wave_t100b.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_strtod_env.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
int runW310RollFile()
{
    using namespace ::t115test;
    using ::ga2::gptr;
    const int before=::ga2test::counters().failures;
    constexpr uint32_t obj=0x900000u, path=0x901000u, table=0x902000u, request=0x903000u;
    constexpr uint32_t block=0xb00000u, size=0x40000u;
    constexpr char text[]="[0]\r\nAB 1 L 100 5\r\n[1]\r\nCD 2 C 200 6\r\n";
    for(bool guest : {false,true}) {
        Env env;
        if(!env.ok) break;
        env.prepare();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        std::memset(mem(obj),0,0x4000u);
        seedHeap(kData_Heap_C00077,block,size);
        strtodenv::seedDivisionTables();
        auto *ctype=mem(kData_CtypeTable);
        for(int i=9;i<=13;++i) ctype[i]=0x28;
        ctype[' ']=0x88;
        for(int i='0';i<='9';++i) ctype[i]=4;
        put32(kData_ReentVar,obj+0x800u);
        std::memcpy(mem(path),"roll.txt",9u);
        std::memset(mem(kData_NamedTables),0,8u*0x28u);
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
        put32(kData_NamedTables+4u,table);
        put32(kData_NamedTables+8u,table+0x100u);
        put32(kData_NamedTables+12u,table+0x200u);
        put32(kData_NamedTables+0x24u,1u);
        put32(table+4u,1u);
        put32(table+0x100u,path);
        put32(table+0x108u,sizeof(text)-1u);
        std::memcpy(mem(table+0x200u),text,sizeof(text)-1u);
        *mem(table+0x200u+sizeof(text)-1u)='X';
        invoke<&Game_LoadRollText_C04198>(env,guest,kAddr_Game_LoadRollText_C04198,
                                           gptr<void>(obj),gptr<const char>(path));
        const uint32_t first=get32(obj+4u);
        GA2T_CHECK(first>=block && first+32u<=block+size && get32(obj+8u)==first+32u);
        if(first>=block && first<block+size-32u) {
            for(unsigned i=0;i<2;++i) {
                const uint32_t row=get32(first+16u*i+4u);
                GA2T_CHECK(get32(first+16u*i+8u)==row+0x2au);
                GA2T_CHECK(row>=block && row<block+size-0x2au &&
                           std::memcmp(mem(row),i?"CD":"AB",3u)==0 &&
                           *mem(row+0x24u)==i+1u && *mem(row+0x25u)==i);
            }
        }
        GA2T_CHECK(get32(kData_List_FreeLoads_t216)==1u && get32(kData_List_FreeLoads_t216+4u)==request);
        GA2T_CHECK(get32(kData_List_DoneLoads_t216)==0u && get32(request+4u)==0u);
        GA2T_CHECK(!guest || env.preserved());
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW310RollFile);
}
GA2_END_DISC_NS
