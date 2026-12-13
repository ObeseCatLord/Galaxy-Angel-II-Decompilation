#include "ga2gen.h"

#include "ga2/ee.h"

GA2_BEGIN_DISC_NS
namespace
{
    uint64_t readScalarGpr(unsigned reg)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg)));
    }

    void writeScalarGpr(unsigned reg, int64_t value)
    {
        const auto entry = ::ga2::gpr128(reg);
        ::ga2::setGpr128(reg, _mm_unpacklo_epi64(_mm_cvtsi64_si128(value), _mm_srli_si128(entry, 8)));
    }
}

// orig zettai 0x2700b0, mugen-1 0x28bcb0, mugen-2 0x271b70, eigou-1 0x298a30, eigou-2 0x28cd30; cluster C05810
// _sceIDC (SDK symbol database). CACHE and SYNC have no effects in the current runtime. The second probe leaves
// the final comparison for each index. At a taken back edge the guest may park with the next index in a2.
uint32_t _sceIDC(uint64_t first, uint64_t last)
{
    constexpr uint32_t cacheSize = 0x1000u;
    constexpr uint32_t lineSize = 0x40u;
    auto &context = ::ga2::cop0::context();
    const uint32_t callerPc = context.pc;

    writeScalarGpr(4, static_cast<int64_t>(first));
    writeScalarGpr(5, static_cast<int64_t>(last));
    writeScalarGpr(6, 0);
    writeScalarGpr(7, -0x1000);
    for (;;)
    {
        const uint32_t index = static_cast<uint32_t>(readScalarGpr(6));
        const uint32_t mask = static_cast<uint32_t>(readScalarGpr(7));
        const uint32_t probe = (::ga2::cop0::tagLo() & mask) + index;
        const uint64_t signedProbe = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(probe)));
        const uint64_t upperBound = readScalarGpr(5);
        const int32_t nextIndex = static_cast<int32_t>(index + lineSize);
        const bool continueSweep = nextIndex < static_cast<int32_t>(cacheSize);

        writeScalarGpr(3, upperBound < signedProbe);
        writeScalarGpr(6, nextIndex);
        writeScalarGpr(2, continueSweep);
        if (!continueSweep)
            break;

        context.pc = kAddr__sceIDC + 0x10u;
        ::ga2::abi::spin();
    }
    context.pc = callerPc;
    return 0;
}

// orig zettai 0x270158, mugen-1 0x28bd58, mugen-2 0x271c18, eigou-1 0x298ad8, eigou-2 0x28cdd8; cluster C05811
// Aligns both addresses and brackets _sceIDC with DIntr/EIntr when Status.EIE was set.
// Descriptive name based on the sole cache-sweep callee.
uint32_t Sce_InvalidateDataCacheRange(uint64_t first, uint64_t last)
{
    constexpr uint64_t alignMask = ~uint64_t{0x3f};
    constexpr uint32_t entry = kAddr_Sce_InvalidateDataCacheRange;
    constexpr uint32_t dispatchCycles = EeScheduler::kGuestDispatchCycles;
    constexpr uint32_t eie = ::ga2::cop0::kStatusEie;
    auto &context = ::ga2::cop0::context();
    const uint32_t callerPc = context.pc;

    const uint32_t stack = static_cast<uint32_t>(readScalarGpr(29)) - 0x40u;
    writeScalarGpr(29, static_cast<int32_t>(stack));
    ::ga2::store<uint64_t>(stack + 0x20u, readScalarGpr(18));
    ::ga2::store<uint64_t>(stack + 0x10u, readScalarGpr(17));
    writeScalarGpr(18, static_cast<int64_t>(first));
    ::ga2::store<uint64_t>(stack + 0x30u, readScalarGpr(31));
    writeScalarGpr(17, static_cast<int64_t>(last));
    ::ga2::store<uint64_t>(stack, readScalarGpr(16));
    writeScalarGpr(16, ::ga2::cop0::status() & eie);
    writeScalarGpr(2, eie);

    if (readScalarGpr(16) != 0)
    {
        writeScalarGpr(31, entry + 0x38u);
        context.pc = kAddr_DIntr;
        ::ga2::abi::spin(dispatchCycles);
        const int32_t disabled = DIntr();
        writeScalarGpr(2, disabled);
        writeScalarGpr(3, disabled != 0 ? eie : 0);
    }

    writeScalarGpr(5, static_cast<int64_t>(readScalarGpr(17) & alignMask));
    writeScalarGpr(31, entry + 0x4cu);
    context.branch_pc = entry + 0x44u;
    writeScalarGpr(4, static_cast<int64_t>(readScalarGpr(18) & alignMask));
    context.pc = kAddr__sceIDC;
    ::ga2::abi::spin(dispatchCycles);
    const uint32_t result = _sceIDC(readScalarGpr(4), readScalarGpr(5));

    const bool restoreInterrupts = readScalarGpr(16) != 0;
    const uint32_t frame = static_cast<uint32_t>(readScalarGpr(29));
    context.branch_pc = entry + 0x4cu;
    writeScalarGpr(31, static_cast<int64_t>(::ga2::load<uint64_t>(frame + 0x30u)));
    writeScalarGpr(18, static_cast<int64_t>(::ga2::load<uint64_t>(frame + 0x20u)));
    writeScalarGpr(17, static_cast<int64_t>(::ga2::load<uint64_t>(frame + 0x10u)));
    writeScalarGpr(16, static_cast<int64_t>(::ga2::load<uint64_t>(frame)));
    writeScalarGpr(29, static_cast<int32_t>(frame + 0x40u));
    context.pc = callerPc;

    if (!restoreInterrupts)
    {
        context.branch_pc = entry + 0x74u;
        return result;
    }

    const int32_t restored = EIntr();
    writeScalarGpr(2, restored);
    writeScalarGpr(3, eie);
    context.branch_pc = kAddr_EIntr + 0x10u;
    return static_cast<uint32_t>(restored);
}
GA2_END_DISC_NS
