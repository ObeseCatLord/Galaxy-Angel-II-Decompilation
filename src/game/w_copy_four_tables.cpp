// C04259's fixed per-disc table and scalar inputs.
#include "ga2gen.h"

#include "ga2/abi.h"
#include "ga2/data_addr_wave_copy-four-tables.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t low64(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[reg]));
    }
    void set64(unsigned reg, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[reg], value);
    }
    void setS32(unsigned reg, int32_t value)
    {
        set64(reg, static_cast<uint64_t>(static_cast<int64_t>(value)));
    }
} // namespace

// orig zettai 0x0020d688, mugen-1 0x00226eb8, mugen-2 0x0020f138, eigou-1 0x00233bb8, eigou-2 0x00227f28; cluster C04259
// Copies seven scalar/byte globals followed by four interleaved nine-word tables. The last word loaded into v0 is
// preserved as the leaf's raw return register. Each taken back edge checkpoints after its t6 delay slot and charges
// eeCheckpointDue()'s default 32 cycles.
uint32_t Game_CopyFourTables_C04259(gptr<void> self)
{
    using ::ga2::abi::spin;
    const uint32_t entry = kAddr_Game_CopyFourTables_C04259;
    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t frameSp = static_cast<uint32_t>(low64(29)) - 0x20u;

    const uint64_t savedS0 = low64(16);
    const uint64_t savedS1 = low64(17);
    const uint64_t savedS2 = low64(18);
    setS32(29, static_cast<int32_t>(frameSp));
    ::ga2::store<uint64_t>(frameSp + 0x00u, savedS0);
    ::ga2::store<uint64_t>(frameSp + 0x08u, savedS1);
    ::ga2::store<uint64_t>(frameSp + 0x10u, savedS2);

    const uint32_t out = self.addr;
    ::ga2::store<uint32_t>(out + 0x00u, at<uint32_t>(kData_Word_C04259_Header));
    ::ga2::store<uint8_t>(out + 0x04u, at<uint8_t>(kData_Byte_C04259_Header));
    ::ga2::store<uint32_t>(out + 0x08u, at<uint32_t>(kData_Word_C04259_Field8));
    ::ga2::store<uint32_t>(out + 0x0cu, at<uint32_t>(kData_Word_C04259_FieldC));
    ::ga2::store<uint8_t>(out + 0x10u, at<uint8_t>(kData_Byte_C04259_Field10));
    ::ga2::store<uint8_t>(out + 0x11u, at<uint8_t>(kData_Byte_C04259_Field11));
    ::ga2::store<uint32_t>(out + 0x14u, at<uint32_t>(kData_Word_C04259_Field14));

    constexpr uint32_t kSource0 = kData_Table_C04259_0;
    constexpr uint32_t kSource1 = kData_Table_C04259_1;
    constexpr uint32_t kSource2 = kData_Table_C04259_2;
    constexpr uint32_t kSource3 = kData_Table_C04259_3;
    const uint32_t out0 = out + 0x18u;
    const uint32_t out1 = out + 0x3cu;
    const uint32_t out2 = out + 0x60u;
    const uint32_t out3 = out + 0x84u;

    // The original forms these four source bases in s2/s1/s0/t9 and keeps them live across its loop.
    setS32(18, static_cast<int32_t>(kSource0));
    setS32(17, static_cast<int32_t>(kSource1));
    setS32(16, static_cast<int32_t>(kSource2));
    setS32(25, static_cast<int32_t>(kSource3));
    const int32_t tableLui = static_cast<int32_t>((kSource0 + 0x8000u) & 0xffff0000u);
    setS32(9, tableLui);
    setS32(10, tableLui);
    setS32(11, tableLui);
    setS32(12, tableLui);
    setS32(8, static_cast<int32_t>(out1));
    setS32(24, static_cast<int32_t>(out0));
    setS32(14, static_cast<int32_t>(out3));
    setS32(13, static_cast<int32_t>(out2));
    set64(15, 0u); // DADDU t7, zero, zero

    uint32_t result = 0;
    for (;;)
    {
        const uint32_t oldIndex = static_cast<uint32_t>(low64(15));
        const uint32_t offset = oldIndex << 2u;
        const uint32_t nextIndex = oldIndex + 1u;
        const uint32_t source0 = static_cast<uint32_t>(low64(18)) + offset;
        const uint32_t source1 = static_cast<uint32_t>(low64(17)) + offset;
        const uint32_t source2 = static_cast<uint32_t>(low64(16)) + offset;
        const uint32_t source3 = static_cast<uint32_t>(low64(25)) + offset;
        const uint32_t dst0 = static_cast<uint32_t>(low64(24));
        const uint32_t dst1 = static_cast<uint32_t>(low64(8));
        const uint32_t dst2 = static_cast<uint32_t>(low64(13));
        const uint32_t dst3 = static_cast<uint32_t>(low64(14));
        const bool taken = static_cast<int32_t>(nextIndex) < 9;

        // Register writes follow the original loop's instruction order and widths.
        setS32(3, static_cast<int32_t>(offset));
        setS32(15, static_cast<int32_t>(nextIndex));
        setS32(2, static_cast<int32_t>(source0));
        setS32(5, static_cast<int32_t>(source1));
        const uint32_t word0 = at<uint32_t>(source0);
        setS32(4, static_cast<int32_t>(word0));
        setS32(6, static_cast<int32_t>(source2));
        setS32(3, static_cast<int32_t>(source3));
        setS32(7, taken ? 1 : 0);
        ::ga2::store<uint32_t>(dst0, word0);
        setS32(24, static_cast<int32_t>(dst0 + 4u));

        const uint32_t word1 = at<uint32_t>(source1);
        setS32(2, static_cast<int32_t>(word1));
        ::ga2::store<uint32_t>(dst1, word1);
        setS32(8, static_cast<int32_t>(dst1 + 4u));

        const uint32_t word2 = at<uint32_t>(source2);
        setS32(2, static_cast<int32_t>(word2));
        ::ga2::store<uint32_t>(dst2, word2);
        setS32(13, static_cast<int32_t>(dst2 + 4u));

        const uint32_t word3 = at<uint32_t>(source3);
        result = word3;
        setS32(2, static_cast<int32_t>(word3));
        ::ga2::store<uint32_t>(dst3, word3);
        setS32(14, static_cast<int32_t>(dst3 + 4u)); // BNEZ delay slot, taken for i < 8.

        if (!taken)
            break;

        ctx = ::ga2::g_env.ctx;
        ctx->pc = entry + 0x98u;       // generated branch target 0x...720
        ctx->branch_pc = entry + 0xe0u; // BNEZ at 0x...768
        ctx->in_delay_slot = false;
        spin(32u); // C04259 calls eeCheckpointDue() without an argument; its default charge is 32.
    }

    // The generated epilogue reloads the saved full 64-bit s registers; the JR delay slot restores SP by +0x20.
    setS32(2, static_cast<int32_t>(result));
    const uint32_t epilogueSp = static_cast<uint32_t>(low64(29));
    set64(16, ::ga2::load<uint64_t>(epilogueSp + 0x00u));
    set64(17, ::ga2::load<uint64_t>(epilogueSp + 0x08u));
    set64(18, ::ga2::load<uint64_t>(epilogueSp + 0x10u));
    const uint64_t returnRa = low64(31);
    set64(29, static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(epilogueSp + 0x20u))));
    ctx = ::ga2::g_env.ctx;
    ctx->pc = static_cast<uint32_t>(returnRa);
    ctx->branch_pc = entry + 0xf4u;
    ctx->in_delay_slot = false;
    return result;
}
GA2_END_DISC_NS
