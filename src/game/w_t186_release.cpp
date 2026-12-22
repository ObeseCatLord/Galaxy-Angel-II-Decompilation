// Wave t186, game: release functions. Descriptive names.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t186.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;

    void releaseTexture186(uint32_t texture) { (void)Axl_ReleaseTexture_C04692(gptr<void>(texture)); }
    // a texture slot: released, then cleared
    void takeTexture186(uint32_t slot)
    {
        const uint32_t texture = load<uint32_t>(slot);
        if (texture != 0u)
        {
            releaseTexture186(texture);
            store<uint32_t>(slot, 0u);
        }
    }
}

// orig zettai 0x001d12f0, mugen-1 0x001e8e00, mugen-2 0x001d2d90, eigou-1 0x001f2db8, eigou-2 0x001e99e0; cluster C03305
// Releases a textured panel: the texture +8, then two lists of 12 byte records (texture first, signed 16 bit counts read
// again after every release; a null texture is passed on), then pushes the node +4 to the pool (C00037, kind 2) and clears
// +4, +8 and the counts. Frame 0x20.
void Game_ReleasePanelTextures_C03305(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kRa);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kCountA = 0x34u, kListA = 0x38u, kCountB = 0x36u, kListB = 0x50u;
#else
    constexpr uint32_t kCountA = 0x40u, kListA = 0x44u, kCountB = 0x42u, kListB = 0x5cu;
#endif
    const uint32_t s = self.addr;
    const uint32_t own = load<uint32_t>(s + 8u);
    if (own != 0u)
        releaseTexture186(own);
    const auto list = [s](uint32_t countAt, uint32_t first) {
        uint32_t record = s + first;
        for (int32_t i = 0; i < load<int16_t>(s + countAt); ++i, record += 0xcu)
        {
            releaseTexture186(load<uint32_t>(record));
            store<uint32_t>(record, 0u);
        }
    };
    list(kCountA, kListA);
    list(kCountB, kListB);
    (void)Common_PoolPushNodeIfNonzero_C00037(gptr<void>(kData_Obj_TexHeapOwner_t186), kData_Obj_DefaultHeap_t186,
                                              static_cast<int32_t>(load<uint32_t>(s + 4u)), 2u);
    store<uint32_t>(s + 4u, 0u);
    store<uint16_t>(s + kCountB, 0u);
    store<uint32_t>(s + 8u, 0u);
    store<uint16_t>(s + kCountA, 0u);
}

// orig zettai 0x00156c80, mugen-1 0x0015ca58, mugen-2 0x00158718, eigou-1 0x0015eab8, eigou-2 0x0015d488; cluster C01473
// Releases the textures and nodes of a scene object: callback 6, the Cg node at +0xb8 (+0x1a8) of the list +0x48, two work
// word arrays, 2 single textures, 5 (10) pairs of entries of five textures each (the entry is freed, then its slot cleared)
// and 5 more textures; then clears the list words. A single texture's slot is cleared after its release. Frame 0x50.
void Game_ReleaseSceneTextures_C01473(::ga2::gptr<void> self)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x48, w114::kRa);
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kNode = 0xb8u, kWorkA = 0xbcu, kWorkB = 0xe4u, kWords = 5u, kSingles = 0x134u, kPairs = 0x10cu,
                       kPairCount = 5u, kRest = 0x13cu, kEnd1 = 0xb4u, kEnd2 = 0xb0u;
#else
    constexpr uint32_t kNode = 0x1a8u, kWorkA = 0x1acu, kWorkB = 0x1fcu, kWords = 10u, kSingles = 0x3b4u, kPairs = 0x364u,
                       kPairCount = 10u, kRest = 0x3bcu, kEnd1 = 0x1a4u, kEnd2 = 0x1a0u;
#endif
    const uint32_t s = self.addr;
    (void)Game_CallCallbackWithWordArg_C01502(static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(s))), 6u);
    const uint32_t node = load<uint32_t>(s + kNode);
    if (node != 0u)
    {
        Common_ReleaseCgNode_C00549(gptr<void>(load<uint32_t>(s + 0x48u)), gptr<void>(node));
        store<uint32_t>(s + kNode, 0u);
    }
    for (uint32_t i = 0; i < kWords; ++i)
    {
        store<uint32_t>(s + kWorkB + 4u * i, 0u);
        store<uint32_t>(s + kWorkA + 4u * i, 0u);
    }
    for (uint32_t i = 0; i < 2u; ++i)
        takeTexture186(s + kSingles + 4u * i);
    for (uint32_t i = 0; i < kPairCount; ++i)
        for (uint32_t j = 0; j < 2u; ++j)
        {
            const uint32_t slot = s + kPairs + 8u * i + 4u * j;
            const uint32_t entry = load<uint32_t>(slot);
            if (entry == 0u)
                continue;
            for (uint32_t k = 0; k < 4u; ++k)
                if (const uint32_t texture = load<uint32_t>(entry + 4u * k); texture != 0u)
                    releaseTexture186(texture);
            if (const uint32_t texture = load<uint32_t>(entry + 0x10u); texture != 0u)
                releaseTexture186(texture);
            (void)C00060(gptr<void>(entry));
            store<uint32_t>(slot, 0u);
        }
    for (uint32_t i = 0; i < 5u; ++i)
        takeTexture186(s + kRest + 4u * i);
    store<uint32_t>(s + kEnd1, 0u);
    store<uint32_t>(s + 0x48u, 0u);
    store<uint32_t>(s + 0x4cu, 0u);
    store<uint32_t>(s + 0x50u, 0u);
    store<uint32_t>(s + kEnd2, 0u);
}

#if !GA2_DISC_IS(EIGOU_1)
namespace
{
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kOmakeLine186 = 0x34cu;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kOmakeLine186 = 0x398u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kOmakeLine186 = 0x36fu;
#else
    constexpr uint32_t kOmakeLine186 = 0x3c0u;
#endif
}

// orig zettai 0x00140030, mugen-1 0x00142338, mugen-2 0x00140a68, eigou-2 0x00142f98; cluster C06735
// descriptive name (game/scene_omake.cpp): destructor of the omake scene. Releases the texture +0x128 of every 0x12c byte
// record of six arrays ({count +8, records +0x14} every 0x10), the block +0x88, then the six record blocks from the last to
// the first, and with flag bit 0 the object (v0 = C00060's result, else 0). Frame 0x50.
uint64_t Game_DestroyOmakeScene_C06735(::ga2::gptr<void> self, uint64_t flags)
{
    const uint32_t s = self.addr;
    {
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x28, w114::kS5);
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x48, w114::kRa);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x30, 22u);
        w114::save(frame, 0x38, 23u);
        w114::save(frame, 0x40, 30u);
        for (uint32_t off = 0; off < 0x60u; off += 0x10u)
        {
            const uint32_t countAt = s + 8u + off;
            if (load<int32_t>(countAt) <= 0)
                continue;
            int32_t i = 0;
            uint32_t record = 0u;
            do
            {
                const uint32_t texture = load<uint32_t>(load<uint32_t>(s + 0x14u + off) + record + 0x128u);
                record += 0x12cu;
                if (texture != 0u)
                    releaseTexture186(texture);
                ++i;
            } while (i < load<int32_t>(countAt));
        }
        (void)C00024(gptr<void>(kData_Obj_DefaultHeap_t186), gptr<void>(load<uint32_t>(s + 0x88u)),
                     kData_Str_OmakeSceneFile_t186, kOmakeLine186);
        if (s != 0xfffffff8u)
            for (uint32_t at = s + 0x58u; at != s - 8u; at -= 0x10u)
                if (const uint32_t block = load<uint32_t>(at + 0xcu); block != 0u)
                    (void)C00062(gptr<void>(block));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
#endif
GA2_END_DISC_NS
