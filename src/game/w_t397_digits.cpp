#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t galaxySlots[]={0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t sceneSlots[]={0x2cca6c,0x2e8fbc,0x2ce58c,0x2f7070,0x2ea06c};
constexpr uint32_t statusOffsets[]={0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
uint32_t galaxy397()
{
    const uint32_t slot=galaxySlots[GA2_DISC];
    uint32_t galaxy=load<uint32_t>(slot);
    if (galaxy==0) {
        galaxy=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(galaxy));
        store<uint32_t>(slot,galaxy);
    }
    return galaxy;
}
int32_t digit397(int32_t value, uint32_t position)
{
    if (value<0) value=0;
    if (position==7) return (value-value/100000000)/10000000;
    constexpr int32_t places[]={1,10,100,1000,10000,100000,1000000};
    return (value/places[position])%10;
}
void draw397(uint64_t first,uint64_t reference,int32_t selector,gptr<void> sprite,
             gptr<void> glyphs,int32_t number,bool clamp)
{
    const uint32_t position=static_cast<uint32_t>(selector)-10u;
    if (position<8) {
        int32_t digit=digit397(number,position);
        if (clamp) {
            if (digit<0) digit=0;
            else if (digit>=10) digit=9;
        }
        const uint32_t value=load<uint32_t>(glyphs.addr+0x84+4u*static_cast<uint32_t>(digit));
        (void)Common_ReplaceReference_C00617(first,reference,
            static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
    }
    Common_DrawSpriteObject_C00527(sprite);
}
}
#if GA2_FAMILY_IS(A)
// orig zettai 0x1baca8, mugen-2 0x1bc748; cluster C07133
// Select the requested decimal glyph from the current scene record and draw it.
void C07133(uint64_t first,uint64_t reference,int32_t selector,gptr<void> sprite,gptr<void> glyphs)
{
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22);
    w114::save(frame,0x38,31);
    const uint32_t galaxy=galaxy397();
    if (load<uint32_t>(load<uint32_t>(galaxy+0x1c)+statusOffsets[GA2_DISC])==0) return;
    const uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    const uint32_t record=Game_GetTableWord174(gptr<void>(scene),load<int32_t>(scene+0x544));
    const int32_t value=load<int32_t>(record+(load<uint32_t>(scene+0x54c)!=0 ? 0x618 : 0x61c));
    draw397(first,reference,selector,sprite,glyphs,value,false);
}
#else
// orig mugen-1 0x1bc780, eigou-1 0x1c21e8, eigou-2 0x1bd318; cluster C02762
// Select and draw a decimal glyph using the active scene's value.
void C02762(uint64_t first,uint64_t reference,int32_t selector,gptr<void> sprite,gptr<void> glyphs)
{
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame frame(0x50);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22); w114::save(frame,0x38,23);
    w114::save(frame,0x40,30); w114::save(frame,0x48,31);
#else
    ::ga2::GuestFrame frame(0x40);
    w114::save(frame,0,16); w114::save(frame,8,17); w114::save(frame,0x10,18);
    w114::save(frame,0x18,19); w114::save(frame,0x20,20); w114::save(frame,0x28,21);
    w114::save(frame,0x30,22);
    w114::save(frame,0x38,31);
#endif
    const uint32_t galaxy=galaxy397();
    const uint32_t data=load<uint32_t>(galaxy+0x1c);
    const uint32_t status=load<uint32_t>(data+statusOffsets[GA2_DISC]);
    if (status==0 || status==3) return;
    const uint32_t scene=load<uint32_t>(sceneSlots[GA2_DISC]);
    int32_t value=0;
#if GA2_DISC_IS(EIGOU_1)
    const uint32_t mode=Game_GetIndexedWord(Game_AddressOf5C54(gptr<void>(data)),0x31);
    if (mode==0 || mode==1) {
        const int32_t key=load<int32_t>(scene+0x5fc);
        uint32_t record=0;
        if (key>0) record=Game_GetTableWord174(gptr<void>(scene),key);
        value=load<int32_t>(record+(mode==0 ? 0x75c : 0x758));
    } else if (mode==2) {
        const uint32_t record=Game_FindRecordByWord170(gptr<void>(scene),7);
        value=load<int32_t>(record+0x758);
    } else if (mode==3) value=Game_MeanOfFoundEntryWords_C01677();
#else
    const uint32_t record=Game_GetTableWord178(gptr<void>(scene),load<int32_t>(scene+0x554));
    value=load<int32_t>(record+(load<uint32_t>(scene+0x55c)!=0 ? 0x678 : 0x67c));
#endif
    draw397(first,reference,selector,sprite,glyphs,value,true);
}
#endif
GA2_END_DISC_NS
