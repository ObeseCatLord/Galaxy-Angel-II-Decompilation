// t332: fixed string keyed game resources.
#include "ga2gen.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t95.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x28a440, mugen-1 0x2a66d0, mugen-2 0x28bf50, eigou-1 0x2b4580, eigou-2 0x2a7750; cluster C06369
// Return the cached collision object or load it after releasing the temporary key.
gptr<void> Game_GetModelColByKey_C06369(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0xb0u);
    w114::save(f,0x80u,16u); w114::save(f,0x88u,17u);
    w114::save(f,0x90u,18u); w114::save(f,0x98u,19u); w114::save(f,0xa0u,31u);
    const uint32_t sp=f.addr();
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
        store<uint8_t>(sp,0u); store<uint8_t>(sp+0x41u,0u);
    }
    (void)Game_StrMapFind_C06373(gptr<void>(sp+0x60u),gptr<void>(self.addr+4u),gptr<const char>(sp));
    const uint32_t node=load<uint32_t>(sp+0x60u);
    const uint32_t head=load<uint32_t>(self.addr+8u);
    store<uint32_t>(sp+0x70u,head);
    store<uint32_t>(sp+0x50u,node);
    if(node!=head)
    {
        const uint32_t obj=load<uint32_t>(node+0x58u);
        C06179(gptr<void>(sp),2u);
        return gptr<void>(obj);
    }
    C06179(gptr<void>(sp),2u);
    return Game_LoadModelColForKey_C06372(self,path);
}

// orig zettai 0x288b98, mugen-1 0x2a4c80, mugen-2 0x28a6a8, eigou-1 0x2b23e8, eigou-2 0x2a5d00; cluster C06335
// Allocate and read an index object, then associate it with the fixed string key.
gptr<void> Game_LoadIdxReadByKey_C06335(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0x120u);
    w114::save(f,0xf0u,16u); w114::save(f,0xf8u,17u);
    w114::save(f,0x100u,18u); w114::save(f,0x108u,19u);
    w114::save(f,0x110u,20u); w114::save(f,0x118u,31u);
    const uint32_t sp=f.addr();
    store<uint32_t>(sp+0x44u,kData_VtblFixString64);
    store<uint8_t>(sp,0u); store<uint8_t>(sp+0x41u,0u);
    if(path.addr)
    {
        const uint32_t n=Libc_strlen(path);
        const uint8_t len=static_cast<uint8_t>(n<0x41u?n:0x40u);
        store<uint8_t>(sp+0x41u,len);
        Libc_memcpy(gptr<void>(sp),gptr<const void>(path.addr),len);
        store<uint8_t>(sp+len,0u);
    }
    const auto obj=C00059(0x14u);
    CIdxRead_CIdxRead(obj);
    store<uint32_t>(obj.addr+0x10u,kData_Vtbl_CIdxReadObj);
    (void)C00234(obj,path,0u);
    (void)Game_StrMapLowerBound_C06341(gptr<void>(sp+0x50u),gptr<void>(self.addr+4u),gptr<const char>(sp));
    uint32_t node=load<uint32_t>(sp+0x50u);
    const uint32_t head=load<uint32_t>(self.addr+8u);
    store<uint32_t>(sp+0x60u,head);
    if(node==head || Libc_strcmp(gptr<const char>(sp),gptr<const char>(node+0x10u))<0)
    {
        store<uint32_t>(sp+0x80u,node);
        Common_FixString64_Copy(gptr<void>(sp+0x90u),gptr<void>(sp));
        store<uint32_t>(sp+0xe0u,node);
        store<uint32_t>(sp+0xd8u,0u);
        (void)Common_FixStringMapInsertHint_C06342(sp+0x70u,gptr<void>(self.addr+4u),gptr<void>(sp+0xe0u),gptr<const void>(sp+0x90u));
        node=load<uint32_t>(sp+0x70u);
        store<uint32_t>(sp+0x50u,node);
        store<uint8_t>(sp+0x90u,0u); store<uint8_t>(sp+0xd1u,0u);
    }
    store<uint32_t>(node+0x58u,obj.addr);
    return obj;
}
GA2_END_DISC_NS
