// orig zettai 0x14df70, mugen-1 0x151848, mugen-2 0x14e7d8, eigou-1 0x153160, eigou-2 0x152460; cluster C01316
// Load the save/load scene index, open its object and CG records, and initialize the scene singleton fields.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr; using ::ga2::load; using ::ga2::store; using ::ga2::types::CIdxRead;
namespace {
struct C01316Data {uint32_t path,file,section,key,section2,section3,section4,section5,section6,table4,table6,sceneSlot,sceneOffset,bgmSlot,bgmIndex,tailOffset,frameSize,saveBase,fpSave,raSave,f20Save,stateFile,stateData,packedOffset,modeOffset,selectOffset,pairOffset,thirdOffset,fourthOffset,recordCount,gateAddr,selectOnModeTwo;};
constexpr C01316Data d[5]={
 {0x2ddf28u,0x2ddf38u,0x2ddf50u,0x2ddf58u,0x2ddf60u,0x2ddf68u,0x2ddf70u,0x2ddf78u,0x2ddf80u,0x2ddf00u,0x2ddf10u,0x2d3be8u,0u,0x2b68f0u,0x8cu,0u,0xd0u,0x70u,0xb0u,0xb8u,0xc0u,0x2ddf88u,0x2ddf90u,0x8b48u,0x8b4cu,0xacu,0xb0u,0xb4u,0u,4u,0x2bcfb4u,0u},
 {0x2faa58u,0x2faa68u,0x2faa80u,0x2faa88u,0x2faa90u,0x2faa98u,0x2faaa8u,0x2faab0u,0x2faab8u,0x2faa20u,0x2faa38u,0x2f01e8u,0x48u,0x2d2df0u,0xd4u,0x50u,0xd0u,0x70u,0xb0u,0xb8u,0xc0u,0x2faac0u,0x2faac8u,0x9d94u,0x9d9cu,0xfcu,0x100u,0x104u,0u,4u,0u,1u},
 {0x2dfad8u,0x2dfae8u,0x2dfb00u,0x2dfb08u,0x2dfb10u,0x2dfb18u,0x2dfb20u,0x2dfb28u,0x2dfb30u,0x2dfab0u,0x2dfac0u,0x2d56e8u,0u,0x2b83f0u,0x8cu,0u,0xd0u,0x70u,0xb0u,0xb8u,0xc0u,0x2dfb38u,0x2dfb40u,0x8b50u,0x8b54u,0xacu,0xb0u,0xb4u,0u,4u,0x2bead0u,0u},
 {0x308e48u,0x308e58u,0x308e70u,0x308e78u,0x308e80u,0x308e88u,0x308e98u,0x308ea0u,0x308ea8u,0x308e10u,0x308e28u,0x2fe2e8u,0x7cu,0x2e0e70u,0x108u,0x88u,0xe0u,0x80u,0xc0u,0xc8u,0xd0u,0x308eb0u,0x308eb8u,0xaea8u,0xaeb0u,0x130u,0x134u,0x138u,0x13cu,5u,0u,1u},
 {0x2fbd68u,0x2fbd78u,0x2fbd90u,0x2fbd98u,0x2fbda0u,0x2fbda8u,0x2fbdb8u,0x2fbdc0u,0x2fbdc8u,0x2fbd30u,0x2fbd48u,0x2f12a8u,0x48u,0x2d3e70u,0xd4u,0x50u,0xd0u,0x70u,0xb0u,0xb8u,0xc0u,0x2fbdd0u,0x2fbdd8u,0x9d98u,0x9da0u,0xfcu,0x100u,0x104u,0u,4u,0u,1u}
};
// The first C01547 result is retained at its disc-specific absolute self offset;
// its immediately repeated call is present in the listing but its result is discarded.
constexpr uint32_t c01547ResultOffset[5]={0u,0xf0u,0u,0x124u,0xf0u};
constexpr uint32_t c01316PartFirst[5]={0xe8u,0x138u,0xe8u,0x170u,0x138u};
constexpr uint32_t c01316PartSecond[5]={0xf8u,0x150u,0xf8u,0x188u,0x150u};
constexpr uint32_t c01316PartFirstCount[5]={4u,6u,4u,6u,6u};
constexpr uint32_t c01316PartSecondCount[5]={6u,8u,6u,8u,8u};
constexpr uint32_t c01316ZeroStart[5]={0xd0u,0x120u,0xd0u,0x158u,0x120u};
constexpr uint32_t c01316PrimaryCount[5]={10u,12u,10u,13u,12u};
constexpr uint32_t c01316PairCount[5]={5u,6u,5u,8u,6u};
constexpr uint32_t c01316PairFirst[5]={0x64u,0xa4u,0x64u,0xc8u,0xa4u};
constexpr uint32_t c01316PairSecond[5]={0x3cu,0x44u,0x3cu,0x48u,0x44u};
}
void C01316(gptr<void> self)
{
 const auto &c=d[GA2_DISC];const uint32_t p=self.addr;
 ::ga2::GuestFrame f(c.frameSize);
 for(uint32_t i=0;i<8u;i++)w114::save(f,c.saveBase+8u*i,16u+i);w114::save(f,c.fpSave,30u);w114::save(f,c.raSave,w114::kRa);
 store<float>(f.addr()+c.f20Save,::ga2::g_env.ctx->f[20]);
 (void)C00225(gptr<uint32_t>(f.addr()),gptr<const char>(c.path),gptr<void>(0u),1u,0u);
 const uint32_t reader=f.addr()+0x10u;CIdxRead_CIdxRead(gptr<void>(reader));
 const auto list=C00059(8u);Common_ListInit(list);store<uint32_t>(p+4u,list.addr);
 (void)C00234(gptr<void>(reader),gptr<const char>(c.file),1u);
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section));
 const auto suffix=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(c.key),gptr<const char>(0u));
 for(uint32_t i=0;i<c01316PrimaryCount[GA2_DISC];i++)store<uint32_t>(p+0x14u+4u*i,C00191(CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i),gptr<const char>(0u)),suffix.addr).addr);
 CIdxRead_CloseSection(gptr<CIdxRead>(reader));
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section2));
 const auto suffix2=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(c.key),gptr<const char>(0u));
 for(uint32_t i=0;i<c01316PairCount[GA2_DISC];i++)for(uint32_t j=0;j<2u;j++){const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i*10u+10u+j),gptr<const char>(0u));store<uint32_t>(p+c01316PairFirst[GA2_DISC]+8u*i+4u*j,path.addr&&load<uint8_t>(path.addr)!=0u?C00191(path,suffix2.addr).addr:0u);}
 CIdxRead_CloseSection(gptr<CIdxRead>(reader));
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section3));
 const auto suffix3=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(c.key),gptr<const char>(0u));
 for(uint32_t i=0;i<c01316PairCount[GA2_DISC];i++)for(uint32_t j=0;j<2u;j++){const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i*10u+10u+j),gptr<const char>(0u));store<uint32_t>(p+c01316PairSecond[GA2_DISC]+8u*i+4u*j,path.addr&&load<uint8_t>(path.addr)!=0u?C00191(path,suffix3.addr).addr:0u);}
 CIdxRead_CloseSection(gptr<CIdxRead>(reader));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section3+8u));
 const auto suffixExtra=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(c.key),gptr<const char>(0u));
 for(uint32_t i=0;i<c01316PairCount[GA2_DISC];i++)for(uint32_t j=0;j<2u;j++){const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),static_cast<int32_t>(i*10u+10u+j),gptr<const char>(0u));store<uint32_t>(p+(GA2_DISC==3u?0x88u:0x74u)+8u*i+4u*j,path.addr&&load<uint8_t>(path.addr)!=0u?C00191(path,suffixExtra.addr).addr:0u);}
 CIdxRead_CloseSection(gptr<CIdxRead>(reader));
#endif
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section4));
 const auto path=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),0,gptr<const char>(0u));store<uint32_t>(p+0x10u,C00546(list,path,0u,0u).addr);CIdxRead_CloseSection(gptr<CIdxRead>(reader));
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section5));store<int32_t>(p+c.bgmIndex,CIdxRead_GetIntFromIdx(gptr<CIdxRead>(reader),0,0));CIdxRead_CloseSection(gptr<CIdxRead>(reader));
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.section6));const auto base=CIdxRead_GetStrPtrFromKey(gptr<CIdxRead>(reader),gptr<const char>(c.key),gptr<const char>(0u));
 for(int32_t i=0;i<2;i++)store<uint32_t>(p+8u+4u*static_cast<uint32_t>(i),C00581(list,CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),i,gptr<const char>(0u)),base,0u,0u).addr);
 CIdxRead_CloseSection(gptr<CIdxRead>(reader));
 for(uint32_t i=0;i<c01316PartFirstCount[GA2_DISC];i++)store<uint32_t>(p+c01316PartFirst[GA2_DISC]+4u*i,Cg_FindPart(list,gptr<void>(load<uint32_t>(p+8u)),static_cast<int32_t>(load<uint32_t>(c.table4+4u*i))).addr);
 for(uint32_t i=0;i<c01316PartSecondCount[GA2_DISC];i++)store<uint32_t>(p+c01316PartSecond[GA2_DISC]+4u*i,Cg_FindPart(list,gptr<void>(load<uint32_t>(p+0xcu)),static_cast<int32_t>(load<uint32_t>(c.table6+4u*i))).addr);
 uint32_t scenePtr=load<uint32_t>(c.sceneSlot);if(!scenePtr){scenePtr=C00059(0x20u).addr;Game_InitGalaxyScene_C00986(gptr<void>(scenePtr));store<uint32_t>(c.sceneSlot,scenePtr);}
 const uint32_t obj=load<uint32_t>(scenePtr+0x1cu);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1)
 constexpr unsigned order[]={51,48,49,50};
#elif GA2_DISC_IS(MUGEN_2)
 constexpr unsigned order[]={49,50,48,51};
#else
 constexpr unsigned order[]={48,49,50,51};
#endif
 const auto scene=gptr<void>(obj);
 for(unsigned i=0;i<4u;++i){
  const int32_t value=order[i]==51?Game_ReadObjectWord_C01551(scene):
      order[i]==48?Game_ReadObjectWord_C01548(scene):
      order[i]==49?Game_ReadObjectWord_C01549(scene):Game_ReadObjectWord_C01550(scene);
  store<int32_t>(p+0x94u+c.sceneOffset+4u*i,value);
 }
 store<int32_t>(p+0xa4u+c.sceneOffset,C01552(gptr<void>(obj)));
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
 store<int32_t>(p+c01547ResultOffset[GA2_DISC],Game_GetWordAtOffsetOrMinusOne_C01547(gptr<void>(obj)));
 (void)Game_GetWordAtOffsetOrMinusOne_C01547(gptr<void>(obj));
#endif
 for(uint32_t i=0;i<5u;i++)store<uint32_t>(p+c01316ZeroStart[GA2_DISC]-4u*i,0u);
 store<uint32_t>(p+c.selectOffset,1u);
 store<uint32_t>(p+c.pairOffset,0xffffffffu);
 store<uint32_t>(p+c.thirdOffset,3u);
 store<uint32_t>(p+c.thirdOffset+4u,0u);
 if(c.fourthOffset)store<uint32_t>(p+c.fourthOffset+4u,0u);
 // Resolve the selected state row from the second IDX file. The original walks IDs until GetIntsFromIdx no longer returns the disc's complete row width.
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(reader),gptr<const char>(c.stateFile));
 const auto transitionPath=CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead>(reader),0,gptr<const char>(0u));
 const uint32_t transitionReader=f.addr()+0x30u;CIdxRead_CIdxRead(gptr<void>(transitionReader));
 (void)C00234(gptr<void>(transitionReader),transitionPath,1u);
 (void)CIdxRead_OpenSection(gptr<CIdxRead>(transitionReader),gptr<const char>(c.stateData));
 const uint32_t packed=load<uint32_t>(obj+c.packedOffset);const int32_t packedHi=static_cast<int32_t>(packed)>>16;const uint32_t packedLo=packed&0xffffu;
 const int32_t mode=load<int32_t>(obj+c.modeOffset);const uint32_t scratch=f.addr()+0x50u;
 for(int32_t id=0;;++id){const int32_t n=CIdxRead_GetIntsFromIdx(gptr<CIdxRead>(transitionReader),id,gptr<int32_t>(scratch),static_cast<int32_t>(c.recordCount));if(n!=static_cast<int32_t>(c.recordCount))break;
  const int32_t first=load<int32_t>(scratch),second=load<int32_t>(scratch+4u);if((first==0&&second==0)||first!=packedHi||static_cast<uint32_t>(second)!=packedLo)continue;
  // All five listings store the matching candidate index before the mode-2 branch.
  store<int32_t>(p+c.selectOffset,id);
  if(mode!=2)break;
  for(int32_t next=id+1;;++next){
  const int32_t extra=CIdxRead_GetIntsFromIdx(gptr<CIdxRead>(transitionReader),next,gptr<int32_t>(scratch),static_cast<int32_t>(c.recordCount));if(extra!=static_cast<int32_t>(c.recordCount))break;
  const int32_t action=load<int32_t>(scratch+0x0cu);bool enabled=false;
  if(c.gateAddr){enabled=action==0||(load<uint32_t>(c.gateAddr)&0x40u)!=0u;}
  else {const uint32_t flags=load<uint32_t>(obj+(GA2_DISC==4u?0x10u:0x0cu));uint32_t mask=0u;
   if(GA2_DISC==1u||GA2_DISC==4u){constexpr uint32_t masks[8]={0u,1u,2u,4u,8u,0x10u,0x20u,0x80u};if(action>=1&&action<=7)mask=masks[static_cast<uint32_t>(action)];}
   else {constexpr uint32_t masks[7]={0u,0x4000u,0x8000u,0x10000u,0x20000u,0x40000u,0x80000u};if(action>=1&&action<=6)mask=masks[static_cast<uint32_t>(action)];}
   enabled=mask==0u||(flags&mask)!=0u;
  }
  if(enabled){const uint32_t firstExtra=load<uint32_t>(scratch),secondExtra=load<uint32_t>(scratch+4u);store<uint32_t>(p+c.pairOffset,(firstExtra<<16)|secondExtra);store<uint32_t>(p+c.thirdOffset,load<uint32_t>(scratch+8u));if(c.fourthOffset)store<uint32_t>(p+c.fourthOffset,load<uint32_t>(scratch+(c.recordCount==5u?0x10u:0x0cu)));break;}
  if(c.gateAddr)break;
  }
  break;
 }
 CIdxRead_CloseSection(gptr<CIdxRead>(transitionReader));CIdxRead_Delete_C00251(gptr<void>(transitionReader),2u);
 // The five timing words are unsigned on Mugen/Eigou and signed on the two Zettai-family listings.
 for(uint32_t i=0;i<5u;i++) { const uint32_t at=p+0x94u+c.sceneOffset+4u*i; const uint32_t v=load<uint32_t>(at); if((GA2_DISC==0u||GA2_DISC==2u)?static_cast<int32_t>(v)>=999999999: v>=999999999u)store<uint32_t>(at,999999999u); }
 store<int32_t>(p+0xd4u+c.tailOffset,-1);store<float>(p+0xbcu+c.tailOffset,1.0f);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
 C06766(self);
#else
 C01320(self);
#endif
 store<uint32_t>(p,1u);
 (void)Cg_SetVisible(gptr<void>(load<uint32_t>(p+4u)),gptr<void>(load<uint32_t>(p+0x10u)),1);
 (void)Cg_Start(0.0f,gptr<void>(load<uint32_t>(p+4u)),gptr<void>(load<uint32_t>(p+8u)),1);
 (void)Game_SwitchBgmAtFullVolume_C00695(gptr<void>(load<uint32_t>(c.bgmSlot)),load<int32_t>(p+c.bgmIndex),0u,0.0f,0.0f);
 CIdxRead_CloseSection(gptr<CIdxRead>(reader));
 CIdxRead_Delete_C00251(gptr<void>(reader),2u);Common_ReleaseIndexAndMaybeFree_C00226(gptr<void>(f.addr()),2u);
 ::ga2::g_env.ctx->f[20]=load<float>(f.addr()+c.f20Save);
}
GA2_END_DISC_NS
