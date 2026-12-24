// Scene initialization and fade timing.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlots391[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
uint32_t scene391() {
    const uint32_t slot=sceneSlots391[GA2_DISC]; uint32_t p=load<uint32_t>(slot);
    if(!p) { p=C00059(0x20).addr; Game_InitGalaxyScene_C00986(gptr<void>(p)); store<uint32_t>(slot,p); }
    return p;
}
}
// orig zettai 0x147e70, mugen-1 0x14ac18, mugen-2 0x1486d8, eigou-1 0x14bef0, eigou-2 0x14b7a0; cluster C01233
void C01233(gptr<void> self)
{
#if GA2_FAMILY_IS(A)
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,19); w114::save(f,0x20,31);
#else
    ::ga2::GuestFrame f(0x40);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,19);
    w114::save(f,0x20,20); w114::save(f,0x28,21); w114::save(f,0x30,31);
#endif
    constexpr uint32_t vtables[]{0x2d47c8,0x2f0e18,0x2d62c8,0x2fefa8,0x2f1ed8};
    constexpr uint32_t data[]{0x2bced0,0x2d93d0,0x2be9d0,0x2e7450,0x2da478};
    store<uint32_t>(self.addr+4,vtables[GA2_DISC]);
    store<uint32_t>(self.addr+8,C00059(0x28).addr);
    const uint32_t setup=C01236();
    const uint32_t holder=load<uint32_t>(self.addr+8);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t size=0x830;
    const uint32_t manager=C00059(size).addr;
    Game_InitSlgManager_C01641(gptr<void>(manager),setup,0);
#else
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t size=0xf20, sceneIndex=0xaeac;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t size=0xd30, sceneIndex=0x9d98;
#else
    constexpr uint32_t size=0xd30, sceneIndex=0x9d9c;
#endif
    const uint32_t manager=C00059(size).addr;
    const uint32_t child=load<uint32_t>(scene391()+0x1c);
    Game_InitSlgManager_C01641(gptr<void>(manager),setup,load<uint32_t>(child+sceneIndex));
#endif
    store<uint32_t>(holder,manager);
    const uint32_t current=load<uint32_t>(self.addr+8);
    const uint32_t list=C00059(8).addr; Common_ListInit(gptr<void>(list)); store<uint32_t>(current+4,list);
    const uint32_t refreshed=load<uint32_t>(self.addr+8);
    Game_SetWord_C01707(gptr<void>(load<uint32_t>(refreshed)),load<uint32_t>(refreshed+4));
    (void)Common_RefFontTextureTail_C00285();
    Game_InitRecordWithDataPointers(gptr<void>(load<uint32_t>(self.addr+8)+8));
    const uint32_t record=load<uint32_t>(self.addr+8);
    store<uint32_t>(record+0x24,GA2_FAMILY_IS(A)?1:3);
    store<uint32_t>(record+0x14,data[GA2_DISC]); store<uint32_t>(record+0x18,4);
    store<uint32_t>(record+0x1c,data[GA2_DISC]-0x10); store<uint32_t>(record+0x20,data[GA2_DISC]+0x20);
}
// orig zettai 0x13bfe8, mugen-1 0x13d0d0, mugen-2 0x13cb80, eigou-2 0x13df58; cluster C06722
void C06722(gptr<void> self,float dt)
{
#if !GA2_DISC_IS(EIGOU_1)
    ::ga2::GuestFrame f(0x30);
    w114::save(f,0,16); w114::save(f,8,17); w114::save(f,0x10,18); w114::save(f,0x18,31);
    auto *ctx=::ga2::g_env.ctx; const uint32_t saved=std::bit_cast<uint32_t>(ctx->f[20]);
    store<uint32_t>(f.addr()+0x20,saved); ctx->f[20]=dt;
    struct Restore { decltype(ctx) c; uint32_t bits; ~Restore(){c->f[20]=std::bit_cast<float>(bits);} } restore{ctx,saved};
    constexpr uint32_t frameworks[]{0x2d3be4,0x2f01e4,0x2d56e4,0,0x2f12a4};
    constexpr uint32_t blends[]{0x2b68f4,0x2d2df4,0x2b83f4,0,0x2d3e74};
    const uint32_t slot=frameworks[GA2_DISC]; uint32_t framework=load<uint32_t>(slot);
    if(!framework) { framework=C00059(0xc8).addr; CFramework_Init_C00296(gptr<void>(framework)); store<uint32_t>(slot,framework); }
    const auto controls=Common_ElementAddr50(gptr<void>(framework),0);
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t timer=0x4c, state=0x6c, cg=0x19c;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t timer=0x50, state=0x6c, cg=0x19c;
#else
    constexpr uint32_t timer=0x88, state=0xa4, cg=0x1d8;
#endif
    const float elapsed=load<float>(self.addr+timer)+dt; store<float>(self.addr+timer,elapsed);
    const uint32_t phase=load<uint32_t>(self.addr+state);
    if(phase==0) {
        if(5.f<=elapsed || Common_AnyChildVfn10_C00347(controls,0x800) || Common_AnyChildVfn10_C00347(controls,0x20)) {
            Common_SetBlendDefault(gptr<void>(load<uint32_t>(blends[GA2_DISC])),2,0);
            store<uint32_t>(self.addr+state,load<uint32_t>(self.addr+state)+1);
        }
    } else if(phase==1 && !Common_HasWord4(gptr<void>(load<uint32_t>(blends[GA2_DISC])))) {
        Common_InitFade(gptr<void>(load<uint32_t>(blends[GA2_DISC])));
        (void)Cg_SetVisible(gptr<void>(load<uint32_t>(self.addr+0xc)),gptr<void>(load<uint32_t>(self.addr+cg)),0);
        C01012(self);
    }
#else
    (void)self; (void)dt;
#endif
}
GA2_END_DISC_NS
