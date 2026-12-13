// Common-library function of wave t21 (C00669, present on mugen-1, eigou-1 and eigou-2 only).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_1) || GA2_DISC_IS(EIGOU_2)
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;
}

// orig mugen-1 0x00127298, eigou-1 0x001273d8, eigou-2 0x00127298; cluster C00669
// Classifies slot (id & 0xff) of the four 0x48-byte slots of the object: 0 when id is 0 (the whole 64-bit register), the
// slot number is not below 4, the slot's id word differs from id (the sign-extended word is compared with the whole
// register), or neither flag bit is set; 3 when flag bit 1 is set; otherwise Common_LookupMaskedByte48 of the slot's
// index word decides: 2 when it returned 1, else 1 (flag bit 0). The JAL path charges/checkpoints 8 cycles at the
// callee entry with the original branch and delay-slot register state; caller-visible GPR results follow the generated
// post-call instructions. Descriptive name; the slot layout differs on eigou-1
// (flags +0xd0, id +0xd8, index word +0xfc) from mugen-1/eigou-2 (flags +0xa8, id +0xb0, index word +0xd4).
int32_t Common_ClassifySlot(gptr<void> self, int64_t id)
{
    using ::ga2::g_env;
    using ::ga2::abi::setScalarReg;
    R5900Context *ctx = g_env.ctx;
    const uint32_t entryPc = kAddr_Common_ClassifySlot;
    const uint64_t savedRa = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[31]));
    const uint32_t frameSp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29])) - 0x10u;
    setScalarReg(ctx->r[29], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(frameSp))));
    ::ga2::store<uint64_t>(frameSp, savedRa);
    const auto write = [&ctx](unsigned reg, int64_t value) { setScalarReg(ctx->r[reg], value); };
    const uint32_t slot = static_cast<uint32_t>(id) & 0xffu;
    write(3, slot);
    write(2, 0);
    write(6, slot < 4u ? 1 : 0);
    int32_t result = 0;
    uint32_t offset = 0;
    if (id != 0 && slot < 4u)
    {
        offset = slot * 0x48u;
        write(6, offset);
#if GA2_DISC_IS(EIGOU_1)
        constexpr uint32_t kBase = 0xd0u, kFlags = 0u, kId = 8u, kIndex = 0xfcu;
#else
        constexpr uint32_t kBase = 0xa0u, kFlags = 8u, kId = 0x10u, kIndex = 0xd4u;
#endif
        const uint32_t entry = self.addr + offset + kBase;
        write(3, static_cast<int32_t>(entry));
        const int64_t slotId = static_cast<int64_t>(at<int32_t>(entry + kId));
        write(2, slotId);
        if (slotId == id)
        {
            const uint32_t flags = at<uint32_t>(entry + kFlags);
            write(3, flags);
            write(5, flags & 1u);
            write(3, flags & 2u);
            if ((flags & 2u) != 0u)
            {
                write(2, 3);
                result = 3;
            }
            else if ((flags & 1u) != 0u)
            {
                const int64_t index = static_cast<int64_t>(at<int32_t>(self.addr + offset + kIndex));
                write(2, static_cast<int32_t>(self.addr + offset));
                write(4, index);
                write(31, kAddr_Common_ClassifySlot + 0x64u);
                const uint32_t lookupPc = kAddr_Common_LookupMaskedByte48;
                ctx->pc = lookupPc;
                ctx->branch_pc = kAddr_Common_ClassifySlot + 0x5cu;
                ctx->in_delay_slot = false;
                ::ga2::abi::spin(::EeScheduler::kGuestDispatchCycles);
                ctx = g_env.ctx;
                const uint64_t lookupIndex = static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[4]));
                const int32_t lookup = Common_LookupMaskedByte48(lookupIndex);
                setScalarReg(ctx->r[5], lookupIndex); // The leaf copies a0 to a1 before consuming it.
                write(3, 1);
                write(4, static_cast<int64_t>(static_cast<uint64_t>(static_cast<int64_t>(lookup)) ^ 1u));
                write(2, 2);
                result = lookup == 1 ? 2 : 1;
            }
        }
    }
    write(2, result);
    const uint32_t resumedSp = static_cast<uint32_t>(_mm_cvtsi128_si64(ctx->r[29]));
    const uint64_t returnRa = ::ga2::load<uint64_t>(resumedSp);
    setScalarReg(ctx->r[31], returnRa);
    ctx->pc = static_cast<uint32_t>(returnRa);
    ctx->branch_pc = entryPc + 0x80u;
    ctx->in_delay_slot = false;
    const uint32_t returnSp = resumedSp + 0x10u;
    setScalarReg(ctx->r[29], static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(returnSp))));
    return result;
}
#endif
GA2_END_DISC_NS
