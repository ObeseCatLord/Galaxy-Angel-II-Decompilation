// Scene-driven CG reference and callback setup.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#if GA2_FAMILY_IS(A)
GA2_BEGIN_DISC_NS
namespace {
using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
uint64_t sx386(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
uint32_t sceneData386()
{
    constexpr uint32_t slot=GA2_DISC_IS(ZETTAI)?0x2d3be8u:0x2d56e8u;
    uint32_t scene=load<uint32_t>(slot);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(slot,scene);
    }
    return load<uint32_t>(scene+0x1c);
}
}
// orig zettai 0x14edf0, mugen-2 0x14f658; cluster C06766
void C06766(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x40);
    for (unsigned i=0;i<6;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x30,31);
    const auto words=Game_AddressOf5C54(gptr<void>(sceneData386()));
    uint32_t first=Game_GetIndexedWord(words,0x15);
    const uint32_t second=Game_GetIndexedWord(words,0x16);
    if (first-1u>=5u) first=1;
    const uint32_t index=first*2u+second;
    (void)Common_ReplaceReference_C00617(sx386(load<uint32_t>(self.addr+4)),
        sx386(load<uint32_t>(self.addr+0xe8)),sx386(load<uint32_t>(self.addr+0x34+index*4u)));
    (void)Common_ReplaceReference_C00617(sx386(load<uint32_t>(self.addr+4)),
        sx386(load<uint32_t>(self.addr+0xec)),sx386(load<uint32_t>(self.addr+0x5c+index*4u)));
    constexpr uint32_t base=GA2_DISC_IS(ZETTAI)?4u:12u;
    const uint32_t data=sceneData386()+base;
    const uint32_t selection=load<uint32_t>(self.addr+0xac);
    const int32_t row=load<int16_t>(data+0xb0+selection*2u);
    const int32_t column=load<int16_t>(data+0xf0+selection*2u);
    store<uint32_t>(self.addr+0xa8,load<uint32_t>(data+0x30+selection*4u));
    const uint32_t selected=static_cast<uint32_t>(row)*2u+static_cast<uint32_t>(column);
    (void)Common_ReplaceReference_C00617(sx386(load<uint32_t>(self.addr+4)),
        sx386(load<uint32_t>(self.addr+0xf0)),sx386(load<uint32_t>(self.addr+0x34+selected*4u)));
    constexpr uint32_t callback=GA2_DISC_IS(ZETTAI)?0x2869d0u:0x288490u;
    constexpr uint32_t listCallback=GA2_DISC_IS(ZETTAI)?0x286a68u:0x288528u;
    Cg_SetPair(gptr<void>(load<uint32_t>(self.addr+4)),gptr<void>(load<uint32_t>(self.addr+0xf4)),callback,self.addr);
    for (unsigned i=0;i<5;++i)
        Cg_SetPair(gptr<void>(load<uint32_t>(self.addr+4)),gptr<void>(load<uint32_t>(self.addr+0xf8+4*i)),listCallback,self.addr);
    (void)Cg_SetBit30(gptr<void>(load<uint32_t>(self.addr+4)),gptr<void>(load<uint32_t>(self.addr+0x10c)),0);
    (void)Unknown_C00592(sx386(load<uint32_t>(self.addr+4)),sx386(load<uint32_t>(self.addr+0xc)),1);
}
GA2_END_DISC_NS
#endif
