// SDK-area functions of wave t91: the table search _search_svdata C05871 (SDK symbol database match) and the libmpeg error printer
// C05285 (the format string "[MPEG ERROR]%s\n" is the program's own).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t91.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x002730f0, mugen-1 0x0028ecf0, mugen-2 0x00274bb0, eigou-1 0x0029ba70, eigou-2 0x0028fd70; cluster C05871
// _search_svdata (SDK symbol database match): walks the list that starts at the word +0x28 of `owner` (links at +0x14); in each
// element walks the chain that starts at its word +8 (links at +0x38) and returns the first node whose word +0 equals `key` (a
// whole register against the sign-extended word); 0 when there is none. The argument names are descriptive.
::ga2::gptr<void> _search_svdata(int64_t key, ::ga2::gptr<void> owner)
{
    using ::ga2::field;
    using ::ga2::gptr;
    uint32_t element = field<uint32_t>(owner, 0x28);
    while (element != 0u)
    {
        uint32_t node = field<uint32_t>(gptr<void>(element), 0x8);
        while (node != 0u)
        {
            if (static_cast<int64_t>(field<int32_t>(gptr<void>(node), 0)) == key)
                return gptr<void>(node);
            node = field<uint32_t>(gptr<void>(node), 0x38);
        }
        element = field<uint32_t>(gptr<void>(element), 0x14);
    }
    return gptr<void>(0u);
}

// orig zettai 0x00253550, mugen-1 0x0026d150, mugen-2 0x00255000, eigou-1 0x00279ec8, eigou-2 0x0026e1c0; cluster C05285
// Descriptive name: prints "[MPEG ERROR]%s\n" with the message `message` (a0, kept as a whole register) through the buffered
// diagnostic printer (Libc_PrintBufferedDiagnostic_C05848): the format goes in a0 and the message in a1; a2, a3 and t0..t3 are
// passed on untouched (the incoming a1 is overwritten), so the tail jump hands the printer's result back.
int64_t Sce_PrintMpegError_C05285(uint64_t message, uint64_t unusedA1, uint64_t arg2, uint64_t arg3, uint64_t arg4, uint64_t arg5,
                                  uint64_t arg6, uint64_t arg7)
{
    (void)unusedA1;
    return Libc_PrintBufferedDiagnostic_C05848(::ga2::gptr<const char>(kData_Str_2ee6e0_t91), message, arg2, arg3, arg4, arg5,
                                               arg6, arg7);
}

GA2_END_DISC_NS
