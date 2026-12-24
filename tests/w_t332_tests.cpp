// t332: fixed string keyed resources and the empty common tail jump.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t157_support.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t9.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace t181test;
    using ::ga2::gptr;
    constexpr uint32_t self=0x940000u, head=0x943000u, node=0x944000u, path=0x947000u;
    constexpr uint32_t arg[]={0x2e92f8u,0x306a98u,0x2eaf98u,0x315308u,0x307f28u};

    void resource332(bool guest,unsigned kind,unsigned mode)
    {
        Env env;
        if(!env.ok) return;
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        seedDefaultHeap();
        // The loaders require a file, including on a cache hit for AXO and index objects.
        // A synthetic named entry keeps the entire load in guest RAM.
        constexpr uint32_t namedHeader=0x908000u, namedEntry=0x909000u, fileData=0x90a000u;
        constexpr uint32_t record=0x90b000u, frameworkObject=0x90c000u;
        constexpr uint32_t framework[]{0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
        constexpr uint32_t ms[]{0x2b64d8u,0x2d29d8u,0x2b7fd8u,0x2e0a58u,0x2d3a58u};
        std::memset(mem(self),0,0x100u);
        std::memset(mem(head),0,0x100u);
        std::memset(mem(node),0,0x100u);
        std::memset(mem(kData_NamedTables),0,8u*0x28u);
        std::memset(mem(namedHeader),0,0x3000u);
        t157test::seedStdio();
        put32(kData_PathTableBase,0);
        put32(kData_FcacheEnabled_4e90e8,0);
        put32(ms[GA2_DISC],0);
        put32(kData_Word_TextFd_t205,0xffffffffu);
        put32(kData_Hook_PathLoad_t216,0);
        put32(kData_Ptr_FileStream_t237,0);
        put32(kData_GlobalObjectPtr,0);
        put32(kData_Flag1CC,0xffffffffu);
        put32(kData_Flag1D0,0xffffffffu);
        put32(kData_List_FreeLoads_t216,1);
        put32(kData_List_FreeLoads_t216+4,record);
        put32(kData_List_FreeLoads_t216+8,record);
        put32(kData_List_DoneLoads_t216,0);
        put32(framework[GA2_DISC],frameworkObject);
        const char *filename=kind==2u?"index":"model";
        std::strcpy(reinterpret_cast<char *>(mem(path)),filename);
        std::strcpy(reinterpret_cast<char *>(mem(namedEntry+0x100u)),filename);
        put32(kData_NamedTables+4u,namedHeader);
        put32(kData_NamedTables+8u,namedEntry);
        put32(kData_NamedTables+12u,fileData);
        put32(kData_NamedTables+0x24u,1);
        put32(namedHeader+4u,1);
        put32(namedEntry,namedEntry+0x100u);
        put32(namedEntry+8u,0x20u);
        if(kind==2u)
            std::memcpy(mem(fileData),"[section]\nkey=value\n",20u);
        else {
            // END chunk: no textures. Collision loading also reads the next chunk header.
            put32(fileData,0x20444e45u);
            put32(fileData+4u,0x10u);
            put32(fileData+0x14u,0x50u);
        }
        put32(self+8u,head);
        put32(head+4u,mode?node:0u);
        put32(head+8u,mode?node:head);
        put32(head+0xcu,mode?node:head);
        if(mode)
        {
            put32(self+0xcu,1);
            put32(node,1); // black root
            put32(node+4u,head);
            std::strcpy(reinterpret_cast<char *>(mem(node+0x10u)),mode==1u?filename:"zzzz");
            *mem(node+0x51u)=static_cast<uint8_t>(std::strlen(reinterpret_cast<const char *>(mem(node+0x10u))));
            put32(node+0x58u,0x123456u);
        }
        env.prepare();
        uint32_t obj=0u;
        if(kind==0u)
            obj=static_cast<uint32_t>(invoke<&Game_GetModelColByKey_C06369>(env,guest,kAddr_Game_GetModelColByKey_C06369,gptr<void>(self),gptr<const char>(path)));
        else if(kind==1u)
            obj=static_cast<uint32_t>(invoke<&Common_LoadAxoByKey_C06164>(env,guest,kAddr_Common_LoadAxoByKey_C06164,gptr<void>(self),gptr<const char>(path)));
        else
            obj=static_cast<uint32_t>(invoke<&Game_LoadIdxReadByKey_C06335>(env,guest,kAddr_Game_LoadIdxReadByKey_C06335,gptr<void>(self),gptr<const char>(path)));
        if(kind==0u && mode==1u)
            GA2T_CHECK(obj==0x123456u);
        else
            GA2T_CHECK(obj!=0u && obj!=0x123456u);
        const uint32_t found=get32(head+8u);
        if(mode==1u)
        {
            GA2T_CHECK(found==node);
            GA2T_CHECK(get32(node+0x58u)==obj);
        }
        else
        {
            GA2T_CHECK(found!=head && found!=0u && found!=node);
            if(found!=head && found!=0u && found!=node)
            {
                GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(found+0x10u)),filename)==0);
                GA2T_CHECK(get32(found+0x58u)==obj);
            }
            if(mode==2u) GA2T_CHECK(get32(node+0x58u)==0x123456u);
        }
        GA2T_CHECK(env.preserved());
    }
}
int runW332()
{
    const int before=::ga2test::counters().failures;
    for(unsigned entry=0;entry<2u;++entry)
    {
        {
            Env env;
            if(env.ok)
            {
#ifdef runNative
                ::origcheck::readOnlyData();
#endif
                env.prepare();
                invoke<&Common_C04477>(env,entry!=0u,kAddr_Common_C04477);
                GA2T_CHECK(get(env.ctx,7u)==arg[GA2_DISC]);
                GA2T_CHECK(env.preserved());
            }
        }
        for(unsigned kind=0;kind<3u;++kind)
            for(unsigned mode=0;mode<3u;++mode)
                resource332(entry!=0u,kind,mode);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW332);
}
GA2_END_DISC_NS
