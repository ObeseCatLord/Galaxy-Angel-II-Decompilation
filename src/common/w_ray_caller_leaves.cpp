// Leaf accessors used from the ray-collision callers.
#include "ga2gen.h"

#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    uint64_t scalar(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }
}

// orig mugen-1 0x00133f30, eigou-1 0x00134090, eigou-2 0x00133f30; cluster C00933
// Returns the indexed 16-bit word from the range at self + 0x90, or zero when the signed index/range check fails.
uint32_t Common_GetRangeEntryWord16(gptr<void> self, int64_t index)
{
    const uint32_t base = self.addr + 0x90u; // addiu a0,a0,0x90 executes in bltz's delay slot on both paths.
    int32_t start = 0;
    bool inRange = false;
    uint32_t result = 0u;
    if (index >= 0)
    {
        start = field<int32_t>(gptr<void>(base), 4u);
        const int32_t end = field<int32_t>(gptr<void>(base), 8u);
        const uint32_t difference = static_cast<uint32_t>(end) - static_cast<uint32_t>(start);
        const int32_t count = static_cast<int32_t>(difference) >> 3; // subu followed by sra.
        inRange = static_cast<uint64_t>(index) < static_cast<uint64_t>(scalar(static_cast<uint32_t>(count)));
        if (inRange)
        {
            // The instruction sequence uses sll a1,3 (low 32 bits), addu with the signed lw result, then lhu.
            const uint32_t scaled = static_cast<uint32_t>(static_cast<uint32_t>(index) << 3u);
            const uint32_t element = static_cast<uint32_t>(start) + scaled;
            result = field<uint16_t>(gptr<void>(element), 0u);
        }
    }

#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
    R5900Context *const ctx = ::ga2::g_env.ctx;
    if (ctx && ctx->pc == kAddr_Common_GetRangeEntryWord16)
    {
        const auto setS32 = [ctx](unsigned reg, uint32_t value)
        { ::ga2::abi::setScalarReg(ctx->r[reg], scalar(value)); };
        setS32(4u, base); // a0 is advanced even on the negative-index branch.
        if (index >= 0)
        {
            setS32(6u, static_cast<uint32_t>(start)); // a2 = lw start.
            setS32(3u, static_cast<uint32_t>(static_cast<uint32_t>(index) << 3u)); // bnez delay slot.
            if (inRange)
                setS32(3u, static_cast<uint32_t>(start) + static_cast<uint32_t>(static_cast<uint32_t>(index) << 3u));
        }
        ::ga2::abi::setScalarReg(ctx->r[2], result); // zero-extended lhu or zero in the JR delay slot.
        // Negative and out-of-range indices share the JR with a zero-result delay slot.
        ctx->branch_pc = kAddr_Common_GetRangeEntryWord16 + (inRange ? 0x34u : 0x24u);
        ctx->in_delay_slot = false;
        ctx->pc = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[31]));
    }
#endif
    return result;
}
GA2_END_DISC_NS
