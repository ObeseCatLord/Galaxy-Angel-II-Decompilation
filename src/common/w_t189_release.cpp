// t189: release routines: two texture release wrappers and the release of the textures, Cg nodes and pool nodes of
// scene objects. Names are descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
    uint64_t sign189(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void releaseTextureIfSet189(uint32_t texture)
    {
        if (texture != 0u)
            (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
    }
}

// orig zettai 0x0010b888, mugen-1 0x0010b8f0, mugen-2 0x0010b908, eigou-1 0x0010b8f0, eigou-2 0x0010b8f0; cluster C00194
// Releases a texture (C04692) behind a 0x10 byte frame; returns its v0.
int32_t Common_ReleaseTexture_C00194(gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return Axl_ReleaseTexture_C04692(texture);
}

// orig zettai 0x00120a98, mugen-1 0x00120cb0, mugen-2 0x00120b18, eigou-1 0x00120cb0, eigou-2 0x00120cb0; cluster C00566
// The same, in cgman_pd.cpp (the release function of the Cg nodes).
int32_t Common_ReleaseTexture_C00566(gptr<void> texture)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kRa);
    return Axl_ReleaseTexture_C04692(texture);
}

// orig zettai 0x001d2848, mugen-1 0x001eaa78, mugen-2 0x001d42e8, eigou-1 0x001f4a68, eigou-2 0x001eb658; cluster C03337
// The two Cg nodes at +0x4c (owner +0x48) are released and cleared with the word pairs at +0x54 and +0x58 (stride 8); the
// two pool nodes at +0x64 are released and cleared; then the textures of the two tables at +0x74 and +0x204 (100 entries;
// mugen-1, eigou-1, eigou-2: +0x274, 128 entries) are released alternately, the words kept. Frame 0x30.
void Game_ReleaseResourceSlots_C03337(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x30u);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x28u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    const uint32_t object = self.addr;
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = object + 0x4cu + 4u * i;
        const uint32_t pair = object + 0x58u + 8u * i;
        const uint32_t node = at<uint32_t>(slot);
        const uint32_t owner = at<uint32_t>(object + 0x48u);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
        at<uint32_t>(slot) = 0u;
        at<uint32_t>(pair - 4u) = 0u;
        at<uint32_t>(pair) = 0u;
    }
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = object + 0x64u + 4u * i;
        Common_ReleasePoolNode_C00195(sign189(at<uint32_t>(slot)));
        at<uint32_t>(slot) = 0u;
    }
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kSecond = 0x204u, kCount = 100u;
#else
    constexpr uint32_t kSecond = 0x274u, kCount = 128u;
#endif
    for (uint32_t i = 0; i < kCount; ++i)
    {
        releaseTextureIfSet189(at<uint32_t>(object + 0x74u + 4u * i));
        releaseTextureIfSet189(at<uint32_t>(object + kSecond + 4u * i));
    }
}

// orig zettai 0x00158048, mugen-1 0x0015e498, mugen-2 0x00159ae0, eigou-1 0x001604f8, eigou-2 0x0015eec8; cluster C01509
// Runs the callback at +0x78 with 6 (C01516), clears +0x78 and +0x7c, releases the Cg node +0x50 (owner +0x48), clears the
// four words +0x60 down to +0x54, and releases and clears the two textures at +0x64. `self` reaches C01516 whole. Frame 0x20.
void Game_ReleaseSceneResources_C01509(uint64_t self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const uint32_t object = static_cast<uint32_t>(self);
    (void)Game_CallCallbackAt78WithWordArg_C01516(self, 6u);
    at<uint32_t>(object + 0x78u) = 0u;
    at<uint32_t>(object + 0x7cu) = 0u;
    {
        const uint32_t owner = at<uint32_t>(object + 0x48u);
        const uint32_t node = at<uint32_t>(object + 0x50u);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    at<uint32_t>(object + 0x50u) = 0u;
    for (uint32_t i = 0; i < 4u; ++i)
        at<uint32_t>(object + 0x60u - 4u * i) = 0u;
    for (uint32_t i = 0; i < 2u; ++i)
    {
        const uint32_t slot = object + 0x64u + 4u * i;
        const uint32_t texture = at<uint32_t>(slot);
        if (texture != 0u)
        {
            (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
            at<uint32_t>(slot) = 0u;
        }
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x001ddef0, mugen-2 0x001df998; cluster C07212
// Releases and clears the texture at +0x54 (when set), releases the Cg node +0x4c (owner +0x48) and clears +0x4c and +0x50.
void Game_ReleaseTextureAndNode_C07212(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t object = self.addr;
    const uint32_t texture = at<uint32_t>(object + 0x54u);
    if (texture != 0u)
    {
        (void)Axl_ReleaseTexture_C04692(gptr<void>(texture));
        at<uint32_t>(object + 0x54u) = 0u;
    }
    {
        const uint32_t owner = at<uint32_t>(object + 0x48u);
        const uint32_t node = at<uint32_t>(object + 0x4cu);
        Common_ReleaseCgNode_C00549(gptr<void>(owner), gptr<void>(node));
    }
    at<uint32_t>(object + 0x4cu) = 0u;
    at<uint32_t>(object + 0x50u) = 0u;
}
#endif
GA2_END_DISC_NS
