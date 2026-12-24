// t304: synthetic resource maps and cache lists.
#include "ga2gen.h"
#include "w_t181_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests
{
namespace
{
    using namespace t181test;
    using ::ga2::gptr;
    constexpr uint32_t self=0x900000u, node=0x902000u, head=0x903000u, state=0x904000u;
    constexpr uint32_t cache=0x905000u, cache2=0x906000u, path=0x907000u;
    constexpr uint32_t cacheWord[]={0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};

    void caches304()
    {
        constexpr uint32_t pair=0x908000u;
        put32(cacheWord[GA2_DISC],pair);
        put32(pair,cache);
        put32(pair+4u,cache2);
        put32(cache+0x78u,cache+0x78u);
        put32(cache2+0x78u,cache2+0x78u);
    }

    void cacheWalk304(bool guest)
    {
        for(unsigned test=0;test<4u;++test)
        {
            Env env;
            if(!env.ok) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            std::memset(mem(self),0,0x1000u);
            std::memset(mem(node),0,0x100u);
            caches304();
            const uint32_t end=self+0xccu;
            put32(end,node); put32(node,end);
            put32(node+0x18u,test==0u?0u:state);
            put32(state+0x94u,test==1u?1u:0u);
            put32(node+0x2cu,test==3u?0x4000u:0x3fffu);
            put32(node+0x30u,test==2u?15u:4u);
            env.prepare();
            invoke<&Game_CancelStaleCacheEntries_C04143>(env,guest,kAddr_Game_CancelStaleCacheEntries_C04143,gptr<void>(self));
            const uint32_t expected=test==0u?4u:test==1u?0u:test==2u?16u:5u;
            GA2T_CHECK(get32(node+0x30u)==expected);
            GA2T_CHECK(get32(end)==node && get32(node)==end);
            GA2T_CHECK(env.preserved());
        }
    }

    void cg304(bool guest)
    {
        for(unsigned mask=0;mask<4u;++mask)
        {
            Env env;
            if(!env.ok) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            caches304();
            put32(self+0xcu,(mask&1u)?head:0u);
            put32(self+0x10u,(mask&2u)?node:0u);
            put32(head,head); put32(node,node);
            env.prepare();
            invoke<&Game_UpdateCgAndCancelCaches_C01262>(env,guest,kAddr_Game_UpdateCgAndCancelCaches_C01262,0.375f,gptr<void>(self));
            GA2T_CHECK(get32(self+0xcu)==((mask&1u)?head:0u));
            GA2T_CHECK(get32(self+0x10u)==((mask&2u)?node:0u));
            GA2T_CHECK(env.preserved());
        }
    }

    void resource304(bool guest,bool model)
    {
        for(unsigned exists=0;exists<2u;++exists)
        {
            Env env;
            if(!env.ok) return;
#ifdef runNative
            ::origcheck::readOnlyData();
#endif
            seedDefaultHeap();
            std::memset(mem(self),0,0x100u);
            std::memset(mem(head),0,0x100u);
            std::memset(mem(node),0,0x100u);
            std::memcpy(mem(path),"dir/",5u);
            put32(self+8u,head);
            put32(head+4u,exists?node:0u);
            put32(head+8u,exists?node:head);
            put32(head+0xcu,exists?node:head);
            if(exists)
            {
                put32(node+4u,head);
                std::memcpy(mem(node+0x10u),"dir/",5u);
            }
            // The rejected directory path leaves the collision buffer null; the loader reads its two headers.
            put32(4u,0x40u); put32(0x44u,0x50u);
            env.prepare();
            uint32_t obj;
            if(model)
                obj=static_cast<uint32_t>(invoke<&Game_LoadModelColForKey_C06372>(env,guest,kAddr_Game_LoadModelColForKey_C06372,gptr<void>(self),gptr<const char>(path)));
            else
                obj=static_cast<uint32_t>(invoke<&Common_LoadByKey_C06165>(env,guest,kAddr_Common_LoadByKey_C06165,gptr<void>(self),gptr<const char>(path)));
            GA2T_CHECK(obj!=0u);
            const uint32_t found=get32(head+4u);
            GA2T_CHECK(found!=0u && (exists?found==node:found!=head));
            if(found) GA2T_CHECK(get32(found+0x58u)==obj);
            GA2T_CHECK(env.preserved());
        }
    }
}
int runW304Resources()
{
    for(unsigned mode=0;mode<2u;++mode)
    {
        cacheWalk304(mode!=0u);
        cg304(mode!=0u);
        resource304(mode!=0u,false);
        resource304(mode!=0u,true);
    }
    return 0;
}
GA2T_REGISTER(runW304Resources);
}
GA2_END_DISC_NS
