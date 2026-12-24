// Scene settings, model cache owners and effect initialization.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/types/CIdxRead.h"
#include <array>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots379[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t sourceIndex379[]{0xcfc,0xe38,0xcfc,0x10a4,0xe3c};
constexpr uint32_t sourceSlot379[]{0xa8c,0xbc8,0xa8c,0xe34,0xbcc};
constexpr uint32_t destOffset379[]{0x134,0x1804,0x13c,0x1b3c,0x1808};
constexpr uint32_t copySize379[]{0x8a14,0x858c,0x8a14,0x9368,0x858c};
constexpr uint32_t soundOffset379[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};

void copySettings379(uint32_t dst,uint32_t src,uint32_t bytes)
{
    // The original loads a full block before storing it, including for overlapping ranges.
    uint32_t offset=0;
    for(;offset+32<=bytes;offset+=32) {
        uint64_t words[4];
        for(unsigned i=0;i<4;++i) words[i]=load<uint64_t>(src+offset+8*i);
        for(unsigned i=0;i<4;++i) store<uint64_t>(dst+offset+8*i,words[i]);
    }
    uint64_t tail[3];
    unsigned n=0;
    for(;offset+8<=bytes;offset+=8) tail[n++]=load<uint64_t>(src+offset);
    const uint32_t last=offset<bytes ? load<uint32_t>(src+offset) : 0;
    const uint32_t start=offset-8*n;
    for(unsigned i=0;i<n;++i) store<uint64_t>(dst+start+8*i,tail[i]);
    if(offset<bytes) store<uint32_t>(dst+offset,last);
}

uint32_t scene379()
{
    const uint32_t slot=sceneSlots379[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return scene;
}
}

// orig zettai 0x1514c8, mugen-1 0x155228, mugen-2 0x151d78, eigou-1 0x157260, eigou-2 0x155e98; cluster C01347
void C01347(gptr<void> self)
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
    const uint32_t scene=scene379();
    const uint32_t index=load<uint32_t>(self.addr+sourceIndex379[GA2_DISC]);
    const uint32_t source=load<uint32_t>(self.addr+sourceSlot379[GA2_DISC]+index*0x30u);
    copySettings379(load<uint32_t>(scene+0x1c)+destOffset379[GA2_DISC],source,copySize379[GA2_DISC]);
    const auto payload=gptr<const uint8_t>(load<uint32_t>(scene379()+0x1c)+soundOffset379[GA2_DISC]);
#if GA2_FAMILY_IS(A)
    Game_ApplyDirectSoundSettings_C06783(payload);
#else
    Game_ApplySoundSettings_C01559(payload);
#endif
}

namespace {
constexpr uint32_t gameSlot379[]{0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t counter379[]{0x2bceb8,0x2d93b8,0x2be9b8,0x2e7438,0x2da460};
constexpr uint32_t handler379[]{0x1a9898,0x1b8740,0x1ab338,0x1be1a8,0x1b92d8};
constexpr uint32_t callback379[]{0x1a9a58,0x1b77c8,0x1ab4f8,0x1bd280,0x1b8360};
constexpr uint32_t table24_379[]{0x2d4ed0,0x2f15c8,0x2d6a18,0x2ff758,0x2f2688};
constexpr uint32_t table2c_379[]{0x2d4eb8,0x2f15b0,0x2d6a00,0x2ff740,0x2f2670};
#if GA2_FAMILY_IS(A)
constexpr uint32_t table8_379[]{0x2d4e90,0,0x2d69d8,0,0};
constexpr uint32_t vectors379[]{0x7eb700,0,0x7ed390,0,0};
constexpr uint32_t clearA379[]{0x2cd4b8,0,0x2cefd8,0,0};
constexpr uint32_t clearB379[]{0x2cd4bc,0,0x2cefdc,0,0};
#else
constexpr uint32_t table8_379[]{0,0x2f1588,0,0x2ff718,0x2f2648};
constexpr uint32_t clearA379[]{0,0x50924c,0,0x517ad4,0x50a6cc};
#endif
uint32_t loadIndex379(gptr<::ga2::types::CIdxRead> reader,int32_t id)
{
    const auto path=CIdxRead_GetStrPtrFromIdx(reader,id,gptr<const char>(0));
    return C00191(path,0).addr;
}
gptr<void> constructCache379(gptr<::ga2::types::CIdxRead> reader)
{
    const uint32_t object=C00059(0x160).addr;
    (void)Common_ConstructObjBase_C01461(gptr<void>(object),0x8c,handler379[GA2_DISC],0);
    store<uint32_t>(counter379[GA2_DISC],load<uint32_t>(counter379[GA2_DISC])+1u);
    store<uint32_t>(object+8,table8_379[GA2_DISC]);
    store<uint32_t>(object+0x24,table24_379[GA2_DISC]);
    store<uint32_t>(object+0x2c,table2c_379[GA2_DISC]);
    store<uint32_t>(object+0x50,callback379[GA2_DISC]);
    const uint32_t state=object+0x60;
#if GA2_FAMILY_IS(A)
    store<uint32_t>(state+0xe0,0x43900000); store<uint32_t>(state+0xe4,0x43500000);
    store<uint32_t>(state+0x48,0);
    for(unsigned i=0;i<8;++i) {
        const uint32_t v=vectors379[GA2_DISC]+16*i;
        store<uint32_t>(v,0); store<uint32_t>(v+4,0); store<uint32_t>(v+8,0); store<uint32_t>(v+12,0x3f800000);
    }
    constexpr uint32_t buffer=0xf0;
#else
    store<uint32_t>(state+0xb0,0x43900000); store<uint32_t>(state+0xb4,0x43500000);
    store<uint32_t>(state+0x48,0);
    constexpr uint32_t buffer=0xb8;
#endif
    for(unsigned i=0;i<4;++i) store<uint32_t>(state+buffer+4*i,C00061(0x400).addr);
#if GA2_FAMILY_IS(A)
    const uint32_t dest=vectors379[GA2_DISC]+0x88;
    store<uint32_t>(state+0xe8,loadIndex379(reader,0));
    store<uint32_t>(state+0xec,loadIndex379(reader,1));
    const uint32_t game=load<uint32_t>(gameSlot379[GA2_DISC]);
    const uint32_t mode=load<uint32_t>(game+0x544);
    uint32_t first=0;
    switch(mode) {
    case 1: first=100; break;
    case 2: first=load<uint32_t>(game+0x548) ? 600 : 200; break;
    case 3: first=300; break;
    case 4: first=400; break;
    case 5: first=load<uint8_t>(game+0x166)<5 ? 550 : 500; break;
    default: break;
    }
    if(first) for(unsigned i=0;i<5;++i) store<uint32_t>(dest+4*i,loadIndex379(reader,first+i));
    store<uint32_t>(clearA379[GA2_DISC],0);
    store<uint32_t>(clearB379[GA2_DISC],0);
    store<uint32_t>(vectors379[GA2_DISC]+0x80,0);
#else
    const uint32_t game=load<uint32_t>(gameSlot379[GA2_DISC]);
    const bool special=GA2_DISC_IS(EIGOU_1);
    const uint32_t mode=load<uint32_t>(game+(special?0x5fc:0x554));
    #if GA2_DISC_IS(EIGOU_1)
    const uint32_t table=Game_GetTableWord174(gptr<void>(game),static_cast<int32_t>(mode));
#else
    const uint32_t table=Game_GetTableWord178(gptr<void>(game),static_cast<int32_t>(mode));
#endif
    store<uint32_t>(state+0xac,table);
    store<uint32_t>(table+(special?0xc68:0xb68),loadIndex379(reader,0));
    store<uint32_t>(table+(special?0xc70:0xb70),loadIndex379(reader,1));
    uint32_t first=100;
    switch(mode) {
    case 2: first=load<uint32_t>(game+(special?0x600:0x558)) ? 600 : 200; break;
    case 3: first=300; break;
    case 4: first=400; break;
    case 5: first=special ? 500 : (load<uint8_t>(game+0x16a)<5 ? 550 : 500); break;
    case 6: first=700; break;
    default: break;
    }
    for(unsigned i=0;i<5;++i) store<uint32_t>(table+(special?0xba8:0xaa8)+4*i,loadIndex379(reader,first+i));
    store<uint32_t>(clearA379[GA2_DISC],0);
    store<uint32_t>(object+0x128,0);
    store<uint32_t>(object+0x12c,0);
    for(uint32_t off : {0x70u,0x74u,0x9cu,0xa0u,0xa4u,0xa8u}) {
        const uint32_t child=C00059(0x24).addr;
        CHGObjAnime_CHGObjAnime(gptr<void>(child));
        store<uint32_t>(state+off,child);
    }
#endif
    return gptr<void>(object);
}
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x1a9b18, mugen-1 -, mugen-2 0x1ab5b8, eigou-1 -, eigou-2 -; cluster C07026
gptr<void> C07026(gptr<::ga2::types::CIdxRead> reader)
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
    return constructCache379(reader);
}
#else
// orig zettai -, mugen-1 0x1b7948, mugen-2 -, eigou-1 0x1bd400, eigou-2 0x1b84e0; cluster C02685
gptr<void> C02685(gptr<::ga2::types::CIdxRead> reader)
{
    ::ga2::GuestFrame f(0x40);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,21); w114::save(f,0x30,31);
    return constructCache379(reader);
}
#endif


#if !GA2_FAMILY_IS(A)
// orig zettai -, mugen-1 0x1ee568, mugen-2 -, eigou-1 0x1f8678, eigou-2 0x1ef148; cluster C03409
void C03409(gptr<void> self,uint32_t value,int64_t mode,uint64_t key,uint64_t resource,uint64_t flags)
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,31);
    constexpr bool extended=GA2_DISC_IS(EIGOU_1);
    constexpr uint32_t rates[]{0,0x2ea008,0,0x2f80f8,0x2eb0b8};
    constexpr uint32_t nodes[]{0,0x1f02d8,0,0x1fa468,0x1f0eb8};
    constexpr uint32_t shift=extended ? 4 : 0;
    const uint32_t p=self.addr;
    store<uint32_t>(p+4,value);
    store<uint32_t>(p+(extended?0x60:0x5c),0xffffffff);
    store<uint32_t>(p,3); store<uint32_t>(p+8,static_cast<uint32_t>(key));
    store<uint32_t>(p+0xc,static_cast<uint32_t>(resource));
    for(uint32_t off : {0x10u,0x14u,0x18u,0x60u,0x64u,0x68u})
        store<uint32_t>(p+off+(off>=0x60 ? shift : 0),0);
    store<uint32_t>(p+0x10,Game_CreateAdvEffect_C03407(key,resource).addr);
    if(mode!=(extended?5:3)) {
        const auto node=Common_AllocSortedNode(gptr<void>(value),nodes[GA2_DISC],p,1,0x4ba);
        store<uint32_t>(p+0x18,node.addr);
    }
    const uint32_t rate=load<uint32_t>(rates[GA2_DISC]+static_cast<uint32_t>(mode)*4u);
    store<uint32_t>(p+0x28,0); store<uint32_t>(p+0x24,0);
    store<uint32_t>(p+0x2c,rate); store<uint32_t>(p+0x30,0x43f00000);
    store<uint32_t>(p+0x1c,rate); store<uint32_t>(p+0x20,0x43f00000);
    store<uint32_t>(p+0x34,extended && (resource&0x2000000u) ? 0x3f333333 : 0x3f800000);
    store<uint32_t>(p+0x38,extended ? 0 : 0x3f800000);
    if(extended) {
        store<uint32_t>(p+0x3c,0x3f800000);
        store<uint32_t>(p+0x70,0);
    }
    store<uint32_t>(p+0x58+shift,0);
    store<uint32_t>(p+0x44+shift,0x3f000000);
    store<uint32_t>(p+0x48+shift,0x3e999999);
    store<uint32_t>(p+0x4c+shift,0x3f199999);
    store<uint32_t>(p+0x40+shift,6);
    const uint32_t low=static_cast<uint32_t>(flags)&3u;
    if(low) {
        if(low&1u) store<uint32_t>(p+0x34,0);
        if(low&2u) {
            uint32_t direction=static_cast<uint32_t>(flags)&0xf0000u;
            while(direction!=0x10000u && direction!=0x20000u &&
                  direction!=0x30000u && direction!=0x40000u)
                direction=load<uint32_t>(rates[GA2_DISC]+(extended?0x18:0x10)+static_cast<uint32_t>(mode)*4u);
            const uint32_t table=rates[GA2_DISC]+(extended?0x30:0x20);
            const bool relative=(low&1u)!=0;
            if(direction<=0x20000u) {
                const float x=relative ? load<float>(p+0x1c)+(direction==0x10000u?-64.f:64.f)
                    : load<float>(table+(direction==0x10000u?0:4));
                store<float>(p+0x1c,x);
            } else {
                const float y=relative ? load<float>(p+0x20)+(direction==0x30000u?-128.f:128.f)
                    : load<float>(table+(direction==0x30000u?8:12));
                store<float>(p+0x20,y);
            }
            store<uint32_t>(p+0x50+shift,load<uint32_t>(p+0x1c));
            store<uint32_t>(p+0x54+shift,load<uint32_t>(p+0x20));
            store<uint32_t>(p+0x58+shift,0);
        }
        if(low==3u) store<uint32_t>(p+0x48+shift,0x3f000000);
    }
    store<uint32_t>(p+0x3c+shift,low ? static_cast<uint32_t>(flags)&15u : 0u);
}
#endif
GA2_END_DISC_NS
