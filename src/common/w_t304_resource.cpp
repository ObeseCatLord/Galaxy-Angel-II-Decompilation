// t304: fixed string keyed resources and the game frame step.
#include "ga2gen.h"
#include "ga2/bits.h"
#include "ga2/data_addr_n5_a.h"
#include "common/w_t114_frame.h"
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    struct Float304
    {
        uint32_t old;
        explicit Float304(const ::ga2::GuestFrame &f, float dt)
        {
            auto *c = ::ga2::g_env.ctx;
            std::memcpy(&old, &c->f[20], 4);
            std::memcpy(&c->f[20], &dt, 4);
        }
        ~Float304() { std::memcpy(&::ga2::g_env.ctx->f[20], &old, 4); }
    };
    constexpr uint32_t bg304[] = {0x2b68f0u,0x2d2df0u,0x2b83f0u,0x2e0e70u,0x2d3e70u};
    constexpr uint32_t timed304[] = {0x2b68e0u,0x2d2de0u,0x2b83e0u,0x2e0e60u,0x2d3e60u};
    constexpr uint32_t movie304[] = {0x2d3d80u,0x2f0380u,0x2d5880u,0x2fe480u,0x2f1440u};
    constexpr uint32_t handles304[] = {0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
}

// orig zettai 0x282648, mugen-1 0x29e1a8, mugen-2 0x284108, eigou-1 0x2aaf28, eigou-2 0x29f228; cluster C06165
// Allocate a resource, then associate it with the fixed string key in the tree.
gptr<void> Common_LoadByKey_C06165(gptr<void> self, gptr<const char> path)
{
    ::ga2::GuestFrame f(0x120u);
    w114::save(f,0xf0u,16u);
    w114::save(f,0xf8u,17u);
    w114::save(f,0x100u,18u);
    w114::save(f,0x108u,19u);
    w114::save(f,0x110u,20u);
    w114::save(f,0x118u,31u);
    const uint32_t sp=f.addr();
    store<uint32_t>(sp+0x44u,kData_VtblFixString64);
    store<uint8_t>(sp,0u);
    if(path.addr)
    {
        const uint32_t n=Libc_strlen(path);
        const uint8_t len=static_cast<uint8_t>(n<0x41u?n:0x40u);
        store<uint8_t>(sp+0x41u,len);
        Libc_memcpy(gptr<void>(sp),gptr<const void>(path.addr),len);
        store<uint8_t>(sp+len,0u);
    }
    else store<uint8_t>(sp+0x41u,0u);
    const auto obj=C00059(8u);
    Common_SetVtblCAmtAt4(obj);
    (void)C00518(gptr<uint32_t>(obj.addr),path);
    (void)Common_StrMapLowerBound_C06170(gptr<void>(sp+0x50u),gptr<void>(self.addr+4u),gptr<const char>(sp));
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
        (void)Common_FixStringMapInsertHint_C06171(sp+0x70u,gptr<void>(self.addr+4u),gptr<void>(sp+0xe0u),gptr<const void>(sp+0x90u));
        node=load<uint32_t>(sp+0x70u);
        store<uint32_t>(sp+0x50u,node);
        store<uint8_t>(sp+0x90u,0u);
        store<uint8_t>(sp+0xd1u,0u);
    }
    store<uint32_t>(node+0x58u,obj.addr);
    return obj;
}

// orig zettai 0x1139f0, mugen-1 0x113aa0, mugen-2 0x113a70, eigou-1 0x113aa0, eigou-2 0x113aa0; cluster C00315
// Advance frame services and lazily initialize the movie and handle tables.
int32_t CGameFrame_vfn_2(gptr<void> self, float dt)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f,0u,16u); w114::save(f,8u,17u); w114::save(f,0x10u,31u);
    auto *ctx=::ga2::g_env.ctx;
    store<uint32_t>(f.addr()+0x18u,::ga2::bitsOfFloat(ctx->f[20]));
    Float304 fp(f,dt);
#if GA2_DISC_IS(ZETTAI)
    Game_UpdateBgmFade_C06699(gptr<void>(load<uint32_t>(bg304[GA2_DISC])),dt);
#else
    Game_UpdateBgmFade_C00687(gptr<void>(load<uint32_t>(bg304[GA2_DISC])),dt);
#endif
    Common_UpdateTimedSounds_C00650(gptr<void>(load<uint32_t>(timed304[GA2_DISC])),dt);
    Game_ReportVoiceCounts_C00817();
    const auto bank=Common_GetScreamBank_C00890();
    Common_UpdateKeyedSlotObjects_C00852(dt);
    (void)bank;
    const uint32_t movie=movie304[GA2_DISC], handles=handles304[GA2_DISC];
    uint32_t p=load<uint32_t>(movie);
    if(!p)
    {
        p=C00059(GA2_FAMILY_IS(A)?0x1cu:0x20u).addr;
#if GA2_FAMILY_IS(A)
        Common_InitObjectWithTable18(gptr<void>(p));
#else
        Common_InitObjectWithTable1C(gptr<void>(p));
#endif
        store<uint32_t>(movie,p);
    }
#if GA2_FAMILY_IS(A)
    Common_StepMovieCommands_C06690(gptr<void>(p),dt);
#else
    Common_StepMovieCommandsAndInterval_C00486(gptr<void>(p),dt);
#endif
    p=load<uint32_t>(handles);
    if(!p)
    {
        p=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(p));
        store<uint32_t>(handles,p);
    }
    Common_UpdateAllSlotLists_C00113(dt,gptr<void>(p));
    p=load<uint32_t>(handles);
    if(!p)
    {
        p=C00059(0x144cu).addr;
        Common_InitRaHandleTables_C00077(gptr<void>(p));
        store<uint32_t>(handles,p);
    }
    Common_DrainPendingList_C00085(gptr<void>(p));
    return 1;
}
GA2_END_DISC_NS
