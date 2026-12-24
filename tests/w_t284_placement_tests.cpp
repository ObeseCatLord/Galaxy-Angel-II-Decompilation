#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t196.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace t181test;
constexpr uint32_t self=0x00900000u, owner=0x00910000u, model=0x00920000u;
constexpr uint32_t aux=0x00930000u, root=0x00940000u, rect=0x00950000u;
void putFloat(uint32_t p,float v) { ::ga2::store<float>(p,v); }
float readFloat(uint32_t p) { return ::ga2::load<float>(p); }
}
int runW284Placement()
{
    using namespace t181test;
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return ::ga2test::counters().failures-before;
    for(bool guest : {false,true})
    {
        // The initial blend copies all four rows even when the step returns early.
        for(float dt : {0.0f,0.25f})
        {
            clearArena(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
            put32(self+0x50u,model); put32(self+0xb0u,1u);
            putFloat(self+0xacu,0.25f);
            for(unsigned i=0;i<16;++i) put32(model+0x70u+4u*i,0x3f000000u+i);
            invoke<&Game_StepPlacedModel_C03041>(env,guest,kAddr_Game_StepPlacedModel_C03041,dt,gptr<void>(self));
            for(unsigned i=0;i<16;++i) GA2T_CHECK(get32(self+0x60u+4u*i)==0x3f000000u+i);
            GA2T_CHECK(readFloat(self+0xacu)==0.25f+dt);
            GA2T_CHECK(!guest || env.preserved());
        }
        for(float val : {0.0f,0.5f,1.0f})
        {
            clearArena(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
#if GA2_FAMILY_IS(A)
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t value=0x2cd4d4u, flag=0x2cd4d0u, count=0x2cd4e4u;
#else
            constexpr uint32_t value=0x2ceff4u, flag=0x2ceff0u, count=0x2cf004u;
#endif
            put32(self+0x13cu,owner); put32(owner+0x2fcu,aux);
            put32(flag,1u);
#else
#if GA2_DISC_IS(EIGOU_1)
            constexpr uint32_t value=0x2f7a5cu, count=0x2f7a64u, context=0x360u;
#elif GA2_DISC_IS(MUGEN_1)
            constexpr uint32_t value=0x2e99acu, count=0x2e99b4u, context=0x340u;
#else
            constexpr uint32_t value=0x2eaa5cu, count=0x2eaa64u, context=0x340u;
#endif
            put32(self+0x10cu,owner); put32(owner+context,aux);
            put32(owner+(GA2_DISC_IS(EIGOU_1)?0xc60u:0xb60u),2u);
#endif
            putFloat(value,val); put32(count,0u);
            invoke<&Game_DrawProjectedRectangles_C02675>(env,guest,kAddr_Game_DrawProjectedRectangles_C02675,
                uint64_t{0},uint64_t{0},uint64_t{0},gptr<void>(rect),gptr<void>(self));
            if(val!=0.0f) GA2T_CHECK(get32(count)==0u);
#if GA2_FAMILY_IS(A)
            GA2T_CHECK(get32(flag)==0u);
#else
            GA2T_CHECK((get32(owner+(GA2_DISC_IS(EIGOU_1)?0xc60u:0xb60u))&2u)==0u);
#endif
            GA2T_CHECK(!guest || env.preserved());
        }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        for(unsigned mode : {0u,2u,3u,4u})
        {
            clearArena(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
#if GA2_DISC_IS(ZETTAI)
            constexpr uint32_t modeWord=0x7eb554u;
#else
            constexpr uint32_t modeWord=0x7ed1e4u;
#endif
            const uint32_t effect=aux+0x100u, anim=aux+0x200u, table=aux+0x300u;
            put32(kData_Ptr_GameSystem_t196,aux);
            put32(self+0x64u,effect); put32(self+0x68u,owner);
            put32(self+0xb0u,1u); put32(self+0xb8u,0u);
            put32(effect+4u,anim); put32(anim,1u);
            put32(owner+0x984u,model); put32(owner+0x2fcu,root); put32(owner+0x364u,1u);
            put32(model+0x44u,table); put32(model+0x24u,table+0x20u);
            put32(table,table+0x40u);
            for(unsigned i=0;i<4;++i) putFloat(root+0x180u+4u*i,10.0f+float(i));
            // Identity basis and a translated point for the return path.
            for(unsigned i=0;i<4;++i) putFloat(owner+0x710u+0x14u*i,1.0f);
            for(unsigned i=0;i<3;++i) putFloat(owner+0x180u+4u*i,10.0f+float(i));
            for(unsigned i=0;i<4;++i) putFloat(self+0x70u+4u*i,1.0f+float(i));
            if(mode==0u)
            {
                putFloat(self+0xbcu,1.57079625f);
                putFloat(self+0xc0u,2.0f);
            }
            put32(modeWord,mode);
            invoke<&Game_UpdatePlacedShot_C06934>(env,guest,kAddr_Game_UpdatePlacedShot_C06934,0.25f,gptr<void>(self));
            if(mode==0u)
            {
                const float x=readFloat(model+0xc0u);
                GA2T_CHECK(x>12.999f && x<13.001f);
                GA2T_CHECK(readFloat(model+0xc4u)==13.0f);
                for(unsigned i=0;i<4;++i) GA2T_CHECK(get32(effect+0x40u+i*4u)==get32(model+0xc0u+i*4u));
                GA2T_CHECK(get32(self+0xa0u)==0u);
            }
            if(mode==2u) for(unsigned i=0;i<4;++i) GA2T_CHECK(readFloat(model+0xc0u+4u*i)==10.0f+float(i));
            if(mode==3u) for(unsigned i=0;i<3;++i) GA2T_CHECK(readFloat(model+0xc0u+4u*i)==11.0f+2.0f*float(i));
            if(mode==4u) GA2T_CHECK(get32(model+0xc0u)==0u);
            GA2T_CHECK(get32(modeWord)==(mode==3u?0u:mode));
            GA2T_CHECK(!guest || env.preserved());
        }
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW284Placement);
}
GA2_END_DISC_NS
