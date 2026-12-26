// orig eigou-1 0x143058; cluster C01111
// Build the scene's base object, eight part records, eight primary paths, and eight optional paths from its index section.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C01111(gptr<void> self, gptr<::ga2::types::CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned i=0;i<7u;++i) w114::save(frame,8u*i,16u+i);
    w114::save(frame,0x38u,31u);
    const uint32_t p=self.addr, manager=load<uint32_t>(p+4u);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(0x00308540u));
    const gptr<const char> base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x003083b8u),gptr<const char>(0u));
    const gptr<const char> name=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(0x003083c8u),gptr<const char>(0u));
    const gptr<void> root=C00581(gptr<void>(manager),name,base,0u,0u);
    store<uint32_t>(p+0x14u,root.addr);
    store<uint32_t>(p+0x38u,Cg_FindPart(gptr<void>(manager),root,1).addr);
    for (int32_t i=0;i<8;++i) {
        const gptr<void> part=Cg_FindPart(gptr<void>(manager),root,i+2);
        store<uint32_t>(p+0x18u+4u*static_cast<uint32_t>(i),part.addr);
        const uint32_t word=Common_GetWord28IfState0(manager,part);
        store<uint32_t>(p+0x3cu+8u*static_cast<uint32_t>(i),word);
        Axl_AddRef(gptr<void>(word));
        const gptr<const char> primary=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));
        store<uint32_t>(p+0x40u+8u*static_cast<uint32_t>(i),C00191(primary,base.addr).addr);
        const gptr<const char> optional=CIdxRead_GetStrPtrFromIdx(reader,i+8,gptr<const char>(0u));
        if (!optional.addr || load<uint8_t>(optional.addr)==0u)
            store<uint32_t>(p+0x7cu+4u*static_cast<uint32_t>(i),0u);
        else
            store<uint32_t>(p+0x7cu+4u*static_cast<uint32_t>(i),C00191(optional,base.addr).addr);
    }
    store<uint32_t>(p+0x9cu,0u);
    CIdxRead_CloseSection(reader);
}
#endif
GA2_END_DISC_NS
