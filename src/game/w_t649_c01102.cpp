#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <cstdint>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t kSection=0x2dd750u,kKey=0x2dd6d8u,kSecond=0x2dd758u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t kSection=0x2fa1c0u,kKey=0x2fa148u,kSecond=0x2fa1c8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t kSection=0x2df300u,kKey=0x2df2d8u,kSecond=0x2df308u;
#elif GA2_DISC_IS(EIGOU_1)
constexpr uint32_t kSection=0x3083c0u,kKey=0x3083b8u,kSecond=0x3083c8u,kThird=0x3083d0u,kFourth=0x3083d8u;
#else
constexpr uint32_t kSection=0x2fb4b0u,kKey=0x2fb478u,kSecond=0x2fb4b8u;
#endif
}

// orig zettai 0x13fa38, mugen-1 0x141c78, mugen-2 0x1405e8, eigou-1 0x141888, eigou-2 0x142aa8; cluster C01102
// Load each disc's indexed part and path layout, then initialize its scene task.
void C01102(gptr<void> self,gptr<CIdxRead> reader)
{
#if GA2_DISC_IS(ZETTAI)
 ::ga2::GuestFrame f(0x40u); for(unsigned i=0;i<7u;++i)w114::save(f,i*8u,16u+i); w114::save(f,0x38u,w114::kRa);
 const uint32_t s=self.addr; (void)CIdxRead_OpenSection(reader,gptr<const char>(kSection));
 const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey),gptr<const char>(0u)); const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kSecond),gptr<const char>(0u));
 store<uint32_t>(s+0x14u,C00581(gptr<void>(load<uint32_t>(s+4u)),first,suffix,0u,0u).addr);
 for(uint32_t i=0;i<7u;++i){const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+2u));store<uint32_t>(s+0x18u+i*4u,part.addr);const auto value=Common_GetWord28IfState0(load<uint32_t>(s+4u),part);store<uint32_t>(s+0x38u+i*8u,value);Axl_AddRef(gptr<void>(value));}
 store<uint32_t>(s+0x34u,Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),1).addr);
 for(uint32_t i=0;i<7u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+0x3cu+i*8u,C00191(path,suffix.addr).addr);}
 for(uint32_t i=0;i<7u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i+7u),gptr<const char>(0u));uint32_t result=0u;if(path&&load<uint8_t>(path.addr)!=0u)result=C00191(path,suffix.addr).addr;store<uint32_t>(s+0x70u+i*4u,result);}
 store<uint32_t>(s+0x8cu,0u); CIdxRead_CloseSection(reader);
#elif GA2_DISC_IS(MUGEN_2)
 ::ga2::GuestFrame f(0x40u); for(unsigned i=0;i<6u;++i)w114::save(f,i*8u,16u+i); w114::save(f,0x30u,w114::kRa);
 const uint32_t s=self.addr; (void)CIdxRead_OpenSection(reader,gptr<const char>(kSection));
 const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey),gptr<const char>(0u)); const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kSecond),gptr<const char>(0u));
 store<uint32_t>(s+0x14u,C00581(gptr<void>(load<uint32_t>(s+4u)),first,suffix,0u,0u).addr);
 for(uint32_t i=0;i<2u;++i){const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+1u));store<uint32_t>(s+0x18u+i*4u,part.addr);const auto value=Common_GetWord28IfState0(load<uint32_t>(s+4u),part);store<uint32_t>(s+0x20u+i*8u,value);Axl_AddRef(gptr<void>(value));}
 for(uint32_t i=0;i<2u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+0x24u+i*8u,C00191(path,suffix.addr).addr);}
 store<uint32_t>(s+0x30u,0u); CIdxRead_CloseSection(reader);
#elif GA2_DISC_IS(MUGEN_1)
 ::ga2::GuestFrame f(0x40u);for(unsigned i=0;i<7u;++i)w114::save(f,i*8u,16u+i);w114::save(f,0x38u,w114::kRa);
 const uint32_t s=self.addr; (void)CIdxRead_OpenSection(reader,gptr<const char>(kSection));
 const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey),gptr<const char>(0u));const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kSecond),gptr<const char>(0u));
 store<uint32_t>(s+0x14u,C00581(gptr<void>(load<uint32_t>(s+4u)),first,suffix,0u,0u).addr);
 for(uint32_t i=0;i<7u;++i){const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+2u));store<uint32_t>(s+0x18u+i*4u,part.addr);const auto value=Common_GetWord28IfState0(load<uint32_t>(s+4u),part);store<uint32_t>(s+0x38u+i*8u,value);Axl_AddRef(gptr<void>(value));}
 store<uint32_t>(s+0x34u,Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),1).addr);
 for(uint32_t i=0;i<7u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+0x3cu+i*8u,C00191(path,suffix.addr).addr);}
 for(uint32_t i=0;i<7u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i+7u),gptr<const char>(0u));uint32_t result=0u;if(path&&load<uint8_t>(path.addr)!=0u)result=C00191(path,suffix.addr).addr;store<uint32_t>(s+0x70u+i*4u,result);}
 const uint32_t scene=C00059(0x208u).addr;uint32_t frameworkSlot=0x2f01e4u,framework=load<uint32_t>(frameworkSlot);if(!framework){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(frameworkSlot,framework);}const auto callback=Common_ElementAddr50(gptr<void>(framework),0).addr;
 Game_ConstructSceneParts_C01533(gptr<void>(scene),0u,load<uint32_t>(s+4u),callback);store<uint32_t>(s+0x90u,scene);
 C01527(gptr<void>(scene),6u);
 Game_SetWordPair1FC(gptr<void>(load<uint32_t>(s+0x90u)),0x1496a8u,s);
 store<uint32_t>(s+0x94u,0xffffffffu);store<uint32_t>(s+0x8cu,0u);CIdxRead_CloseSection(reader);
#elif GA2_DISC_IS(EIGOU_2)
 ::ga2::GuestFrame f(0x40u);for(unsigned i=0;i<7u;++i)w114::save(f,i*8u,16u+i);w114::save(f,0x38u,w114::kRa);
 const uint32_t s=self.addr;(void)CIdxRead_OpenSection(reader,gptr<const char>(kSection));const auto suffix=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey),gptr<const char>(0u));const auto first=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kSecond),gptr<const char>(0u));
 store<uint32_t>(s+0x14u,C00581(gptr<void>(load<uint32_t>(s+4u)),first,suffix,0u,0u).addr);
 for(uint32_t i=0;i<3u;++i){const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x14u)),static_cast<int32_t>(i+1u));store<uint32_t>(s+0x18u+i*4u,part.addr);const auto value=Common_GetWord28IfState0(load<uint32_t>(s+4u),part);store<uint32_t>(s+0x24u+i*8u,value);Axl_AddRef(gptr<void>(value));}
 for(uint32_t i=0;i<3u;++i){const auto path=CIdxRead_GetStrPtrFromIdx(reader,static_cast<int32_t>(i),gptr<const char>(0u));store<uint32_t>(s+0x28u+i*8u,C00191(path,suffix.addr).addr);}
 const uint32_t scene=C00059(0x208u).addr;uint32_t framework=load<uint32_t>(0x2f12a4u);if(!framework){framework=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(framework));store<uint32_t>(0x2f12a4u,framework);}const auto callback=Common_ElementAddr50(gptr<void>(framework),0).addr;Game_ConstructSceneParts_C01533(gptr<void>(scene),0u,load<uint32_t>(s+4u),callback);store<uint32_t>(s+0x40u,scene);
 C01527(gptr<void>(scene),6u);
 Game_SetWordPair1FC(gptr<void>(load<uint32_t>(s+0x40u)),0x14a270u,s);store<uint32_t>(s+0x44u,0xffffffffu);store<uint32_t>(s+0x3cu,0u);CIdxRead_CloseSection(reader);
#else
 ::ga2::GuestFrame f(0x90u);for(unsigned i=0;i<8u;++i)w114::save(f,0x30u+i*8u,16u+i);w114::save(f,0x70u,30u);w114::save(f,0x78u,w114::kRa);const float savedF20=::ga2::g_env.ctx->f[20];store<float>(f.addr()+0x80u,savedF20);
 const uint32_t s=self.addr;(void)CIdxRead_OpenSection(reader,gptr<const char>(kSection));const auto basePath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kKey),gptr<const char>(0u));const auto secondPath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kSecond),gptr<const char>(0u));const auto thirdPath=CIdxRead_GetStrPtrFromKey(reader,gptr<const char>(kThird),gptr<const char>(0u));
 store<uint32_t>(f.addr()+0x20u,s+0xcu);const uint32_t objectA=C00581(gptr<void>(load<uint32_t>(s+4u)),secondPath,basePath,0u,0u).addr;store<uint32_t>(s+0x14u,objectA);const uint32_t objectB=C00581(gptr<void>(load<uint32_t>(s+4u)),thirdPath,basePath,0u,0u).addr;store<uint32_t>(s+0x18u,objectB);
 for(uint32_t i=0;i<5u;++i){const auto part=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(objectA),static_cast<int32_t>(i+1u));store<uint32_t>(s+0x1cu+i*4u,part.addr);const auto value=Common_GetWord28IfState0(load<uint32_t>(s+4u),part);store<uint32_t>(s+0x34u+i*4u,value);Axl_AddRef(gptr<void>(value));if(i==0u){(void)Cg_GetRect(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(load<uint32_t>(s+0x1cu)),gptr<float>(f.addr()));store<float>(s+0x48u,0.0f);store<float>(s+0x4cu,0.0f);}else{(void)Cg_GetRect(gptr<void>(load<uint32_t>(s+4u)),part,gptr<float>(f.addr()+0x10u));const float dx=load<float>(f.addr()+0x10u)-load<float>(f.addr());const float dy=load<float>(f.addr()+0x14u)-load<float>(f.addr()+4u);store<float>(s+0x48u+i*8u,dx);store<float>(s+0x4cu+i*8u,dy);}}
 const auto part5=Cg_FindPart(gptr<void>(load<uint32_t>(s+4u)),gptr<void>(objectB),5);store<uint32_t>(s+0x30u,part5.addr);if(part5)Cg_SetPair(gptr<void>(load<uint32_t>(s+4u)),part5,0x2aecc8u,s);
 const auto path0=CIdxRead_GetStrPtrFromIdx(reader,0,gptr<const char>(0u));store<uint32_t>(s+0x70u,C00191(path0,basePath.addr).addr);
 const uint32_t scene=C00059(0x278u).addr;uint32_t fw=load<uint32_t>(0x2fe2e4u);if(!fw){fw=C00059(0xc8u).addr;CFramework_Init_C00296(gptr<void>(fw));store<uint32_t>(0x2fe2e4u,fw);}const auto callback=Common_ElementAddr50(gptr<void>(fw),0).addr;Game_ConstructSceneParts_C01533(gptr<void>(scene),0u,load<uint32_t>(s+4u),callback);store<uint32_t>(s+0x78u,scene);
 C01527(gptr<void>(scene),6u);
 Game_SetWordPair1FC(gptr<void>(load<uint32_t>(s+0x78u)),0x14a7a0u,s);store<uint32_t>(s+0x7cu,0xffffffffu);store<uint32_t>(s+0x74u,0u);CIdxRead_CloseSection(reader);::ga2::g_env.ctx->f[20]=savedF20;
#endif
}
GA2_END_DISC_NS
#endif
