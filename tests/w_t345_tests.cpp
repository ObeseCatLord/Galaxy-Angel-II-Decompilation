// Synthetic scene, indicator, indexed-record and model transform cases.
#include "ga2gen.h"
#include "ga2/data_addr_n5_b.h"
#include "ga2/data_addr_n6_f.h"
#include "ga2/data_addr_n6_b.h"
#include "ga2/data_addr_wave_t129.h"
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
constexpr uint32_t self=0x900000u, scene=0x910000u, child=0x920000u,
    object=0x940000u, record=0x950000u, owner=0x960000u, root=0x970000u,
    framework=0x980000u, data=0x990000u, heap=0xb00000u;
constexpr uint32_t sceneSlots[]={0x2d3be8u,0x2f01e8u,0x2d56e8u,0x2fe2e8u,0x2f12a8u};
constexpr uint32_t frameworkSlots[]={0x2d3be4u,0x2f01e4u,0x2d56e4u,0x2fe2e4u,0x2f12a4u};
constexpr uint32_t rootSlots[]={0x2b6640u,0x2d2b40u,0x2b8140u,0x2e0bc0u,0x2d3bc0u};
constexpr uint32_t gameSlots[]={0x2cca6cu,0x2e8fbcu,0x2ce58cu,0x2f7070u,0x2ea06cu};
void boot(Env &env)
{
    clearArena();
#ifdef runNative
    ::origcheck::readOnlyData();
#endif
    env.prepare();
}
void scene345(bool guest)
{
    Env env; if(!env.ok) return;
    boot(env);
    put32(frameworkSlots[GA2_DISC],framework);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1cu,child);
    put32(rootSlots[GA2_DISC],root);
    put32(root+0xcu,data);
    put32(gameSlots[GA2_DISC],owner);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t objects=0x53cu, words=0x538u, last=0x530u;
    constexpr uint32_t percent=GA2_DISC_IS(ZETTAI)?0x8b54u:0x8b5cu;
    constexpr uint32_t second=GA2_DISC_IS(ZETTAI)?0x8b58u:0x8b60u;
    constexpr uint32_t third=GA2_DISC_IS(ZETTAI)?0x8b5cu:0x8b64u;
    constexpr uint32_t time=0x1ccu, first=0x614u, b=0x618u, c=0x61cu;
    put32(owner+0x544u,0u);
    put32(owner+0x174u,record);
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t objects=0x5ecu, words=0x5e8u, last=0x5e0u;
    constexpr uint32_t percent=0xaec4u,second=0xaec8u,third=0xaeccu;
    constexpr uint32_t time=0x200u,first=0x754u,b=0x758u,c=0x75cu;
    put32(self+0x5fcu,1u); put32(self+0x17cu,record);
    put32(child+0x769cu+0xc4u,1u);
#else
    constexpr uint32_t objects=0x54cu, words=0x548u, last=0x540u;
    constexpr uint32_t percent=GA2_DISC_IS(MUGEN_1)?0x9db0u:0x9db4u;
    constexpr uint32_t second=GA2_DISC_IS(MUGEN_1)?0x9db4u:0x9db8u;
    constexpr uint32_t third=GA2_DISC_IS(MUGEN_1)?0x9db8u:0x9dbcu;
    constexpr uint32_t time=0x200u,first=0x674u,b=0x678u,c=0x67cu;
    put32(self+0x554u,1u); put32(self+0x17cu,record);
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t secondOff=second,thirdOff=third;
#else
    constexpr uint32_t secondOff=second,thirdOff=third;
#endif
    put32(self+objects,object);
    put32(self+words,owner+0x2000u);
    put32(self+last,owner+0x3000u);
    put32(record+time,100u); put32(record+first,25u);
    put32(record+b,17u); put32(record+c,29u);
    invoke<&Game_UpdateSceneComponents_C01643>(env,guest,kAddr_Game_UpdateSceneComponents_C01643,gptr<void>(self));
    GA2T_CHECK(get32(framework+0x20u)==1u && get32(data+0x18u)==0xffffffffu);
    GA2T_CHECK(get32(child+percent)==75000u);
    GA2T_CHECK(get32(child+secondOff)==17u && get32(child+thirdOff)==(GA2_DISC_IS(EIGOU_1)?0u:29u));
    GA2T_CHECK(get32(object+0x1fcu+(GA2_DISC_IS(EIGOU_1)?0x64u:(GA2_FAMILY_IS(A)?0u:4u)))==0u);
    GA2T_CHECK(get32(owner+0x2000u+0x78u)==0u);
    GA2T_CHECK(!guest || env.preserved());
}

#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
void indicators345(bool guest)
{
    Env env; if(!env.ok) return;
    boot(env);
    put32(sceneSlots[GA2_DISC],scene);
    put32(scene+0x1cu,child);
    put32(child+0x9d98u,0u);
    constexpr uint32_t node=0x9a0000u, marker=0x9b0000u, selected=0x9c0000u;
    put32(gameSlots[GA2_DISC],owner);
    put32(rootSlots[GA2_DISC],root);
    put32(root+0xcu,data); put32(data,selected);
    put32(self+0x48u,framework); put32(self+0x70u,marker);
    put32(self+0x78u,node); put32(self+0x7cu,marker);
#if GA2_DISC_IS(EIGOU_1)
    put32(owner+0x504u,0x80402010u);
    put32(owner+0x5fcu,3u);
#else
    put32(owner+0x464u,0x80402010u);
    put32(owner+0x554u,3u);
#endif
    put32(node+0x168u,3u);
    for(uint32_t i=0;i<3;++i) {
        put32(self+0x80u+4u*i,object+0x100u*i);
        put32(self+0x8cu+4u*i,object+0x400u+0x100u*i);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t totals[]={0x200u,0x218u,0x224u};
        constexpr uint32_t parts[]={0x208u,0x21cu,0x228u};
        constexpr uint32_t enabled[]={0x214u,0x220u,0x22cu};
#else
        constexpr uint32_t totals[]={0x200u,0x20cu,0x218u};
        constexpr uint32_t parts[]={0x204u,0x210u,0x21cu};
        constexpr uint32_t enabled[]={0x208u,0x214u,0x220u};
#endif
        put32(node+totals[i],i==2u?10u:100u);
        put32(node+parts[i],i==0u?20u:(i==1u?5u:7u));
        put32(node+enabled[i],1u);
    }
    invoke<&Game_UpdateSelectionIndicators_C03190>(env,guest,kAddr_Game_UpdateSelectionIndicators_C03190,
        gptr<void>(self),0,0,30,40);
    GA2T_CHECK(get32(marker+0x38u)==0xffffffffu);
    GA2T_CHECK(get32(marker+0x3cu)==floatBitsOf(24.f) && get32(marker+0x40u)==floatBitsOf(34.f));
    GA2T_CHECK(get32(object+0x400u+0x38u)==0xffffd062u);
    GA2T_CHECK(get32(object+0x500u+0x38u)==0x80402010u);
    GA2T_CHECK(get32(object+0x600u+0x38u)==0xff40f070u);
    GA2T_CHECK(get32(object+0x600u+0x60u)==floatBitsOf(0.7f));
    GA2T_CHECK(get32(object+0x600u+0x64u)==floatBitsOf(1.f));
    // Group 1, row 2 displays node 5. Only the marker and bars use row 2.
    constexpr uint32_t other=0x9d0000u, otherMarker=0x9e0000u;
    std::memcpy(mem(other),mem(node),0x240u);
    put32(other+0x168u,4u);
    for(uint32_t row:{25u,41u}) {
        put32(self+0x1408u+4u*row,5u);
        put32(self+0x7cu+32u*row,row==41u?marker:otherMarker);
        for(uint32_t i=0;i<6u;++i)
            put32(self+0x80u+32u*row+4u*i,get32(self+0x80u+4u*i));
    }
    for(uint32_t slot:{28u,30u,46u}) put32(self+0x78u+32u*slot,other);
    put32(self+0x78u+32u*44u,node);
    put32(marker+0x38u,0x11223344u);
    invoke<&Game_UpdateSelectionIndicators_C03190>(env,guest,kAddr_Game_UpdateSelectionIndicators_C03190,
        gptr<void>(self),1,2,60,80);
    GA2T_CHECK(get32(marker+0x38u)==0xffffffffu);
    GA2T_CHECK(get32(marker+0x3cu)==floatBitsOf(54.f) && get32(marker+0x40u)==floatBitsOf(74.f));
#if GA2_DISC_IS(EIGOU_2)
    // This scene suppresses white selection but still accepts the yellow marker.
    put32(child+0x9d98u,0x30003u);
    put32(marker+0x38u,0x11223344u);
    put32(node+0x178u,2u);
    invoke<&Game_UpdateSelectionIndicators_C03190>(env,guest,kAddr_Game_UpdateSelectionIndicators_C03190,
        gptr<void>(self),0,0,30,40);
    GA2T_CHECK(get32(marker+0x38u)==0x11223344u);
    put32(node+0x178u,0x10u);
    invoke<&Game_UpdateSelectionIndicators_C03190>(env,guest,kAddr_Game_UpdateSelectionIndicators_C03190,
        gptr<void>(self),0,0,30,40);
    GA2T_CHECK(get32(marker+0x38u)==0xffffff00u);
#endif
    GA2T_CHECK(!guest || env.preserved());
}
#endif

void model345(bool guest)
{
    Env env; if(!env.ok) return;
    boot(env);
    constexpr uint32_t basis=0x9a0000u,clump=0x9b0000u,frame=0x9c0000u,
        handles=0x9d0000u,slots=0x9e0000u,generations=0x9f0000u;
    constexpr uint32_t scales[]={0x2cdb38u,0x2ea168u,0x2cf658u,0x2f8268u,0x2eb218u};
    constexpr uint32_t handleSlots[]={0x2b64c0u,0x2d29c0u,0x2b7fc0u,0x2e0a40u,0x2d3a40u};
    env.ctx.vu0_vf[0]=_mm_set_ps(1.f,0.f,0.f,0.f);
    put32(scales[GA2_DISC],floatBitsOf(2.f));
    put32(handleSlots[GA2_DISC],handles);
    put32(handles+4u,slots); put32(handles+8u,slots+4u); put32(handles+0x14u,generations);
    put32(generations,1u); put32(slots,owner);
    put32(self+0x44u,0x10000u); put32(self+0x58u,record);
    // The ordinary draw uses the active slot. Slot zero has a different, empty clump.
    put32(self+0x50u,1u); put32(self+0x54u,0u);
    put32(self+0x58u,child); put32(child+4u,scene); put32(self+0x5cu,record);
    put32(owner+0x70u,1u);
    put32(clump+0x18u,data); put32(clump+0x1cu,1u);
    put32(data+4u,stubAddress(0));
    // Slot one supplies the texture only while the render callback is active.
    constexpr uint32_t textures[]={0x839108u,0x556c68u,0x83ad98u,0x565508u,0x5580e8u};
    constexpr uint32_t list=0xa00000u,item=0xa01000u,texture=0xa02000u;
    put32(self+0x40u,6u);
    put32(self+0xbcu,list); put32(self+0xecu,0u);
    put32(list+0x50u,item+0x10u); put32(item+0x10u,list+0x50u);
    put32(list+0x58u,1u);
    put32(texture+0x18u,5u);
    put32(textures[GA2_DISC]+(GA2_FAMILY_IS(A)?0u:6u*96u),texture);
    stubs().peekAddress=item;
    put32(record+4u,clump); put32(clump+0xcu,frame);
    put32(kData_PlugInTable_7fb788-4u,0u);
    for(uint32_t i=0;i<4;++i) {
        put32(basis+16u*i+4u*i,floatBitsOf(1.f));
        put32(self+16u*i+4u*i,floatBitsOf(1.f));
        put32(frame+0x30u+16u*i+4u*i,floatBitsOf(1.f));
    }
    invoke<&Game_TransformAndRenderModel_C03914>(env,guest,kAddr_Game_TransformAndRenderModel_C03914,
        gptr<void>(self),gptr<void>(basis));
    GA2T_CHECK(get32(self)==floatBitsOf(2.f));
    GA2T_CHECK(get32(self+0x0cu)==0u && get32(self+0x3cu)==floatBitsOf(1.f));
    GA2T_CHECK(get32(frame+0x70u)==floatBitsOf(2.f));
    GA2T_CHECK(stubs().seen.size()==1u);
    if(!stubs().seen.empty()) {
        GA2T_CHECK(stubs().seen.front().a0==data);
        GA2T_CHECK(stubs().seen.front().peek==texture);
    }
    GA2T_CHECK(get32(item)==0u && get32(texture+0x18u)==5u);
    GA2T_CHECK(!guest || env.preserved());
}

void records345(bool guest)
{
    Env env; if(!env.ok) return;
    boot(env);
    t44idx::setupLibc();
    strtodenv::seedDivisionTables();
    t157test::seedStdio();
    constexpr uint32_t heaps[]={0x2b6420u,0x2d2920u,0x2b7f20u,0x2e09a0u,0x2d39a0u};
    seedHeap(heaps[GA2_DISC],heap,0x40000u);
    put32(kData_FixedPool_2b6690+0xcu,1u);
    put32(kData_FixedPool_2b6690+0x10u,data+0x1000u);
    put32(data+0x1000u,0u);
    put32(self+0x64u,root);
    put32(root,root); put32(root+4u,root);
    constexpr uint32_t keys[]={0x2e6160u,0x3038f0u,0x2e7e00u,0x312138u,0x304d78u};
    const uint32_t key=keys[GA2_DISC];
    auto str=[](uint32_t p,const char *s) { std::memcpy(mem(p),s,std::strlen(s)+1); };
    str(key,"index"); str(key+0x10u,"R%02d"); str(key+0x20u,"TYPE");
    str(key+0x28u,"NAME"); str(key+0x30u,"KEY"); str(key+0x38u,"MIN"); str(key+0x40u,"MAX");
    constexpr uint32_t kinds[]={0x2e61c0u,0x303950u,0x2e7e60u,0x312198u,0x304dd8u};
    str(data,"WORD"); str(data+0x10u,"LIST"); str(data+0x20u,"BIT");
    for(uint32_t i=0;i<3;++i) {
        put32(kinds[GA2_DISC]+8u*i,data+0x10u*i);
        put32(kinds[GA2_DISC]+8u*i+4u,i);
    }
    put32(kData_NamedTables+4u,record+0x100u);
    put32(kData_NamedTables+8u,record+0x200u);
    put32(kData_NamedTables+0xcu,record);
    put32(kData_NamedTables+0x24u,1u);
    put32(record+0x104u,1u);
    str(owner,"index");
    const char contents[]="[R00]\nTYPE=WORD\nNAME=Alpha\nKEY=3\nMIN=4\nMAX=9\n";
    std::memcpy(mem(record),contents,sizeof contents);
    put32(record+0x200u,owner); put32(record+0x204u,0u);
    put32(record+0x208u,sizeof(contents)-1u); put32(record+0x20cu,0u);
    put32(kData_Word_TextFd_t205,0xffffffffu);
    put32(sceneSlots[GA2_DISC],scene); put32(scene+0x1cu,child);
    constexpr uint32_t indexedOffsets[]={0x5c54u,0x7324u,0x5c5cu,0x769cu,0x7328u};
    put32(child+indexedOffsets[GA2_DISC]+12u,123u);
    put32(self+0x58u,object); put32(self+0x5cu,object); put32(self+0x60u,object+0x100u);
    invoke<&Game_LoadSceneNamedRecords_C04086>(env,guest,kAddr_Game_LoadSceneNamedRecords_C04086,gptr<void>(self));
    GA2T_CHECK(get32(self+0x5cu)==object+0x20u);
    GA2T_CHECK(get32(object+4u)==0u && get32(object+0xcu)==3u && get32(object+0x10u)==123u);
    GA2T_CHECK(get32(object+0x14u)==4u && get32(object+0x18u)==9u);
    const uint32_t name=get32(object);
    GA2T_CHECK(name && std::strcmp(reinterpret_cast<const char *>(mem(name)),"Alpha")==0);
    GA2T_CHECK(!guest || env.preserved());
}
}
int runW345SceneTests()
{
    const int before=::ga2test::counters().failures;
    for(bool guest:{false,true}) {
        scene345(guest);
#if !(GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2))
        indicators345(guest);
#endif
        model345(guest);
        records345(guest);
    }
    return ::ga2test::counters().failures-before;
}
GA2T_REGISTER(runW345SceneTests);
}
GA2_END_DISC_NS
