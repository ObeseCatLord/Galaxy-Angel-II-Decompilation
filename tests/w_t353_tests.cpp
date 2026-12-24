// Synthetic scene lookup, selection, flag and render fixtures for t353.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n4_s.h"
#include "ga2/data_addr_n5_c.h"
#include "ga2/data_addr_wave_t180.h"
#include "ga2/data_addr_wave_t196.h"
#include "w_t115_support.h"
#include "w_t172_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t object=0x900000, scene=0x910000, data=0x920000,
    records=0x940000, output=0x950000, game=0x960000, node=0x970000,
    header=0x980000, path=0x990000, condition=0x9a0000;
constexpr uint32_t sceneSlots[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
void seed353(Env &env) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
    std::memset(mem(object),0,0x200);
    std::memset(mem(scene),0,0x40);
    std::memset(mem(data),0,0x9000);
    std::memset(mem(records),0,0x400);
    std::memset(mem(output),0,0x400);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1c,data);
}
void lookup353(bool guest) {
    Env env; if(!env.ok) return;
    seed353(env);
    constexpr uint32_t games[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
    constexpr uint32_t offset=GA2_DISC_IS(EIGOU_1)?0x4d8:GA2_FAMILY_IS(A)?0x430:0x438;
    std::memset(mem(game),0,0x800); std::memset(mem(node),0,0x60);
    std::memset(mem(header),0,0x10);
    put32(games[GA2_DISC],game);
    put32(game+offset+8,header);
    put32(header+4,node);
    std::memcpy(mem(path),"sample",7);
    std::memcpy(mem(node+0x10),"sample",7);
    put32(node+0x58,records);
    put32(output,0x1234);
    invoke<&Game_FindCurrentModelCol_C01796>(env,guest,kAddr_Game_FindCurrentModelCol_C01796,
        gptr<uint32_t>(output),gptr<const char>(path));
    GA2T_CHECK(get32(output)==records);
    GA2T_CHECK(get32(header+4)==node && get32(node+0x58)==records);
    GA2T_CHECK(!guest || env.preserved());
}
void flags353(bool guest) {
    Env env; if(!env.ok) return;
    seed353(env);
    constexpr uint32_t first=GA2_FAMILY_IS(A)?0x50:0x5c;
    constexpr uint32_t second=GA2_FAMILY_IS(A)?0x80:0x8c;
    constexpr uint32_t half1=GA2_FAMILY_IS(A)?0x74:0x80;
    constexpr uint32_t half2=GA2_FAMILY_IS(A)?0xa4:0xb0;
    constexpr uint32_t third=GA2_FAMILY_IS(A)?0xd8:GA2_DISC_IS(EIGOU_1)?0xe8:0xe4;
    constexpr uint32_t half3=GA2_FAMILY_IS(A)?0xcc:GA2_DISC_IS(EIGOU_1)?0xdc:0xd8;
    constexpr uint32_t wordOff=GA2_DISC_IS(ZETTAI)?0x5c54:GA2_DISC_IS(MUGEN_1)?0x7324:
        GA2_DISC_IS(MUGEN_2)?0x5c5c:GA2_DISC_IS(EIGOU_1)?0x769c:0x7328;
    put32(object+4,2); put32(object+8,5);
    auto evaluate=[&](int64_t index) {
        return invoke<&Game_EvaluateSceneFlags_C04107>(env,guest,kAddr_Game_EvaluateSceneFlags_C04107,
            gptr<void>(object),index);
    };
    GA2T_CHECK(evaluate(1)==0 && evaluate(6)==0);
    GA2T_CHECK(evaluate(0x100000002LL)==0 && evaluate(-0x100000000LL)==0);
    put16(object+half1,1); put16(object+half2,1); put16(object+half3,1);
    put32(object+half1+8,3); put32(object+half3+8,4);
    GA2T_CHECK(evaluate(2)==15u);
    put32(data+wordOff+0x100,1u<<3);
    GA2T_CHECK(evaluate(5)==13u);
    put32(data+wordOff+0x100,(1u<<3)|(1u<<4));
    GA2T_CHECK(evaluate(3)==5u);
    // The third flag depends on the first flag, even with the same halfword set.
    put32(data+wordOff+0x100,0);
    put16(object+0x14,0xffff);
    GA2T_CHECK(evaluate(2)==10u);
    put16(object+0x14,0);
    // Invalid condition kind rejects the first and second predicates.
    std::memset(mem(condition),0,0x20); put32(condition,99);
    put32(object+first,condition); put32(object+second,condition); put32(object+third,condition);
    put32(data+wordOff+0x100,0);
    GA2T_CHECK(evaluate(3)==0u);
    put16(object+0x14,0xffff);
    GA2T_CHECK(evaluate(3)==0u);
    GA2T_CHECK(!guest || env.preserved());
}
#if !GA2_FAMILY_IS(A)
void selection353(bool guest) {
    Env env; if(!env.ok) return;
    seed353(env);
    constexpr bool extended=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t count=extended?0xe0:0xc0, out=extended?0xf8:0xd8,
        entries=extended?0x108:0xe8, selected=extended?0xdc:0xbc;
    constexpr uint32_t bank[]{0,0x2d93b4,0,0x2e7434,0x2da45c};
    constexpr uint32_t dataBias=extended?0xc:GA2_DISC_IS(MUGEN_1)?0x14:0x18;
    constexpr uint32_t lower=extended?0x1530:0x11f0, upper=extended?0x1830:0x14f0;
    constexpr uint32_t firstA=extended?0x16b0:0x1370, firstB=extended?0x1770:0x1430;
    constexpr uint32_t secondA=extended?0x19b0:0x1670, secondB=extended?0x1a70:0x1730;
    put32(bank[GA2_DISC],0);
    put32(object+count,2); put32(object+selected,1);
    put32(object+out,output); put32(object+entries,records);
    constexpr uint32_t stride=extended?0xbc:GA2_DISC_IS(MUGEN_1)?0xa0:0xb8;
    constexpr uint32_t outStride=0x8c;
    put32(records+(extended?0x18:0x14),0);
    put32(records+stride+(extended?0x18:0x14),1);
    put32(data+dataBias+lower,12); put32(data+dataBias+lower+4,0);
    put32(data+dataBias+upper,3); put32(data+dataBias+upper+4,0xffffffff);
    put16(data+dataBias+firstA,1); put16(data+dataBias+firstB,0);
    put16(data+dataBias+secondA,1); put16(data+dataBias+secondB,0);
    put32(object+0xc+0x50,0);
    invoke<&Game_RefreshSceneSelection_C01144>(env,guest,kAddr_Game_RefreshSceneSelection_C01144,gptr<void>(object));
    GA2T_CHECK(get32(output)==0 && get32(output+outStride)==1);
    GA2T_CHECK(get32(output+4)==12 && get32(output+8)==3);
    GA2T_CHECK(get32(output+outStride+4)==0 && get32(output+outStride+0x60)==0);
#if GA2_DISC_IS(EIGOU_1)
    // Modes 2 and 3 select the final two reference slots on this disc.
    put32(records+0x10,2);
    put32(object+0xc+0x90+12*4,0x1234);
    put32(object+0xc+0x50+12*4,0x5678);
    invoke<&Game_RefreshSceneSelection_C01144>(env,guest,kAddr_Game_RefreshSceneSelection_C01144,gptr<void>(object));
    GA2T_CHECK(get32(output+0x64)==0x1234 && get32(output+0x60)==0x5678);
    put32(records+0x10,3);
    put32(object+0xc+0x90+14*4,0x2345);
    put32(object+0xc+0x50+14*4,0x6789);
    invoke<&Game_RefreshSceneSelection_C01144>(env,guest,kAddr_Game_RefreshSceneSelection_C01144,gptr<void>(object));
    GA2T_CHECK(get32(output+0x64)==0x2345 && get32(output+0x60)==0x6789);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
#endif
void render353(bool guest) {
    Env env; if(!env.ok) return;
    seed353(env);
    constexpr uint32_t rootSlots[]{0x2b6640,0x2d2b40,0x2b8140,0x2e0bc0,0x2d3bc0};
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0x2fe2e4,0x2f12a4};
    constexpr uint32_t counters[]{0x2cdb18,0x2ea148,0x2cf638,0x2f8248,0x2eb1f8};
    constexpr uint32_t root=0x9b0000, views=0x9c0000, view=0x9d0000, lights=0x9e0000,
        framework=0x9f0000, textures=0xa00000, packet=0xa10000;
    std::memset(mem(root),0,0x40); std::memset(mem(views),0,0x40);
    std::memset(mem(view),0,0x100); std::memset(mem(lights),0,0xa0);
    std::memset(mem(framework),0,0x100);
    put32(rootSlots[GA2_DISC],root); put32(root+0xc,views); put32(root+8,lights);
    put32(views,view); put32(views+0x18,0); put32(lights+0x90,0);
    put32(view+0xc0,floatBitsOf(1.f)); put32(view+0xc4,floatBitsOf(1.f));
    put32(frameworks[GA2_DISC],framework);
    constexpr uint32_t width=GA2_FAMILY_IS(A)?0xb4:0xb8;
    put32(framework+width,640); put32(framework+width+4,448);
    t172test::openPacketState(packet);
    put32(Axl_GetStateMember().addr+8,640); put32(Axl_GetStateMember().addr+0xc,448);
    put32(kData_BlockTable_7f96e8+0x2004,0);
    put16(kData_BlockTable_7f96e8+0x2008,2);
    put16(kData_BlockTable_7f96e8+0x200a,0x100);
    put16(kData_BlockTable_7f96e8+0x200c,2);
    put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
    put32(kData_NodeList_7fb700+4,kData_NodeList_7fb700);
    AxlFixedMemPool_Init(gptr<void>(kData_TexPool),textures,0x60*8,0x60);
    put32(counters[GA2_DISC],99); put32(counters[GA2_DISC]+4,99);
    invoke<&Game_RenderSceneGroups_C03917>(env,guest,kAddr_Game_RenderSceneGroups_C03917,gptr<void>(object));
    GA2T_CHECK(get32(counters[GA2_DISC])==0 && get32(counters[GA2_DISC]+4)==0);
    GA2T_CHECK(get32(views+0x18)==0 && get32(lights+0x90)==0);
    // Two models enter the same depth list; inactive events skip drawing it.
    constexpr uint32_t nearModel=0xa20000, farModel=0xa21000, masks=0xa30000;
    std::memset(mem(nearModel),0,0x140); std::memset(mem(farModel),0,0x140);
    std::memset(mem(masks),0,0x100);
    std::memset(mem(view+0x20),0,0x40);
    for(uint32_t i=0;i<4;++i) put32(view+0x20+0x14*i,floatBitsOf(1.f));
    put32(object,2); put32(object+4,condition); put32(object+8,condition+0x400);
    std::memset(mem(condition),0,0x800);
    put32(condition+4,floatBitsOf(10.f)); put32(condition+0x404,floatBitsOf(20.f));
    put32(object+0x18,farModel); put32(object+0x1c,nearModel); put32(object+0x58,masks);
    put32(farModel+0x34,floatBitsOf(1.f)); put32(nearModel+0x34,floatBitsOf(1.f));
    put32(farModel+0x38,floatBitsOf(5.f)); put32(nearModel+0x38,floatBitsOf(3.f));
    put32(farModel+0x3c,floatBitsOf(1.f)); put32(nearModel+0x3c,floatBitsOf(1.f));
    invoke<&Game_RenderSceneGroups_C03917>(env,guest,kAddr_Game_RenderSceneGroups_C03917,gptr<void>(object));
    GA2T_CHECK(get32(farModel+0x120)==floatBitsOf(5.f) && get32(nearModel+0x120)==floatBitsOf(3.f));
    GA2T_CHECK(get32(farModel+0x48)==nearModel+0x48 && get32(nearModel+0x4c)==farModel+0x48);
    // The list is descending regardless of input order.
    put32(object+0x18,nearModel); put32(object+0x1c,farModel);
    invoke<&Game_RenderSceneGroups_C03917>(env,guest,kAddr_Game_RenderSceneGroups_C03917,gptr<void>(object));
    GA2T_CHECK(get32(farModel+0x48)==nearModel+0x48 && get32(nearModel+0x4c)==farModel+0x48);
    // Equal depths retain insertion order.
    put32(object+0x18,farModel); put32(object+0x1c,nearModel);
    put32(nearModel+0x38,floatBitsOf(5.f));
    invoke<&Game_RenderSceneGroups_C03917>(env,guest,kAddr_Game_RenderSceneGroups_C03917,gptr<void>(object));
    GA2T_CHECK(get32(farModel+0x48)==nearModel+0x48 && get32(nearModel+0x4c)==farModel+0x48);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW353Functions() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        lookup353(guest); flags353(guest);
#if !GA2_FAMILY_IS(A)
        selection353(guest);
#endif
        render353(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW353Functions);
}
GA2_END_DISC_NS
