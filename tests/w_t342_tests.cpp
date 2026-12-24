// Synthetic resource and selection cases for t342.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t227.h"
#include "ga2/data_addr_n5_b.h"
#include "w_t115_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t obj=0x900000, path=0x910000, node=0x920000, queue=0x930000,
    heap=0xa00000, manager=0xb00000, db=0xb10000, array=0xb20000;
constexpr uint32_t queues[]{0x2cca74,0x2e8fc4,0x2ce594,0x2f7078,0x2ea074};
constexpr uint32_t managers[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t databases[]{0x2d4820,0x2f0e70,0x2d6320,0x2ff000,0x2f1f30};
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
}
void insertCase(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    put32(kData_NodeList_7fb700,node+0x1c);
    put32(node+0x1c,kData_NodeList_7fb700);
    put32(node+0x18,4);
    std::memcpy(mem(node+0x34),"ship",5);
    std::memcpy(mem(path),"dir/ship.agi",13);
    put32(queues[GA2_DISC],queue);
    put32(queue+8,obj); put32(queue+12,obj+8);
    invoke<&C01755>(e,guest,kAddr_C01755,gptr<const char>(path));
    GA2T_CHECK(get32(obj)==node && get32(queue+8)==obj+4 && get32(node+0x18)==5);
    invoke<&C01755>(e,guest,kAddr_C01755,gptr<const char>(path));
    GA2T_CHECK(get32(obj+4)==node && get32(queue+8)==obj+8 && get32(node+0x18)==6);
    GA2T_CHECK(!guest || e.preserved());
}
void constructCase(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    seedHeap(kData_Obj_DefaultHeap,heap,0x40000);
    put32(managers[GA2_DISC],manager);
    put32(manager+(GA2_FAMILY_IS(A)?0x660:GA2_DISC_IS(EIGOU_1)?0xc6c:0xb00),db); put32(db+0x180,5);
    put32(kData_RandomIndex,0); put32(kData_RandomState+4,37);
    const auto p=invoke<&C02546>(e,guest,kAddr_C02546,uint32_t(obj),0ull,1u,42u,77u);
    const uint32_t a=static_cast<uint32_t>(p);
    GA2T_CHECK(a>=heap && a<heap+0x40000);
    if(a>=heap && a<heap+0x40000) {
        GA2T_CHECK(get32(a+0x60)==0 && get32(a+0x64)==0x42000000 && get32(a+0x68)==0x43b40000);
        GA2T_CHECK(get32(a+0x84)==42 && get32(a+0x88)==1 && get32(a+0x8c)==3);
        GA2T_CHECK(get32(a+0x90)==obj && get32(a+0x94)==77 && get32(a+0x98)==0);
    }
    GA2T_CHECK(!guest || e.preserved());
}
void resourceCase(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    put32(databases[GA2_DISC],db);
    put32(db+0x14+0x2c,array); put32(db+0x14+0x30,array+0x28);
    put32(obj+0x48,7); put32(obj+0x9c,0);
    put32(obj+0x68,0x3f800000); put32(obj+0x6c,0x40000000);
    invoke<&C03375>(e,guest,kAddr_C03375,gptr<void>(obj),int32_t(-1),0ull);
    GA2T_CHECK(get32(obj+0x48)==4 && get32(obj+0xa0)==0xffffffff && get32(obj+0x9c)==1);
    GA2T_CHECK(get32(obj+0x5c)==0 && get32(obj+0x60)==0x3f800000 && get32(obj+0x64)==0x40000000);
    GA2T_CHECK(get32(obj+0x78)==0x3f800000 && get32(obj+0x7c)==0x40000000);
    GA2T_CHECK(get32(obj+0x68)==0 && get32(obj+0x6c)==0);
    GA2T_CHECK(!guest || e.preserved());
}
#if !GA2_DISC_IS(EIGOU_1)
void selectionCase(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    constexpr uint32_t fw[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
    put32(fw[GA2_DISC],manager); put32(manager+0x24,db);
    put32(db+0x48,array);
    const uint32_t mode=GA2_FAMILY_IS(A)?0x170:0x198;
    const uint32_t sel=GA2_FAMILY_IS(A)?0x174:0x19c;
    put32(obj+mode,0x1234); put32(obj+sel,2);
    invoke<&C06763>(e,guest,kAddr_C06763,gptr<void>(obj));
    GA2T_CHECK(get32(obj+mode)==0x1234 && get32(obj+sel)==2);
    GA2T_CHECK(!guest || e.preserved());
}
void selectionEnterCase(bool guest) {
    Env e; if(!e.ok) return; setup(e);
    constexpr uint32_t fw[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0,0x2f12a8};
    constexpr uint32_t element=0xb30000, childObject=0xb40000, table=0xb50000;
    constexpr uint32_t scene=0xc00000, flags=0xc10000, voices=0xc20000, voice=0xc30000;
    put32(fw[GA2_DISC],manager); put32(manager+0x24,element);
    put32(element,childObject); put32(element+0x48,array);
    put32(array+5*4,1); put32(childObject,table);
    vtableSlot(childObject,table,0x10,0,stubAddress(0));
    stubs().results[0]={1};
    put32(scenes[GA2_DISC],scene); put32(scene+0x1c,flags);
    put32(kData_Word_VoiceManager_t227,voices);
    for(unsigned i=0;i<24;++i) put32(voices+8+4*i,voice);
    put32(voice+8,1); // all voices busy
    constexpr uint32_t count=GA2_FAMILY_IS(A)?0x15c:0x184;
    constexpr uint32_t selected=GA2_FAMILY_IS(A)?0x174:0x19c;
    constexpr uint32_t mode=GA2_FAMILY_IS(A)?0x170:0x198;
    constexpr uint32_t entries=GA2_FAMILY_IS(A)?0xe0:0xf0;
    constexpr uint32_t limit=GA2_FAMILY_IS(A)?0x188:0x1b0;
    put32(obj+count,2); put32(obj+selected,1);
    put32(obj+entries,1); put32(obj+entries+4,2); put32(obj+limit,99);
    invoke<&C06763>(e,guest,kAddr_C06763,gptr<void>(obj));
    GA2T_CHECK(stubs().served[0]==1);
    GA2T_CHECK(get32(obj+selected)==1 && get32(obj+mode)==0);
    GA2T_CHECK(get32(obj+(GA2_FAMILY_IS(A)?0x178:0x1a0))==1);
    GA2T_CHECK(get32(obj+(GA2_FAMILY_IS(A)?0x160:0x188))==0x40490fda);
    GA2T_CHECK(!guest || e.preserved());
}

#endif
}
int runW342Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        insertCase(guest); constructCase(guest); resourceCase(guest);
#if !GA2_DISC_IS(EIGOU_1)
        selectionCase(guest); selectionEnterCase(guest);
#endif
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW342Functions);
}
GA2_END_DISC_NS
