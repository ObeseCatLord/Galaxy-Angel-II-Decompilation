// Synthetic scene initialization, texture cache and model snapshot cases.
#include "ga2gen.h"
#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_a.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t37.h"
#include "ga2/data_addr_wave_t171.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t205.h"
#include "w_t115_support.h"
#include "w_t44_idx_env.h"
#include "w_t157_support.h"
#include <cstring>

GA2_BEGIN_DISC_NS
namespace tests {
namespace {
using namespace ::t115test;
using ::ga2::gptr;
constexpr uint32_t self=0x9d0000u, path=0x9e0000u, node=0x920000u, header=0x930000u,
    data=0x940000u, second=0x950000u, heap=0x960000u, block=0xb00000u, pool=0xa10000u;
constexpr uint32_t idx[]{0x2deca0u,0x2fb9b8u,0x2e0948u,0x309d68u,0x2fcdd0u};
constexpr uint32_t strings[]{0x2bcfa4u,0x2d94bcu,0x2beac0u,0x2e755cu,0x2da560u};
constexpr uint32_t hook[]{0x2b64d0u,0x2d29d0u,0x2b7fd0u,0x2e0a50u,0x2d3a50u};
constexpr uint32_t fmt[]{0x2dd768u,0x2fa1d8u,0x2df318u,0x308550u,0x2fb4c8u};
constexpr uint32_t releaseFile[]{0x2dd770u,0x2fa1e0u,0x2df320u,0x308580u,0x2fb4d0u};
constexpr uint32_t mgr[]{0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
constexpr uint32_t pending[]{0x2ccb18u,0x2e9068u,0x2ce638u,0x2f7118u,0x2ea118u};
void txt(uint32_t p,const char *s) { std::strcpy(reinterpret_cast<char *>(mem(p)),s); }
void setup(Env &e) {
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    e.prepare();
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    e.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
}
void parts(Env &e,bool guest) {
    setup(e);
    seedHeap(kData_Obj_DefaultHeap,block,0x40000u);
    put32(hook[GA2_DISC],0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    std::memset(mem(kData_NamedTables),0,0x140u);
    put32(kData_NamedTables+4u,header); put32(kData_NamedTables+8u,node);
    put32(kData_NamedTables+0xcu,data); put32(kData_NamedTables+0x24u,1u);
    put32(header+4u,1u);
    txt(idx[GA2_DISC],"scene");
    constexpr const char content[]="[BASE]\nBASEDIR=base\n[PARTS]\n#0=one\n#1=two\n";
    txt(data,content);
    put32(node,idx[GA2_DISC]); put32(node+4u,0u); put32(node+8u,sizeof(content)-1u); put32(node+0xcu,0u);
    put32(strings[GA2_DISC],path); put32(strings[GA2_DISC]+4u,path+0x10u);
    put32(strings[GA2_DISC]+8u,path+0x20u);
    txt(path,"BASE"); txt(path+0x10u,"BASEDIR"); txt(path+0x20u,"PARTS");
    put32(kData_NodeList_7fb700,second+0x1cu);
    put32(second+0x1cu,second+0x100u+0x1cu);
    put32(second+0x100u+0x1cu,kData_NodeList_7fb700);
    txt(second+0x34u,"one"); txt(second+0x134u,"two");
    put32(second+0x18u,4u); put32(second+0x118u,7u);
    AxlFixedMemPool_Init(gptr<void>(kData_FixedPool_2b6690),pool,0x400,0x118);
    std::memset(mem(self),0x5a,0x260u); put32(self+0x48u,self+0x48u);
    put32(kData_Word_FontRefs_t173,1u);
    invoke<&Game_InitSceneParts_C01525>(e,guest,kAddr_Game_InitSceneParts_C01525,gptr<void>(self));
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t part=0x60u, begin=0x68u, end=0x244u, link=0x248u;
#elif GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t part=0x5cu, begin=0x64u, end=0x1e0u, link=0x1e4u;
#else
    constexpr uint32_t part=0x60u, begin=0x68u, end=0x1e4u, link=0x1e8u;
#endif
    GA2T_CHECK(get32(self+part)==second && get32(self+part+4u)==second+0x100u);
    GA2T_CHECK(get32(second+0x18u)==5u && get32(second+0x118u)==8u);
    for(uint32_t off=begin;off<=end;off+=4u) GA2T_CHECK(get32(self+off)==0u);
    const uint32_t n=get32(self+link);
    GA2T_CHECK(n>=pool && n<pool+0x400u);
    if(n>=pool && n<pool+0x400u) {
        GA2T_CHECK(get32(self+0x48u)==n && get32(n)==self+0x48u && get32(n+4u)==self+0x48u);
        GA2T_CHECK(get32(n+0xcu)==0x11170u && get32(n+0x10u)==0x60000000u && get32(n+0x7cu)==self);
    }
    GA2T_CHECK(get32(kData_Word_FontRefs_t173)==2u && (!guest || e.preserved()));
}
void textures(Env &e,bool guest) {
    setup(e);
    constexpr uint32_t out=self+0x20u;
    put32(kData_NodeList_7fb700,node+0x1cu); put32(node+0x1cu,kData_NodeList_7fb700);
    txt(node+0x34u,"ship"); put32(node+0x18u,4u); txt(path,"dir/ship.agi"); put32(out,0xdeadbeefu);
    auto run=[&]() { return invoke<&Game_LoadCachedSceneTexture_C01118>(e,guest,kAddr_Game_LoadCachedSceneTexture_C01118,
        gptr<void>(self),gptr<const char>(path),sx(data),gptr<gptr<void>>(out)); };
    GA2T_CHECK(run()==1u && get32(out)==node && get32(node+0x18u)==5u);
    std::memset(mem(path),'x',0x81u); *mem(path+0x81u)=0;
    put32(out,0xdeadbeefu);
    GA2T_CHECK(run()==0u && get32(out)==0xdeadbeefu);
    txt(path,"dir/ship.agi"); put32(kData_NodeList_7fb700,kData_NodeList_7fb700);
    seedHeap(kData_Obj_DefaultHeap,block,0x40000u);
    put32(self+0x64u,heap); put32(heap+0x78u,heap+0x78u); put32(heap+0x7cu,heap+0x78u);
    txt(data,"asset"); txt(fmt[GA2_DISC],"%s"); txt(releaseFile[GA2_DISC],"test");
    // A pending cached file returns 2 from C00735 without starting filesystem I/O.
    txt(node,"asset"); put32(heap+0x78u,node+0x88u); put32(heap+0x7cu,node+0x88u);
    put32(node+0x88u,heap+0x78u); put32(node+0x8cu,heap+0x78u);
    put32(node+0x90u,1u); put32(node+0x94u,0u);
    GA2T_CHECK(run()==0u && get32(out)==0xdeadbeefu);
    GA2T_CHECK(get32(node+0x90u)==1u && get32(heap+0x78u)==node+0x88u);
    // The completed cached file contains a minimal direct color AGI.
    put32(node+0x80u,0x140u); put32(node+0x84u,0u); put32(node+0x90u,0u);
    const uint32_t image=node+0xc0u;
    std::memset(mem(image),0,0x140u);
    put16(image+4u,1u); put16(image+6u,0u); put32(image+8u,0x40u);
    put16(image+0x18u,8u); put16(image+0x1au,8u);
    for(uint32_t i=0;i<0x100u;++i) *mem(image+0x40u+i)=static_cast<uint8_t>(i^0x5au);
    AxlFixedMemPool_Init(gptr<void>(kData_TexPool_t171),pool,0x60,0x60);
    AxlFixedMemPool_Init(gptr<void>(kData_RasterPool_t171),pool+0x100u,0x20,0x20);
    put32(kData_TexList_t171,kData_TexList_t171); put32(kData_TexList_t171+4u,kData_TexList_t171);
    put32(kData_RasterOwner_t171,0x1234u); put32(kData_RasterOwner_t171+4u,stubAddress(0));
    stubs().results[0]={second};
    GA2T_CHECK(run()==1u);
    const uint32_t tex=get32(out);
    GA2T_CHECK(tex==pool);
    if(tex==pool) {
        GA2T_CHECK(std::strcmp(reinterpret_cast<const char *>(mem(tex+0x34u)),"ship")==0);
        const uint32_t raster=get32(tex+0x24u);
        GA2T_CHECK(raster==pool+0x100u && get32(raster+0x18u)==second);
        GA2T_CHECK(std::memcmp(mem(second),mem(image+0x40u),0x100u)==0);
    }
    GA2T_CHECK(stubs().seen.size()==1u && (!guest || e.preserved()));
}
void snapshot(Env &e,bool guest) {
    setup(e);
    constexpr uint32_t manager=0x970000u, object=0x980000u, table=0x990000u,
        result=0x9a0000u, val=0x9b0000u, matrix=0x9c0000u;
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t ix=0x5fcu, tab=0x178u, obj=0x764u, a=0xdb0u, b=0xdb4u, c=0xdacu, m=0xb54u;
#elif GA2_FAMILY_IS(B)
    constexpr uint32_t ix=0x554u, tab=0x178u, obj=0x684u, a=0xcb0u, b=0xcb4u, c=0xcacu, m=0xa54u;
#else
    constexpr uint32_t ix=0x544u, tab=0x174u, obj=0x624u, a=0xae0u, b=0xae4u, c=0xadcu, m=0x974u;
#endif
    for(int16_t adjust:{int16_t(-16),int16_t(24)}) {
        put32(mgr[GA2_DISC],manager); put32(manager+ix,3u); put32(manager+tab+12u,node);
        put32(node+obj,object); put32(node+a,0x3f800000u); put32(node+b,0xc0000000u);
        put32(node+c,0x3fa00000u); put32(node+m,matrix);
        vtableSlot(object,table,0xa8u,adjust,stubAddress(0));
        put32(result+0x20u,val); put32(val+0x24u,0x40200000u);
        for(uint32_t i=0;i<3u;++i) put32(matrix+0x30u+4u*i,0x3f000000u+i);
        put32(pending[GA2_DISC],0u); put32(pending[GA2_DISC]+4u,0u);
        std::memset(mem(self),0x5a,0x200u);
        stubs().reset(); stubs().results[0]={result};
        invoke<&Game_SnapshotModel_C02745>(e,guest,kAddr_Game_SnapshotModel_C02745,gptr<void>(self));
        GA2T_CHECK(stubs().seen.size()==1u);
        if(!stubs().seen.empty()) GA2T_CHECK(stubs().seen[0].a0==sx(object+static_cast<int32_t>(adjust)) && stubs().seen[0].a1==object);
        GA2T_CHECK(get32(self+0x150u)==0x3f800000u && get32(self+0x154u)==0xc0000000u);
        GA2T_CHECK(get32(self+0x15cu)==0x40700000u && get32(self+0x170u)==1u);
        for(uint32_t i=0;i<3u;++i) GA2T_CHECK(get32(self+0x160u+4u*i)==0x3f000000u+i);
        for(uint32_t off:{0x178u,0x1a0u,0x1a4u,0x1a8u,0x1b8u}) GA2T_CHECK(get32(self+off)==0u);
        for(uint32_t i=0;i<16u;++i) GA2T_CHECK(get32(self+0xd0u+4u*i)==(i%5u==0u ? 0x3f800000u : 0u));
    }
    GA2T_CHECK(!guest || e.preserved());
}
}
int runW328Parts() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { Env e; if(e.ok) parts(e,guest); }
    return ::ga2test::counters().failures-before;
}
int runW328Textures() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { Env e; if(e.ok) textures(e,guest); }
    return ::ga2test::counters().failures-before;
}
int runW328Snapshot() {
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) { Env e; if(e.ok) snapshot(e,guest); }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW328Parts);
GA2T_REGISTER(runW328Textures);
GA2T_REGISTER(runW328Snapshot);
}
GA2_END_DISC_NS
