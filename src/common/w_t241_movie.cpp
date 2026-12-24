// t241: probes a movie file and opens it when it is a program stream. The name is descriptive.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_n4_a.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

// orig zettai 0x00243c58, mugen-1 0x0025d858, mugen-2 0x00245708, eigou-1 0x0026a560, eigou-2 0x0025e8c8; cluster C05019
// C05118 reads the head of `path` to `dest` and gives the stream kind, which is stored in the global word. For kind 1
// the movie is opened (C05016, with the same second argument as input and 1 as its unused third) and its result
// returned; else 0. Frame 0x20: s0 +0, s1 +8, ra +0x10.
int32_t Game_OpenMovieIfProgramStream_C05019(gptr<const char> path, uint32_t dest)
{
    ::ga2::GuestFrame frame(0x20u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x10u, w114::kRa);
    const int32_t kind = Common_ProbeStreamHeader_C05118(path, dest);
    ::ga2::store<int32_t>(kData_BlitState_2cfa28, kind);
    if (kind != 1)
        return 0;
    return Game_OpenMovieByPath_C05016(path, static_cast<int32_t>(dest), 1u);
}
GA2_END_DISC_NS
