#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    template<uint32_t entry, uint32_t cursorOffset, uint32_t countDelta>
    int32_t advanceIoRing(::ga2::gptr<void> record)
    {
        constexpr unsigned v0 = 2u, v1 = 3u, a0 = 4u, a1 = 5u, ra = 31u;
        auto &ctx = *::ga2::g_env.ctx;
        const auto low = [&](unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx.r[reg])); };
        const auto putWord = [&](unsigned reg, uint32_t value) {
            ::ga2::abi::setScalarReg(ctx.r[reg], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))));
        };

        ::ga2::abi::setScalarReg(ctx.r[a1], low(a0));
        uint32_t result = ::ga2::load<uint32_t>(record.addr + 4u);
        uint32_t cursor = ::ga2::load<uint32_t>(record.addr + cursorOffset);
        const uint32_t capacity = ::ga2::load<uint32_t>(record.addr);
        result += countDelta;
        ++cursor;
        putWord(v0, result);
        putWord(a0, cursor);
        ::ga2::store<uint32_t>(record.addr + 4u, result);

        const uint32_t start = record.addr + 0x10u;
        const uint32_t limit = start + capacity;
        putWord(v1, limit);
        ::ga2::store<uint32_t>(record.addr + cursorOffset, cursor);
        if (cursor == limit)
        {
            result = start;
            putWord(v0, result);
            ::ga2::store<uint32_t>(record.addr + cursorOffset, result);
        }

        // The generated return omits its NOP, leaving the prior BNE as the last delay-slot site.
        ctx.branch_pc = entry + 0x24u;
        ctx.pc = static_cast<uint32_t>(low(ra));
        ctx.in_delay_slot = false;
        return static_cast<int32_t>(result);
    }
}

// orig zettai 0x270a28, mugen-1 0x28c628, mugen-2 0x2724e8, eigou-1 0x2993a8, eigou-2 0x28d6a8; cluster C05830
// Advances the byte ring's write cursor and increments its count.
int32_t Libc_AdvanceIoRingWrite_C05830(::ga2::gptr<void> record)
{
    return advanceIoRing<kAddr_Libc_AdvanceIoRingWrite_C05830, 0xcu, 1u>(record);
}

// orig zettai 0x270a68, mugen-1 0x28c668, mugen-2 0x272528, eigou-1 0x2993e8, eigou-2 0x28d6e8; cluster C05831
// Advances the byte ring's read cursor and decrements its count.
int32_t Libc_AdvanceIoRingRead_C05831(::ga2::gptr<void> record)
{
    return advanceIoRing<kAddr_Libc_AdvanceIoRingRead_C05831, 8u, UINT32_MAX>(record);
}

GA2_END_DISC_NS
