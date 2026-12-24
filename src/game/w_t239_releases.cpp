// t239: releases of model effects. Each takes the object word at +0x60 off the model system's list, deletes the object
// through its vtable (+0x1c, slot +8) with flags 3 (a2 keeps the object), and then gives back the clump at +0x64 to the
// game's clump list; C02381, C03027 and C07057 differ after the delete. Frame 0x10: s0 +0, ra +8.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t234.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::gptr;

namespace
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kClumps239 = 0x5c0u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kClumps239 = 0x734u;
#else
    constexpr uint32_t kClumps239 = 0x670u;
#endif

    void saveFrame239(const ::ga2::GuestFrame &frame)
    {
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kRa);
    }

    void dropObject239(uint32_t block)
    {
        const uint32_t key = at<uint32_t>(block);
        Common_RemoveWordFromList28_C00429(gptr<void>(at<uint32_t>(at<uint32_t>(kData_Ptr_ModelSystem_t234) + 4u)), key);
        const uint32_t object = at<uint32_t>(block);
        if (object != 0u)
        {
            const uint32_t slot = at<uint32_t>(object + 0x1cu) + 8u;
            const uint32_t adjust = static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(slot)));
            const uint32_t function = at<uint32_t>(slot + 4u);
            ::ga2::call<void(uint32_t, uint64_t, uint64_t)>(
                function, object + adjust, 3u, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(object))));
        }
    }

    void releaseClump239(uint32_t clump)
    {
        Common_ReleaseClumpParts_C00646(gptr<void>(at<uint32_t>(kData_Ptr_Game_t234) + kClumps239), gptr<void>(clump));
    }

    void releaseEffect239(uint32_t self)
    {
        ::ga2::GuestFrame frame(0x10u);
        saveFrame239(frame);
        const uint32_t block = self + 0x60u;
        dropObject239(block);
        releaseClump239(at<uint32_t>(block + 4u));
    }
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001a44b0, eigou-1 0x001a9a30, eigou-2 0x001a5038; cluster C02393
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02393(gptr<void> self)
{
    releaseEffect239(self.addr);
}
#endif

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001a4eb0, eigou-1 0x001aa440, eigou-2 0x001a5a38; cluster C02400
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02400(gptr<void> self)
{
    releaseEffect239(self.addr);
}
#endif

// orig zettai 0x001994b8, mugen-1 0x001a7520, mugen-2 0x0019af58, eigou-1 0x001acac0, eigou-2 0x001a80a8; cluster C02431
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02431(gptr<void> self)
{
    releaseEffect239(self.addr);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001a7c10, eigou-1 0x001ad1b0, eigou-2 0x001a8798; cluster C02437
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02437(gptr<void> self)
{
    releaseEffect239(self.addr);
}
#endif

// orig zettai 0x0019a6c0, mugen-1 0x001a83e8, mugen-2 0x0019c160, eigou-1 0x001ad988, eigou-2 0x001a8f70; cluster C02444
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02444(gptr<void> self)
{
    releaseEffect239(self.addr);
}

// orig zettai 0x0019ac30, mugen-1 0x001a8958, mugen-2 0x0019c6d0, eigou-1 0x001adef8, eigou-2 0x001a94e0; cluster C02452
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02452(gptr<void> self)
{
    releaseEffect239(self.addr);
}

// orig zettai 0x0019bc08, mugen-1 0x001a99d8, mugen-2 0x0019d6a8, eigou-1 0x001aef78, eigou-2 0x001aa560; cluster C02467
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02467(gptr<void> self)
{
    releaseEffect239(self.addr);
}

// orig zettai 0x0019c3e8, mugen-1 0x001aa1b0, mugen-2 0x0019de88, eigou-1 0x001af750, eigou-2 0x001aad38; cluster C02473
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02473(gptr<void> self)
{
    releaseEffect239(self.addr);
}

// orig zettai 0x0019ca20, mugen-1 0x001aa7c8, mugen-2 0x0019e4c0, eigou-1 0x001afd68, eigou-2 0x001ab350; cluster C02479
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02479(gptr<void> self)
{
    releaseEffect239(self.addr);
}

// orig zettai 0x0019d0b0, mugen-1 0x001aae30, mugen-2 0x0019eb50, eigou-1 0x001b03d0, eigou-2 0x001ab9b8; cluster C02485
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02485(gptr<void> self)
{
    releaseEffect239(self.addr);
}

// orig zettai 0x0019d6c0, mugen-1 0x001ab428, mugen-2 0x0019f160, eigou-1 0x001b09c8, eigou-2 0x001abfb0; cluster C02491
// Deletes the object of +0x60, then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C02491(gptr<void> self)
{
    releaseEffect239(self.addr);
}

#if !GA2_FAMILY_IS(A)
// orig mugen-1 0x001a2c28, eigou-1 0x001a8180, eigou-2 0x001a37b0; cluster C02381
// Deletes the object of +0x60; when the word +0x110 (+0xb0 from +0x60) is set, its tree is queued (no clump).
void Game_ReleaseTreeEffect_C02381(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame239(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject239(block);
    const uint32_t tree = at<uint32_t>(block + 0xb0u);
    if (tree != 0u)
        Common_QueueTreeOfWord30_C00090(gptr<void>(tree));
}
#endif

// orig zettai 0x001c54f0, mugen-1 0x001c9ba8, mugen-2 0x001c6f90, eigou-1 0x001d11f8, eigou-2 0x001ca740; cluster C03027
// Deletes the object of +0x60, then releases the clump of +0x64 when that word is set.
void Game_ReleaseOptionalClumpEffect_C03027(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame239(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject239(block);
    const uint32_t clump = at<uint32_t>(block + 4u);
    if (clump != 0u)
        releaseClump239(clump);
}

#if GA2_FAMILY_IS(A)
// orig zettai 0x001b0aa8, mugen-2 0x001b2548; cluster C07057
// Deletes the object of +0x60, calls C01910 on the object of +0xe4 (+0x84 from +0x60), then releases the clump of +0x64.
void Game_ReleaseClumpEffect_C07057(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    saveFrame239(frame);
    const uint32_t block = self.addr + 0x60u;
    dropObject239(block);
    (void)Game_SetTwoWordsOne_C01910(gptr<void>(at<uint32_t>(block + 0x84u)));
    releaseClump239(at<uint32_t>(block + 4u));
}
#endif
GA2_END_DISC_NS
