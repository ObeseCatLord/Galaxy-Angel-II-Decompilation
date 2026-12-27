// Synthetic parsed index and real AXO cache for C03915.
#include "ga2gen.h"
#include "ga2/data_addr_wave_t172.h"
#include "ga2/data_addr_wave_t36.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t216.h"
#include "ga2/data_addr_wave_t237.h"
#include "ga2/data_addr_wave_t9.h"
#include "w_t157_support.h"
#include "w_t181_support.h"
#include "w_t44_idx_env.h"
#include <cstring>
#include <string>

GA2_BEGIN_DISC_NS
namespace tests { namespace {
using namespace ::t115test;
using ::ga2::gptr;
using ::ga2::load;
constexpr uint32_t entry[]{0x1f4698u,0x20dad8u,0x1f6150u,0x21a100u,0x20e838u};
constexpr uint32_t dbslot[]{0x2d4820u,0x2f0e70u,0x2d6320u,0x2ff000u,0x2f1f30u};
constexpr uint32_t ownerSlot[]{0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t dbsection[]{0x2e5bf0u,0x3032f0u,0x2e7890u,0x311b30u,0x304770u};
constexpr uint32_t floorSlot[]{0x2cdb2cu,0x2ea15cu,0x2cf64cu,0x2f825cu,0x2eb20cu};
constexpr uint32_t baseSlot[]{0x2cdb30u,0x2ea160u,0x2cf650u,0x2f8260u,0x2eb210u};
constexpr uint32_t labelsSection[]{0x2e5a80u,0x303180u,0x2e7720u,0x3119c0u,0x304600u};
constexpr uint32_t labelsKey[]{0x2e5a60u,0x303160u,0x2e7700u,0x3119a0u,0x3045e0u};
constexpr uint32_t format[]{0x2e5a88u,0x303188u,0x2e7728u,0x3119c8u,0x304608u};
constexpr uint32_t sectionFormat[]{0x2cdb34u,0x2ea164u,0x2cf654u,0x2f8264u,0x2eb214u};
constexpr uint32_t textureKey[]{0x2cdb28u,0x2ea158u,0x2cf648u,0x2f8258u,0x2eb208u};
constexpr uint32_t self=0x00d00000u, db=0x00d01000u, owner=0x00d02000u,
 manager=0x00d03000u, head=0x00d03100u, nodes=0x00d04000u,
 axos=0x00d05000u, clumps=0x00d06000u, texture=0x00d07000u,
 header=0x00d08000u, named=0x00d08100u, name=0x00d08200u, data=0x00d10000u;
void literal(uint32_t p,const std::string &s) { std::memcpy(mem(p),s.c_str(),s.size()+1u); }

void seed(Env &e)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    seedHeap(kData_Heap_Default,0x01000000u,0x40000u);
    t44idx::setupLibc(); strtodenv::seedDivisionTables(); t157test::seedStdio();
    literal(format[GA2_DISC],"%s%s");
    constexpr uint32_t fmtText=0x00d09100u, primaryText=0x00d09120u;
    literal(fmtText,"T%d_%d"); literal(primaryText,"PRIMARY");
    put32(sectionFormat[GA2_DISC],fmtText); put32(textureKey[GA2_DISC],primaryText);
    literal(dbsection[GA2_DISC],"DB");
    literal(labelsSection[GA2_DISC],"LABELS");
    literal(labelsKey[GA2_DISC],"BASE");
    constexpr uint32_t floorText=0x00d09000u, baseText=0x00d09020u;
    literal(floorText,"FLOOR"); literal(baseText,"BASE");
    put32(floorSlot[GA2_DISC],floorText); put32(baseSlot[GA2_DISC],baseText);
    t44idx::buildTable({{"DB",{{"#0","index"}}}});
    put32(db+0x150u,t44idx::kReader); put32(dbslot[GA2_DISC],db);

    std::string index="[FLOOR]\nBASE=floor/\n#0=north\n#1=east\n#2=south\n#3=west\n"
                      "[LABELS]\nBASE=texture\n";
    for(unsigned i=0;i<6u;++i) index+="#"+std::to_string(i)+"=texture\n";
    index+="[PRIMARY]\nBASE=floor/\n";
    for(unsigned i=0;i<12u;++i) index+="#"+std::to_string(i)+"=north\n";
    for(unsigned i=100;i<112u;++i) index+="#"+std::to_string(i)+"=absent\n";
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,named);
    put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u); put32(named,name); put32(named+4u,0u);
    put32(named+8u,static_cast<uint32_t>(index.size())); put32(named+12u,0u);
    literal(name,"index"); literal(data,index);
    put32(kData_Word_TextFd_t205,0xffffffffu);

    put32(ownerSlot[GA2_DISC],owner); put32(owner+4u,manager);
    put32(manager+8u,head); put32(manager+0xcu,4u);
    auto node=[](uint32_t i){return nodes+i*0x100u;};
    // North root, east left, south right, west right of south.
    put32(head+4u,node(0)); put32(head+8u,node(1)); put32(head+0xcu,node(3));
    constexpr const char *keys[]{"floor/north","floor/east","floor/south","floor/west"};
    for(uint32_t i=0;i<4u;++i) {
        uint32_t n=node(i);
        put32(n,i==3u?0u:1u); // red=0, black=1
        put32(n+4u,i==0u?head:i==3u?node(2):node(0));
        put32(n+8u,i==0u?node(1):0u);
        put32(n+0xcu,i==0u?node(2):i==2u?node(3):0u);
        literal(n+0x10u,keys[i]); mem(n)[0x51u]=static_cast<uint8_t>(std::strlen(keys[i]));
        put32(n+0x58u,axos+i*0x100u);
        put32(axos+i*0x100u+4u,clumps+i*0x100u);
        put32(clumps+i*0x100u+0x1cu,0u);
    }
    put32(kData_NodeList_7fb700,texture+0x1cu);
    put32(texture+0x1cu,kData_NodeList_7fb700);
    put32(texture+0x18u,1u); put16(texture+0x54u,16u); put16(texture+0x56u,8u);
    literal(texture+0x34u,"texture");
    std::memset(mem(self),0xa5,0x400u);
    for(uint32_t i=0;i<4u;++i) put32(self+4u+4u*i,0u);
}
void check(bool guest,uint32_t mode)
{
    Env e; GA2T_CHECK(e.ok); if(!e.ok) return;
    seed(e); const uint32_t sp=get(e.ctx,29u); const float f20=e.ctx.f[20];
    (void)invoke<&Game_LoadRamblingRenderFloorRecords_C03915>(e,guest,entry[GA2_DISC],gptr<void>(self),mode);
    GA2T_CHECK(get(e.ctx,29u)==sp && e.preserved());
    GA2T_CHECK(e.ctx.f[20]==f20);
    GA2T_CHECK(load<uint32_t>(self)==4u && load<uint32_t>(self+0x14u)==0u && load<uint32_t>(self+0x58u)==mode);

    for(uint32_t i=0;i<4u;++i) {
        uint32_t r=load<uint32_t>(self+4u+4u*i);
        GA2T_CHECK(r!=0u);
        if(!r) continue;
        GA2T_CHECK(load<uint32_t>(r+0x10u)==axos+i*0x100u);
        GA2T_CHECK(load<uint32_t>(r+0x324u)==(i<3u?load<uint32_t>(self+8u+4u*i):0u));
        GA2T_CHECK(load<uint32_t>(r+0x0cu)==0x3f800000u);
        GA2T_CHECK(load<float>(r+4u)==static_cast<float>(i)*-20.0f);
    }
    for(uint32_t i=0;i<16u;++i) GA2T_CHECK(load<uint32_t>(self+0x18u+4u*i)==0u);
}
}
int runW627C03915()
{
    const int before=counters().failures;
    for(bool guest:{false,true}) for(uint32_t mode:{0u,7u}) check(guest,mode);
    return counters().failures-before;
}
GA2T_REGISTER(runW627C03915);
}
GA2_END_DISC_NS
