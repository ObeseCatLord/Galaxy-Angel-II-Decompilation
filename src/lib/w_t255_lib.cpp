#include "ga2gen.h"
#include "common/w_t114_frame.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
// orig zettai 0x263ca8, mugen-1 0x27f8b0, mugen-2 0x265758, eigou-1 0x28c630, eigou-2 0x280920; cluster C05587
// Calls the C++ terminate handler through std::terminate.
void Libc_TerminateEntry_C05587()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    Libc_StdTerminate_C05586();
}

// orig zettai 0x264290, mugen-1 0x27fe98, mugen-2 0x265d40, eigou-1 0x28cc18, eigou-2 0x280f08; cluster C05600
// Return 1 when a current exception record exists and its word at +0x14 is zero.
uint32_t Libc_UncaughtException_C05600()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0u, w114::kRa);
    const uint32_t record = ::ga2::load<uint32_t>(Libc_GetEhInfo_C05520());
    return record != 0u && ::ga2::load<uint32_t>(record + 0x14u) == 0u ? 1u : 0u;
}

// orig zettai 0x265810, mugen-1 0x281418, mugen-2 0x2672c0, eigou-1 0x28e198, eigou-2 0x282488; cluster C05623
// Walk the reent streams with fflush as the callback.
uint64_t Libc_FlushStreams_C05623(::ga2::gptr<void> reent)
{
    {
        ::ga2::GuestFrame frame(0x10u);
        w114::save(frame, 0u, w114::kRa);
    }
    return Libc_fwalk(reent, kAddr_Libc_fflush);
}
GA2_END_DISC_NS
