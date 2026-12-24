#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
uint64_t signedWord385(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
constexpr uint32_t sceneSlot385[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
}
// orig zettai 0x1417a0, mugen-1 0x143ac0, mugen-2 0x1421e0, eigou-1 0x144b00, eigou-2 0x144720; cluster C01123
// Select the first available entry for the current page.
uint32_t C01123(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50);
    for (unsigned i=0;i<8;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x40,31);
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t row=0x10c,column=0x114,tableField=0x11c,baseOffset=0x28;
    constexpr uint32_t current=0x118,destField=0x120,captionOffset=0x38,recordSize=336,nameOffset=0x2c;
#else
    constexpr uint32_t row=0xf8,column=0x100,tableField=0x108,baseOffset=8;
    constexpr uint32_t current=0x104,destField=0x10c,captionOffset=0x68,recordSize=300,nameOffset=0x28;
#endif
    uint32_t base=load<uint32_t>(self.addr+tableField);
#if !GA2_DISC_IS(EIGOU_1)
    base+=load<uint32_t>(self.addr+0xf4)*16u;
#endif
    const uint32_t index=load<uint32_t>(self.addr+row)*6u+load<uint32_t>(self.addr+column);
    if (static_cast<int32_t>(index)>=load<int32_t>(base+baseOffset)) return 0;
    const uint32_t record=load<uint32_t>(base+baseOffset+0xc)+index*recordSize;
    if (load<int16_t>(record+6)<=0) return 0;
    if (load<uint32_t>(record)==1) {
#if !GA2_DISC_IS(EIGOU_2)
        (void)Game_CallSlotObjectMethod_C01225(gptr<void>(load<uint32_t>(self.addr)),
            GA2_DISC_IS(EIGOU_1)?6:7,GA2_DISC_IS(EIGOU_1)?4:3,0);
#endif
        Game_SetSceneBlend_C01226(gptr<void>(load<uint32_t>(self.addr)),load<uint32_t>(record+8));
        return 1;
    }
    const uint32_t slot=sceneSlot385[GA2_DISC];
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t bitsOffset=0;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t bitsOffset=0xc;
#else
    constexpr uint32_t bitsOffset=8;
#endif
    const uint32_t words=load<uint32_t>(scene+0x1c)+bitsOffset;
    for (int32_t i=0;i<load<int16_t>(record+4);++i) {
        const uint32_t key=load<uint32_t>(record+8+4u*static_cast<uint32_t>(i));
        if (!Game_TestIndexedBit_C01572(gptr<void>(words),signedWord385(key))) continue;
        const uint32_t destination=load<uint32_t>(self.addr+destField);
        const uint32_t caption=load<uint32_t>(self.addr+tableField)+captionOffset;
        store<uint32_t>(self.addr+current,static_cast<uint32_t>(i));
        (void)Libc_strcpy(gptr<char>(destination+0x24),gptr<const char>(record+nameOffset+0x20u*static_cast<uint32_t>(i)));
        (void)Libc_strcpy(gptr<char>(destination+4),gptr<const char>(caption));
        if (load<uint32_t>(destination)==2 && load<uint32_t>(destination+0x44)) {
            const uint32_t old=load<uint32_t>(destination+0x48);
            if (old) Common_ReleasePoolNode_C00195(signedWord385(old));
            store<uint32_t>(destination+0x48,load<uint32_t>(destination+0x44));
            store<uint32_t>(destination+0x5c,load<uint32_t>(destination+0x54));
            store<uint32_t>(destination+0x60,load<uint32_t>(destination+0x58));
            store<uint32_t>(destination+0x44,0);
        }
        store<uint32_t>(destination,1);
        return 1;
    }
    return 0;
}
GA2_END_DISC_NS
