// The three entries of the C++ runtime that call a handler and never return. Each opens a 0x10-byte frame, saves ra and
// calls through its handler pointer; no instruction follows the jalr, so the compiler relied on the handler not to
// return (the bytes after it belong to the next function). The names are descriptive: the initial pointers are
// C05514 (jumps to abort) and C05587 (calls std::terminate), and libgcc 2.x's eh runtime has this shape. If a handler
// does return, the original would run into the next function; these natives stop with a fatal message instead.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t184.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::at;

namespace
{
    // Never returns: [[noreturn]]-style (the generated declarations carry no attribute).
    void callNoReturnHandlerT184(uint32_t pointerWord, const char *what)
    {
        ::ga2::GuestFrame frame(0x10u);
        at<uint64_t>(frame.addr()) = static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[31]));
        const uint32_t handler = at<uint32_t>(pointerWord);
        ::ga2::call<void()>(handler);
        ::ga2::fatal("%s: the handler 0x%08x returned", what, handler);
    }
}

// orig zettai 0x25fd38, mugen-1 0x27b8a0, mugen-2 0x2617e8, eigou-1 0x288620, eigou-2 0x27c910; cluster C05515
// libgcc's __terminate: calls the terminate handler. Does not return.
void Libc_CallTerminateHandler_C05515()
{
    callNoReturnHandlerT184(kData_Ptr_TerminateHandler_t184, "C05515 terminate");
}

// orig zettai 0x263c90, mugen-1 0x27f898, mugen-2 0x265740, eigou-1 0x28c618, eigou-2 0x280908; cluster C05586
// std::terminate: calls the same terminate handler pointer. Does not return.
void Libc_StdTerminate_C05586()
{
    callNoReturnHandlerT184(kData_Ptr_TerminateHandler_t184, "C05586 std::terminate");
}

// orig zettai 0x263ce8, mugen-1 0x27f8f0, mugen-2 0x265798, eigou-1 0x28c670, eigou-2 0x280960; cluster C05588
// std::unexpected: calls the unexpected handler pointer. Does not return.
void Libc_StdUnexpected_C05588()
{
    callNoReturnHandlerT184(kData_Ptr_UnexpectedHandler_t184, "C05588 std::unexpected");
}

GA2_END_DISC_NS
