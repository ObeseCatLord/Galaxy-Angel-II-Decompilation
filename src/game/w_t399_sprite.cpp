// Sprite adjustment for the map-view draw path.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x1a6a18, mugen-1 0x1b4368, mugen-2 0x1a84b8, eigou-1 0x1b9e20, eigou-2 0x1b4f00; cluster C02650
// Temporarily adjust the sprite rectangle and optionally replace its texture.
void C02650(uint64_t unused0,uint64_t unused1,uint64_t unused2,
            ::ga2::gptr<void> sprite,::ga2::gptr<void> owner)
{
    using ::ga2::gptr; using ::ga2::load; using ::ga2::store;
    (void)unused0; (void)unused1; (void)unused2;
    ::ga2::GuestFrame frame(0x30);
    for(unsigned i=0;i<4;++i) w114::save(frame,8*i,16+i);
    w114::save(frame,0x20,31);
    auto *ctx=::ga2::g_env.ctx;
    store<float>(frame.addr()+0x28,ctx->f[20]);
    struct Restore { uint32_t slot; R5900Context *ctx; ~Restore(){ctx->f[20]=load<float>(slot);} } restore{frame.addr()+0x28,ctx};
    constexpr uint32_t scenes[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
    constexpr uint32_t settings[]{0x8b4c,0x9d9c,0x8b54,0xaeb0,0x9da0};
#if !GA2_FAMILY_IS(A)
    ctx->f[20]=0.f;
#endif
    uint32_t scene=load<uint32_t>(scenes[GA2_DISC]);
    if (!scene) {
        scene=C00059(0x20).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(scenes[GA2_DISC],scene);
    }
    const uint32_t data=load<uint32_t>(scene+0x1c);
    ctx->f[20]=load<uint32_t>(data+settings[GA2_DISC]) ? 0.f : (GA2_FAMILY_IS(A)?60.f:32.f);
    const float top=load<float>(sprite.addr+0x18)-ctx->f[20];
    const uint32_t texture=load<uint32_t>(owner.addr+0x124);
    const float bottom=load<float>(sprite.addr+0x20)-ctx->f[20];
    store<float>(sprite.addr+0x18,top);
    store<float>(sprite.addr+0x20,bottom);
    if (texture) {
        const uint32_t saved=load<uint32_t>(sprite.addr+0xc);
        store<uint32_t>(sprite.addr+0xc,texture);
        Common_DrawSpriteObject_C00527(sprite);
        store<uint32_t>(sprite.addr+0xc,saved);
    } else Common_DrawSpriteObject_C00527(sprite);
    const float afterTop=load<float>(sprite.addr+0x18)+ctx->f[20];
    const float afterBottom=load<float>(sprite.addr+0x20)+ctx->f[20];
    store<float>(sprite.addr+0x18,afterTop);
    store<float>(sprite.addr+0x20,afterBottom);
}
GA2_END_DISC_NS
