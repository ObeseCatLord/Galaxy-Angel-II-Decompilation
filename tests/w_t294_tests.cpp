// Synthetic movie, bank and voice file cases for t294.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t200.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "w_t185_support.h"
#include "w_t194_support.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t obj=0x00900000, out=0x00901000, record=0x00902000, table=0x00903000,
                           names=0x00904000, heapBlock=0x00c00000, send=0x00908000, records=0x0090a000;
        constexpr uint32_t heaps[]={0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
        constexpr uint32_t pads[]={0x2b68d0,0x2d2dd0,0x2b83d0,0x2e0e50,0x2d3e50};
        constexpr uint32_t formats[]={0x2dbc08,0x2f8418,0x2dd788,0x306698,0x2f9518};
        constexpr uint32_t callbacks[]={0x12d708,0x12df80,0x12ddc8,0x12e0e0,0x12df80};
        void text294(uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); }
        void prep294(Env &env)
        {
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.prepare();
            env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            std::memset(mem(obj),0,0x10000);
        }
        void movie294(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep294(env);
            put32(pads[GA2_DISC],0); // no open pad slot
            auto p=gptr<void>(obj);
            invoke<&C00491>(env,guest,kAddr_C00491,p);
            invoke<&C00492>(env,guest,kAddr_C00492,p);
#if !GA2_FAMILY_IS(A)
            invoke<&C00489>(env,guest,kAddr_C00489,p,int64_t(1),3.f);
            invoke<&C00490>(env,guest,kAddr_C00490,p,int64_t(1),3.f);
#endif
            GA2T_CHECK(get32(obj+0xc)==0 && get32(obj+0x10)==0 && get32(obj+0x14)==0);
            put32(obj+8,1); put32(obj+4,0);
            put32(obj+0xc,42); put32(obj+0x10,0x12345678); put32(obj+0x14,0xabcdef);
#if !GA2_FAMILY_IS(A)
            invoke<&C00489>(env,guest,kAddr_C00489,p,int64_t(-1),2.5f);
            GA2T_CHECK(get32(obj+0xc)==0xffffffff && get32(obj+0x10)==floatBitsOf(2.5f));
            GA2T_CHECK(get32(obj+0x18)==0);
            invoke<&C00489>(env,guest,kAddr_C00489,p,int64_t(0x100000000ll),-2.f);
            GA2T_CHECK(get32(obj+0xc)==0 && get32(obj+0x18)==floatBitsOf(5.f));
            put32(obj+0x18,0);
            invoke<&C00490>(env,guest,kAddr_C00490,p,int64_t(0x100000001ll),4.f);
            GA2T_CHECK(get32(obj+0x14)==floatBitsOf(4.f) && get32(obj+0x18)==0);
            invoke<&C00490>(env,guest,kAddr_C00490,p,int64_t(1),-1.f);
            GA2T_CHECK(get32(obj+0x14)==floatBitsOf(-1.f) && get32(obj+0x18)==floatBitsOf(5.f));
#endif
            invoke<&C00491>(env,guest,kAddr_C00491,p);
            invoke<&C00492>(env,guest,kAddr_C00492,p);
            GA2T_CHECK(get32(obj+0xc)==0 && get32(obj+0x10)==0 && get32(obj+0x14)==0);
            GA2T_CHECK(env.preserved());
        }
        void bank294(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep294(env);
            auto run=[&](uint64_t async) { return invoke<&C00795>(env,guest,kAddr_C00795,gptr<void>(obj),async); };
            put32(obj,2);
            GA2T_CHECK(run(1)==0 && get32(obj)==2);
            put32(kData_Ptr_ScreamSend_t200,send);
            put32(kData_Ptr_ScreamRecords_t200,records);
            put32(kData_Word_ScreamIndex_t200,0);
            put32(kData_Word_ScreamFree_t200,0x800);
            put32(kData_Word_ScreamHold_t200,0);
            put32(kData_Word_ScreamPending_t200,0);
            put32(kData_Word_RpcPending_t159,0);
            put32(kData_Word_ScreamLoadPending_t190,0);
            put32(kData_Word_ScreamQuiet_t200,1);
            put32(send,3); // existing commands keep the callback in the queue
            put32(obj,3); put32(obj+4,0x12345678); put32(obj+0xc,9);
            GA2T_CHECK(run(0x100000000ull)==1);
            GA2T_CHECK(get32(obj)==4 && get32(obj+4)==0 && get32(obj+0xc)==0);
            GA2T_CHECK(get32(send)==4 && get32(kData_Word_ScreamFree_t200)==0x7f8);
            GA2T_CHECK(get32(records+0x30)==callbacks[GA2_DISC]);
            uint64_t user; std::memcpy(&user,mem(records+0x38),8);
            GA2T_CHECK(user==(0x1000000000000000ull|obj));
        }
        void file294(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep294(env);
            text294(names,"a.bin");
            put32(kData_NamedTables+4,0); // no named tables yet
            std::memset(mem(kData_NamedTables),0,8*0x28);
            put32(kData_PathTableBase,0);
            put32(kData_Word_TextFd_t205,0xffffffff);
            put32(kData_Hook_PathLoad_t216,0);
            put32(kData_List_FreeLoads_t216,1); put32(kData_List_FreeLoads_t216+4,record);
            put32(kData_List_FreeLoads_t216+8,record);
            put32(kData_List_DoneLoads_t216,0);
            put32(kData_Obj_FileQueue_t237,0);
            put32(kData_GlobalObjectPtr,0);
            put32(kData_Flag1CC,0x80000000);
            put32(kData_Flag1D0,0x80000000);
            put32(out,obj); put32(obj+4,0x1111); put32(obj+8,0x2222);
            auto run=[&] { invoke<&C00496>(env,guest,kAddr_C00496,gptr<gptr<void>>(out),gptr<const char>(names)); };
            text294(names,"dir/"); run();
            GA2T_CHECK(get32(obj+4)==0x1111 && get32(obj+8)==0x2222);
            text294(names,"a.bin");
            ::t36test::seedHeap(heaps[GA2_DISC],heapBlock,0x20000);
            put32(kData_NamedTables+4,table+0x100);
            put32(kData_NamedTables+8,table+0x200);
            put32(kData_NamedTables+0xc,table+0x300);
            put32(kData_NamedTables+0x24,1);
            put32(table+0x104,1); put32(table+0x200,names);
            put32(table+0x204,0); put32(table+0x208,4); put32(table+0x20c,0);
            put32(table+0x300,0x12345678);
            run();
            uint32_t dst=get32(obj+4);
            GA2T_CHECK(dst!=0 && dst==get32(obj+8));
            if(dst) GA2T_CHECK(get32(dst)==0x12345678);
            // The heap accounts for the requested bytes separately from alignment.
            constexpr uint32_t request=GA2_FAMILY_IS(A)?4u:64u;
            GA2T_CHECK(get32(heaps[GA2_DISC]+0x30u)==0x100u+request);
            // The synchronous step retires the queued record before returning.
            GA2T_CHECK(get32(kData_List_DoneLoads_t216)==0 && get32(record+4)==6);
            GA2T_CHECK(get32(kData_List_FreeLoads_t216)==1 && get32(kData_List_FreeLoads_t216+4)==record);
        }
        void voice294(bool guest)
        {
            Env env;
            if (!env.ok) return;
            prep294(env);
            t185test::seedStdout();
            auto run=[&](uint64_t deferred) {
                return invoke<&C00651>(env,guest,kAddr_C00651,gptr<void>(obj),uint64_t(names+0x20),
                                       uint64_t(names),deferred);
            };
            text294(names,"A"); text294(names+0x20,"B");
            text294(formats[GA2_DISC],"%s%s"); text294(formats[GA2_DISC]+0x18,"S%s%s");
            put32(obj+0xa4,1);
            GA2T_CHECK(run(1)==0 && get32(obj+0xa4)==1);
            put32(obj+0xa4,3);
            std::memset(mem(kData_NamedTables),0,8*0x28);
            text294(names+0x40,"AB"); text294(names+0x60,"SAB");
            text294(names+0x80,"resolvedA"); text294(names+0xa0,"resolvedS");
            put32(kData_PathTableBase,table); put32(kData_PathTableCount,2);
            put32(table+4,names+0x40); put32(table+8,names+0x80);
            put32(table+0xc,0x100); put32(table+0x10,12);
            put32(table+0x18+4,names+0x60); put32(table+0x18+8,names+0xa0);
            put32(table+0x18+0xc,0x200); put32(table+0x18+0x10,7);
            ::t36test::seedHeap(heaps[GA2_DISC],heapBlock,0x20000);
            const uint32_t pool=kData_Ptr_LoadPool_t216;
            std::memset(mem(pool),0,0x30);
            put32(pool+0x1c,record); put32(pool+0x20,record);
            put32(record,pool+0x1c); put32(record+4,pool+0x1c);
            put32(record+8,0x123); put32(pool+0x24,pool+0x24); put32(pool+0x28,pool+0x24);
            put32(pool+0x18,8); put32(kData_Word_LoadTag_t216,0x987);
            GA2T_CHECK(run(1)==1);
            GA2T_CHECK(get32(obj+0x9c)==get32(obj+4) && get32(obj+0xa0)==12 && get32(obj+0xa4)==1);
            GA2T_CHECK(get32(record+0x94)==0x100 && get32(record+0x98)==12);
            GA2T_CHECK(get32(record+0x11c)==0x200 && get32(record+0x120)==7);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(record+0x14)),"resolvedA")==0);
            GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(record+0x9c)),"resolvedS")==0);
        }
    }
    int runW294Functions()
    {
        int before=counters().failures;
        for(bool guest : {false,true}) {
            movie294(guest); bank294(guest); file294(guest); voice294(guest);
        }
        return counters().failures-before;
    }
    GA2T_REGISTER(runW294Functions);
}
GA2_END_DISC_NS
