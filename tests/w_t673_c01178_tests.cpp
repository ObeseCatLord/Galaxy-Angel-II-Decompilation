#include "ga2gen.h"
#include "w_t181_support.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <string>
#include <vector>

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_2)
GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x00960000u,manager=0x00961000u,scene=0x00962000u,sub=0x00963000u;
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t entry=0x001471c8u,managerSlot=0x002b6688u,sceneSlot=0x002d3be8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t entry=0x0014a000u,managerSlot=0x002d2b88u,sceneSlot=0x002f01e8u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t entry=0x00147a70u,managerSlot=0x002b8188u,sceneSlot=0x002d56e8u;
#else
constexpr uint32_t entry=0x0014abc8u,managerSlot=0x002d3c08u,sceneSlot=0x002f12a8u;
#endif
#if GA2_DISC_IS(ZETTAI)
constexpr uint32_t section=0x2dd8a0u,baseKey=0x2dd6d8u,node0=0x2dd8a8u,node1=0x2dd8b0u,node2=0x2dd8b8u,recordSection=0x2dd8c0u,recordKey=0x2dd8c8u;
#elif GA2_DISC_IS(MUGEN_1)
constexpr uint32_t section=0x2fa310u,baseKey=0x2fa148u,node0=0x2fa318u,node1=0x2fa320u,node2=0x2fa328u,recordSection=0x2fa330u,recordKey=0x2fa338u;
#elif GA2_DISC_IS(MUGEN_2)
constexpr uint32_t section=0x2df450u,baseKey=0x2df2d8u,node0=0x2df458u,node1=0x2df460u,node2=0x2df468u,recordSection=0x2df470u,recordKey=0x2df478u;
#else
constexpr uint32_t section=0x2fb600u,baseKey=0x2fb478u,node0=0x2fb608u,node1=0x2fb610u,node2=0x2fb618u,recordSection=0x2fb620u,recordKey=0x2fb628u;
#endif
void run(bool guest){
 Env e;GA2T_CHECK(e.ok);if(!e.ok)return;clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();t44idx::setupLibc();strtodenv::seedDivisionTables();t181test::seedDefaultHeap();
 t44idx::putText(section,"INPUT");t44idx::putText(baseKey,"BASE");
 t44idx::putText(node0,"ITEM0");t44idx::putText(node1,"ITEM1");t44idx::putText(node2,"ITEM2");
 t44idx::putText(recordSection,"ROWS");t44idx::putText(recordKey,"LIMIT");
 std::vector<t44idx::Entry> first{{std::string(reinterpret_cast<const char*>(mem(baseKey))),"base/"},
  {std::string(reinterpret_cast<const char*>(mem(node0))),"cover.zzz"},
  {std::string(reinterpret_cast<const char*>(mem(node1))),"scene.zzz"},
  {std::string(reinterpret_cast<const char*>(mem(node2))),"music.zzz"}};
 for(int i=0;i<40;++i)first.push_back({"#"+std::to_string(i),""});
 std::vector<t44idx::Entry> rows{{std::string(reinterpret_cast<const char*>(mem(recordKey))),"73"},
  {"#0","17"},{"#1","row-one"},{"#10","29"},{"#11","row-two"}};
 CIdxRead_CIdxRead(gptr<void>(t44idx::kReader));
 t44idx::buildTable({{std::string(reinterpret_cast<const char*>(mem(section))),std::move(first)},
                      {std::string(reinterpret_cast<const char*>(mem(recordSection))),std::move(rows)}});
 put32(managerSlot,manager);put32(sceneSlot,scene);put32(scene+0x1cu,sub);
 std::memset(mem(self),0,0x180u);put32(self+4u,manager);put32(self+0x34u,0x00964000u);
 put32(self+0x7cu,0xfeedfaceu);put32(self+0x80u,0xfeedfaceu);put32(self+0x84u,0xfeedfaceu);put32(self+0x88u,0xfeedfaceu);
 invoke<&C01178>(e,guest,entry,gptr<void>(self),0x11223344u,manager,gptr<::ga2::types::CIdxRead>(t44idx::kReader));
 GA2T_CHECK(get32(self)==0x11223344u&&get32(self+4u)==manager&&get32(self+8u)==0u&&get32(self+0xcu)==0u);
#if GA2_DISC_IS(ZETTAI)
 GA2T_CHECK(get32(self+0x10u)==0x2d4660u);
#elif GA2_DISC_IS(MUGEN_1)
 GA2T_CHECK(get32(self+0x10u)==0x2f0cb0u);
#elif GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(self+0x10u)==0x2d6160u);
#else
 GA2T_CHECK(get32(self+0x10u)==0x2f1d70u);
#endif
 GA2T_CHECK(get32(self+0x14u)==0u&&get32(self+0x18u)==0u&&get32(self+0x1cu)==0u);
 GA2T_CHECK(get32(self+0x20u)==0u&&get32(self+0x34u)==0u);
#if GA2_DISC_IS(ZETTAI)
 GA2T_CHECK(get32(self+0x94u)==2u&&get32(self+0x90u)==0u&&get32(self+0x98u)==0u);
 const uint32_t rowTable=get32(self+0x9cu);
#elif GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(self+0x90u)==2u&&get32(self+0x8cu)==0u&&get32(self+0x94u)==0u);
 const uint32_t rowTable=get32(self+0x98u);
#else
 GA2T_CHECK(get32(self+0x94u)==2u&&get32(self+0x90u)==0u&&get32(self+0x98u)==200u);
 const uint32_t rowTable=get32(self+0xa0u);
#endif
 GA2T_CHECK(rowTable!=0u);
 GA2T_CHECK(static_cast<int32_t>(get32(rowTable))==17&&static_cast<int32_t>(get32(rowTable+0x44u))==29);
 #if GA2_DISC_IS(ZETTAI)
 GA2T_CHECK(get32(self+0x8cu)==1u);
#elif GA2_DISC_IS(MUGEN_2)
 GA2T_CHECK(get32(self+0x88u)==1u);
#else
 GA2T_CHECK(get32(self+0x8cu)==1u&&get32(self+0x9cu)==0u);
#endif
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn&&e.preserved());
 for(unsigned i=0;i<9u;++i)GA2T_CHECK(get64(kStack-0x60u+0x10u+8u*i)==pattern(i<8u?16u+i:30u));
 GA2T_CHECK(get64(kStack-0x60u+0x58u)==kReturn);
}
}
int runW673C01178(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW673C01178);
}
GA2_END_DISC_NS
#endif
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>
#include <vector>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(EIGOU_1)
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t kSelf=0x00960000u,kManager=0x00970000u,kEntry=0x0014a998u;
void setup(Env &e){clearArena();
#ifdef runNative
 ::origcheck::readOnlyData();
#endif
 e.prepare();stubs().reset();t44idx::setupLibc();
    t44idx::putText(0x308540,"FILES"); t44idx::putText(0x3083b8,"BASE"); t44idx::putText(0x3083c8,"NAME");
    const std::string section="FILES",baseKey="BASE",nameKey="NAME";
    put32(0x18u,0u);
    constexpr uint32_t texture=0xa60000;
    put32(kData_NodeList_7fb700,texture+0x1c); put32(texture+0x1c,kData_NodeList_7fb700);
    t44idx::putText(texture+0x34,"tile"); put32(texture+0x18,4);
 std::vector<t44idx::Entry> entries{{baseKey,"synthetic/"},{nameKey,"missing.bad"}};
 for(int i=0;i<8;++i)entries.push_back({"#"+std::to_string(i),"tile"});
 for(int i=0;i<8;++i)entries.push_back({"#"+std::to_string(i+8),i==3?"":"tile"});
 t44idx::buildTable({{section,std::move(entries)}});
 std::memset(mem(kSelf),0,0xa0u);put32(kSelf+4u,kManager);put32(kManager,kManager);put32(kManager+4u,kManager);
 put32(0x002e0c08u,1u);
}
void run(bool guest){Env e;GA2T_CHECK(e.ok);if(!e.ok)return;setup(e);
 invoke<&C01178>(e,guest,kEntry,gptr<void>(kSelf),0x11223344u,kManager,gptr<::ga2::types::CIdxRead>(t44idx::kReader));
 GA2T_CHECK(get32(kSelf)==0x11223344u&&get32(kSelf+4u)==kManager&&get32(kSelf+8u)==0u&&get32(kSelf+0xcu)==0u&&get32(kSelf+0x10u)==0x2fee40u);
 GA2T_CHECK(get32(kSelf+0x14u)==0u&&get32(kSelf+0x38u)==0u);
 for(uint32_t i=0;i<8u;++i){GA2T_CHECK(get32(kSelf+0x18u+4u*i)==0u);GA2T_CHECK(get32(kSelf+0x3cu+8u*i)==0u);GA2T_CHECK(get32(kSelf+0x40u+8u*i)==0xa60000u);GA2T_CHECK(get32(kSelf+0x7cu+4u*i)==(i==3?0u:0xa60000u));}
 GA2T_CHECK(get32(kSelf+0x9cu)==0u&&get32(0x18u)==8u&&get32(0xa60018)==19u);
 GA2T_CHECK(get(e.ctx,29u)==kStack&&get(e.ctx,31u)==kReturn);
 for(unsigned i=0;i<7u;++i)GA2T_CHECK(get64(kStack-0x40u+8u*i)==pattern(16u+i));
 GA2T_CHECK(get64(kStack-8u)==kReturn&&e.preserved());
}
}
int runW673C01178Eigou1(){const int before=::ga2test::counters().failures;run(false);run(true);return ::ga2test::counters().failures-before;}
GA2T_REGISTER(runW673C01178Eigou1);
}
#endif
GA2_END_DISC_NS
