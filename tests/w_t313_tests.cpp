// Synthetic model queue, resource, palette and render initialization cases.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t209.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/data_addr.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/bits.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t self=0x00900000, sys=0x00901000, records=0x00902000, model=0x00903000,
            db=0x00904000, reader=0x00905000, data=0x00906000, section=0x00907000,
            keys=0x00908000, strings=0x00909000, bank=0x0090a000, fw=0x0090b000,
            clump=0x0090c000, motion=0x0090d000, alloc=0x00c00000, heapBlock=0x00d00000;
        constexpr uint32_t sysSlot[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
        constexpr uint32_t tableSlot[]={0x2ccb30,0x2e9080,0x2ce650,0x2f7130,0x2ea130};
        constexpr uint32_t pending[]={0x2ccb18,0x2e9068,0x2ce638,0x2f7118,0x2ea118};
        constexpr uint32_t limits[]={0x2ccf80,0x2e9500,0x2ceaa0,0x2f75b0,0x2ea5b0};
        constexpr uint32_t models[]={0x4e6598,0x504120,0x4e8218,0x5129a0,0x5055a0};
        constexpr uint32_t dbSlot[]={0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
        constexpr uint32_t sectSlot[]={0x2e5030,0x302700,0x2e6cd0,0x310e78,0x303b30};
        constexpr uint32_t bankSlot[]={0x2b694c,0x2d2e4c,0x2b844c,0x2e0ecc,0x2d3ecc};
        constexpr uint32_t palSection[]={0x2e5338,0x302a10,0x2e6fd8,0x311190,0x303e40};
        constexpr uint32_t pal[]={0x2cda50,0x2ea080,0x2cf570,0x2f8180,0x2eb130};
        constexpr uint32_t fwSlot[]={0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
        constexpr uint32_t clumps[]={0x8390d8,0x556c38,0x83ad68,0x5654d8,0x5580b8};
        constexpr uint32_t motions[]={0x839348,0x556f08,0x83afd8,0x5657a8,0x558388};
        constexpr uint32_t vectors[]={0x2e5bb0,0x3032b0,0x2e7850,0x311af0,0x304730};
        constexpr uint32_t sourceHeap[]={0x2b6420,0x2d2920,0x2b7f20,0x2e09a0,0x2d39a0};
        void setup313(Env &env)
        {
            env.prepare();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            std::memset(mem(self),0,0x20000);
        }
        void text313(uint32_t p,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)),s); }
        uint32_t hash313(const char *s)
        {
            uint32_t h=0;
            while(*s) h=h*0x25u+static_cast<uint8_t>(*s++);
            return h;
        }
        void index313(uint32_t name)
        {
            text313(name,"section313");
            put32(reader+4,1); put32(reader+0xc,data);
            put32(data,2); put32(data+8,section); put32(data+0xc,keys);
            put32(data+0x10,1); put32(data+0x14,12);
            put32(section,hash313("section313")); put32(section+4,name); put32(section+8,0);
            for(uint32_t i=0;i<12;++i) {
                const uint32_t k=keys+0x14*i, str=strings+0x40*i;
                put32(k+4,(i/4)*10+i%4); put32(k+0xc,str);
                text313(str,"255,128,0");
            }
        }
        void queues313(bool guest)
        {
            Env env; if(!env.ok) return; setup313(env);
            put32(sysSlot[GA2_DISC],sys);
            put32(pending[GA2_DISC],0); put32(pending[GA2_DISC]+4,0);
            auto run=[&](uint64_t target) {
                invoke<&Game_QueueModelPair_C01837>(env,guest,kAddr_Game_QueueModelPair_C01837,
                    gptr<void>(self),int32_t(0),target);
            };
            put32(tableSlot[GA2_DISC],0); put32(tableSlot[GA2_DISC]+4,0);
            run(0);
            // A pending entry with higher priority rejects the request before touching the model table.
            put32(tableSlot[GA2_DISC],1); put32(pending[GA2_DISC],model);
            put32(model+0x60,2); put32(limits[GA2_DISC]+8,2); put32(limits[GA2_DISC]+4,1);
            run(0); GA2T_CHECK(get32(pending[GA2_DISC])==model);
            put32(pending[GA2_DISC],0);
            // The second model uses a distinct priority table. The first table
            // deliberately points the other way for the same two indices.
            put32(tableSlot[GA2_DISC],0); put32(tableSlot[GA2_DISC]+4,1);
            put32(pending[GA2_DISC]+4,model);
            put32(limits[GA2_DISC]+8,1); put32(limits[GA2_DISC]+4,2);
            put32(limits[GA2_DISC]+0x20,3); put32(limits[GA2_DISC]+0x1c,2);
            run(0);
            GA2T_CHECK(get32(pending[GA2_DISC]+4)==model && get32(pending[GA2_DISC])==0);
            put32(pending[GA2_DISC]+4,0);
            put32(tableSlot[GA2_DISC],1); put32(tableSlot[GA2_DISC]+4,0);
            put32(models[GA2_DISC],records);
            put32(records+0x10+4,records+0x100); put32(records+0x10+8,records+0x138);
            put32(records+0x100+0xc,floatBitsOf(1.f));
            // Distance 5 exceeds the limit: no allocation or queue operation.
            put32(self+0x90,floatBitsOf(3.f)); put32(self+0x94,floatBitsOf(4.f));
            run(model+0x200);
            GA2T_CHECK(get32(pending[GA2_DISC])==0);
            // A null target bypasses the limit and creates a task from an empty group.
            ::t36test::seedHeap(sourceHeap[GA2_DISC],heapBlock,0x40000);
            put32(records+0x10+8,records+0x100);
            put32(self+0x60,0x1234); put32(self+0x78,0x5678);
            run(0);
            const uint32_t task=get32(pending[GA2_DISC]);
            GA2T_CHECK(task!=0);
            if(task) GA2T_CHECK(get32(task+0x60)==1);
            GA2T_CHECK(get32(self+0x130)==0x1234 && get32(self+0x128)==0x5678);
            GA2T_CHECK(env.preserved());
        }
        void reset313(bool guest)
        {
            Env env; if(!env.ok) return; setup313(env);
            invoke<&Game_ResetModelPair_C01846>(env,guest,kAddr_Game_ResetModelPair_C01846,gptr<void>(self));
            for(uint32_t row=0;row<4;++row)
                for(uint32_t col=0;col<4;++col)
                    GA2T_CHECK(get32(self+0xd0+row*16+col*4)==floatBitsOf(row==col?1.f:0.f));
            GA2T_CHECK(get32(pending[GA2_DISC])==0 && get32(pending[GA2_DISC]+4)==0);
        }
        void resources313(bool guest)
        {
            Env env; if(!env.ok) return; setup313(env);
            put32(dbSlot[GA2_DISC],db); put32(db+0x150,reader); put32(bankSlot[GA2_DISC],bank);
            index313(sectSlot[GA2_DISC]);
            put32(self+0x228,0xfeed);
            auto run=[&](int64_t id) { invoke<&Game_RequestAdvResource_C03545>(env,guest,
                kAddr_Game_RequestAdvResource_C03545,gptr<void>(self),id); };
            run(99); GA2T_CHECK(get32(self+0x228)==0xfeed);
            run(3); GA2T_CHECK(get32(self+0x228)==3 && !(get32(reader+4)&2));
#if GA2_DISC_IS(EIGOU_1)
            run(-1); GA2T_CHECK(get32(self+0x228)==3);
#endif
            t44idx::setupLibc();
            index313(palSection[GA2_DISC]);
            invoke<&Game_LoadPaletteTriples_C03684>(env,guest,kAddr_Game_LoadPaletteTriples_C03684,gptr<void>(reader));
            const float scale=::ga2::floatFromBits(0x3b808080u);
            for(uint32_t block=0;block<3;++block) for(uint32_t pair=0;pair<2;++pair)
                for(uint32_t side=0;side<2;++side) {
                    const uint32_t p=pal[GA2_DISC]+block*0x40+pair*0x20+side*0x10;
                    GA2T_CHECK(get32(p)==floatBitsOf(255.f*scale));
                    GA2T_CHECK(get32(p+4)==floatBitsOf(128.f*scale) && get32(p+8)==0);
                }
            GA2T_CHECK(!(get32(reader+4)&2) && env.preserved());
        }
        void render313(bool guest)
        {
            Env env; if(!env.ok) return; setup313(env);
            ::t36test::seedHeap(sourceHeap[GA2_DISC],heapBlock,0x40000);
            put32(fwSlot[GA2_DISC],fw); put32(fw+0x30,stubAddress(0));
            put32(self+0x48,model); put32(self+0x50,0);
            put32(motion+0x10,0x5f544d41); put32(motion+0x14,1);
            for(uint32_t i=0;i<12;++i) {
                put32(clumps[GA2_DISC]+4*i,clump);
                put32(motions[GA2_DISC]+4*i,motion);
                stubs().results[0].push_back(alloc+0x100*(2*i));
                stubs().results[0].push_back(alloc+0x100*(2*i+1));
            }
            put32(kData_Word_ClumpExtra_t172,0); put32(kData_PlugInTable_7fb788-4,0);
            invoke<&Game_InitRamblingRender_C03912>(env,guest,kAddr_Game_InitRamblingRender_C03912,
                gptr<void>(self),uint32_t(17),uint32_t(29));
            GA2T_CHECK(get32(self+0x40)==17 && get32(self+0x44)==29);
            GA2T_CHECK(get32(self+0x124)==0 && get32(self+0x12c)==0xffffffffu);
            GA2T_CHECK(get32(self+0x50)==0 && get32(self+0x54)==0xffffffffu);
            for(uint32_t i=0;i<12;++i) {
                const uint32_t a=get32(self+0x88+4*i);
                GA2T_CHECK(a==alloc+0x100*(2*i+1));
                GA2T_CHECK(get32(a+0x1c)==motion);
                GA2T_CHECK(get32(self+0xe8+4*i)==0xffffffffu);
            }
            GA2T_CHECK(stubs().served[0]==24 && env.preserved());
        }
    }
    int runW313Functions()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest : {false,true}) {
            queues313(guest); reset313(guest); resources313(guest); render313(guest);
        }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW313Functions);
}
GA2_END_DISC_NS
