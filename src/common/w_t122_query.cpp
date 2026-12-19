// Wave t122, common (owner unknown): C05612, a thunk that runs three argument callbacks and tail-calls Common_QueryRecord_C05576
// with their results.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
}

// orig zettai 0x00264d50, mugen-1 0x00280958, mugen-2 0x00266800, eigou-1 0x0028d6d8, eigou-2 0x002819c8; cluster C05612
// Descriptive name: with a0, a1 and t0 holding function addresses, runs the three through jalr in that order (a0 first, the
// listing sets no arguments for them, so each is claimed as a call without arguments; v0 of the first and the second are kept in
// s0 and s1, the third stays in v0), then tail-calls (j) Common_QueryRecord_C05576(s0, a2, s1, a3, v0, t1) after its 0x40 byte
// frame (s0..s6 at +0..+0x30, ra at +0x38) is popped. The jalr callees run below that frame; the tail callee runs on the
// caller's stack, and the result is the callee's.
int32_t Common_RunThreeThunksAndQuery_C05612(uint64_t first, uint64_t second, uint64_t a2, uint64_t a3, uint64_t third, uint64_t t1)
{
    uint64_t s0, s1;
    uint64_t v0;
    {
        ::ga2::GuestFrame frame(0x40u);
        for (unsigned i = 0; i < 7u; ++i)
            ::ga2::store<uint64_t>(frame.addr() + 8u * i, gpr(16u + i));
        ::ga2::store<uint64_t>(frame.addr() + 0x38u, gpr(31));
        s0 = ::ga2::call<uint64_t()>(static_cast<uint32_t>(first));
        s1 = ::ga2::call<uint64_t()>(static_cast<uint32_t>(second));
        v0 = ::ga2::call<uint64_t()>(static_cast<uint32_t>(third));
    }
    return Common_QueryRecord_C05576(gptr<void>(static_cast<uint32_t>(s0)), a2, s1, a3, v0, t1);
}
GA2_END_DISC_NS
