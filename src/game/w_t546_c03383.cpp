#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(MUGEN_2) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
using ::ga2::gptr;
using ::ga2::load;

namespace {
constexpr uint32_t kTextureManager[]{0x2cd9a8u,0x2e9fd0u,0x2cf4c8u,0x2f80c0u,0x2eb080u};
uint64_t signedNode(uint32_t node) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(node))); }
}

// orig zettai 0x1d5970, mugen-1 0x1edbb0, mugen-2 0x1d7418, eigou-1 0x1f7c60, eigou-2 0x1ee790; cluster C03383
// Load the cached texture for the path and suffix; when present, open its display object and release the temporary texture reference.
uint64_t Game_LoadTextureAndOpenObject_C03383(gptr<void> owner,gptr<const char> path,uint64_t suffix,uint64_t key)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame,0x00u,w114::kS0);
    w114::save(frame,0x08u,w114::kS1);
    w114::save(frame,0x10u,w114::kS2);
    w114::save(frame,0x18u,w114::kS3);
    w114::save(frame,0x20u,w114::kRa);

    const gptr<void> texture=Game_LoadCachedTexture_C03239(
        gptr<void>(load<uint32_t>(kTextureManager[GA2_DISC])),1,path,suffix,0u);
    // UNVERIFIED: the texture-present path reaches OpenGObj and C00195; the unit fixture below exercises the loader's overlong-name miss.
    if(!texture) return 0u;
    const gptr<void> opened=OpenGObj(gptr<void>(load<uint32_t>(owner.addr+0x4cu)),path,texture,0u,static_cast<uint32_t>(key));
    Common_ReleasePoolNode_C00195(signedNode(texture.addr));
    return signedNode(opened.addr);
}
#endif
GA2_END_DISC_NS
