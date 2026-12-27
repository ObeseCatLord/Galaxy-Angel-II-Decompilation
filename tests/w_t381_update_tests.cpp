// Synthetic full-entry C01646 matrix callback and timer fixture.
#include "ga2gen.h"
#include "ga2/data_addr_n4_b.h"
#include "w_t115_support.h"

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0x900000, scene=0x910000, manager=0x920000, list=0x930000,
    camera=0x940000, target=0x950000, link=0x960000, vt=0x970000, result=0x980000,
    framework=0x990000, event=0x9a0000, program=0x9b0000, state=0x9c0000,
    bank=0x9d0000, sink=0x9e0000, holder=0x9f0000, childvt=0xa00000;
__m128i captured381[4];
unsigned callbacks381;
uint32_t linkOffset381;
constexpr uint32_t link2=link+0x100, link3=link+0x200;
constexpr uint32_t slotObject=0xa10000, slotVt=0xa20000;
void capture381(unsigned stub,R5900Context *ctx)
{
    if (stub==1) {
        if (callbacks381==0) {
            for(unsigned i=0;i<4;++i) captured381[i]=ctx->r[8+i];
            put32(target+linkOffset381,link2);
        } else if (callbacks381==1) {
            put32(target+linkOffset381,link3);
        }
        ++callbacks381;
    }
}
void entry381(bool guest, uint32_t initialState, bool masked=false)
{
    Env env; if(!env.ok) return;
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare(); env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t sceneSlot=0x2cca6c,eventSlot=0x2cca70,managerSlot=0x2b6640,fwSlot=0x2d3be4;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t sceneSlot=0x2ce58c,eventSlot=0x2ce590,managerSlot=0x2b8140,fwSlot=0x2d56e4;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneSlot=0x2e8fbc,eventSlot=0x2e8fc0,managerSlot=0x2d2b40,fwSlot=0x2f01e4;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t sceneSlot=0x2f7070,eventSlot=0x2f7074,managerSlot=0x2e0bc0,fwSlot=0x2fe2e4;
#else
    constexpr uint32_t sceneSlot=0x2ea06c,eventSlot=0x2ea070,managerSlot=0x2d3bc0,fwSlot=0x2f12a4;
#endif
#if GA2_FAMILY_IS(A)
    constexpr uint32_t current=0x448, sceneState=0x454, control=0x614, programOffset=0x65c, slots=0x514;
    constexpr uint32_t table=0x174,key=0x544,flag=0x364,linkOffset=0x624;
    constexpr uint32_t blocked=0x600,active=0x5f8,timer=0x604,resultOffset=0x16c;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t current=0x4f0,sceneState=0x4fc,control=0xbb0,programOffset=0xc68,slots=0x5c4;
    constexpr uint32_t table=0x178,key=0x5fc,flag=0x3ec,linkOffset=0x764;
    constexpr uint32_t blocked=0xb98,active=0xb90,timer=0xb9c,resultOffset=0x170;
#else
    constexpr uint32_t current=0x450,sceneState=0x45c,control=0xaa4,programOffset=0xafc,slots=0x524;
    constexpr uint32_t table=0x178,key=0x554,flag=0x3bc,linkOffset=0x684;
    constexpr uint32_t blocked=0xa8c,active=0xa84,timer=0xa90,resultOffset=0x170;
#endif
    put32(sceneSlot,scene); put32(eventSlot,event); put32(managerSlot,manager);
    put32(manager+0xc,list); put32(list+4,camera); put32(camera+0xc8,childvt);
    put16(childvt+0x10,0); put32(childvt+0x14,stubAddress(0));
    put32(fwSlot,framework); put32(framework+0x98,holder);
    put32(kData_KeyedEntryTablePtr,bank); put32(bank+4,sink);
    put32(obj+current,1); put32(obj+current+4,1); put32(obj+sceneState,initialState); put32(obj+control,3);
    put32(obj+slots+4,slotObject); put32(slotObject,slotVt);
    put16(slotVt+0x18,static_cast<uint16_t>(-8)); put32(slotVt+0x1c,stubAddress(2));
    put16(slotVt+0x20,12); put32(slotVt+0x24,stubAddress(3));
    put16(slotVt+0x28,static_cast<uint16_t>(-8)); put32(slotVt+0x2c,stubAddress(2));
    put32(obj+programOffset,program); put32(program,state); put32(state+0xc,0);
    put32(scene+current,1); put32(scene+key,3); put32(scene+table+12,target);
#if GA2_FAMILY_IS(A)
    put32(scene+0x514,holder); put32(obj+0x66c,0x40400000);
#endif
    put32(target+flag,1); put32(target+linkOffset,link); put32(link,vt);
    put16(vt+0x78,4); put32(vt+0x7c,stubAddress(1));
    put32(link2,vt+0x100); put16(vt+0x178,static_cast<uint16_t>(-8)); put32(vt+0x17c,stubAddress(1));
    put32(link3,vt+0x200); put16(vt+0x278,12); put32(vt+0x27c,stubAddress(1));
    put32(camera+0xc0,0x40000000); put32(camera+0xc4,0x40400000);
    for(unsigned i=0;i<16;++i) put32(camera+0x60+4*i,0x3f000000u+i*0x10000u);
    put32(result+0x30,0x40000000); put32(result+0x34,0x40400000); put32(result+0x38,0x40800000);
    put32(obj+blocked,0); put32(obj+active,1); put32(obj+timer,0x40000000);
    constexpr uint32_t defaults[]={0x2cca80u,0x2e8fd0u,0x2ce5a0u,0x2f7080u,0x2ea080u};
    const uint32_t matrix=defaults[GA2_DISC];
    if(masked) {
        constexpr uint32_t flags=GA2_FAMILY_IS(A)?0x700u:GA2_DISC_IS(EIGOU_1)?0xd90u:0xba4u;
        put32(obj+flags,0x40u);
        for(unsigned i=0;i<16;++i) put32(matrix+4*i,i%5==0?0x3f800000u:0u);
        put32(matrix+0x34u,0x49742400u);
    }
    callbacks381=0; linkOffset381=linkOffset; stubs().effect=&capture381; stubs().peekAddress=obj+sceneState;
    stubs().results[1]={result,result,result};
    invoke<&C01646>(env,guest,kAddr_C01646,gptr<void>(obj),0.25f);
    if(masked) {
        GA2T_CHECK(callbacks381==0);
        GA2T_CHECK(get32(sink+0x20u)==matrix);
        GA2T_CHECK(get32(sink+4u)==0xc9742400u);
        GA2T_CHECK(!guest || env.preserved());
        return;
    }
    GA2T_CHECK(callbacks381==3);
    unsigned matrixCalls=0, slotCalls=0;
    const uint32_t links[]={link,link2,link3};
    const uint32_t adjusted[]={link+4,link2-8,link3+12};
    for(const auto &call : stubs().seen) {
        if(call.stub==1) {
            GA2T_CHECK(matrixCalls<3);
            if (matrixCalls<3) {
                GA2T_CHECK(call.a0==adjusted[matrixCalls]);
                GA2T_CHECK(call.a1==links[matrixCalls]);
            }
            GA2T_CHECK(call.f20==0x3e800000);
            ++matrixCalls;
        } else if(call.stub==2 || call.stub==3) {
            GA2T_CHECK(matrixCalls==0);
            const bool first=initialState==0 && slotCalls==0;
            const bool exit=initialState==2;
            GA2T_CHECK(call.stub==(first || exit ? 2u : 3u));
            GA2T_CHECK(call.a0==(first || exit ? slotObject-8 : slotObject+12));
            GA2T_CHECK(call.a1==slotObject);
            GA2T_CHECK(call.f12==0x3e800000);
            GA2T_CHECK(call.f20==0x3e800000);
            GA2T_CHECK(call.peek==(first ? 0u : exit ? 2u : 1u));
            ++slotCalls;
        }
    }
    GA2T_CHECK(matrixCalls==3);
    GA2T_CHECK(slotCalls==(initialState==0 ? 2u : initialState==3 ? 0u : 1u));
    GA2T_CHECK(get32(obj+sceneState)==(initialState==2 ? 0u : initialState==3 ? 3u : 1u));
    for(unsigned i=0;i<4;++i) {
        const __m128i expected=::ga2::load128(camera+0x60+16*i);
        GA2T_CHECK(_mm_movemask_epi8(_mm_cmpeq_epi8(captured381[i],expected))==0xffff);
    }
    GA2T_CHECK(get32(obj+resultOffset)==6);
    GA2T_CHECK(get32(obj+timer)==0x40100000);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW381Update()
{
    const int before=::ga2test::counters().failures;
    entry381(false,1u,true); entry381(true,1u,true);
    for (uint32_t state=0;state<4;++state) { entry381(false,state); entry381(true,state); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW381Update);
}
GA2_END_DISC_NS
