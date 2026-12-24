#include "ga2gen.h"
#include "common/w_t114_frame.h"

#include <cstdint>
GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;
// orig zettai 0x2680a8, mugen-1 0x283cb0, mugen-2 0x269b58, eigou-1 0x290a30, eigou-2 0x284d20; cluster C05650
// Flush the stream when both bits of the 0x9 mask are set.
uint64_t Libc_lflush_C05650(uint64_t fp)
{
    bool flush;
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
        flush = (load<uint16_t>(static_cast<uint32_t>(fp) + 0xcu) & 9u) == 9u;
    }
    if (flush)
        return Libc_fflush(fp);
    return 0u;
}

GA2_END_DISC_NS
