// t336: access to the shared omake scene and event mode teardown.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include <bit>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace {
constexpr uint32_t sceneSlot336[]{0x2d3be8,0x2f01e8,0x2d56e8,0x2fe2e8,0x2f12a8};
constexpr uint32_t settings336[]{0x8b3c,0x9d85,0x8b44,0xae98,0x9d89};
uint32_t scene336()
{
    uint32_t scene=load<uint32_t>(sceneSlot336[GA2_DISC]);
    if (!scene) {
        // UNVERIFIED: full scene initialization needs the framework and resource setup.
        scene=C00059(0x20u).addr;
        Game_InitGalaxyScene_C00986(gptr<void>(scene));
        store<uint32_t>(sceneSlot336[GA2_DISC],scene);
    }
    return scene;
}
uint32_t settingsBase336() { return load<uint32_t>(scene336()+0x1c)+settings336[GA2_DISC]; }
void saveFloat336(const ::ga2::GuestFrame &f)
{
    store<uint32_t>(f.addr()+0x28,std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[20]));
}
}
// orig zettai 0x13e7e8, mugen-1 0x1407d0, mugen-2 0x13f398, eigou-1 0x1403e0, eigou-2 0x141600; cluster C01057
// Copy the scene settings bytes into the omake record.
void Game_CopyOmakeSceneSettings_C01057(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t base=settingsBase336();
#if GA2_FAMILY_IS(A)
    for(uint32_t i=0;i<8;++i) {
        const uint32_t value=load<uint8_t>(base+i);
        store<uint32_t>(self.addr+0x130+4*i,i==2 ? uint32_t(value==0) : value);
    }
#else
    constexpr uint32_t offsets[]{0,1,9,10,8};
    for(uint32_t i=0;i<5;++i)
        store<uint32_t>(self.addr+0xb0+4*i,load<uint8_t>(base+offsets[i]));
#endif
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x141190, eigou-1 0x140da0, eigou-2 0x141fc0; cluster C01089
// Copy the second set of scene settings into the omake record.
void Game_CopyOmakeSceneSettings2_C01089(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
    const uint32_t base=settingsBase336();
    constexpr uint32_t offsets[]{1,2,4,5,6};
    for(uint32_t i=0;i<5;++i) {
        const uint32_t value=load<uint8_t>(base+offsets[i]);
        store<uint32_t>(self.addr+0xd8+4*i,i==1 ? uint32_t(value==0) : value);
    }
}
#endif

// orig zettai 0x1658c0, mugen-1 0x16fba8, mugen-2 0x167360, eigou-1 0x173878, eigou-2 0x1706c8; cluster C01721
// Look up a scene map attribute using the indexed word table.
uint32_t Game_GetSceneMapAttribute_C01721(uint64_t unused, int32_t index)
{
    (void)unused;
    constexpr uint32_t tables[]{0x2dff48,0x2fd1a8,0x2e1be8,0x30b788,0x2fe5d8};
    const uint32_t limit=GA2_FAMILY_IS(A)?5u:6u;
    uint32_t object, entry;
    {
        ::ga2::GuestFrame frame(0x20);
        w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,31);
        const uint32_t n=static_cast<uint32_t>(index);
        if(n-1u>=limit) return GA2_FAMILY_IS(A)?3u:2u;
        object=Game_AddressOf5C54(gptr<void>(load<uint32_t>(scene336()+0x1c))).addr;
        entry=load<uint32_t>(tables[GA2_DISC]+4u*n);
    }
    // The original restores its frame before the tail call.
    return Game_GetIndexedWord(gptr<void>(object),static_cast<int32_t>(entry));
}

// orig zettai 0x1e4f08, mugen-1 0x1fd5e8, mugen-2 0x1e69b0, eigou-1 0x207e20, eigou-2 0x1fe1c8; cluster C03675
// Release event nodes or start the scene's audio fade.
void Game_EndEventParticle_C03675(gptr<void> self, uint64_t release)
{
    ::ga2::GuestFrame frame(0x30);
    w114::save(frame,0,16); w114::save(frame,8,17);
    w114::save(frame,0x10,18); w114::save(frame,0x18,19);
    w114::save(frame,0x20,31);
    auto *ctx=::ga2::g_env.ctx;
    saveFloat336(frame);
    constexpr uint32_t bitOffset[]{0x134,0x1804,0x13c,0x1b3c,0x1808};
    Game_SetBit1OfWord0_C01581(gptr<void>(load<uint32_t>(scene336()+0x1c)+bitOffset[GA2_DISC]),0);
    const uint32_t p=self.addr;
    if(release) {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0x48)),gptr<void>(load<uint32_t>(p+0x4c)));
        store<uint32_t>(p+0x4c,0);
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(p+0x48)),gptr<void>(load<uint32_t>(p+0x50)));
        store<uint32_t>(p+0x50,0);
        store<uint32_t>(p+0x5c,0);
    } else {
        const uint32_t state=load<uint32_t>(p+0x5c);
        if(state-1u<2u) {
            constexpr uint32_t audio[]{0x2b68f0,0x2d2df0,0x2b83f0,0x2e0e70,0x2d3e70};
            ctx->f[20]=2.f;
#if GA2_DISC_IS(ZETTAI)
            Game_FadeOutBgm_C06709(gptr<void>(load<uint32_t>(audio[GA2_DISC])),2.f);
#else
            Common_BgmMgrStop_C00705(gptr<void>(load<uint32_t>(audio[GA2_DISC])),2.f);
#endif
            Common_SetBlend(gptr<void>(load<uint32_t>(audio[GA2_DISC]+4)),2,0x80000000u,0,2.f);
            store<uint32_t>(p+0x5c,3);
        }
    }
    ctx->f[20]=std::bit_cast<float>(load<uint32_t>(frame.addr()+0x28));
}
GA2_END_DISC_NS
