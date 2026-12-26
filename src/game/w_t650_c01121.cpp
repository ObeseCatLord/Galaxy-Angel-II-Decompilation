#include "ga2gen.h"
#include "ga2/bits.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
struct Config650 { uint32_t section,baseKey,secondKey,recordsSection,partKeys,callbackA,callbackB,nodeKey; };
#if GA2_DISC_IS(ZETTAI)
constexpr Config650 k650{0x2dd870u,0x2dd6d8u,0x2dd758u,0x2dd878u,0x2dd7f0u,0x286048u,0x2860e0u,0x286178u};
#elif GA2_DISC_IS(MUGEN_1)
constexpr Config650 k650{0x2fa2e0u,0x2fa148u,0x2fa1c8u,0x2fa2e8u,0x2fa260u,0x2a1ea8u,0x2a1f40u,0x2a1fd8u};
#elif GA2_DISC_IS(MUGEN_2)
constexpr Config650 k650{0x2df420u,0x2df2d8u,0x2df308u,0x2df428u,0x2df3a0u,0x287b08u,0x287ba0u,0x287c38u};
#elif GA2_DISC_IS(EIGOU_1)
constexpr Config650 k650{0x308658u,0x3083b8u,0x3083c8u,0x308660u,0x3085d8u,0x2aedf8u,0x2aee90u,0x2aef28u};
#else
constexpr Config650 k650{0x2fb5d0u,0x2fb478u,0x2fb4b8u,0x2fb5d8u,0x2fb550u,0x282f28u,0x282fc0u,0x2a3058u};
#endif
void save650(const ::ga2::GuestFrame &f){for(unsigned i=0;i<8u;++i)w114::save(f,8u*i,16u+i);w114::save(f,0x40u,30u);w114::save(f,0x48u,31u);}
}
// orig zettai 0x1413d8, mugen-1 0x1436f8, mugen-2 0x141e18, eigou-1 0x144750, eigou-2 0x144358; cluster C01121
// Load scene model parts and image records, initialize the two scene nodes, then attach the sorted startup node.
void Game_InitOmakeSceneSaveLoad_C01121(gptr<void> self,gptr<CIdxRead> reader)
{
    ::ga2::GuestFrame frame(0x50u);save650(frame);const uint32_t s=self.addr;
    (void)CIdxRead_OpenSection(reader,gptr<const char>(k650.section));
    const auto base=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k650.baseKey),gptr<const char>(0u));
    const auto second=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k650.secondKey),gptr<const char>(0u));
    const uint32_t object=C00581(gptr<void>(load<uint32_t>(s+4u)),second,base,0u,0u).addr;
    store<uint32_t>(s+0x14u,object);
    for(uint32_t i=0;i<6u;++i){
        const uint32_t managerA=load<uint32_t>(s+4u),current=load<uint32_t>(s+0x14u);
        const auto p2=Cg_FindPart(gptr<void>(managerA),gptr<void>(current),static_cast<int32_t>(i+2u));
        store<uint32_t>(s+0x30u+4u*i,p2.addr);
        const uint32_t managerB=load<uint32_t>(s+4u);const auto p20=Cg_FindPart(gptr<void>(managerB),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+0x14u));
        store<uint32_t>(s+0x18u+4u*i,p20.addr);
        const uint32_t managerC=load<uint32_t>(s+4u);const auto p8=Cg_FindPart(gptr<void>(managerC),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+8u));
        store<uint32_t>(s+0x48u+4u*i,p8.addr);
        const uint32_t managerD=load<uint32_t>(s+4u);const auto p26=Cg_FindPart(gptr<void>(managerD),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+0x1au));
        store<uint32_t>(s+0x60u+4u*i,p26.addr);
        Cg_SetPair(gptr<void>(load<uint32_t>(s+4u)),p20,k650.callbackA,s);
        Cg_SetPair(gptr<void>(load<uint32_t>(s+4u)),p26,k650.callbackB,s);
    }
    for(uint32_t i=0;i<8u;++i){const int32_t key=load<int32_t>(k650.partKeys+4u*i);const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),key);store<uint32_t>(s+0x78u+4u*i,part.addr);}
    for(int32_t i=0;i<(GA2_DISC==3u?26:22);++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,i,gptr<const char>(0u));store<uint32_t>(s+0x9cu+4u*static_cast<uint32_t>(i),C00191(path,second.addr).addr);}
    CIdxRead_CloseSection(reader);
    (void)CIdxRead_OpenSection(reader,gptr<const char>(k650.recordsSection));
    const auto scenePath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(k650.recordsSection),gptr<const char>(0u));
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t scene=C00059(0x60u).addr;C01115(gptr<void>(scene),scenePath);store<uint32_t>(s+0x11cu,scene);
#else
    const uint32_t scene=C00059(0x90u).addr;
    for(uint32_t i=0;i<6u;++i){store<uint32_t>(scene+8u+i*0x10u,0u);store<uint32_t>(scene+0x14u+i*0x10u,0u);}
    store<uint32_t>(s+0x108u,scene);C06736(gptr<void>(scene),scenePath);
#endif
    CIdxRead_CloseSection(reader);
    const uint32_t node=C00059(0x68u).addr;
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(node+0x64u,s+0x124u);store<uint32_t>(s+0x120u,node);
#else
    store<uint32_t>(node+0x64u,s+0x110u);store<uint32_t>(s+0x10cu,node);
#endif
    store<uint32_t>(node+0x44u,0u);store<uint32_t>(node+0x48u,0u);
    store<uint32_t>(node+0x54u,0u);store<uint32_t>(node+0x58u,0u);store<uint32_t>(node+0x5cu,0u);store<uint32_t>(node+0x60u,0u);
    store<uint32_t>(node,0u);store<uint32_t>(node+0x4cu,0x3e800000u);store<uint32_t>(node+0x50u,0x3e800000u);
    const uint32_t sorted=Common_AllocSortedNode(gptr<void>(load<uint32_t>(s+4u)),k650.nodeKey,s,1u,0x2710u).addr;
    store<uint32_t>(s+0x98u,sorted);
#if GA2_DISC_IS(EIGOU_1)
    store<uint32_t>(s+0x104u,0u);store<uint32_t>(s+0x110u,1u);store<uint32_t>(s+0x114u,0u);store<uint32_t>(s+0x108u,0u);store<uint32_t>(s+0x10cu,0u);
#else
    store<uint32_t>(s+0xf4u,0u);store<uint32_t>(s+0xf8u,0u);store<uint32_t>(s+0x100u,0u);
    const uint32_t count=load<uint32_t>(load<uint32_t>(s+0x108u)+8u);store<uint32_t>(s+0xfcu,(count+5u)/6u);
#endif
}
GA2_END_DISC_NS
