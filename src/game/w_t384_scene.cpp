// Timed selection state update.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
#if !GA2_FAMILY_IS(A)
namespace {
uint32_t scene384()
{
    constexpr uint32_t slots[]{0,0x2f01e8,0,0x2fe2e8,0x2f12a8};
    const uint32_t slot=slots[GA2_DISC];
    uint32_t value=load<uint32_t>(slot);
    if(!value) {
        value=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(value));
        store<uint32_t>(slot,value);
    }
    return value;
}
}
// orig mugen-1 0x152568, eigou-1 0x153e78, eigou-2 0x153180; cluster C01319
// Update the two displayed selection records once the timer exceeds one second.
void C01319(gptr<void> self,float dt)
{
    ::ga2::GuestFrame frame(0x40);
    for(unsigned i=0;i<7;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x38,31);
    const uint32_t p=self.addr;
    constexpr uint32_t timer=GA2_DISC_IS(EIGOU_1)?0x10c:0xd8;
    const float elapsed=load<float>(p+timer)+dt;
    store<float>(p+timer,elapsed);
    if(!(1.f<elapsed)) return;
    const uint32_t flags=load<uint32_t>(scene384()+0x1c);
    const uint32_t indexed=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene384()+0x1c))).addr;
    uint32_t character=Game_GetIndexedWord(gptr<void>(indexed),0x19);
    const uint32_t settings=load<uint32_t>(scene384()+0x1c);
    constexpr uint32_t groupOffset=GA2_DISC_IS(EIGOU_1)?0xaeac:GA2_DISC_IS(MUGEN_1)?0x9d98:0x9d9c;
    const uint32_t group=load<uint32_t>(settings+groupOffset);
    uint32_t variant=0,refIndex;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t mode=Game_GetIndexedWord(gptr<void>(indexed),0x31);
    if(mode==2) refIndex=6;
    else if(mode==3) refIndex=7;
    else {
        if(character-1u>=6u) character=1;
        refIndex=character-1;
        variant=Game_GetIndexedWord(gptr<void>(indexed),static_cast<int32_t>(character+0x23));
    }
#else
    if(character-1u>=6u) character=1;
    refIndex=character;
    variant=Game_GetIndexedWord(gptr<void>(indexed),static_cast<int32_t>(character+0x23));
#endif
    (void)Common_C00842(10);
    constexpr uint32_t current=GA2_DISC_IS(EIGOU_1)?0x120:0xec;
    constexpr uint32_t previous=GA2_DISC_IS(EIGOU_1)?0x128:0xf4;
    constexpr uint32_t selected=GA2_DISC_IS(EIGOU_1)?0x130:0xfc;
    constexpr uint32_t target=GA2_DISC_IS(EIGOU_1)?0x170:0x138;
    constexpr uint32_t refs=GA2_DISC_IS(EIGOU_1)?0x48:0x3c;
    for(uint32_t side=0;side<2;++side) {
        const uint32_t desired=load<uint32_t>(p+current+4*side);
        const uint32_t old=load<uint32_t>(p+previous+4*side);
        if(side==0 ? old>=desired : desired>=old) continue;
        const uint32_t reference=load<uint32_t>(p+refs+4*(2*refIndex+variant));
        const uint32_t manager=load<uint32_t>(p+4);
        const uint32_t object=load<uint32_t>(p+target+4*side);
        const auto signedWord=[](uint32_t value) {
            return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
        };
        (void)Common_ReplaceReference_C00617(signedWord(manager),signedWord(object),signedWord(reference));
        const uint32_t oldAfterCall=load<uint32_t>(p+previous+4*side);
        if((side==0 && oldAfterCall==0) || (side==1 && oldAfterCall==0xffffffffu))
            (void)Cg_SetBit30(gptr<void>(load<uint32_t>(p+4)),gptr<void>(load<uint32_t>(p+target+4*side)),1);
        const uint32_t slot=group*32u+load<uint32_t>(p+selected);
        const uint32_t finalDesired=load<uint32_t>(p+current+4*side);
        store<uint32_t>(p+previous+4*side,finalDesired);
        constexpr uint32_t base=GA2_DISC_IS(EIGOU_1)?0x0c:(GA2_DISC_IS(EIGOU_2)?0x18:0x14);
        constexpr uint32_t word0=GA2_DISC_IS(EIGOU_1)?0x1530:0x11f0;
        constexpr uint32_t short0=GA2_DISC_IS(EIGOU_1)?0x16b0:0x1370;
        constexpr uint32_t short1=GA2_DISC_IS(EIGOU_1)?0x1770:0x1430;
        const uint32_t add=side*0x300u;
        store<uint32_t>(flags+base+word0+add+slot*4,finalDesired);
        store<uint16_t>(flags+base+short0+add+slot*2,static_cast<uint16_t>(character));
        store<uint16_t>(flags+base+short1+add+slot*2,static_cast<uint16_t>(variant));
    }
    store<uint32_t>(p,5);
    store<uint32_t>(p+(GA2_DISC_IS(EIGOU_1)?0x140:0x108),1);
}
#endif
GA2_END_DISC_NS
