// Select scene CG references and connect the event handlers.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if !GA2_FAMILY_IS(A)
namespace {
uint64_t sx383(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t scene383() {
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t slot=0x2fe2e8;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t slot=0x2f01e8;
#else
    constexpr uint32_t slot=0x2f12a8;
#endif
    uint32_t scene=load<uint32_t>(slot);
    if(!scene) { scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene)); store<uint32_t>(slot,scene); }
    return scene;
}
}
#endif
// orig mugen-1 0x1527d8, eigou-1 0x154110, eigou-2 0x1533f0; cluster C01320
void C01320(gptr<void> self)
{
#if !GA2_FAMILY_IS(A)
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame f(0x50);
    for(unsigned i=0;i<8;++i) w114::save(f,i*8,16+i);
    w114::save(f,0x40,30); w114::save(f,0x48,31);
    constexpr uint32_t sceneIndex=0xaeac, entryBase=0xc, firstWord=0x1530, secondWord=0x1830;
    constexpr uint32_t halfA=0x16b0,halfB=0x1770,halfC=0x19b0,halfD=0x1a70;
    constexpr uint32_t wordOff=0x128,indexOff=0x130,objOff=0x170,extraOff=0x188;
    constexpr uint32_t callbacks[]{0x2af780,0x2af818,0x2af8b0,0x2af948};
#else
    ::ga2::GuestFrame f(0x40);
    for(unsigned i=0;i<7;++i) w114::save(f,i*8,16+i);
    w114::save(f,0x38,31);
#if GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t sceneIndex=0x9d98, entryBase=0x14;
    constexpr uint32_t callbacks[]{0x2a2830,0x2a28c8,0x2a2960,0x2a29f8};
#else
    constexpr uint32_t sceneIndex=0x9d9c, entryBase=0x18;
    constexpr uint32_t callbacks[]{0x2a38b0,0x2a3948,0x2a39e0,0x2a3a78};
#endif
    constexpr uint32_t firstWord=0x11f0,secondWord=0x14f0,halfA=0x1370,halfB=0x1430,halfC=0x1670,halfD=0x1730;
    constexpr uint32_t wordOff=0xf4,indexOff=0xfc,objOff=0x138,extraOff=0x150;
#endif
    const uint32_t p=self.addr;
    uint32_t scene=scene383();
    const auto table=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene+0x1c)));
    uint32_t selected=Game_GetIndexedWord(table,0x19);
    if(selected-1u>=6u) selected=1;
    uint32_t variation=Game_GetIndexedWord(table,static_cast<int32_t>(selected+0x23));
    scene=scene383();
    const uint32_t group=load<uint32_t>(load<uint32_t>(scene+0x1c)+sceneIndex);
    if(!scene) scene=scene383();
    const uint32_t record=group*32u+load<uint32_t>(p+indexOff);
    const uint32_t base=load<uint32_t>(scene+0x1c)+entryBase;
    store<uint32_t>(p+wordOff,load<uint32_t>(base+4*record+firstWord));
    const int32_t a=load<int16_t>(base+2*record+halfA);
    store<uint32_t>(p+wordOff+4,load<uint32_t>(base+4*record+secondWord));
    const int32_t b=load<int16_t>(base+2*record+halfB);
    const int32_t c=load<int16_t>(base+2*record+halfC);
    const int32_t d=load<int16_t>(base+2*record+halfD);
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t mode=Game_GetIndexedWord(table,0x31);
    int32_t selectedIndex=static_cast<int32_t>(selected)-1;
    int32_t aIndex=a-1,cIndex=c-1;
    if(mode==2) { selectedIndex=6; variation=0; aIndex=6; cIndex=6; }
    else if(mode==3) { selectedIndex=6; variation=0; aIndex=7; cIndex=7; }
    const uint32_t source=p+8, refA=0x80, refB=0xc0, refFace=0x40;
#else
    const uint32_t mode=0;
    const int32_t selectedIndex=static_cast<int32_t>(selected), aIndex=a,cIndex=c;
    const uint32_t source=p+4, refA=0x68,refB=0x98,refFace=0x38;
#endif
    const auto manager=[&] { return gptr<void>(load<uint32_t>(p+4)); };
    const auto ref=[&](uint32_t dest,uint32_t value) { (void)Common_ReplaceReference_C00617(sx383(load<uint32_t>(p+4)),sx383(load<uint32_t>(p+dest)),sx383(value)); };
    const uint32_t selection=static_cast<uint32_t>(2*selectedIndex)+variation;
    ref(objOff+0x10,load<uint32_t>(source+refA+4*selection));
    ref(objOff+0x14,load<uint32_t>(source+refB+4*selection));
    ref(objOff,load<uint32_t>(source+refFace+4*static_cast<uint32_t>(2*aIndex+b)));
    if(!load<uint32_t>(p+wordOff)) (void)Cg_SetBit30(manager(),gptr<void>(load<uint32_t>(p+objOff)),0);
    ref(objOff+4,load<uint32_t>(source+refFace+4*static_cast<uint32_t>(2*cIndex+d)));
    if(load<uint32_t>(p+wordOff+4)==0xffffffffu) (void)Cg_SetBit30(manager(),gptr<void>(load<uint32_t>(p+objOff+4)),0);
    Cg_SetPair(manager(),gptr<void>(load<uint32_t>(p+objOff+8)),callbacks[0],p);
    Cg_SetPair(manager(),gptr<void>(load<uint32_t>(p+objOff+12)),callbacks[1],p);
    for(uint32_t i=0;i<5;++i) {
#if GA2_DISC_IS(EIGOU_1)
        if(mode && i==3) { ref(extraOff+12,load<uint32_t>(p+0x44)); continue; }
#endif
        Cg_SetPair(manager(),gptr<void>(load<uint32_t>(p+extraOff+4*i)),callbacks[2],p);
    }
    Cg_SetPair(manager(),gptr<void>(load<uint32_t>(p+extraOff+0x14)),callbacks[3],p);
    (void)Cg_SetBit30(manager(),gptr<void>(load<uint32_t>(p+extraOff+0x18)),0);
    (void)Cg_SetBit30(manager(),gptr<void>(load<uint32_t>(p+extraOff+0x1c)),0);
    (void)Unknown_C00592(sx383(load<uint32_t>(p+4)),sx383(load<uint32_t>(p+0xc)),1);
#else
    (void)self;
#endif
}
GA2_END_DISC_NS
