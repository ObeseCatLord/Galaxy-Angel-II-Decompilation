// t130, game and libc: small wrappers around native callees (C01713 flag wrapper, C00959 record-table reset with a cleared flag,
// C05591 exception-info setup, C06010 StartTimerCounter).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t130.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

// orig zettai 0x00165700, mugen-1 0x0016f9c8, mugen-2 0x001671a0, eigou-1 0x00173698, eigou-2 0x001704e8; cluster C01713
// Descriptive name: frame of 0x10 bytes (ra at +0) around Game_SetFlagAndRunHandlers_C01664(self, 2); returns its result.
uint32_t Game_SetFlag2AndRunHandlers_C01713(gptr<void> self)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    return Game_SetFlagAndRunHandlers_C01664(self, 2u);
}

// orig zettai 0x00138088, mugen-1 0x00138c00, mugen-2 0x001388b0, eigou-1 0x00138d60, eigou-2 0x00139900; cluster C00959
// Descriptive name (twin of C00960, which stores 1): clears the global word kData_Word_2bca80_t130, runs the record-table reset
// (C00950) and returns 1. The original keeps ra at +0 of a 0x10 byte frame around the call.
int32_t Common_ClearFlagAndResetRecordTables_C00959()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    at<uint32_t>(kData_Word_2bca80_t130) = 0u;
    Common_ResetRecordTables_C00950();
    return 1;
}

// orig zettai 0x00263d48, mugen-1 0x0027f950, mugen-2 0x002657f8, eigou-1 0x0028c6d0, eigou-2 0x002809c0; cluster C05591
// Descriptive name: Libc_GetEhInfo_C05520 (__get_eh_info) returns a pointer to the word naming the current exception-info
// object; its +0x14 word is set to 1 and its doubleword +0x20 is incremented. The object pointer (lw, sign-extended) is the
// result. The original keeps ra at +0 of a 0x10 byte frame around the call.
uint32_t Libc_EnterExceptionInfo_C05591()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00, w114::kRa);
    const uint32_t word = Libc_GetEhInfo_C05520();
    const uint32_t object = at<uint32_t>(word);
    const uint64_t count = at<uint64_t>(object + 0x20u);
    at<uint32_t>(object + 0x14u) = 1u;
    at<uint64_t>(object + 0x20u) = count + 1u;
    return object;
}

// orig zettai 0x0027a258, mugen-1 0x00295e58, mugen-2 0x0027bd18, eigou-1 0x002a2bd8, eigou-2 0x00296ed8; cluster C06010
// Descriptive name (the SDK's StartTimerCounter, the interrupt-safe form of iStartTimerCounter, as C06006 is of
// iFreeTimerCounter): DIntr; iStartTimerCounter(id, the whole register); EIntr again only when DIntr's result was non-zero;
// the callee's result is returned.
int32_t StartTimerCounter(int64_t id)
{
    const int32_t wasEnabled = DIntr();
    const int32_t result = iStartTimerCounter(id);
    if (wasEnabled != 0)
        (void)EIntr();
    return result;
}
GA2_END_DISC_NS
