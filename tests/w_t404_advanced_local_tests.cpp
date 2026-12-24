// C03193 gate and panel animation cases, with synthetic CG objects.
#include "ga2gen.h"
#include "w_t115_support.h"

#if !GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self404=0x900000, game404=0x910000, control404=0x920000;
constexpr uint32_t manager404=0x930000, flags404=0x940000, cg404=0x950000;
constexpr uint32_t gameSlots404[]{0,0x2e8fbc,0,0x2f7070,0x2ea06c};
constexpr uint32_t openSlots404[]{0,0x2e9f84,0,0x2f8074,0x2eb034};
constexpr uint32_t mode404=GA2_DISC_IS(EIGOU_1)?0x4f0:0x450;
constexpr uint32_t flag404=GA2_DISC_IS(EIGOU_1)?0x5e0:0x540;
void seedAdvanced404(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(gameSlots404[GA2_DISC],game404); put32(game404+mode404,3);
    put32(game404+flag404,flags404); put32(flags404+0x198,0x42);
    put32(self404+0x48,manager404); put32(self404+0x4c,control404);
    for(uint32_t i=0;i<9;++i) {
        put32(self404+0x50+4*i,cg404+0x100*i);
        put32(cg404+0x100*i+0x10,0x20000055);
    }
}
void invokeAdvanced404(Env &env,bool guest)
{
    env.prepare();
    invoke<&CSlgAdvanced_vfn_2>(env,guest,kAddr_CSlgAdvanced_vfn_2,gptr<void>(self404));
    GA2T_CHECK(!guest || env.preserved());
}
void gateAdvanced404(bool guest,uint32_t gate)
{
    Env env; if(!env.ok) return; seedAdvanced404(env);
    if(gate==0) put32(self404+0x48,0);
    if(gate==1) put32(self404+0x4c,0);
    if(gate==2) put32(game404+mode404,2);
    put32(self404+0x16a8,7); put32(self404+0x1694,0x12345678);
    invokeAdvanced404(env,guest);
    GA2T_CHECK(get32(self404+0x1694)==0x12345678);
    GA2T_CHECK(get32(self404+0x16a8)==(gate==2?0u:7u));
    GA2T_CHECK(get32(cg404+0x10)==(gate==2?0x55u:0x20000055u));
}
void closedAdvanced404(bool guest)
{
    Env env; if(!env.ok) return; seedAdvanced404(env);
    put32(self404+0x16a8,7); put32(openSlots404[GA2_DISC],0);
    invokeAdvanced404(env,guest);
    GA2T_CHECK(get32(self404+0x16a8)==7);
    // Visibility at +0x54 and +0x58 changes inside the row loop only.
    for(uint32_t i=0;i<9;++i) {
        const uint32_t expected=(i==1 || i==2)?0x20000055u:0x55u;
        GA2T_CHECK(get32(cg404+0x100*i+0x10)==expected);
    }
    GA2T_CHECK(get32(flags404+0x198)==0x42);
}
void hideRowsAdvanced404(bool guest)
{
    constexpr uint32_t unitBase=0xa00000, sprites=0xb00000;
    constexpr uint32_t listA=GA2_DISC_IS(EIGOU_1)?0x998:0x890;
    Env env; if(!env.ok) return; seedAdvanced404(env);
    put32(game404+mode404,2);
    for(uint32_t group:{0u,2u}) {
        const uint32_t row=group*0x4e0, unit=unitBase+group*0x10000;
        put32(self404+0x13f8+4*group,1);
        put32(self404+0x78+row,unit);
        for(uint32_t list=0;list<3;++list) put32(unit+listA+0x24*list+0x1c,0x81);
        put32(self404+0x7c+row,sprites+group*0x10000);
        put32(sprites+group*0x10000+0x10,0x20000001);
        for(uint32_t i=0;i<6;++i) {
            const uint32_t object=sprites+group*0x10000+0x100*(i+1);
            put32(self404+0x80+row+4*i,object);
            put32(object+0x10,0x20000001);
        }
    }
    invokeAdvanced404(env,guest);
    for(uint32_t i=0;i<9;++i) GA2T_CHECK(get32(cg404+0x100*i+0x10)==0x55);
    for(uint32_t group:{0u,2u}) {
        const uint32_t unit=unitBase+group*0x10000;
        for(uint32_t list=0;list<3;++list) GA2T_CHECK(get32(unit+listA+0x24*list+0x1c)==0x80);
        for(uint32_t i=0;i<7;++i) GA2T_CHECK(get32(sprites+group*0x10000+0x100*i+0x10)==1);
    }
}
void openingAdvanced404(bool guest)
{
    Env env; if(!env.ok) return; seedAdvanced404(env);
    put32(openSlots404[GA2_DISC],1);
    put32(self404+0x16ac,1); put32(self404+0x1694,static_cast<uint32_t>(-96));
    put32(self404+0x1698,33); put32(self404+0x168c,0xffffffffu); put32(self404+0x1690,0xffffffffu);
    invokeAdvanced404(env,guest);
    GA2T_CHECK(get32(self404+0x1694)==static_cast<uint32_t>(-63));
    GA2T_CHECK(get32(self404+0x1698)==33 && get32(self404+0x16ac)==1);
    GA2T_CHECK(get32(openSlots404[GA2_DISC])==1 && get32(flags404+0x198)==0x40);
    GA2T_CHECK(get32(cg404+0x100*1+0x10)==0x20000055); // +54
    GA2T_CHECK(get32(cg404+0x100*3+0x3c)==floatBitsOf(44.f)); // +5c
    GA2T_CHECK(get32(cg404+0x100*3+0x40)==floatBitsOf(48.f));
}
void navigationAdvanced404(bool guest)
{
    constexpr uint32_t keys=0x960000, child=0x970000, table=0x980000;
    constexpr uint32_t voice=0x990000, entry=0x9a0000;
    constexpr uint32_t voiceSlots[]{0,0x2d2e50,0,0x2e0ed0,0x2d3ed0};
    constexpr uint32_t keyTable=GA2_DISC_IS(EIGOU_1)?0xdac:0xbc0;
    Env env; if(!env.ok) return; seedAdvanced404(env);
    put32(openSlots404[GA2_DISC],1); put32(self404+0x16b0,1);
    put32(self404+0x1694,static_cast<uint32_t>(-24)); put32(self404+0x1698,24);
    put32(self404+0x168c,1); put32(self404+0x1690,0xffffffffu);
    put32(control404+0x48,keys); put32(control404+0x4c,1);
    put32(control404,child); vtableSlot(child,table,0x20,8,stubAddress(0));
    put32(game404+keyTable+4*4,1); put32(keys+4*4,0x12345678);
    stubs().results[0]={1};
    // All sound slots busy: the navigation sound has no allocator dependency.
    put32(voiceSlots[GA2_DISC],voice); put32(entry+8,1);
    for(uint32_t i=0;i<24;++i) put32(voice+8+4*i,entry);
    invokeAdvanced404(env,guest);
    GA2T_CHECK(get32(self404+0x1694)==0 && get32(self404+0x1698)==24);
    GA2T_CHECK(stubs().seen.size()==1);
    if(stubs().seen.size()==1) {
        GA2T_CHECK(stubs().seen[0].a0==child+8);
        GA2T_CHECK(stubs().seen[0].a1==0x12345678);
    }
}
void closeAdvanced404(bool guest)
{
    Env env; if(!env.ok) return; seedAdvanced404(env);
    put32(openSlots404[GA2_DISC],1);
    put32(self404+0x16ac,1); put32(self404+0x1694,static_cast<uint32_t>(-93));
    put32(self404+0x1698,static_cast<uint32_t>(-31));
    put32(flags404+0x198,0x40);
    invokeAdvanced404(env,guest);
    GA2T_CHECK(get32(self404+0x1694)==static_cast<uint32_t>(-124));
    GA2T_CHECK(get32(self404+0x1698)==0 && get32(self404+0x16ac)==0);
    GA2T_CHECK(get32(openSlots404[GA2_DISC])==0 && get32(flags404+0x198)==0x42);
}
}
int runW404AdvancedGates()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        for(uint32_t gate:{0u,1u,2u}) gateAdvanced404(guest,gate);
        closedAdvanced404(guest); hideRowsAdvanced404(guest); openingAdvanced404(guest); closeAdvanced404(guest);
        navigationAdvanced404(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW404AdvancedGates);
}
GA2_END_DISC_NS
#endif
