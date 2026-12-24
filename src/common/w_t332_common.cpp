// t332: fixed string keyed AXO resources.
#include "ga2gen.h"
#include "ga2/data_addr_n5_a.h"
#include "ga2/data_addr_wave_t95.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    void key332(uint32_t sp, gptr<const char> path)
    {
        store<uint32_t>(sp+0x44u,kData_VtblFixString64);
        store<uint8_t>(sp,0u);
        store<uint8_t>(sp+0x41u,0u);
        if(path.addr)
        {
            const uint32_t n=Libc_strlen(path);
            const uint8_t len=static_cast<uint8_t>(n<0x41u?n:0x40u);
            store<uint8_t>(sp+0x41u,len);
            Libc_memcpy(gptr<void>(sp),gptr<const void>(path.addr),len);
            store<uint8_t>(sp+len,0u);
        }
    }
}

// orig zettai 0x21be50, mugen-1 0x235838, mugen-2 0x21d900, eigou-1 0x242538, eigou-2 0x2368a8; cluster C04477
// Tail jump to the empty common leaf, with the address loaded in a3.
void Common_C04477()
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f,0u,31u);
    constexpr uint32_t arg[]={0x2e92f8u,0x306a98u,0x2eaf98u,0x315308u,0x307f28u};
    ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[7],arg[GA2_DISC]);
    Common_C00623();
}

// orig zettai 0x2824d8, mugen-1 0x29e038, mugen-2 0x283f98, eigou-1 0x2aadb8, eigou-2 0x29f0b8; cluster C06164
// Load an AXO object, inserting its key when absent and replacing the stored pointer.
gptr<void> Common_LoadAxoByKey_C06164(gptr<void> self,gptr<const char> path)
{
    ::ga2::GuestFrame f(0x120u);
    w114::save(f,0xf0u,16u); w114::save(f,0xf8u,17u);
    w114::save(f,0x100u,18u); w114::save(f,0x108u,19u);
    w114::save(f,0x110u,20u); w114::save(f,0x118u,31u);
    const uint32_t sp=f.addr();
    key332(sp,path);
    const auto obj=C00059(0xcu);
    CAxo_CAxo(obj);
    (void)C00510(gptr<uint32_t>(obj.addr),path);
    (void)Common_StrMapLowerBound_C06168(gptr<void>(sp+0x50u),gptr<void>(self.addr+4u),gptr<const char>(sp));
    uint32_t node=load<uint32_t>(sp+0x50u);
    const uint32_t head=load<uint32_t>(self.addr+8u);
    store<uint32_t>(sp+0x60u,head);
    if(node==head || Libc_strcmp(gptr<const char>(sp),gptr<const char>(node+0x10u))<0)
    {
        store<uint32_t>(sp+0x80u,node);
        Common_FixString64_Copy(gptr<void>(sp+0x90u),gptr<void>(sp));
        store<uint32_t>(sp+0xe0u,node);
        store<uint32_t>(sp+0xd8u,0u);
        (void)Common_FixStringMapInsertHint_C06169(sp+0x70u,gptr<void>(self.addr+4u),gptr<void>(sp+0xe0u),gptr<const void>(sp+0x90u));
        node=load<uint32_t>(sp+0x70u);
        store<uint32_t>(sp+0x50u,node);
        store<uint8_t>(sp+0x90u,0u); store<uint8_t>(sp+0xd1u,0u);
    }
    store<uint32_t>(node+0x58u,obj.addr);
    return obj;
}
GA2_END_DISC_NS
