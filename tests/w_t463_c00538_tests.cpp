#include "ga2gen.h"
#include "w_t115_support.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kOwner=0x009c0000u, kBytes=0x009c1000u, kCopy=0x009c2000u;
constexpr uint32_t kAllocatorObject=0x009c3000u;
constexpr uint32_t kPool[]{0x002b6690u,0x002d2b90u,0x002b8190u,0x002e0c10u,0x002d3c10u};
constexpr uint32_t kAllocatorGlobal[]{0x002b6688u,0x002d2b88u,0x002b8188u,0x002e0c08u,0x002d3c08u};
constexpr uint32_t kPoolName[]{0x002da310u,0x002f6b20u,0x002dbe90u,0x00304da0u,0x002f7c20u};
constexpr uint32_t kDebugName[]{0x002da290u,0x002f6aa0u,0x002dbe10u,0x00304d20u,0x002f7ba0u};
constexpr uint32_t kEntry[]{0x0011e730u,0x0011e948u,0x0011e7b0u,0x0011e948u,0x0011e948u};
uint64_t gotT0,gotT1,gotT2;
void allocEffect(unsigned stub,R5900Context *ctx)
{
    if(stub==0u) { gotT0=get(*ctx,8u); gotT1=get(*ctx,9u); gotT2=get(*ctx,10u); }
}
void prepare(Env &env,uint64_t length,uint64_t start,uint64_t key)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    stubs().reset();
    put32(kAllocatorGlobal[GA2_DISC],kAllocatorObject);
    put32(kAllocatorObject,kOwner+0x100u);
    put32(kAllocatorObject+4u,stubAddress(0));
    put32(kAllocatorObject+8u,stubAddress(1));
    put32(kPool[GA2_DISC]+0xcu,0u);
    put32(kPool[GA2_DISC]+0x10u,0u);
    // C00535 sees a zero-entry copied source and returns when its static node pool is exhausted.
    std::memset(mem(kBytes),0,0x40u);
    for(uint32_t i=0;i<0x40u;++i) mem(kBytes)[i]=static_cast<uint8_t>(i*13u+7u);
    put32(kBytes+0x14u,0u);
    std::memset(mem(kCopy),0xcc,0x80u);
    put32(kOwner,0x009c4000u);
    put32(kOwner+4u,0x009c4000u);
    gotT0=gotT1=gotT2=0u;
    stubs().results[0]={kCopy};
    stubs().effect=&allocEffect;
    (void)length; (void)start; (void)key;
}
void exhausted(bool guest,uint64_t length,uint64_t start,uint64_t key)
{
    Env env; GA2T_CHECK(env.ok); if(!env.ok)return;
    prepare(env,length,start,key);
    const uint64_t path=0x11223344009c5000ull, name=0x55667788009c6000ull;
    const uint64_t got=invoke<&C00538>(env,guest,kEntry[GA2_DISC],gptr<void>(kOwner),gptr<const void>(kBytes),
                                        length,path,name,start,key);
    GA2T_CHECK(got==0u);
    GA2T_CHECK(stubs().seen.size()==2u);
    if(stubs().seen.size()==2u)
    {
        const auto &alloc=stubs().seen[0];
        GA2T_CHECK(alloc.stub==0u&&alloc.a0==kOwner+0x100u&&alloc.a1==length&&alloc.a2==0x10u);
        GA2T_CHECK(alloc.a3==kPoolName[GA2_DISC]);
        GA2T_CHECK(gotT0==kDebugName[GA2_DISC]&&gotT1==0x658u&&gotT2==key);
        GA2T_CHECK(alloc.sp+(alloc.ra==0x10u?kCalloutGap:0u)==kStack-0x50u);
        for(unsigned i=0;i<8u;++i) GA2T_CHECK(get64(kStack-0x50u+8u*i)==pattern(16u+i));
        GA2T_CHECK(get64(kStack-0x10u)==pattern(30u)&&get64(kStack-8u)==kReturn);
        const auto &release=stubs().seen[1];
        GA2T_CHECK(release.stub==1u&&release.a0==kOwner+0x100u&&release.a1==kCopy);
        GA2T_CHECK(release.a2==kDebugName[GA2_DISC]&&release.a3==0x65eu);
    }
    if(length<=0x40u)
        GA2T_CHECK(std::memcmp(mem(kCopy),mem(kBytes),static_cast<uint32_t>(length))==0);
    GA2T_CHECK(get32(kPool[GA2_DISC]+0xcu)==0u&&get32(kPool[GA2_DISC]+0x10u)==0u);
    GA2T_CHECK(env.preserved());
    GA2T_CHECK(get(env.ctx,29u)==kStack);
}
}
int runW463C00538()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true})
    {
        exhausted(guest,0x20u,0u,0x00000000a1b2c3d4ull);
        exhausted(guest,0x40u,1u,0x88776655a1b2c3d4ull);
        exhausted(guest,0x18u,0x100u,0xffffffffu);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW463C00538);
}
GA2_END_DISC_NS
