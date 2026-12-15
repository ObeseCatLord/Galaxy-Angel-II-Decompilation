// C00901 is the registered 16-byte getter at each listed start. The analysis
// row spans 80 bytes but the generated getter returns from the JR at +8.
#include "ga2gen.h"

#include "ga2/data_addr_n4_b.h"
#include "runtime/ga2_abi.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace { using ::ga2::gptr; }

// orig zettai 0x00132460, mugen-1 0x00132de0, mugen-2 0x00132b20, eigou-1 0x00132f40, eigou-2 0x00132de0; cluster C00901
// Loads the float at +0xc through the global keyed-entry-table pointer (D08124).
float Common_GetKeyedEntryTableFloat12()
{
    R5900Context *const ctx = ::ga2::g_env.ctx;
    const bool guestEntry = ctx && ctx->pc == kAddr_Common_GetKeyedEntryTableFloat12;

    const uint32_t pointer = ::ga2::load<uint32_t>(kData_KeyedEntryTablePtr);
    const uint32_t floatBits = ::ga2::load<uint32_t>(pointer + 0xcu);
    float result;
    std::memcpy(&result, &floatBits, sizeof(result));

    if (guestEntry)
    {
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        constexpr int32_t luiBase = 0x002c0000;
#elif GA2_DISC_IS(MUGEN_1)
        constexpr int32_t luiBase = 0x002d0000;
#else
        constexpr int32_t luiBase = 0x002e0000;
#endif
        ::ga2::abi::setScalarReg(ctx->r[2], static_cast<uint64_t>(static_cast<int64_t>(luiBase)));
        ::ga2::abi::setScalarReg(ctx->r[3], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(pointer))));
        ctx->f[0] = result;
        ctx->branch_pc = kAddr_Common_GetKeyedEntryTableFloat12 + 8u;
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
    }
    return result;
}

GA2_END_DISC_NS
