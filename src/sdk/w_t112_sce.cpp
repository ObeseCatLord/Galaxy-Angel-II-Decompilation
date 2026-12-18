// libmpeg's callback dispatcher of wave t112 (_sceMpegDispatchMpegCallback, C05257; the name is the SDK symbol database match).
// The callback is a stored function pointer called with ga2::call<Signature> under the gp of its table entry, as the sibling
// _sceMpegDispatchMpegCbNodata (C05258, n7k_mpeg_wait.cpp) does. The original's frame holds s0 (it parks the caller's gp there)
// and ra; the callee runs below it.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
    using ::ga2::store;

    uint64_t reg(unsigned number)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[number]));
    }
}

// orig zettai 0x0024ef78, mugen-1 0x00268b78, mugen-2 0x00250a28, eigou-1 0x002758f0, eigou-2 0x00269be8; cluster C05257
// SDK symbol _sceMpegDispatchMpegCallback. `mpeg` (the whole register is tested for 0) has a table at +0x40 (0 = none) of 12 byte
// entries; the entry for the event number read from *id (index * 12, 32 bit arithmetic) holds the callback at +0xc, its gp at +0x14 and
// the argument word at +0x10. When the table and the callback exist, the callback is called with (mpeg unchanged, id unchanged,
// the argument word) under that gp (the event number is read a second time for the argument; gp is the caller's again afterwards)
// and its whole v0 is the result; every other path returns 0. Frame 0x20: s0 at +0, ra at +0x10.
uint64_t _sceMpegDispatchMpegCallback(uint64_t mpeg, gptr<int32_t> id)
{
    ::ga2::GuestFrame frame(0x20u);
    store<uint64_t>(frame.addr(), reg(16u));
    store<uint64_t>(frame.addr() + 0x10u, reg(31u));
    uint64_t result = 0u; // t1
    if (mpeg != 0u)
    {
        const uint32_t table = at<uint32_t>(static_cast<uint32_t>(mpeg) + 0x40u); // a2
        if (table != 0u)
        {
            const uint32_t entry = table + static_cast<uint32_t>(at<int32_t>(id.addr)) * 12u; // v0 (mult: low 32 bits)
            const uint32_t callback = at<uint32_t>(entry + 0xcu);                              // a3
            if (callback != 0u)
            {
                const uint32_t callbackGp = at<uint32_t>(entry + 0x14u); // v1
                const uint32_t argumentEntry = static_cast<uint32_t>(at<int32_t>(id.addr)) * 12u + table;
                const int32_t argument = at<int32_t>(argumentEntry + 0x10u); // a2
                ::ga2::GpScope gp(callbackGp);
                result = ::ga2::call<uint64_t(uint64_t, gptr<int32_t>, int32_t)>(callback, mpeg, id, argument);
            }
        }
    }
    return result;
}

GA2_END_DISC_NS
