// t248: w_t248_objects.cpp
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
namespace
{
    constexpr uint32_t per248Object(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
    {
        const uint32_t values[]{z, m1, m2, e1, e2};
        return values[GA2_DISC];
    }
}

// orig zettai 0x2848a8, mugen-1 0x2a0640, mugen-2 0x286368, eigou-1 0x2ad3c0, eigou-2 0x2a16c0; cluster C06206
// Restores the sound control vtable; bit zero frees the object (vtable slot 3).
void Game_DeleteSoundKeepControl_C06206(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        store<uint32_t>(self.addr, per248Object(0x2d4278u, 0x2f0878u, 0x2d5d78u, 0x2fe978u, 0x2f1938u));
    }
    if ((flags & 1u) != 0u) AxlFixedMemPool_Free(gptr<void>(per248Object(0x838aa0u, 0x5565e0u, 0x83a720u, 0x564e60u, 0x557a60u)), self);
}

// orig zettai 0x284c50, mugen-1 0x2a09e8, mugen-2 0x286710, eigou-1 0x2ad768, eigou-2 0x2a1a68; cluster C06213
// Restores the sound control vtable; bit zero frees the object (vtable slot 3).
void Game_DeleteSoundShotControl_C06213(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        store<uint32_t>(self.addr, per248Object(0x2d4278u, 0x2f0878u, 0x2d5d78u, 0x2fe978u, 0x2f1938u));
    }
    if ((flags & 1u) != 0u) AxlFixedMemPool_Free(gptr<void>(per248Object(0x838aa0u, 0x5565e0u, 0x83a720u, 0x564e60u, 0x557a60u)), self);
}

// orig zettai 0x285d90, mugen-1 0x2a1bf0, mugen-2 0x287850, eigou-1 0x2ae970, eigou-2 0x2a2c70; cluster C06251
// Task base destructor, then optionally releases self (vtable slot 1).
uint64_t Game_DeleteSceneConfigTask_C06251(gptr<void> self, uint64_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        result = CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u) return C00060(self);
    return result;
}

// orig zettai 0x286398, mugen-1 0x2a21f8, mugen-2 0x287e58, eigou-1 0x2af148, eigou-2 0x2a3278; cluster C06275
// Task base destructor, then optionally releases self (vtable slot 1).
uint64_t Game_DeleteSceneOmakeTask_C06275(gptr<void> self, uint64_t flags)
{
    uint64_t result;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0u, w114::kS0);
        w114::save(frame, 8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        result = CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u) return C00060(self);
    return result;
}

GA2_END_DISC_NS
