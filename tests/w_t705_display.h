#pragma once
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n4_a.h"
#include "w_t197_support.h"
#include "ga2/data_addr_n1.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_n5_d.h"
#include "ga2/data_addr_wave_t105.h"
#include "ga2/data_addr_wave_t115.h"
#include "ga2/data_addr_wave_t118.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/data_addr_wave_t161.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t181.h"
#include "ga2/data_addr_wave_t182.h"
#include "ga2/data_addr_wave_t185.h"
#include "ga2/data_addr_wave_t190.h"
#include "ga2/data_addr_wave_t192.h"
#include "ga2/data_addr_wave_t196.h"
#include "ga2/data_addr_wave_t197.h"
#include "ga2/data_addr_wave_t205.h"
#include "ga2/data_addr_wave_t6.h"
GA2_BEGIN_DISC_NS
namespace tests {
// Eigou 1 creates an additional scene child which opens a separate IDX.
inline void prepareSceneParts(uint32_t header,uint32_t entries,uint32_t data,unsigned previous)
{
    using namespace ::t115test;
    if(!GA2_DISC_IS(EIGOU_1)) return;
    put32(0x2fe2e4u,0x9a0000u);put32(0x9a0024u,0x9a1000u);
    constexpr uint32_t labels=0xa15000u, file=0x309d68u, section=0x2e755cu;
    const auto text=[](uint32_t a,const char *s){std::memcpy(mem(a),s,std::strlen(s)+1);};
    text(file,"tiles.idx"); // Sorted after selector.idx and selector.start for the binary search.
    put32(section,labels);put32(section+4u,labels+16u);put32(section+8u,labels+32u);
    text(labels,"BASE");text(labels+16u,"BASEDIR");text(labels+32u,"PARTS");
    constexpr char parts[]="[BASE]\nBASEDIR=dir/\n[PARTS]\n#0=tile.zzz\n#1=tile.zzz\n";
    text(data+0x800u,parts);
    put32(kData_NamedTables+4u,header);put32(kData_NamedTables+8u,entries);
    put32(kData_NamedTables+12u,data);put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,previous+1u);
    const auto row=entries+previous*16u;
    put32(row,file);put32(row+4u,0x800u);put32(row+8u,sizeof(parts)-1u);put32(row+12u,0u);
    constexpr uint32_t node=0x9b0000u;
    put32(kData_NodeList_7fb700,node+0x1cu);put32(kData_NodeList_7fb700+4u,node+0x1cu);
    put32(node+0x1cu,kData_NodeList_7fb700);put32(node+0x20u,kData_NodeList_7fb700);
    text(node+0x34u,"tile");
}

inline void prepareSceneDisplay(::t115test::Env &env)
{
    using namespace ::t115test;
    constexpr uint32_t kBlock=0xc10000u, kAllocator=0xc20000u, kRenderer=0xc40000u, kChunk=0xc50000u;
    constexpr uint32_t modes[]={0x2da3c8u,0x2f6bd8u,0x2dbf48u,0x304e58u,0x2f7cd8u};
    constexpr uint32_t kModes=modes[GA2_DISC];
    t197test::openPacket();
    put32(kData_PacketState_t171+4u,t197test::kPacket);
    GA2T_CHECK(env.scope.runtime.registerFunction(t197test::kRoom,&t197test::roomHandler));
    const uint32_t state = kData_Obj_Chunks_C04762;
    put32(state + 4u, kChunk);
    put32(state + 8u, 100u);
    put32(kChunk + 8u, kChunk + 0x1000u);
    put32(kData_Obj_AxlFlush_t182 + 0xcu, 0x7fffffffu);
    put32(kData_AxlBss - 0x370u, kRenderer);
    for (uint32_t o = 0; o < 0x100u; o += 4u)
        put32(kRenderer + o, stubAddress(1));
    put32(kRenderer + 0x20u, t197test::kRoom);
    put32(kRenderer + 0x3cu, stubAddress(2));
    put32(kRenderer + 0x40u, stubAddress(3));
    put32(kData_Word_7fd7f8_t118, 3u);
    for (uint32_t i = 0; i < 8u; ++i)
    {
        put32(kData_Obj_PointTables_t190 + 0x30u + 4u * i, 1u);
        put32(kData_Obj_PointTables_t190 + 0x10u + 4u * i, 4u);
        put32(kModes + 4u * i, i == 2u ? 0x12u : 2u + i);
    }
    put32(kData_Ptr_DisplayListAlloc_t197, kAllocator);
    put32(kAllocator, 0x1234abcdu);
    put32(kAllocator + 4u, stubAddress(0));
    put32(kData_Word_DisplayListTag_t197, 0x44332211u);
    stubs().results[0] = {kBlock, kBlock + 0x2000u};
    stubs().results[2] = {0x21u, 0x13u, 0x7u, 0x5u};
}
}
GA2_END_DISC_NS
