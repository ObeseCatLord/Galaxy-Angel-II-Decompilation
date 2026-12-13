// Axl block-table registration, range reservation and selector update (Wave 9, t33).
#include "ga2gen.h"

#include "ga2/data_addr_n4_a.h"
#include "ga2/data_addr_wave_t18.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    constexpr uint32_t kBlockTable = kData_BlockTable_7f96e8;
    constexpr uint32_t kBlockTableState = kBlockTable - 0xa8u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kBlockTableLui = 0x00800000u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kBlockTableLui = 0x00510000u;
#else
    constexpr uint32_t kBlockTableLui = 0x00520000u;
#endif
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kStateGetterLui = 0x00800000u;
#elif GA2_DISC_IS(EIGOU_2) || GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kStateGetterLui = 0x00510000u;
#else
    constexpr uint32_t kStateGetterLui = 0x00520000u;
#endif

    uint64_t guestReg(unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::g_env.ctx->r[index]));
    }

    void setGuestReg(unsigned index, uint64_t value)
    {
        ::ga2::abi::setScalarReg(::ga2::g_env.ctx->r[index], value);
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint32_t blockEntry(uint32_t index)
    {
        return kBlockTable + (index << 4);
    }
}

// orig zettai 0x002298d0, mugen-1 0x00243328, mugen-2 0x0022b380, eigou-1 0x00250028, eigou-2 0x00244398; cluster C04665
// Registers the range described by the 16-bit length at object+0x12. Entry arithmetic follows the original 32-bit
// instructions; the initial start-vs-end comparison is 64-bit signed. The return is the end, except when it matches
// the table's upper bound, in which case the signed lower bound is returned.
int32_t Axl_SetBlockRangeFields(int64_t startArg, gptr<void> objectArg)
{
    constexpr uint32_t kFrameSize = 0x20u;
    constexpr uint32_t kGetterJalOffset = 0x14u;
    constexpr uint32_t kGetterReturnOffset = 0x1cu;
    constexpr uint32_t kLoopHeadOffset = 0x60u;
    constexpr uint32_t kLoopBranchOffset = 0x84u;
    constexpr uint32_t kReturnJrOffset = 0xacu;

    auto *ctx = ::ga2::g_env.ctx;
    const uint32_t entryPc = kAddr_Axl_SetBlockRangeFields;
    const bool guestEntry = ctx->pc == entryPc;
    const uint64_t liveStartArg = guestEntry ? guestReg(4) : static_cast<uint64_t>(startArg);
    const uint64_t objectRaw = guestEntry ? guestReg(5) : static_cast<uint64_t>(objectArg.addr);
    uint32_t frameSp = static_cast<uint32_t>(guestReg(29)) - kFrameSize;

    // Match the original frame before the internal JAL can checkpoint.
    at<uint64_t>(frameSp + 0x00u) = guestReg(16);
    at<uint64_t>(frameSp + 0x08u) = guestReg(17);
    at<uint64_t>(frameSp + 0x10u) = guestReg(31);
    setGuestReg(29, sign32(frameSp));
    setGuestReg(16, objectRaw);
    setGuestReg(17, liveStartArg);
    setGuestReg(31, entryPc + kGetterReturnOffset);
    ctx->pc = kAddr_Axl_GetStateWord40;
    ctx->branch_pc = entryPc + kGetterJalOffset;
    ctx->in_delay_slot = false;

    // The stock JAL dispatch is 8 cycles. C04589 itself has no charge; its
    // LUI/LW/JR body leaves v1 at the LUI base and the word in v0.
    ::ga2::abi::spin(8u);
    ctx = ::ga2::g_env.ctx;
    uint32_t stateWord40 = Axl_GetStateWord40();
    ctx = ::ga2::g_env.ctx;
    setGuestReg(2, sign32(stateWord40));
    setGuestReg(3, sign32(kStateGetterLui));
    ctx->pc = entryPc + kGetterReturnOffset;
    ctx->branch_pc = kAddr_Axl_GetStateWord40 + 4u;
    ctx->in_delay_slot = false;

    const uint64_t s1 = guestReg(17);
    const uint64_t s0 = guestReg(16);
    const uint32_t objectAddr = static_cast<uint32_t>(s0);
    const uint32_t startLow = static_cast<uint32_t>(s1);
    const uint32_t tableLui = kBlockTableLui;
    const uint32_t tableBase = tableLui + (kBlockTable - kBlockTableLui);
    const uint32_t offset = startLow << 4;
    const uint16_t length = field<uint16_t>(gptr<void>(objectAddr), 0x12);
    const uint32_t endBits = startLow + static_cast<uint32_t>(length);
    const uint64_t endValue = sign32(endBits);
    const uint32_t firstFlags = tableBase + offset + 4u;

    // The generated post-getter instructions establish these live registers before
    // branching into either the loop or the skipped-loop epilogue.
    setGuestReg(10, sign32(tableLui));                  // lui t2
    setGuestReg(9, sign32(stateWord40));                // daddu t1, v0, zero
    setGuestReg(8, sign32(tableBase));                  // addiu t0, t2, displacement
    setGuestReg(7, sign32(offset));                     // sll a3, s1, 4
    setGuestReg(2, length);                             // lhu v0, 0x12(s0)
    setGuestReg(5, s1);                                 // daddu a1, s1, zero
    setGuestReg(6, endValue);                           // addu a2, s1, v0
    const uint32_t previousFirstFlags = at<uint32_t>(firstFlags);
    setGuestReg(2, sign32(previousFirstFlags));
    const bool enterLoop = static_cast<int64_t>(s1) < static_cast<int64_t>(endValue);
    setGuestReg(4, enterLoop ? 1u : 0u);                // slt a0, a1, a2
    const uint32_t firstFlagsValue = previousFirstFlags | 0x2u;
    at<uint32_t>(firstFlags) = firstFlagsValue;         // ori v0, v0, 2; beqz delay sw
    setGuestReg(2, sign32(firstFlagsValue));

    if (enterLoop)
    {
        uint32_t entry = tableBase + offset;
        const uint32_t initialRemaining = endBits - startLow;
        setGuestReg(4, sign32(entry));                  // addu a0, a3, t0
        setGuestReg(5, sign32(initialRemaining));       // subu a1, a2, a1
        for (;;)
        {
            const uint64_t liveS0 = guestReg(16);
            const uint64_t liveS1 = guestReg(17);
            const uint32_t liveEntry = static_cast<uint32_t>(guestReg(4));
            const uint64_t liveA1 = guestReg(5);
            at<int16_t>(liveEntry + 8u) = static_cast<int16_t>(liveS1);
            const uint32_t decrementedA1 = static_cast<uint32_t>(liveA1) - 1u;
            setGuestReg(5, sign32(decrementedA1));      // addiu a1, a1, -1
            const uint32_t flagsBefore = at<uint32_t>(liveEntry + 4u);
            const uint16_t liveLength = field<uint16_t>(gptr<void>(static_cast<uint32_t>(liveS0)), 0x12);
            setGuestReg(3, liveLength);                 // lhu v1, 0x12(s0)
            const uint32_t flags = flagsBefore | 1u;
            setGuestReg(2, sign32(flags));              // ori v0, v0, 1
            at<uint32_t>(liveEntry + 0xcu) = static_cast<uint32_t>(liveS0);
            at<uint32_t>(liveEntry + 4u) = flags;
            at<uint16_t>(liveEntry + 0xau) = liveLength;
            at<uint32_t>(liveEntry + 0x10u) = static_cast<uint32_t>(guestReg(9));
            const uint32_t incrementedA0 = liveEntry + 0x10u;
            setGuestReg(4, sign32(incrementedA0));     // branch delay addiu a0, a0, 0x10
            if (guestReg(5) == 0u)
                break;
            ctx->pc = entryPc + kLoopHeadOffset;
            ctx->branch_pc = entryPc + kLoopBranchOffset;
            ctx->in_delay_slot = false;
            // The generated branch invokes eeCheckpointDue() with its 32-cycle default.
            ::ga2::abi::spin();
            ctx = ::ga2::g_env.ctx;
        }
    }

    // The epilogue recomputes a0 from the live t2, compares signed upper against the full
    // live a2, and puts full a2 in v0 in the BNE delay slot.
    const uint32_t liveTableLui = static_cast<uint32_t>(guestReg(10));
    const uint32_t returnTable = liveTableLui + (kBlockTable - kBlockTableLui);
    const int16_t upper = at<int16_t>(returnTable + 0x200au);
    const uint64_t liveA2 = guestReg(6);
    const uint64_t result = static_cast<int64_t>(upper) != static_cast<int64_t>(liveA2)
        ? liveA2 : sign32(static_cast<uint32_t>(static_cast<int32_t>(at<int16_t>(returnTable + 0x2008u))));

    // JR RA's dispatcher return is not an extra charge in this runtime. Restore
    // the values from the actual guest frame, as the original LDs do.
    const uint32_t liveFrameSp = static_cast<uint32_t>(guestReg(29));
    const uint64_t returnRa = at<uint64_t>(liveFrameSp + 0x10u);
    setGuestReg(2, result);
    setGuestReg(3, sign32(static_cast<uint32_t>(static_cast<int32_t>(upper))));
    setGuestReg(4, sign32(returnTable));
    setGuestReg(16, at<uint64_t>(liveFrameSp + 0x00u));
    setGuestReg(17, at<uint64_t>(liveFrameSp + 0x08u));
    setGuestReg(31, returnRa);
    setGuestReg(29, sign32(liveFrameSp + kFrameSize));
    ctx->pc = static_cast<uint32_t>(returnRa);
    ctx->branch_pc = entryPc + kReturnJrOffset;
    ctx->in_delay_slot = false;
    return static_cast<int32_t>(static_cast<uint32_t>(result));
}

// orig zettai 0x00228760, mugen-1 0x002421b8, mugen-2 0x0022a210, eigou-1 0x0024eeb8, eigou-2 0x00243228; cluster C04651
// Updates the selected slot word from the block-table state, then stores that 0/1 state at Axl state word +0x44 and returns it.
uint32_t Axl_UpdateBlockSlotState()
{
    constexpr uint32_t entry = kAddr_Axl_UpdateBlockSlotState;
    auto *ctx = ::ga2::g_env.ctx;
    const bool direct = ctx && ctx->pc == entry;
    if (direct)
    {
        const uint32_t sp = static_cast<uint32_t>(guestReg(29)) - 16u;
        at<uint64_t>(sp) = guestReg(16);
        at<uint64_t>(sp + 8) = guestReg(31);
        setGuestReg(29, sign32(sp));
        setGuestReg(16, kBlockTableState);
    }
    const uint32_t slots = kBlockTableState + 0x50u;
    const uint32_t active = at<uint32_t>(kBlockTableState + 0x88u) == 0;
    const uint32_t overrideSlot = at<uint32_t>(slots) & 0x10u;
    at<uint32_t>(kBlockTableState + 0x88u) = active;
    const uint32_t source = slots + 0x20u + (overrideSlot ? 4u : active << 2);
    uint32_t argument = at<uint32_t>(source);
    if (direct)
    {
        const uint32_t call = entry + (overrideSlot ? 0x38u : 0x48u);
        setGuestReg(2, active);
        setGuestReg(3, overrideSlot);
        setGuestReg(4, sign32(argument));
        setGuestReg(5, slots);
        setGuestReg(31, call + 8);
        ctx->branch_pc = call;
        ctx->pc = kAddr_Axl_SetLow9BitsOfSlotWords;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8);
        argument = static_cast<uint32_t>(guestReg(4));
    }
    Axl_SetLow9BitsOfSlotWords(argument);
    const auto stateWord = [&]() {
        const uint32_t base = direct ? static_cast<uint32_t>(guestReg(16)) : kBlockTableState;
        return at<uint32_t>(base + 0x88u);
    };
    uint32_t state = stateWord();
    if (direct)
    {
        // C04641 leaves both updated doublewords live at the second JAL.
        setGuestReg(2, at<uint64_t>(kData_SlotWords_7f8df0 + 0x20u));
        setGuestReg(3, at<uint64_t>(kData_SlotWords_7f8df0 + 0x70u));
        setGuestReg(4, sign32(state));
        setGuestReg(5, kData_SlotWords_7f8df0);
        setGuestReg(6, ~0x1ffull);
        setGuestReg(31, entry + 0x58u);
        ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + 0x50u;
        ctx->pc = kAddr_Axl_SetStateWord44;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8);
        state = static_cast<uint32_t>(guestReg(4));
    }
    Axl_SetStateWord44(state);
    const uint32_t result = stateWord();
    if (direct)
    {
        const uint32_t sp = static_cast<uint32_t>(guestReg(29));
        setGuestReg(31, at<uint64_t>(sp + 8));
        setGuestReg(16, at<uint64_t>(sp));
        setGuestReg(29, sign32(sp + 16u));
        ctx = ::ga2::g_env.ctx;
        ctx->branch_pc = entry + 0x64u;
        ctx->in_delay_slot = false;
    }
    return result;
}

// orig zettai 0x0022c150, mugen-1 0x00245ba8, mugen-2 0x0022dc00, eigou-1 0x002528a8, eigou-2 0x00246c18; cluster C04684
// Reserves count entries after releasing the same range. Nonpositive requests and requests larger than the remaining
// signed-short bound return -1. The table counters and entry fields retain the source's 32-bit arithmetic and short stores.
int32_t Axl_ReserveBlockRange(int64_t count)
{
    constexpr uint32_t kFrameSize = 0x30u;
    constexpr uint32_t kReleaseCallOffset = 0x44u;
    constexpr uint32_t kReleaseReturnOffset = 0x4cu;
    constexpr uint32_t kGetterCallOffset = 0x4cu;
    constexpr uint32_t kGetterReturnOffset = 0x54u;
    constexpr uint32_t kFillLoopHeadOffset = 0x88u;
    constexpr uint32_t kFillBranchOffset = 0xa8u;
    constexpr uint32_t kReturnJrOffset = 0xf0u;

    R5900Context *const ctx = ::ga2::g_env.ctx;
    const uint32_t entryPc = kAddr_Axl_ReserveBlockRange;
    const uint64_t entrySp = guestReg(29);
    const uint64_t savedS0 = guestReg(16);
    const uint64_t savedS1 = guestReg(17);
    const uint64_t savedS2 = guestReg(18);
    const uint64_t savedS3 = guestReg(19);
    const uint64_t entryRa = guestReg(31);
    const uint32_t frameSp = static_cast<uint32_t>(entrySp) - kFrameSize;

    at<uint64_t>(frameSp + 0x00u) = savedS0;
    at<uint64_t>(frameSp + 0x08u) = savedS1;
    at<uint64_t>(frameSp + 0x10u) = savedS2;
    at<uint64_t>(frameSp + 0x18u) = savedS3;
    at<uint64_t>(frameSp + 0x20u) = entryRa;
    setGuestReg(29, sign32(frameSp));
    setGuestReg(2, sign32(0xffffffffu));
    setGuestReg(17, static_cast<uint64_t>(count));

    // BLEZ's delay slot saves RA regardless of whether the signed 64-bit count is positive.
    int32_t first = 0;
    int32_t result = -1;
    if (count > 0)
    {
        const int32_t upperBound = at<int16_t>(kBlockTable + 0x200au);
        const int32_t current = at<int16_t>(kBlockTable + 0x2008u);
        const int32_t remainingCapacity = static_cast<int32_t>(static_cast<uint32_t>(upperBound) - static_cast<uint32_t>(current));
        const bool capacityExceeded = static_cast<int64_t>(remainingCapacity) < count;
        setGuestReg(3, capacityExceeded ? 1u : 0u);
        setGuestReg(4, sign32(static_cast<uint32_t>(current)));
        if (!capacityExceeded)
        {
            const uint32_t tableBase = kBlockTable & 0xffff0000u;
            setGuestReg(18, sign32(kBlockTable));
            setGuestReg(19, sign32(tableBase));
            setGuestReg(31, entryPc + kReleaseReturnOffset);
            setGuestReg(5, static_cast<uint64_t>(count)); // JAL delay slot: daddu a1,s1,$zero
            ctx->pc = kAddr_Axl_ReleaseBlockRange;
            ctx->branch_pc = entryPc + kReleaseCallOffset;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u); // JAL dispatch to C04686.
            Axl_ReleaseBlockRange(current, static_cast<int32_t>(count));
            ctx->pc = entryPc + kReleaseReturnOffset;
            ctx->in_delay_slot = false;

            first = at<int16_t>(kBlockTable + 0x2008u);
            setGuestReg(16, sign32(static_cast<uint32_t>(first))); // getter JAL delay slot: lh s0, 0x2008(s2)
            setGuestReg(31, entryPc + kGetterReturnOffset);
            ctx->pc = kAddr_Axl_GetStateWord40;
            ctx->branch_pc = entryPc + kGetterCallOffset;
            ctx->in_delay_slot = false;
            ::ga2::abi::spin(8u); // JAL dispatch to C04589; the getter body has no charge.
            const uint32_t stateWord40 = Axl_GetStateWord40();
            setGuestReg(2, sign32(stateWord40));
            setGuestReg(3, sign32(tableBase)); // C04589's LUI remains in v1 after its LW delay slot.
            ctx->pc = entryPc + kGetterReturnOffset;
            ctx->in_delay_slot = false;

            const int32_t end = static_cast<int32_t>(static_cast<uint32_t>(first) + static_cast<uint32_t>(count));
            const uint32_t offset = static_cast<uint32_t>(first) << 4;
            const uint32_t firstFlags = blockEntry(static_cast<uint32_t>(first)) + 4u;
            at<uint32_t>(firstFlags) = at<uint32_t>(firstFlags) | 0x2u; // unconditional beqz delay-slot store

            if (static_cast<int64_t>(first) < static_cast<int64_t>(end))
            {
                int32_t remaining = static_cast<int32_t>(static_cast<uint32_t>(end) - static_cast<uint32_t>(first));
                uint32_t entry = kBlockTable + offset;
                const uint64_t firstIndex = sign32(static_cast<uint32_t>(first));
                const uint64_t endIndex = sign32(static_cast<uint32_t>(end));
                const uint64_t firstOffset = sign32(offset);
                const uint64_t firstTable = sign32(kBlockTable);
                const uint64_t stateValue = sign32(stateWord40);
                do
                {
                    remaining = static_cast<int32_t>(static_cast<uint32_t>(remaining) - 1u);
                    const uint32_t flags = at<uint32_t>(entry + 4u) | 0x5u;
                    at<int16_t>(entry + 8u) = static_cast<int16_t>(first);
                    at<uint32_t>(entry + 4u) = flags;
                    at<uint16_t>(entry + 0xau) = static_cast<uint16_t>(count);
                    at<uint32_t>(entry + 0xcu) = 0u;
                    at<uint32_t>(entry + 0x10u) = stateWord40;
                    entry += 0x10u; // branch delay slot: addiu v1,v1,0x10
                    if (remaining != 0)
                    {
                        setGuestReg(2, sign32(flags));
                        setGuestReg(3, sign32(entry));
                        setGuestReg(4, sign32(static_cast<uint32_t>(remaining)));
                        setGuestReg(5, endIndex);
                        setGuestReg(6, firstOffset);
                        setGuestReg(7, stateValue);
                        setGuestReg(16, firstIndex);
                        setGuestReg(17, static_cast<uint64_t>(count));
                        setGuestReg(18, firstTable);
                        setGuestReg(19, sign32(tableBase));
                        setGuestReg(29, sign32(frameSp));
                        setGuestReg(31, entryPc + kGetterReturnOffset);
                        ctx->pc = entryPc + kFillLoopHeadOffset;
                        ctx->branch_pc = entryPc + kFillBranchOffset;
                        ctx->in_delay_slot = false;
                        ::ga2::abi::spin(); // Generated taken BNE checkpoint: 32 cycles.
                    }
                } while (remaining != 0);
            }

            const uint32_t counterBase = kBlockTable + 0x2008u;
            const uint32_t nextLow = static_cast<uint32_t>(at<uint16_t>(counterBase)) + static_cast<uint32_t>(count);
            const int16_t nextSigned16 = static_cast<int16_t>(nextLow);
            const int16_t highWater = at<int16_t>(kBlockTable + 0x200cu);
            at<uint16_t>(counterBase) = static_cast<uint16_t>(nextLow); // unconditional beqz delay-slot store
            const bool raisesHighWater = highWater < nextSigned16;
            if (raisesHighWater)
                at<uint16_t>(kBlockTable + 0x200cu) = static_cast<uint16_t>(nextLow);

            setGuestReg(2, sign32(static_cast<uint32_t>(first) << 5));
            setGuestReg(3, raisesHighWater ? 1u : 0u);
            setGuestReg(4, sign32(nextLow));
            setGuestReg(5, sign32(kBlockTable)); // ADDIU a1, s3, table offset before the counter loads.
            setGuestReg(6, sign32(static_cast<uint32_t>(first) << 4));
            setGuestReg(7, sign32(stateWord40));
            result = static_cast<int32_t>(static_cast<uint32_t>(first) << 5);
        }
    }

    const uint64_t returnRa = at<uint64_t>(frameSp + 0x20u);
    setGuestReg(2, sign32(static_cast<uint32_t>(result)));
    setGuestReg(16, at<uint64_t>(frameSp + 0x00u));
    setGuestReg(17, at<uint64_t>(frameSp + 0x08u));
    setGuestReg(18, at<uint64_t>(frameSp + 0x10u));
    setGuestReg(19, at<uint64_t>(frameSp + 0x18u));
    setGuestReg(31, returnRa);
    setGuestReg(29, sign32(frameSp + kFrameSize));
    ctx->pc = static_cast<uint32_t>(returnRa);
    ctx->branch_pc = entryPc + kReturnJrOffset;
    ctx->in_delay_slot = false;
    return result;
}

GA2_END_DISC_NS
