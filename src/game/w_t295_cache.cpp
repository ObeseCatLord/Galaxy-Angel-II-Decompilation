// t295: background model cache operations.
#include "ga2gen.h"
#include "common/w_t114_frame.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;

// orig zettai 0x1cc6e0, mugen-1 0x1e41e8, mugen-2 0x1ce180, eigou-1 0x1ee128, eigou-2 0x1e4dc8; cluster C03253
// Cancel marked entries in each of the two caches.
void Game_CancelBackgroundCaches_C03253(gptr<void> caches)
{
    ::ga2::GuestFrame f(0x20u);
    w114::save(f, 0u, 16u);
    w114::save(f, 8u, 17u);
    w114::save(f, 0x10u, 31u);
    Common_CancelMarkedFiles_C00724(gptr<void>(load<uint32_t>(caches.addr)));
    Common_CancelMarkedFiles_C00724(gptr<void>(load<uint32_t>(caches.addr + 4u)));
}

// orig zettai 0x1cc770, mugen-1 0x1e4278, mugen-2 0x1ce210, eigou-1 0x1ee1b8, eigou-2 0x1e4e58; cluster C03255
// Cancel a named entry in the indexed cache.
uint32_t Game_CancelBackgroundCacheEntry_C03255(gptr<void> caches, int32_t index, gptr<const char> name)
{
    ::ga2::GuestFrame f(0x10u);
    w114::save(f, 0u, 31u);
    const uint32_t cache = load<uint32_t>(caches.addr + (static_cast<uint32_t>(index) << 2));
    return Common_CancelNamedFile_C00728(gptr<void>(cache), name);
}
GA2_END_DISC_NS
