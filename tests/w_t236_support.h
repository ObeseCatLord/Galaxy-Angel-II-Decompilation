// t236 test support: callee-saved marks to check the stored frames, and the run of a native that waits on one RPC.
#pragma once
#include "ga2gen.h"

#include "ga2/data_addr_wave_t157.h"
#include "w_t194_support.h"

#include <cstring>
#include <functional>

GA2_BEGIN_DISC_NS
namespace t236test
{
    using namespace t194test;

    inline uint64_t wide236(uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); }
    inline uint64_t mark236(unsigned r) { return 0x5150000000001100ull + r; }
    inline void marks(R5900Context &c)
    {
        for (unsigned r = 16u; r <= 23u; ++r)
            set(c, r, mark236(r));
        set(c, 28u, 0x00bb1230u);
        set(c, 30u, mark236(30u));
    }
    // the doubleword the listing stores at `offset` of a frame of `size` bytes: register r as the caller left it
    inline bool saved(uint32_t size, uint32_t offset, unsigned r)
    {
        return get64(kSp - size + offset) == (r == 31u ? uint64_t{kReturnTo} : mark236(r));
    }
    inline void clearStack() { std::memset(mem(kSp - 0x800u), 0, 0x800u); }

    // the address of this disc, in the order zettai, mugen-1, mugen-2, eigou-1, eigou-2
    inline uint32_t perDisc(uint32_t z, uint32_t m1, uint32_t m2, uint32_t e1, uint32_t e2)
    {
        const uint32_t all[5]{z, m1, m2, e1, e2};
        return all[GA2_DISC];
    }
}
GA2_END_DISC_NS
