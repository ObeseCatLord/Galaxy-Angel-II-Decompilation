// t243: libcdvd's two stream seeks, the stream resume and the power off interrupt handler. Names are SDK symbol database
// matches.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t173.h"
#include "ga2/data_addr_wave_t194.h"
#include "ga2/data_addr_wave_t201.h"
#include "ga2/data_addr_wave_t202.h"
#include "ga2/data_addr_wave_t243.h"
#include "ga2/data_addr_wave_t93.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::load;
using ::ga2::store;

namespace
{
    uint64_t sx243c(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }

    // stream command `command` for `lbn` with the program's mode block; frame 0x10: ra at +0
    int32_t streamSeek243(uint32_t lbn, uint32_t command)
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0x00u, w114::kRa);
        return sceCdStream(lbn, 0u, 0u, command, sx243c(kData_Buf_CdStreamMode_t201));
    }
}

// orig zettai 0x0024d318, mugen-1 0x00266f18, mugen-2 0x0024edc8, eigou-1 0x00273c90, eigou-2 0x00267f88; cluster C05224
// sceCdStSeekF: stream command 9.
int32_t sceCdStSeekF(uint32_t lbn) { return streamSeek243(lbn, 9u); }

// orig zettai 0x0024d348, mugen-1 0x00266f48, mugen-2 0x0024edf8, eigou-1 0x00273cc0, eigou-2 0x00267fb8; cluster C05225
// sceCdStSeek: stream command 4.
int32_t sceCdStSeek(uint32_t lbn) { return streamSeek243(lbn, 4u); }

// orig zettai 0x0024d588, mugen-1 0x00267188, mugen-2 0x0024f038, eigou-1 0x00273f00, eigou-2 0x002681f8; cluster C05229
// sceCdStResume: sets the stream word, prints a message when the debug level is positive, sends stream command 8. The
// print gets the level in a1, as the original leaves it. Frame 0x10: ra at +0.
int32_t sceCdStResume()
{
    ::ga2::GuestFrame frame(0x10u);
    const int32_t level = load<int32_t>(kData_Word_CdVerbose_t173);
    w114::save(frame, 0x00u, w114::kRa);
    store<uint32_t>(kData_CdStMode_t202, 1u);
    if (level > 0)
        (void)Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(kData_Str_CdStResume_t243),
                                                  static_cast<uint64_t>(static_cast<int64_t>(level)), 0u, 0u, 0u, 0u, 0u,
                                                  0u);
    return sceCdStream(0u, 0u, 0u, 8u, sx243c(kData_Buf_CdStreamMode_t201));
}

// orig zettai 0x0024bd88, mugen-1 0x00265988, mugen-2 0x0024d838, eigou-1 0x00272700, eigou-2 0x002669f8; cluster C05203
// _sceCd_Poff_Intr: unless there is no power off callback or libcdvd is initialising, calls the callback with its
// argument (a0; a1 still holds the callback) under its own gp. Frame 0x20: s0 +0, ra +0x10.
void _sceCd_Poff_Intr()
{
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t callback = load<uint32_t>(kData_Word_825a48_t93);
    w114::save(frame, 0x10u, w114::kRa);
    w114::save(frame, 0x00u, w114::kS0);
    if (callback == 0u)
        return;
    if (load<uint32_t>(kData_Word_CdInitState_t194) != 0u)
        return;
    ::ga2::GpScope gp(load<uint32_t>(kData_Word_825a4c_t93));
    (void)::ga2::call<uint64_t(int32_t, int32_t)>(callback, load<int32_t>(kData_Word_825a50_t93),
                                                  static_cast<int32_t>(callback));
}
GA2_END_DISC_NS
