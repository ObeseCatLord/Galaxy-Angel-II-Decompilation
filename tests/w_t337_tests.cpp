// Synthetic scene and text-slot cases for t337.
#include "ga2gen.h"
#include "ga2/data_addr_n5_c.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0xa00000, scene=0xa10000, flags=0xa20000,
                   block=0xa30000, text=0xa40000, db=0xa50000, path=0xa60000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t flagOffsets[]{0x8b40,0x9d89,0x8b48,0xae9c,0x9d8d};
constexpr uint32_t resourceSlots[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
constexpr uint32_t textureSlots[]{0x2cd9a8,0x2e9fd0,0x2cf4c8,0x2f80c0,0x2eb080};
void setup(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,flags);
    env.prepare();
}
void soundCase(bool guest)
{
    Env env; if(!env.ok) return;
    setup(env);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t state=0x100, mode=0x140, table=0x654, result=0x1bc;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t state=0xf0, mode=0x130, table=0xb50, result=0x1ac;
#else
    constexpr uint32_t state=0xe0, mode=0x120, table=0xb20, result=0x184;
#endif
    put32(object+state,1);
    put32(object+state+0x18,1);
    put32(object+mode+8,1);
    put32(object+table+(16+9)*4,0xffffffffu);
    put32(kData_RngState_7fd890,0);
    put32(object+result,0x12345678);
    *gptr<uint8_t>(flags+flagOffsets[GA2_DISC])=1;
    invoke<&C01284>(env,guest,kAddr_C01284,gptr<void>(object),int32_t(0));
    GA2T_CHECK(get32(object+result)==0);
    GA2T_CHECK(get32(kData_RngState_7fd890)==0);
    // Zero mode selects the random column in the same row.
    put32(object+mode+8,0);
    put32(kData_RngState_7fd890+8,4);
    put32(object+table+(16+2)*4,0xffffffffu);
    invoke<&C01284>(env,guest,kAddr_C01284,gptr<void>(object),int32_t(0));
    GA2T_CHECK(get32(kData_RngState_7fd890)==1);
    GA2T_CHECK(get32(object+result)==0);
    put32(object+result,0x12345678);
    *gptr<uint8_t>(flags+flagOffsets[GA2_DISC])=0;
    invoke<&C01284>(env,guest,kAddr_C01284,gptr<void>(object),int32_t(0));
    GA2T_CHECK(get32(object+result)==0);
    GA2T_CHECK(!guest || env.preserved());
}
void effectCase(bool guest,bool negative)
{
    Env env; if(!env.ok) return;
    setup(env);
    put32(resourceSlots[GA2_DISC],db);
    put32(textureSlots[GA2_DISC],block);
    put32(db+0x40,path);
    put32(db+0x44,path+0x28);
    // An overlong name fails the texture path split before any file request.
    std::memset(mem(path),'a',128);
    *gptr<uint8_t>(path+128)=0;
    put32(object+0xa8,7);
    invoke<&C03377>(env,guest,kAddr_C03377,gptr<void>(object),negative?int64_t(-1):int64_t(0));
    GA2T_CHECK(get32(object+0x90)==0);
    GA2T_CHECK(get32(object+0xa8)==(negative?7u:0u));
    GA2T_CHECK(!guest || env.preserved());
}
void textCase(bool guest,uint32_t slot,uint32_t reset)
{
    Env env; if(!env.ok) return;
    setup(env);
    std::memcpy(mem(text),"AB",3);
    if(slot<4) put32(object+slot*0xa0+0x50,block);
    *gptr<uint8_t>(flags+flagOffsets[GA2_DISC])=1;
    *gptr<uint8_t>(flags+flagOffsets[GA2_DISC]-1)=1;
    constexpr float first=1.25f, second=2.5f;
    const auto self=gptr<void>(object);
    const auto str=gptr<const char>(text);
#if GA2_DISC_IS(EIGOU_1)
    const float duration=4.f;
    if(guest) {
        env.ctx.f[12]=first; env.ctx.f[13]=second; env.ctx.f[14]=duration;
        set(env.ctx,4,object); set(env.ctx,5,slot); set(env.ctx,6,0); set(env.ctx,7,text);
        set(env.ctx,8,0x1234); set(env.ctx,9,reset); set(env.ctx,10,1); set(env.ctx,11,~0ull);
        put32(kStack,60); put32(kStack+8,0x5678);
        env.ctx.pc=kAddr_C03556;
        ::ga2::abi::callin<&C03556,0u>(::ga2::g_arena,&env.ctx,&env.scope.runtime);
    } else {
        env.ctx.pc=0x00400100;
        C03556(first,second,duration,self,slot,0,str,0x1234,reset,1,-1,60,0x5678);
    }
#else
    if(guest) {
        env.ctx.f[12]=first; env.ctx.f[13]=second;
        set(env.ctx,4,object); set(env.ctx,5,slot); set(env.ctx,6,0); set(env.ctx,7,text);
        set(env.ctx,8,0x1234); set(env.ctx,9,reset); set(env.ctx,10,1); set(env.ctx,11,~0ull);
        put32(kStack,60); put32(kStack+8,0x5678);
        env.ctx.pc=kAddr_C07208;
        ::ga2::abi::callin<&C07208,0u>(::ga2::g_arena,&env.ctx,&env.scope.runtime);
    } else {
        env.ctx.pc=0x00400100;
        C07208(first,second,self,slot,0,str,0x1234,reset,1,-1,60,0x5678);
    }
#endif
    if(slot<4) {
        const uint32_t rec=object+slot*0xa0;
        GA2T_CHECK(get32(rec+0x54)==0x3fa00000 && get32(rec+0x58)==0x40200000);
        GA2T_CHECK(get32(rec+0x64)==0x5678 && get32(rec+0x6c)==0x1234);
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(rec+0x70)),"AB")==0);
        GA2T_CHECK(get32(block+0x1c08)==2);
#if GA2_DISC_IS(EIGOU_1)
        GA2T_CHECK(get32(block+0x1c18)==0x40000000);
#endif
    } else {
        GA2T_CHECK(get32(object+0x50)==0);
    }
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW337Functions()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        soundCase(guest);
        effectCase(guest,true); effectCase(guest,false);
        textCase(guest,0,0); textCase(guest,3,1); textCase(guest,4,0);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW337Functions);
}
GA2_END_DISC_NS
