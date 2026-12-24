// Transfer scene bits and update the selected event flags.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots391[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t scene391() {
    const uint32_t slot=sceneSlots391[GA2_DISC];
    uint32_t p=load<uint32_t>(slot);
    if(!p) { p=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(p)); store<uint32_t>(slot,p); }
    return p;
}
}
// orig zettai 0x151028, mugen-1 0x154c60, mugen-2 0x1518d8, eigou-1 0x156d10, eigou-2 0x1558c0; cluster C01345
void C01345()
{
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,31);
    const uint32_t child=load<uint32_t>(scene391()+0x1c);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t flagOff=4, first=5, limit=10, mask=0x80;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t flagOff=0xc, first=5, limit=10, mask=0x80;
#elif GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t flagOff=0x10, first=6, limit=12, mask=0x100;
#else
    constexpr uint32_t flagOff=0xc, first=6, limit=12, mask=0x100;
#endif
    for(uint32_t i=first;i<limit;++i) {
        const uint32_t current=scene391();
        const auto table=Game_AddressOf5C54(gptr<void>(load<uint32_t>(current+0x1c)));
        if(Game_TestBit100(table,static_cast<int32_t>(i)))
            store<uint32_t>(child+flagOff,load<uint32_t>(child+flagOff)|(mask<<(i-first)));
    }
}
// orig eigou-1 0x214128; cluster C03825
uint32_t C03825(uint64_t unused0,uint64_t unused1,uint64_t unused2,int64_t count,gptr<uint32_t> args)
{
#if GA2_DISC_IS(EIGOU_1)
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18);
    w114::save(f,0x18,19); w114::save(f,0x20,20); w114::save(f,0x28,31);
    if(count!=2) return 4;
    const uint32_t index=load<uint32_t>(args.addr);
    if(index>=5) return 4;
    const uint32_t mode=load<uint32_t>(args.addr+4);
    if(mode>=3) return 4;
    const uint32_t child=load<uint32_t>(scene391()+0x1c);
    const uint32_t low=0x400000u<<index, high=0x8000000u<<index;
    uint32_t flags=load<uint32_t>(child+0xc);
    if(mode==0) flags=(flags&~low)&~high;
    else if(mode==1) flags=(flags|low)&~high;
    else flags=(flags|low)|high;
    store<uint32_t>(child+0xc,flags);
    return 0;
#else
    (void)unused0; (void)unused1; (void)unused2; (void)count; (void)args; return 0;
#endif
}
GA2_END_DISC_NS
