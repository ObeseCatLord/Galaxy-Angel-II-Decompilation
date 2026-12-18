// t115: a table of (function, argument, gp) records walked with each function called under its own gp.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t115.h"
#include "../common/w_t115_vcall.h"

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    // Puts the whole gp register back (daddu gp, s2, zero) however the function is left.
    struct GpRestore
    {
        R5900Context *ctx;
        uint64_t value;
        ~GpRestore() { ::ga2::abi::setScalarReg(ctx->r[28], value); }
    };
}

// orig zettai 0x0027aeb0, mugen-1 0x00296ab0, mugen-2 0x0027c970, eigou-1 0x002a3830, eigou-2 0x00297b30; cluster C06031
// Descriptive name. Walks the table of 16 byte records (function, argument, gp, unused): the built-in table
// kData_Table_C06031 with 0x20 records when `builtin` (a whole register) is not zero, else the table the pointer word at
// kData_Ptr_C06031 holds with the count in the word after it (nothing is walked for a count of 0 or less). For each record
// whose function is set, gp becomes the record's gp (a word, sign-extended) and function(arg, record argument) is called;
// gp is not put back between records. The result is the whole gp register after the walk (the last called record's gp,
// or the caller's gp when nothing was called); gp itself is restored to the caller's value.
uint64_t Sce_RunGpRecords_C06031(uint64_t builtin, uint64_t arg)
{
    ::ga2::GuestFrame frame(0x50u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x10u, 17u);
    t115::spill(frame, 0x20u, 18u);
    t115::spill(frame, 0x30u, 19u);
    t115::spill(frame, 0x40u, 31u);
    auto *ctx = t115::context();
    const GpRestore restore{ctx, t115::gpr(28u)};
    uint32_t record;
    int32_t count;
    if (builtin != 0u)
    {
        record = kData_Table_C06031;
        count = 0x20;
    }
    else
    {
        record = ::ga2::at<uint32_t>(kData_Ptr_C06031);
        count = ::ga2::at<int32_t>(kData_Ptr_C06031 + 4u);
    }
    if (count > 0)
    {
        do
        {
            const uint32_t function = ::ga2::at<uint32_t>(record);
            if (function != 0u)
            {
                ::ga2::abi::setScalarReg(ctx->r[28], t115::word(::ga2::at<uint32_t>(record + 8u)));
                ::ga2::call<void(uint64_t, uint64_t)>(function, arg, t115::word(::ga2::at<uint32_t>(record + 4u)));
            }
            --count;
            record += 0x10u;
        } while (count != 0);
    }
    return t115::gpr(28u);
}
GA2_END_DISC_NS
