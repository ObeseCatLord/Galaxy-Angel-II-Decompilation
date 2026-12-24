// Wave t264: entries and adapters.
#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/guest.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x25c5a8, mugen-1 0x2761a8, mugen-2 0x25e058, eigou-1 0x282f28, eigou-2 0x277218; cluster C05437
int32_t Sce_ScreamCommandEntry_C05437(uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3,
                                      uint32_t a4, uint32_t a5)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamCommand1D_C05438(a0, a1, a2, a3, a4, a5, 0u, 0u);
}

// orig zettai 0x25cdd0, mugen-1 0x2769d0, mugen-2 0x25e880, eigou-1 0x283750, eigou-2 0x277a40; cluster C05452
int32_t Sce_ScreamPollEntry_C05452()
{
    ::ga2::GuestFrame frame(0x10u);
    const uint32_t gp = static_cast<uint32_t>(w114::reg(28u));
    store<uint32_t>(gp - 0x7fbcu, 0u);
    w114::save(frame, 0u, w114::kRa);
    return Sce_ScreamPollCallbacks_C05375();
}

// orig zettai 0x278708, mugen-1 0x294308, mugen-2 0x27a1c8, eigou-1 0x2a1088, eigou-2 0x295388; cluster C05950
int32_t Sce_LoadModuleEntry_C05950(gptr<const char> path, int64_t length, gptr<const void> args, gptr<int32_t> result)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    return _sceSifLoadModule(path, length, args, result, 0u);
}

GA2_END_DISC_NS
