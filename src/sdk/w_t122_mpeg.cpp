// Wave t122, sdk: C05294, the per-buffer finish step of the libmpeg picture decode (the plg_skin_clump..scream file region of the
// libmpeg object code): runs the two callback tables of buffer `index`, reports a state error and tail-calls the reference-image
// copy routines.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t122.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x002546c8, mugen-1 0x0026e2c8, mugen-2 0x00256178, eigou-1 0x0027b048, eigou-2 0x0026f338; cluster C05294
// Descriptive name: the libmpeg object `mpeg` has 0x140 byte buffer records (the offset of buffer `index` is the 32-bit product
// index * 0x140): word +0x6D8 non-zero: the callbacks are run `count` times (the word +0x6CC, re-read after every turn; j = 0 ..): the
// pointer at +0x5C8 + 4 j and the pointer at +0x5D8 + 4 j are called (jalr) with (record + 0x5A0 + 0x1C j + 0x48) and (record +
// 0x5A0 + 0x1C j + 0xB8). Then, when the words +0x6D0 and +0x6DC of the record are both non-zero, _sceMpegError(mpeg, message) reports
// the string kData_Str_2ee778_t122 (the other arguments are not set by the listing: 0). Finally the frame is popped and a copy
// routine is tail-called: with +0x6D0 non-zero Sce_copyRefImage_C05310(word +0x6C8, word +0x5A4); with +0x6D0 zero and +0x6DC
// non-zero C05310(word +0x6C8, mpeg word +0x830); else _copyAddRefImage(word +0x6C8, mpeg word +0x830, word +0x5A4) (all of the
// record). The result is the tail callee's, which no caller reads. The jalr callbacks get one argument. Frame 0xB0: s0 +0x10 ..
// s7 +0x80 (s4 +0x50), fp +0x90, ra +0xA0; the words +0 / +4 / +8 are the index and two addresses the listing keeps for itself (dead).
void Sce_FinishMpegBuffer_C05294(uint64_t mpeg, int32_t index)
{
    const uint32_t base = static_cast<uint32_t>(mpeg);
    const uint32_t offset = static_cast<uint32_t>(index) * 0x140u; // mult: the low word of the product
    {
        ::ga2::GuestFrame frame(0xB0u);
        for (unsigned i = 0; i < 8u; ++i) // s0 .. s7 at +0x10 .. +0x80
            ::ga2::store<uint64_t>(frame.addr() + 0x10u + 0x10u * i, gpr(16u + i));
        ::ga2::store<uint64_t>(frame.addr() + 0x90u, gpr(30));
        ::ga2::store<uint64_t>(frame.addr() + 0xA0u, gpr(31));
        if (field<uint32_t>(gptr<void>(base + offset), 0x6D8) != 0u)
        {
            int32_t j = 0;
            if (field<int32_t>(gptr<void>(base + offset), 0x6CC) > 0)
            {
                do
                {
                    const uint32_t jOffset = static_cast<uint32_t>(j) * 4u + offset;
                    const uint32_t step = static_cast<uint32_t>(j) * 0x1Cu;
                    const uint32_t record = base + offset + 0x5A0u;
                    ++j;
                    ::ga2::call<void(gptr<void>)>(field<uint32_t>(gptr<void>(base + 0x5C8u + jOffset), 0), gptr<void>(record + step + 0x48u));
                    ::ga2::call<void(gptr<void>)>(field<uint32_t>(gptr<void>(base + 0x5D8u + jOffset), 0), gptr<void>(record + step + 0xB8u));
                } while (j < field<int32_t>(gptr<void>(base + offset), 0x6CC));
            }
        }
        if (field<uint32_t>(gptr<void>(base + offset), 0x6D0) != 0u && field<uint32_t>(gptr<void>(base + offset), 0x6DC) != 0u)
            (void)_sceMpegError(mpeg, kData_Str_2ee778_t122, 0u, 0u, 0u, 0u, 0u, 0u);
    }
    // the frame is popped before the tail call
    const uint32_t record = base + offset;
    if (field<uint32_t>(gptr<void>(record), 0x6D0) != 0u)
        (void)Sce_copyRefImage_C05310(gptr<void>(field<uint32_t>(gptr<void>(base + 0x6C8u + offset), 0)),
                                      gptr<const void>(field<uint32_t>(gptr<void>(record), 0x5A4)));
    else if (field<uint32_t>(gptr<void>(record), 0x6DC) != 0u)
        (void)Sce_copyRefImage_C05310(gptr<void>(field<uint32_t>(gptr<void>(base + 0x6C8u + offset), 0)),
                                      gptr<const void>(field<uint32_t>(gptr<void>(base), 0x830)));
    else
        _copyAddRefImage(gptr<void>(field<uint32_t>(gptr<void>(base + 0x6C8u + offset), 0)), gptr<void>(field<uint32_t>(gptr<void>(base), 0x830)),
                         gptr<void>(field<uint32_t>(gptr<void>(record), 0x5A4)));
}
GA2_END_DISC_NS
