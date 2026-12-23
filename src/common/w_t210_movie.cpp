// t210: the reset of the movie playback thread state.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t210.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0011a448, mugen-1 0x0011a5a0, mugen-2 0x0011a4c8, eigou-1 0x0011a5a0, eigou-2 0x0011a5a0; cluster C00479
// descriptive name: wakes the movie thread, deletes it and resets the state words; returns what C05041(0) returns.
// Frame 0x10: s0 +0, ra +8.
int32_t Common_ResetMovieState_C00479()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    Common_WakeMovieThread_C00484();
    (void)DeleteThread(static_cast<uint64_t>(static_cast<int64_t>(load<int32_t>(kData_Word_MovieThread_t210))));
    store<uint32_t>(kData_Word_Movie6674_t210, 0u);
    store<uint32_t>(kData_Word_Movie6670_t210, 0xffffffffu);
    store<uint32_t>(kData_Word_MovieThread_t210, 0xffffffffu);
    store<uint32_t>(kData_Word_Movie6680_t210, 0u);
    store<uint32_t>(kData_Word_Movie6684_t210, 0u);
    store<uint32_t>(kData_Word_Movie667c_t210, 0u);
    return Common_StoreGlobalWord_C05041(0u);
}
GA2_END_DISC_NS
