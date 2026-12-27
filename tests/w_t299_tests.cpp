// t299: synthetic file, bank and pad history cases.
#include "ga2gen.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_wave_t188.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t216.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    namespace
    {
        using namespace ::t115test;
        using ::ga2::gptr;
        constexpr uint32_t obj=0x00900000, name=0x00901000, table=0x00902000,
                           record=0x00903000, dma=0x00650000, block=0x00b00000;
        constexpr uint32_t heaps[]={0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
        constexpr uint32_t banks[]={0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
        constexpr uint32_t states[]={0x7e93b8,0x506ef8,0x7eb038,0x515778,0x508378};
        constexpr uint32_t maps[]={0x2b6850,0x2d2d50,0x2b8350,0x2e0dd0,0x2d3dd0};
        void init299(Env &env)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            std::memset(mem(obj),0,0x10000);
        }
        void file299(bool guest)
        {
            Env env; if(!env.ok) return;
            init299(env);
            std::memcpy(mem(name),"dir/",5);
            auto run=[&] { return invoke<&C00515>(env,guest,kAddr_C00515,gptr<const char>(name)); };
            GA2T_CHECK(run()==0);
            std::memcpy(mem(name),"a.bin",6);
            std::memset(mem(kData_NamedTables),0,8*0x28);
            put32(kData_PathTableBase,0); put32(kData_GlobalObjectPtr,0);
            put32(kData_Flag1CC,0x80000000); put32(kData_Flag1D0,0x80000000);
            put32(kData_Hook_PathLoad_t216,0);
            put32(kData_List_FreeLoads_t216,1); put32(kData_List_FreeLoads_t216+4,record);
            put32(kData_List_FreeLoads_t216+8,record);
            put32(kData_List_DoneLoads_t216,0); put32(kData_Obj_FileQueue_t237,0);
            ::t36test::seedHeap(heaps[GA2_DISC],block,0x20000);
            put32(kData_NamedTables+4,table+0x100); put32(kData_NamedTables+8,table+0x200);
            put32(kData_NamedTables+0xc,table+0x300); put32(kData_NamedTables+0x24,1);
            put32(table+0x104,1); put32(table+0x200,name); put32(table+0x204,0);
            put32(table+0x208,4); put32(table+0x20c,0); put32(table+0x300,0x12345678);
            const uint32_t result=static_cast<uint32_t>(run());
            GA2T_CHECK(result!=0);
            if(result) GA2T_CHECK(get32(result)==0x12345678);
            GA2T_CHECK(get32(kData_List_DoneLoads_t216)==0 && get32(record+4)==6);
            GA2T_CHECK(get32(kData_List_FreeLoads_t216)==1 && get32(kData_List_FreeLoads_t216+4)==record);
        }
        void bank299(bool guest)
        {
            Env env; if(!env.ok) return;
            init299(env);
            ::t36test::seedHeap(heaps[GA2_DISC],block,0x20000);
            auto alloc=[&](uint32_t n) {
                return C00022(gptr<void>(heaps[GA2_DISC]),n,0x40,gptr<const char>(name),gptr<const char>(name),1).addr;
            };
            auto init=[&](uint64_t n) {
                (void)invoke<&C00786>(env,guest,kAddr_C00786,gptr<void>(obj),n);
            };
            init(0);
            GA2T_CHECK(get32(obj+4)==0 && get32(obj+8)==0 && get32(obj+12)==0);
            init(2);
            const uint32_t begin=get32(obj+4);
            GA2T_CHECK(begin && get32(obj+8)==begin+2*0x11c);
            if(begin) for(uint32_t i=0;i<2;++i)
            {
                const uint32_t p=begin+i*0x11c;
                GA2T_CHECK(get32(p)==0 && get32(p+4)==0 && get32(p+0x10)==0xffffffffu);
            }
            put32(obj+4,0); put32(obj+8,0); put32(obj+12,0);
            put32(banks[GA2_DISC],0);
            (void)invoke<&C00802>(env,guest,kAddr_C00802);
            GA2T_CHECK(get32(banks[GA2_DISC])==0);
            const uint32_t b=alloc(0x40);
            GA2T_CHECK(b!=0);
            if(b)
            {
                std::memset(mem(b),0,0x40);
                put32(banks[GA2_DISC],b);
                (void)invoke<&C00802>(env,guest,kAddr_C00802);
                GA2T_CHECK(get32(banks[GA2_DISC])==0);
            }
            const uint32_t payload=alloc(0x40);
            GA2T_CHECK(payload!=0);
            std::memset(mem(obj),0,0x40);
            put32(obj+0x14,payload);
            (void)invoke<&C00789>(env,guest,kAddr_C00789,gptr<void>(obj),uint64_t(0x100000000ull));
            GA2T_CHECK(get32(obj+0x14)==0);
            const uint32_t entry=alloc(0x40);
            GA2T_CHECK(entry!=0);
            if(entry) {
                std::memset(mem(entry),0,0x40);
                (void)invoke<&C00789>(env,guest,kAddr_C00789,gptr<void>(entry),uint64_t(1));
            }
        }
        void pad299(bool guest)
        {
            Env env; if(!env.ok) return;
            init299(env);
            const uint32_t g=states[GA2_DISC], m=maps[GA2_DISC];
            std::memset(mem(g-0xe8),0,0x160);
            std::memset(mem(m-8),0,0xa0);
            std::memset(mem(kData_SlotFlags_7fea00),0,0x1a0);
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(get32(m)==0xffffffffu && get32(m+4)==0xffffffffu);
            GA2T_CHECK(get32(g-0xe8)==0xffffffffu && get32(g-0xc8)==0xffffffffu);
            // A ready digital/analog packet on port zero; port one remains disconnected.
            for(uint32_t n=0x20;n<0x80;n+=4) put32(m+n,2);
            put32(m+0x88,1);
            const uint32_t port=kData_PadPorts_t188+0x10;
            put32(port-0x10,dma); put32(port-0xc,dma); put32(port,1);
            std::memset(mem(dma),0,0x100);
            *mem(dma+0x70)=2; put32(dma+0x60,8); *mem(dma)=0; *mem(dma+1)=0x70;
            *mem(dma+2)=0x12; *mem(dma+3)=0x34;
            for(uint32_t n=4;n<8;++n) *mem(dma+n)=0x80;
            put32(kData_SlotFlags_7fea00,1);
            put32(kData_SlotTableB_2cf9b0,7);
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(*mem(g-0xe8+1)==0x70 && *mem(g-0xe8+2)==0x12);
            GA2T_CHECK(get32(m+4)==0xffffffffu);
            // Repeated packet drives the stable history path with nonzero divisors.
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK((get32(m)&0xfff)==0x234);
            // A held Down from the auxiliary mask must reach both input maps.
            *mem(dma+2)=0xff; *mem(dma+3)=0xff;
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(get32(m)==0x00ffffffu);
            put32(m+8,0xffffbfffu);
            put32(g+4,1);
            put32(m+0x30,1); // Advance the first repeat phase after one extra tick.
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(get32(m)==0x00ffbfffu && get32(m+0x18)==get32(m));
            GA2T_CHECK(get32(g-0x30)==0);
            GA2T_CHECK(get32(g+4)==0);
            // The repeat period divides the elapsed count, not the button bits.
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(get32(g-0x68)==0x00ffbfffu && get32(g-0x30)==1);
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(get32(g-0x68)==0xffffffffu && get32(g-0x30)==2);
            GA2T_CHECK(get32(g-0x2c)==1);
            *mem(dma)=1;
            (void)invoke<&C00627>(env,guest,kAddr_C00627);
            GA2T_CHECK(get32(m)==0xffffffffu && *mem(g-0xe8+4)==0x80);
        }
    }
    int runW299()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) { file299(guest); bank299(guest); pad299(guest); }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW299);
}
GA2_END_DISC_NS
