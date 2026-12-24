// t304: model cache maintenance and model selection.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t cache304[]={0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
    constexpr uint32_t system304[]={0u,0x2e8fbcu,0u,0x2f7070u,0x2ea06cu};
    struct Frame304GameFloat
    {
        uint32_t old;
        explicit Frame304GameFloat(const ::ga2::GuestFrame &f, float dt)
        {
            auto *c=::ga2::g_env.ctx;
            std::memcpy(&old,&c->f[20],4);
            store<uint32_t>(f.addr()+0x18u,old);
            std::memcpy(&c->f[20],&dt,4);
        }
        ~Frame304GameFloat() { std::memcpy(&::ga2::g_env.ctx->f[20],&old,4); }
    };
}

// orig zettai 0x28a818, mugen-1 0x2a6aa8, mugen-2 0x28c328, eigou-1 0x2b4958, eigou-2 0x2a7b28; cluster C06372
// Load a collision resource and associate it with the fixed string key.
gptr<void> Game_LoadModelColForKey_C06372(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame frame(0x120u);
    w114::save(frame,0xf0u,16u);
    w114::save(frame,0xf8u,17u);
    w114::save(frame,0x100u,18u);
    w114::save(frame,0x108u,19u);
    w114::save(frame,0x110u,20u);
    w114::save(frame,0x118u,31u);
    const uint32_t sp=frame.addr();
    Common_FixString64_Init(gptr<void>(sp));
    if(path.addr)
    {
        const uint32_t n=Libc_strlen(path);
        const uint8_t len=static_cast<uint8_t>(n<0x41u?n:0x40u);
        store<uint8_t>(sp+0x41u,len);
        Libc_memcpy(gptr<void>(sp),gptr<const void>(path.addr),len);
        store<uint8_t>(sp+len,0u);
    }
    else
    {
        store<uint8_t>(sp,0u);
        store<uint8_t>(sp+0x41u,0u);
    }
    const auto obj=C00059(0x10u);
    Game_ClearWords4(obj);
    Game_LoadModelCol_C01787(obj,path);
    (void)Game_StrMapLowerBound_C06374(gptr<void>(sp+0x50u),gptr<void>(self.addr+4u),gptr<const char>(sp));
    uint32_t node=load<uint32_t>(sp+0x50u);
    store<uint32_t>(sp+0x60u,load<uint32_t>(self.addr+8u));
    bool insert=node==load<uint32_t>(sp+0x60u);
    if(!insert) insert=Libc_strcmp(gptr<const char>(sp),gptr<const char>(node+0x10u))<0;
    if(insert)
    {
        store<uint32_t>(sp+0x80u,node);
        Common_FixString64_Copy(gptr<void>(sp+0x90u),gptr<void>(sp));
        store<uint32_t>(sp+0xe0u,node);
        store<uint32_t>(sp+0xd8u,0u);
        (void)Game_FixStringMapInsertHint_C06375(sp+0x70u,gptr<void>(self.addr+4u),gptr<void>(sp+0xe0u),gptr<const void>(sp+0x90u));
        node=load<uint32_t>(sp+0x70u);
        C06179(gptr<void>(sp+0x90u),2u);
    }
    store<uint32_t>(node+0x58u,obj.addr);
    C06179(gptr<void>(sp),2u);
    return obj;
}

// orig zettai 0x202e98, mugen-1 0x21c588, mugen-2 0x204940, eigou-1 0x229240, eigou-2 0x21d5f8; cluster C04143
// Walk the cache list, clearing or advancing the age and cancelling entries at the limit.
void Game_CancelStaleCacheEntries_C04143(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0u,16u);
    w114::save(frame,8u,17u);
    w114::save(frame,0x10u,18u);
    w114::save(frame,0x18u,19u);
    w114::save(frame,0x20u,31u);
    const uint32_t end=self.addr+0xccu;
    uint32_t p=load<uint32_t>(end);
    while(p!=end)
    {
        const uint32_t state=load<uint32_t>(p+0x18u);
        const uint32_t next=load<uint32_t>(p);
        if(state)
        {
            if(Common_GetWord94(gptr<void>(state))) store<uint32_t>(p+0x30u,0u);
            else
            {
                const uint32_t age=load<uint32_t>(p+0x30u)+1u;
                const uint32_t size=load<uint32_t>(p+0x2cu);
                store<uint32_t>(p+0x30u,age);
                if(size>=0x4000u || static_cast<int32_t>(age)>=0x10)
                    (void)Game_CancelBackgroundCacheEntry_C03255(gptr<void>(load<uint32_t>(cache304[GA2_DISC])),0,gptr<const char>(p+8u));
            }
        }
        p=next;
    }
}

// orig zettai 0x1494e8, mugen-1 0x14c750, mugen-2 0x149d50, eigou-1 0x14dbf0, eigou-2 0x14d368; cluster C01262
// Update the two optional CG objects, then cancel both background caches.
void Game_UpdateCgAndCancelCaches_C01262(float dt,gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame,0u,16u); w114::save(frame,8u,17u); w114::save(frame,0x10u,31u);
    Frame304GameFloat saved(frame,dt);
    for(uint32_t i=0;i<2u;++i)
    {
        const uint32_t p=load<uint32_t>(self.addr+0xcu+4u*i);
        if(p) Cg_UpdateAll(dt,gptr<void>(p));
    }
    Game_CancelBackgroundCaches_C03253(gptr<void>(load<uint32_t>(cache304[GA2_DISC])));
}

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
// orig zettai -, mugen-1 0x1c1ce8, mugen-2 -, eigou-1 0x1c8f68, eigou-2 0x1c2880; cluster C02929
// Select a model using the indexed byte or the system fallback index.
int32_t Game_SelectModelFromIndex_C02929(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame,0u,31u);
#if GA2_DISC_IS(EIGOU_1)
    const int32_t idx=Common_GetIndexedByte2B(self,0u);
    constexpr uint32_t off=0x5fcu;
#else
    const int32_t idx=Common_GetIndexedByte2(self,0u);
    constexpr uint32_t off=0x554u;
#endif
    const uint32_t sys=load<uint32_t>(system304[GA2_DISC]);
    const int32_t selected=idx<0?static_cast<int32_t>(load<uint32_t>(sys+off)):idx;
    uint32_t model=0u;
    if(idx>=0 || selected>0)
    {
#if GA2_DISC_IS(EIGOU_1)
        model=Game_GetTableWord174(gptr<void>(sys),selected);
#else
        model=Game_GetTableWord178(gptr<void>(sys),selected);
#endif
    }
    (void)Game_SelectModelForObject_C02228(gptr<void>(model));
    return 0;
}
#endif
GA2_END_DISC_NS
