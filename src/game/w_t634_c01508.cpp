// orig zettai 0x157ea0, mugen-1 0x15e2f0, mugen-2 0x159938, eigou-1 0x160350, eigou-2 0x15ed20; cluster C01508
// Load the scene's four parts and two post-effect paths, recording the part-presence mask.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

void C01508(gptr<void> self, int64_t index)
{
    ::ga2::GuestFrame frame(0x70u);
    for (unsigned i=0;i<8u;++i) w114::save(frame,0x20u+8u*i,16u+i);
    w114::save(frame,0x60u,31u);
    const uint32_t p=self.addr;
    const uint32_t keysBase[]={0x002bcf94u,0x002d94acu,0x002beab0u,0x002e754cu,0x002da550u};
    const uint32_t idxPath[]={0x002dec60u,0x002fb978u,0x002e0908u,0x00309d28u,0x002fcd90u};
    const unsigned d=GA2_DISC;
    const uint32_t kSection=load<uint32_t>(keysBase[d]);
    const uint32_t kBase=load<uint32_t>(keysBase[d]+4u);
    const uint32_t kParts=load<uint32_t>(keysBase[d]+8u);
    const uint32_t kPaths=load<uint32_t>(keysBase[d]+12u);
    CIdxRead_CIdxRead(gptr<void>(frame.addr()));
    Libc_memset(gptr<void>(p+0x64u),0,8u);
    (void)C00234(gptr<void>(frame.addr()),gptr<const char>(idxPath[d]),0u);
    (void)CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(frame.addr()),gptr<const char>(kSection));
    const auto base=CIdxRead_GetStrPtrFromKey(gptr<::ga2::types::CIdxRead>(frame.addr()),gptr<const char>(kBase),gptr<const char>(0u));
    CIdxRead_CloseSection(gptr<::ga2::types::CIdxRead>(frame.addr()));
    (void)CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(frame.addr()),gptr<const char>(kParts));
    const auto file=CIdxRead_GetStrPtrFromIdx(gptr<::ga2::types::CIdxRead>(frame.addr()),static_cast<int32_t>(index),gptr<const char>(0u));
    store<uint32_t>(p+0x50u,C00581(gptr<void>(load<uint32_t>(p+0x48u)),file,base,0u,0u).addr);
    uint32_t mask=0;
    for(int32_t i=0;i<4;++i){
        const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(p+0x48u)),gptr<void>(load<uint32_t>(p+0x50u)),i);
        store<uint32_t>(p+0x54u+4u*static_cast<uint32_t>(i),part.addr);
        if(part.addr) mask|=1u<<static_cast<uint32_t>(i);
    }
    CIdxRead_CloseSection(gptr<::ga2::types::CIdxRead>(frame.addr()));
    (void)CIdxRead_OpenSection(gptr<::ga2::types::CIdxRead>(frame.addr()),gptr<const char>(kPaths));
    for(int32_t i=0;i<2;++i){
        const auto path=CIdxRead_GetStrPtrFromIdx(gptr<::ga2::types::CIdxRead>(frame.addr()),i,gptr<const char>(0u));
        store<uint32_t>(p+0x64u+4u*static_cast<uint32_t>(i),C00191(path,base.addr).addr);
    }
    CIdxRead_CloseSection(gptr<::ga2::types::CIdxRead>(frame.addr()));
    store<uint32_t>(p+0x70u,mask);
    CIdxRead_Delete_C00251(gptr<void>(frame.addr()),2u);
}
GA2_END_DISC_NS
