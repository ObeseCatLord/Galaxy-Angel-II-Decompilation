// Synthetic constructor and event command fixtures for t331.
#include "ga2gen.h"
#include "w_t115_support.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_wave_t195.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
    using namespace ::t115test;
    using ::ga2::gptr;
    namespace
    {
        constexpr uint32_t self=0x900000u, args=0x902000u, fw=0x904000u, child=0x905000u,
            entries=0x906000u, obj=0x907000u, vt=0x908000u, table=0x910000u,
            slots=0x912000u, gens=0x913000u, event=0x914000u, node=0x918000u;
        constexpr uint32_t fwSlot[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
        constexpr uint32_t tableSlot[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
        constexpr uint32_t eventSlot[]={0x2d4814u,0x2f0e68u,0x2d6314u,0x2feff8u,0x2f1f28u};
        constexpr uint32_t heapSlot[]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t base=0xecu, flagOff=0x114u, limit=200u;
#else
        constexpr uint32_t base=0xc8u, flagOff=0xf0u, limit=100u;
#endif
        void setup(Env &e)
        {
            clearArena();
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            e.prepare();
            e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
            std::memset(mem(self),0,0xa000u);
            std::memset(mem(table),0,0x10000u);
            put32(fwSlot[GA2_DISC],fw);
            put32(fw+0x24u,child);
            put32(child+0x48u,entries);
            put32(child+0x4cu,1u);
            put32(entries+0x28u,0u);
        }
        void parameters(bool guest)
        {
            Env e; if(!e.ok) return;
            setup(e);
            auto run=[&](uint64_t flag,int64_t count) {
                e.prepare();
                return invoke<&Game_EventModeSetParameters_C03829>(e,guest,kAddr_Game_EventModeSetParameters_C03829,
                    gptr<void>(self),uint64_t(0),flag,count,gptr<void>(args));
            };
            for(uint32_t i=0;i<8;++i) put32(args+4*i,0x100u+i);
            put32(args+4,static_cast<uint32_t>(-17)); put32(args+8,23);
            put32(self+base,0xdeadbeefu);
            GA2T_CHECK(run(2,3)==4 && get32(self+base)==0xdeadbeefu);
            GA2T_CHECK(run(2,9)==4 && get32(self+base)==0xdeadbeefu);
            GA2T_CHECK(run(2,4)==0);
            GA2T_CHECK(get32(self+base)==0x100u);
            GA2T_CHECK(get32(self+base+4)==0xc1880000u && get32(self+base+8)==0x41b80000u);
            GA2T_CHECK(get32(self+base+12)==0x103u && get32(self+base+16)==0xffffffffu);
            GA2T_CHECK(get32(self+base+20)==0xffffffffu && get32(self+base+24)==100u && get32(self+base+28)==1u);
            GA2T_CHECK(run(2,5)==0 && get32(self+base+16)==0xffffffffu);
            GA2T_CHECK(run(2,6)==0 && get32(self+base+16)==0x104u && get32(self+base+20)==0x105u);
            // The range check narrows count to a word; the later comparisons use the whole register.
            put32(args+24,12); put32(args+28,0);
            GA2T_CHECK(run(2,0x100000004ll)==0 && get32(self+base+24)==12 && get32(self+base+28)==0);
            GA2T_CHECK(run(2,-0xfffffffcLL)==0 && get32(self+base+24)==100 && get32(self+base+28)==1);
            put32(args+24,static_cast<uint32_t>(-2)); put32(args+28,0);
            GA2T_CHECK(run(2,8)==0);
            GA2T_CHECK(get32(self+base+16)==0x104u && get32(self+base+20)==0x105u);
            GA2T_CHECK(get32(self+base+24)==0 && get32(self+base+28)==0);
            put32(args+24,limit+1u); put32(args+28,3);
            GA2T_CHECK(run(2,7)==0 && get32(self+base+24)==limit && get32(self+base+28)==1);
            put32(args+24,150);
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(run(2,8)==0 && get32(self+base+24)==150);
#else
            GA2T_CHECK(run(2,8)==0 && get32(self+base+24)==100);
#endif
            put32(args+24,37);
            GA2T_CHECK(run(2,8)==0 && get32(self+base+24)==37 && get32(self+base+28)==1);
            // A non-2 flag asks the event dispatcher first; a successful child prevents the writes.
            put32(self+flagOff,1); put32(entries+0x28u,0x12345678u);
            put32(child,obj); put32(obj,vt); put16(vt+0x10u,0); put32(vt+0x14u,stubAddress(0));
            put32(child+0x4cu,1);
            stubs().results[0]={1};
            put32(self+base,0xabcdef01u);
            GA2T_CHECK(run(0,4)==2 && get32(self+base)==0xabcdef01u);
            GA2T_CHECK(stubs().served[0]==1);
            GA2T_CHECK(stubs().seen.size()==1);
            if (!stubs().seen.empty())
                GA2T_CHECK(stubs().seen[0].a0==obj && stubs().seen[0].a1==0x12345678u);
            GA2T_CHECK(e.preserved());
        }
        void rate(bool guest)
        {
            Env e; if(!e.ok) return;
            setup(e);
            auto run=[&](uint64_t selector) {
                e.prepare();
                return invoke<&Game_EventModeSetRateCommand_C03831>(e,guest,kAddr_Game_EventModeSetRateCommand_C03831,
                    gptr<void>(self),uint64_t(0),uint64_t(0),selector,gptr<int32_t>(args));
            };
            GA2T_CHECK(run(0)==4 && run(0x100000001ull)==4);
            put32(tableSlot[GA2_DISC],table); put32(eventSlot[GA2_DISC],event);
            put32(table+4,slots); put32(table+8,slots+4); put32(table+0x14,gens);
            put32(slots,node); put32(gens,1); put32(event+0x28u,0x10000u);
            for(uint32_t i=0;i<4;++i) put32(node+0x50+0xa0*i,obj+0x2000*i);
            put32(args,1500);
            GA2T_CHECK(run(1)==0);
            for(uint32_t i=0;i<4;++i) {
                const uint32_t p=obj+0x2000*i;
                GA2T_CHECK(get32(p+0x1c1c)==0x3fc00000u && get32(p+0x1c20)==0x3fc00000u && get32(p+0x1c04)==2);
            }
            put32(args,static_cast<uint32_t>(-1));
            GA2T_CHECK(run(1)==0);
            for(uint32_t i=0;i<4;++i) {
                const uint32_t p=obj+0x2000*i;
                GA2T_CHECK(get32(p+0x1c08)==0 && get32(p+0x1c0c)==0);
            }
            // Successful dispatch is returned by the tail call after the rate writes.
            put32(self+flagOff,1); put32(entries+0x28u,0x12345678u);
            put32(child,obj+0x10000u); put32(obj+0x10000u,vt);
            put16(vt+0x10u,0); put32(vt+0x14u,stubAddress(0));
            put32(child+0x4cu,1);
            stubs().results[0]={1};
            put32(args,500);
            GA2T_CHECK(run(1)==2 && get32(self+flagOff)==0 && get32(self+flagOff+4)==1);
            GA2T_CHECK(stubs().served[0]==1);
            GA2T_CHECK(stubs().seen.size()==1);
            if (!stubs().seen.empty())
                GA2T_CHECK(stubs().seen[0].a0==obj+0x10000u && stubs().seen[0].a1==0x12345678u);
            GA2T_CHECK(get32(obj+0x1c1c)==0x3f000000u);
            GA2T_CHECK(e.preserved());
        }
        void constructor(bool guest)
        {
            Env e; if(!e.ok) return;
            setup(e);
            seedHeap(heapSlot[GA2_DISC],0xb00000u,0x40000u);
            // CUnit on eigou-1 draws one random word from the global generator.
            put32(kData_AxlBss+0x1da0u,4u);
            put32(kData_AxlBss+0x1da0u+24u,0x12345678u);
#if GA2_DISC_IS(EIGOU_1)
            put32(kData_Table_UnitWords_t195,0x77770001u);
            put32(kData_Table_UnitWords_t195+4u,0x77770002u);
#endif
            std::memset(mem(self),0,0x1000u);
            invoke<&CUnitFriend_CUnitFriend>(e,guest,kAddr_CUnitFriend_CUnitFriend,gptr<void>(self));
            constexpr uint32_t v8[]={0x2d56c0u,0x2f1e58u,0x2d7208u,0x300078u,0x2f2f18u};
            constexpr uint32_t v24[]={0x2d5718u,0x2f1ed0u,0x2d7260u,0x300100u,0x2f2f90u};
            constexpr uint32_t v2c[]={0x2d5700u,0x2f1eb8u,0x2d7248u,0x3000e8u,0x2f2f78u};
            GA2T_CHECK(get32(self+8)==v8[GA2_DISC]);
            GA2T_CHECK(get32(self+0x24)==v24[GA2_DISC] && get32(self+0x2c)==v2c[GA2_DISC]);
#if GA2_DISC_IS(EIGOU_1)
            GA2T_CHECK(get32(self+0xb50)==0 && get32(self+0xb54)==0 && get32(self+0xb58)==0);
            GA2T_CHECK(get32(self+0x94c)==0x12345678u%10u);
            GA2T_CHECK(get32(self+0x958)==0x77770001u && get32(self+0x95c)==0x77770001u);
#endif
#if GA2_FAMILY_IS(B) || GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t block=GA2_DISC_IS(EIGOU_1)?0xb24u:0xa1cu;
            GA2T_CHECK(get32(self+block)!=0 && get32(self+block+4)!=0);
            GA2T_CHECK(get32(self+block)!=get32(self+block+4));
#endif
            GA2T_CHECK(e.preserved());
        }
    }
    int runW331Functions()
    {
        const int before=::ga2test::counters().failures;
        for(bool guest:{false,true}) { parameters(guest); rate(guest); constructor(guest); }
        return ::ga2test::counters().failures-before;
    }
    GA2T_REGISTER(runW331Functions);
}
GA2_END_DISC_NS
