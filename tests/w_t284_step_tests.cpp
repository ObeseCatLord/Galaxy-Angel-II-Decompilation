// C03041: exercise the completed step with a real object chain and a virtual matrix provider.
#include "ga2gen.h"
#include "w_t181_support.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t175.h"
#include "ga2/data_addr_wave_t6.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t195.h"
#include "ga2/data_addr_wave_t208.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/bits.h"

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
using namespace t181test;
constexpr uint32_t self284=0x00900000u, owner284=0x00910000u, target284=0x00920000u;
constexpr uint32_t ownerNew284=0x00930000u, targetNew284=0x00940000u, source284=0x00950000u;
constexpr uint32_t sourceNew284=0x00951000u, matrix284=0x00960000u, receiver284=0x00961000u;
constexpr uint32_t table284=0x00962000u, game284=0x00c00000u, models284=0x00c08000u;
constexpr uint32_t desc284=0x00c09000u, motion284=0x00c0b000u, clump284=0x00c0d000u;
constexpr uint32_t frames284=0x00c0d100u, materials284=0x00c0d200u, atomics284=0x00c0d300u;
constexpr uint32_t state284=0x00c0d400u, objects284=0x00c10000u, atoms284=0x00c14000u;
constexpr uint32_t drawAt284=0x00c18000u, draw284=0x00c18100u, sentinel284=0x00c18200u, bank284=0x00c19000u;
#if GA2_DISC_IS(EIGOU_1)
constexpr uint32_t pos284=0x190u, valid284=0x3ecu, hp284=0x208u, cost284=0x21cu, recv284=0x764u;
constexpr uint32_t tableOff284=0x728u, pools284=0x734u, modelEntry284=0xccu;
constexpr uint32_t budget284=0x2f7fe0u, mode284=0x2f7fe4u, reset284=0x2f7ff0u, value284=0x2f8000u;
constexpr uint32_t bankGlobal284=0x2f75dcu;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t pos284=0x190u, valid284=0x3bcu, hp284=0x204u, cost284=0x210u, recv284=0x684u;
constexpr uint32_t tableOff284=0x664u, pools284=0x670u, modelEntry284=0xccu;
constexpr uint32_t budget284=0x2e9ef0u, mode284=0x2e9ef4u, reset284=0x2e9f00u, value284=0x2e9f10u;
constexpr uint32_t bankGlobal284=0x2e952cu;
#elif GA2_DISC_IS(EIGOU_2)
constexpr uint32_t pos284=0x190u, valid284=0x3bcu, hp284=0x204u, cost284=0x210u, recv284=0x684u;
constexpr uint32_t tableOff284=0x664u, pools284=0x670u, modelEntry284=0xccu;
constexpr uint32_t budget284=0x2eafa0u, mode284=0x2eafa4u, reset284=0x2eafb0u, value284=0x2eafc0u;
constexpr uint32_t bankGlobal284=0x2ea5dcu;
#elif GA2_DISC_IS(ZETTAI)
constexpr uint32_t pos284=0x180u, valid284=0x364u, hp284=0x1d0u, cost284=0x1dcu, recv284=0x624u;
constexpr uint32_t tableOff284=0x5b4u, pools284=0x5c0u, modelEntry284=0xe0u;
constexpr uint32_t budget284=0x2cd8f0u, mode284=0x2cd8f4u, reset284=0x2cd900u, value284=0x2cd910u;
#else
constexpr uint32_t pos284=0x180u, valid284=0x364u, hp284=0x1d0u, cost284=0x1dcu, recv284=0x624u;
constexpr uint32_t tableOff284=0x5b4u, pools284=0x5c0u, modelEntry284=0xe0u;
constexpr uint32_t budget284=0x2cf410u, mode284=0x2cf414u, reset284=0x2cf420u, value284=0x2cf430u;
#endif
void sf284(uint32_t addr,float f) { put32(addr,floatBitsOf(f)); }
float lf284(uint32_t addr) { return floatOf(get32(addr)); }

thread_local float direction284[4];
void matrixProvider284(unsigned, R5900Context *ctx)
{
    // The original has already loaded f20..f22 and the scaled direction when it calls this slot.
    GA2T_CHECK(floatBitsOf(ctx->f[20])==floatBitsOf(GA2_FAMILY_IS(A)?0.5f:0.0f));
    GA2T_CHECK(floatBitsOf(ctx->f[21])==floatBitsOf(GA2_FAMILY_IS(A)?0.0f:0.5f));
    const uint32_t target=get32(self284+0x4cu);
    const bool usable=target && get32(target+valid284) && static_cast<int32_t>(get32(target+hp284))>0;
    GA2T_CHECK(floatBitsOf(ctx->f[22])==floatBitsOf(usable?2.0f:300.0f));
    GA2T_CHECK(ctx->f[0]==(usable?10.0f:1500.0f));
    float vf4[4];
    _mm_storeu_ps(vf4,ctx->vu0_vf[4]);
    for(unsigned i=0;i<4u;++i)
        GA2T_CHECK(floatBitsOf(vf4[i])==get32(self284+0xd0u+4u*i));
    for(unsigned i=0;i<4u;++i) direction284[i]=vf4[i];
    // A callback may change the pointers. The code reloads all three after the call.
    put32(self284+0x48u,ownerNew284);
    put32(self284+0x4cu,targetNew284);
    put32(self284+0x50u,sourceNew284);
}
void seedStep284(Env &env, bool active)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    stubs().reset(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
    env.ctx.vu0_vf[0]=_mm_set_ps(1.0f,0.0f,0.0f,0.0f);
    seedNodePool(); seedDefaultHeap();
    put32(kData_Ptr_HandleTables_t105,0u);
    put32(kData_Word_NoSlotHandle_t175,0x0badc0deu);
    put32(kData_ObjCounter_t208,5u);
    put32(kData_ListOwner_t208,drawAt284); put32(drawAt284+4u,draw284); put32(drawAt284+0xcu,sentinel284);
    put32(draw284+0x2cu,sentinel284); put32(sentinel284,sentinel284); put32(sentinel284+4u,sentinel284);
    put32(kData_GamePtr_t208,game284);
    put32(game284+tableOff284,models284);
    for(uint32_t i=0;i<0x40u;++i) put32(models284+4u*i,desc284);
    put32(desc284+0xcu,clump284); put32(desc284+0x1cu,motion284);
    put32(motion284+0x10u,0x5f544d41u); put32(motion284+0x14u,1u);
    put32(kData_Word_2cf7a4,0x21u); put32(kData_Word_2cf78c,0x31u);
    put32(clump284+4u,frames284); put32(clump284+8u,1u); put32(clump284+0x10u,materials284);
    put32(clump284+0x18u,atomics284); put32(clump284+0x20u,state284); put32(frames284,1u);
    AxlFixedMemPool_Init(gptr<void>(game284+pools284),objects284,0x1000u,0x400u);
    AxlFixedMemPool_Init(gptr<void>(game284+pools284+0x18u),atoms284,0x2000u,0x800u);
#if !GA2_FAMILY_IS(A)
    put32(bankGlobal284,bank284); // empty voice bank, so the voice update does nothing
#endif
    put32(self284+0x48u,owner284); put32(self284+0x4cu,target284); put32(self284+0x50u,source284);
    put32(self284+0x58u,1u); // shot object already exists
    put32(self284+0xb0u,active?1u:0u); sf284(self284+0xacu,0.75f);
    put32(target284+valid284,1u); put32(target284+hp284,1u);
#if GA2_FAMILY_IS(A)
    put32(target284+0x168u,10u); sf284(target284+0x680u,2.0f);
#elif GA2_DISC_IS(EIGOU_1)
    put32(target284+0x16cu,0x14u); sf284(target284+0x7c0u,2.0f);
#else
    put32(target284+0x16cu,10u); sf284(target284+0x6e0u,2.0f);
#endif
    put32(owner284+cost284,1000u); put32(budget284,37u);
    put32(owner284+recv284,receiver284);
    vtableSlot(receiver284,table284,0x78u,-8,stubAddress(0));
    stubs().results[0]={matrix284}; stubs().effect=&matrixProvider284;
    // Matrix rows are deliberately distinct. The callback changes the source used for the final copy.
    for(unsigned i=0;i<16u;++i)
    {
        sf284(source284+0x70u+4u*i,(i%5u)==0u?1.0f:0.0f);
        sf284(sourceNew284+0xa0u+4u*i,46.0f+float(i));
    }
    const float rows[16]={2,0,0,0, 0,3,0,0, 4,5,6,0, 8,9,10,1};
    for(unsigned i=0;i<16u;++i) sf284(matrix284+4u*i,rows[i]);
    for(unsigned i=0;i<4u;++i)
    {
        sf284(ownerNew284+pos284+4u*i,0.0f);
        sf284(targetNew284+pos284+4u*i,i==0u?6.0f:0.0f);
    }
#if GA2_DISC_IS(EIGOU_1)
    // The adjacent vector is a decoy: this disc reads +0x190.
    sf284(targetNew284+0x180u,33.0f);
#endif
    put32(value284,floatBitsOf(3.5f)); put32(mode284,71u); put32(reset284,93u);
    put32(kData_RngState_7fd890,0u);
    put32(kData_RngState_7fd890+4u,0x20000000u);
    put32(kData_RngState_7fd890+8u,0x40000000u);
    put32(kData_RngState_7fd890+12u,0x60000000u);
}
}
int runW284Step()
{
    using namespace t181test;
    const int before=::ga2test::counters().failures;
    Env env;
    GA2T_CHECK(env.ok);
    if(!env.ok) return ::ga2test::counters().failures-before;
    // Name the function directly so origcheck redirects this call to the original as well.
    for(float elapsed : {0.5f,0.75f})
    {
        clearArena();
#ifdef runNative
        ::origcheck::readOnlyData();
#endif
        stubs().reset(); env.prepare(); ::ga2::g_env.ctx=&env.ctx;
        put32(self284+0x50u,source284); put32(self284+0xb0u,1u);
        sf284(self284+0xacu,elapsed); put32(self284+0xa0u,0x1234u);
        for(unsigned i=0;i<16u;++i) put32(source284+0x70u+4u*i,0x3f000000u+i);
        Game_StepPlacedModel_C03041(0.125f,gptr<void>(self284));
        GA2T_CHECK(lf284(self284+0xacu)==elapsed+0.125f);
        GA2T_CHECK(get32(self284+0xa0u)==0x1234u && stubs().seen.empty());
        for(unsigned i=0;i<16u;++i) GA2T_CHECK(get32(self284+0x60u+4u*i)==0x3f000000u+i);
        GA2T_CHECK(env.preserved());
    }
    for(unsigned scenario=0;scenario<5u;++scenario)
    {
        const bool active=scenario!=0u;
        seedStep284(env,active);
        if(scenario==2u) put32(self284+0x4cu,0u);
        if(scenario==3u) put32(target284+valid284,0u);
        if(scenario==4u) put32(target284+hp284,0xffffffffu);
        Game_StepPlacedModel_C03041(0.25f,gptr<void>(self284));
        GA2T_CHECK(env.preserved());
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0==receiver284-8u);
        GA2T_CHECK(get32(owner284+cost284)==963u);
        GA2T_CHECK(get32(self284+0xa0u)==2u && lf284(self284+0xacu)==0.0f);
        GA2T_CHECK(lf284(self284+0xa8u)==3.5f);
        GA2T_CHECK(get32(self284+0xb4u)==(active?93u:71u));
        // +E0 is the newly selected source row; +F0 is matrix row 2 * (6/3) + that row.
        for(unsigned i=0;i<4u;++i)
            GA2T_CHECK(lf284(self284+0xe0u+4u*i)==46.0f+float(i));
        const float expected[4]={54.0f,57.0f,60.0f,49.0f};
        float scaledRow[4];
        _mm_storeu_ps(scaledRow,env.ctx.vu0_vf[5]);
        GA2T_CHECK(scaledRow[0]==8.f && scaledRow[1]==10.f && scaledRow[2]==12.f && scaledRow[3]==0.f);
        for(unsigned i=0;i<4u;++i) GA2T_CHECK(lf284(self284+0xf0u+4u*i)==expected[i]);
        const float x=direction284[0], y=direction284[1], z=direction284[2];
        const float transformed[4]={2.0f*x+4.0f*z,3.0f*y+5.0f*z,6.0f*z,0.0f};
        for(unsigned i=0;i<4u;++i)
        {
            const float actual=lf284(self284+0xd0u+4u*i);
            GA2T_CHECK(lf284(self284+0x60u+4u*i)==(i==0u?1.0f:0.0f));
            const float error=actual-transformed[i];
            GA2T_CHECK(error>-0.001f && error<0.001f);
        }
        const float length=x*x+y*y+z*z;
        const float expectedLength=scenario<2u?100.0f:2250000.0f;
        GA2T_CHECK(length>expectedLength*0.9999f && length<expectedLength*1.0001f);
        GA2T_CHECK(active?x>=0.0f:x<=0.0f);
        GA2T_CHECK(lf284(matrix284+0x30u)==0.0f && lf284(matrix284+0x34u)==0.0f && lf284(matrix284+0x38u)==0.0f);
        // Prologue saves remain in their original slots even after nested calls.
        for(unsigned i=0;i<3u;++i)
            GA2T_CHECK(get32(kStack-0x30u+0x18u+8u*i)==0x3f000000u+20u+i);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW284Step);
}
GA2_END_DISC_NS
