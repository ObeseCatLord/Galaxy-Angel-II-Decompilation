#include "ga2gen.h"
#include "ga2/field.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::store;
namespace
{
gptr<void> lookup427(gptr<void> self, uint64_t path, bool axo)
{
    ::ga2::GuestFrame f(0xB0u);
    w114::save(f,0x80u,16u); w114::save(f,0x88u,17u); w114::save(f,0x90u,18u);
    w114::save(f,0x98u,19u); w114::save(f,0xA0u,31u);
    const uint32_t sp=f.addr();
    Common_FixString64_Init(gptr<void>(sp));
    if(path==0u) { store<uint8_t>(sp,0u); store<uint8_t>(sp+0x41u,0u); }
    else {
        const auto p=gptr<const char>(static_cast<uint32_t>(path));
        const uint32_t n=Libc_strlen(p);
        const uint8_t len=static_cast<uint8_t>(n<0x41u?n:0x40u);
        store<uint8_t>(sp+0x41u,len);
        Libc_memcpy(gptr<void>(sp),gptr<const void>(p.addr),len);
        store<uint8_t>(sp+len,0u);
    }
    const auto out=gptr<void>(sp+0x60u);
    if(axo) Common_StrMapFind_C06166(out,gptr<void>(self.addr+4u),gptr<const char>(sp));
    else Common_StrMapFind_C06167(out,gptr<void>(self.addr+4u),gptr<const char>(sp));
    const uint32_t node=field<uint32_t>(out,0u);
    const uint32_t header=field<uint32_t>(self,8u);
    store<uint32_t>(sp + 0x70u, header);
    store<uint32_t>(sp + 0x50u, node);
    const uint32_t value = node == header ? 0u : field<uint32_t>(gptr<void>(node), 0x58u);
    C06179(gptr<void>(sp),2u);
    if(node==header) return axo ? Common_LoadAxoByKey_C06164(self,gptr<const char>(static_cast<uint32_t>(path)))
                              : Common_LoadByKey_C06165(self,gptr<const char>(static_cast<uint32_t>(path)));
    return gptr<void>(value);
}
}
// orig zettai 0x281c40, mugen-1 0x29d7a0, mugen-2 0x283700, eigou-1 0x2aa520, eigou-2 0x29e820; cluster C06161
// Find an AXO object by key, loading it when the map has no entry.
gptr<void> Common_LoadAxoByKey_C06161(gptr<void> self, uint64_t path) { return lookup427(self,path,true); }
// orig zettai 0x2823e0, mugen-1 0x29df40, mugen-2 0x283ea0, eigou-1 0x2aacc0, eigou-2 0x29efc0; cluster C06163
// Find a resource by key, loading it when the map has no entry.
gptr<void> Common_LoadByKey_C06163(gptr<void> self, uint64_t path) { return lookup427(self,path,false); }
GA2_END_DISC_NS
