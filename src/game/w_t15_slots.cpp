// Slot-table functions of the game proper (wave t15): the object holder keeps its effect objects in a table of 8 byte slots
// at +0x50 (the object pointer is the first word of each slot). Two functions find the object whose word +8 equals a key and
// rewrite its state words (+0x5c .. +0x6c), one summarises every slot into an 8 byte record. The number of slots and the state
// word offsets differ between the discs; every number is taken from that disc's instruction listing. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t15.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
    using ::ga2::at;

    // number of slots walked (the loop bounds of the listings: 3 on zettai and mugen-2, 4 on mugen-1 and eigou-2, 6 on eigou-1)
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kSlots = 6;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kSlots = 4;
#else
    constexpr uint32_t kSlots = 3;
#endif

#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kRecordTargetPc = 0x00127578u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
    constexpr uint32_t kRecordTargetPc = 0x00127768u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kRecordTargetPc = 0x001275F8u;
#else
    constexpr uint32_t kRecordTargetPc = 0x001278B0u;
#endif

    uint64_t scalarReg(const R5900Context *ctx, unsigned index)
    {
        return static_cast<uint64_t>(_mm_cvtsi128_si64(ctx->r[index]));
    }

    uint64_t sign32(uint32_t value)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value)));
    }

    uint64_t addiuSp(uint64_t sp, uint32_t delta)
    {
        return sign32(static_cast<uint32_t>(sp) + delta);
    }

    void callSetBit0At(uint32_t callPc, uint32_t returnPc, uint32_t target)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(target));
        ::ga2::abi::setScalarReg(ctx->r[5], 0u);
        ::ga2::abi::setScalarReg(ctx->r[31], returnPc);
        ctx->pc = kAddr_Game_SetBit0ClearWordA0;
        ctx->branch_pc = callPc;
        ctx->in_delay_slot = false;
        // This is the caller's JAL edge. C03313 separately charges its own getter edge.
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t resumedTarget = static_cast<uint32_t>(scalarReg(ctx, 4));
        const int64_t resumedSet = static_cast<int64_t>(scalarReg(ctx, 5));
        Game_SetBit0ClearWordA0(gptr<void>(resumedTarget), resumedSet);
    }

    gptr<void> callRecordTargetAt(uint32_t callPc, uint32_t returnPc, int64_t index)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const gptr<void> manager(at<uint32_t>(kData_RecordMgr_2b68ec));
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(manager.addr));
        // The stock caller copies a2 to a1 with DADDU, preserving the complete 64-bit scalar lane.
        ::ga2::abi::setScalarReg(ctx->r[5], static_cast<uint64_t>(index));
        ::ga2::abi::setScalarReg(ctx->r[31], returnPc);
        ctx->pc = kRecordTargetPc;
        ctx->branch_pc = callPc;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(8u);
        ctx = ::ga2::g_env.ctx;
        const uint32_t resumedManager = static_cast<uint32_t>(scalarReg(ctx, 4));
        const int32_t resumedIndex = static_cast<int32_t>(static_cast<uint32_t>(scalarReg(ctx, 5)));
        // The callback may change the call arguments while this JAL is parked. The stock callee reads a0/a1.
        const gptr<void> result = Common_GetRecordTarget(gptr<void>(resumedManager), resumedIndex);
        return result;
    }

    void slotBackedge(uint32_t branchPc, uint32_t resumePc)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        ctx->pc = resumePc;
        ctx->branch_pc = branchPc;
        ctx->in_delay_slot = false;
        ::ga2::abi::spin(32u);
    }

    void resetSlotNullBackedge(uint32_t nextSlot, uint32_t nextIndex)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[2], 1u);
        ::ga2::abi::setScalarReg(ctx->r[3], 0u);
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(nextSlot));
        ::ga2::abi::setScalarReg(ctx->r[6], nextIndex);
        slotBackedge(kAddr_Game_ResetSlotObjectByKey + 0x34u,
                     kAddr_Game_ResetSlotObjectByKey + 0x18u);
    }

    void resetSlotMismatchBackedge(uint32_t object, uint32_t index)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[2], index < kSlots ? 1u : 0u);
        ::ga2::abi::setScalarReg(ctx->r[3], sign32(object));
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(static_cast<uint32_t>(scalarReg(ctx, 4)) + 8u));
        ::ga2::abi::setScalarReg(ctx->r[6], index);
        slotBackedge(kAddr_Game_ResetSlotObjectByKey + 0x4Cu,
                     kAddr_Game_ResetSlotObjectByKey + 0x1Cu);
    }

    bool setSlotLoopBackedge(gptr<void> self, uint32_t nextIndex, bool nullSkip = false)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
#if GA2_DISC_IS(EIGOU_1)
        (void)self;
        (void)nullSkip;
        (void)nextIndex;
        const uint32_t nextSlot = static_cast<uint32_t>(scalarReg(ctx, 17));
        const int64_t remaining = static_cast<int64_t>(scalarReg(ctx, 19)) - 1;
        ::ga2::abi::setScalarReg(ctx->r[19], static_cast<uint64_t>(remaining));
        if (remaining < 0)
            return false;
        ::ga2::abi::setScalarReg(ctx->r[16], sign32(::ga2::load<uint32_t>(nextSlot)));
        slotBackedge(kAddr_Game_SetSlotObjectState + 0xB4u,
                     kAddr_Game_SetSlotObjectState + 0x48u);
        // spin resumes at +0x48, before the loop-head BEQZ and its ordinary
        // +0x224 delay slot. Emulate that s1 increment for the native iteration.
        ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[17], sign32(static_cast<uint32_t>(scalarReg(ctx, 17)) + 8u));
        return true;
#else
        (void)self;
        (void)nextIndex;
        (void)nullSkip;
        const uint32_t nextSlot = static_cast<uint32_t>(scalarReg(ctx, 4));
        const uint32_t nextCount = static_cast<uint32_t>(scalarReg(ctx, 3)) + 1u;
        ::ga2::abi::setScalarReg(ctx->r[16], sign32(::ga2::load<uint32_t>(nextSlot)));
        ::ga2::abi::setScalarReg(ctx->r[3], nextCount);
        ::ga2::abi::setScalarReg(ctx->r[2], nextCount < kSlots ? 1u : 0u);
        if (nextCount >= kSlots)
            return false;
        slotBackedge(kAddr_Game_SetSlotObjectState + 0x88u,
                     kAddr_Game_SetSlotObjectState + 0x20u);
        ctx = ::ga2::g_env.ctx;
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(static_cast<uint32_t>(scalarReg(ctx, 4)) + 8u));
        return true;
#endif
    }

    void restoreOuterFrame(uint32_t frameSize, uint32_t raOffset, uint32_t jrPc,
                           uint32_t saveS0Offset, uint32_t hasS0)
    {
        R5900Context *ctx = ::ga2::g_env.ctx;
        const uint32_t frameAddress = static_cast<uint32_t>(scalarReg(ctx, 29));
        if (hasS0 != 0u)
            ::ga2::abi::setScalarReg(ctx->r[16], ::ga2::load<uint64_t>(frameAddress + saveS0Offset));
        const uint64_t returnPc = ::ga2::load<uint64_t>(frameAddress + raOffset);
        ::ga2::abi::setScalarReg(ctx->r[31], returnPc);
        ::ga2::abi::setScalarReg(ctx->r[29], addiuSp(scalarReg(ctx, 29), frameSize));
        ctx->pc = static_cast<uint32_t>(returnPc);
        ctx->branch_pc = jrPc;
        ctx->in_delay_slot = false;
    }
}

// orig zettai 0x001d8968, mugen-1 0x001f0f88, mugen-2 0x001da410, eigou-1 0x001fb2c0, eigou-2 0x001f1b68; cluster C03474
// Finds the first slot whose object has the word +8 equal to key (compared as 64 bits with the sign-extended word) and resets
// it: -1 to +0x5c (+0x60 on eigou-1), 0 to the next words (+0x60, +0x64; eigou-1 +0x64, +0x68), then
// Game_SetBit0ClearWordA0(word +0x10, 0) - on mugen-1, eigou-1 and eigou-2 only when that word is not 0.
void Game_ResetSlotObjectByKey(gptr<void> self, int64_t key)
{
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint64_t frameSp = addiuSp(scalarReg(ctx, 29), 0xFFFFFFF0u);
    ::ga2::abi::setScalarReg(ctx->r[29], frameSp);
    ::ga2::store<uint64_t>(static_cast<uint32_t>(frameSp), scalarReg(ctx, 31));
    ::ga2::abi::setScalarReg(ctx->r[4], sign32(self.addr + 0x50u));
    ::ga2::abi::setScalarReg(ctx->r[6], 0u);
    ::ga2::abi::setScalarReg(ctx->r[7], sign32(0xFFFFFFFFu));
    ::ga2::abi::setScalarReg(ctx->r[2], 0u);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallOffset = 0x64u;
    constexpr uint32_t kJrOffset = 0x70u;
#else
    constexpr uint32_t kCallOffset = 0x68u;
    constexpr uint32_t kJrOffset = 0x74u;
#endif
    uint32_t i = 0u;
    uint32_t slotPointer = self.addr + 0x50u;
    while (i < kSlots)
    {
        const uint32_t obj = ::ga2::load<uint32_t>(slotPointer);
        if (obj == 0u)
        {
            resetSlotNullBackedge(self.addr + 0x50u + (i + 1u) * 8u, i + 1u);
            ctx = ::ga2::g_env.ctx;
            i = static_cast<uint32_t>(scalarReg(ctx, 6));
            slotPointer = static_cast<uint32_t>(scalarReg(ctx, 4));
            continue;
        }
        const gptr<void> o(obj);
        if (static_cast<int64_t>(field<int32_t>(o, 8)) != key)
        {
            resetSlotMismatchBackedge(obj, i + 1u);
            ctx = ::ga2::g_env.ctx;
            i = static_cast<uint32_t>(scalarReg(ctx, 6));
            slotPointer = static_cast<uint32_t>(scalarReg(ctx, 4));
            continue;
        }
#if GA2_DISC_IS(EIGOU_1)
        const uint32_t target = field<uint32_t>(o, 0x10);
        field<uint32_t>(o, 0x60) = 0xFFFFFFFFu;
        field<uint32_t>(o, 0x64) = 0u;
        field<uint32_t>(o, 0x68) = 0u;
#elif GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
        const uint32_t target = field<uint32_t>(o, 0x10);
        field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
        field<uint32_t>(o, 0x60) = 0u;
        field<uint32_t>(o, 0x64) = 0u;
#else
        field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
        field<uint32_t>(o, 0x60) = 0u;
        field<uint32_t>(o, 0x64) = 0u;
        const uint32_t target = field<uint32_t>(o, 0x10);
#endif
        ::ga2::abi::setScalarReg(ctx->r[3], sign32(obj));
        ::ga2::abi::setScalarReg(ctx->r[4], sign32(target));
        ::ga2::abi::setScalarReg(ctx->r[6], i + 1u);
        ::ga2::abi::setScalarReg(ctx->r[7], sign32(0xFFFFFFFFu));
        ::ga2::abi::setScalarReg(ctx->r[2],
                                 static_cast<uint64_t>(static_cast<int64_t>(field<int32_t>(o, 8))));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
        callSetBit0At(kAddr_Game_ResetSlotObjectByKey + kCallOffset,
                      kAddr_Game_ResetSlotObjectByKey + kCallOffset + 8u, target);
#else
        if (target != 0u)
            callSetBit0At(kAddr_Game_ResetSlotObjectByKey + kCallOffset,
                          kAddr_Game_ResetSlotObjectByKey + kCallOffset + 8u, target);
#endif
        restoreOuterFrame(0x10u, 0u, kAddr_Game_ResetSlotObjectByKey + kJrOffset, 0u, 0u);
        return;
    }
    restoreOuterFrame(0x10u, 0u, kAddr_Game_ResetSlotObjectByKey + kJrOffset, 0u, 0u);
}

// orig zettai 0x001d88c8, mugen-1 0x001f0ee8, mugen-2 0x001da370, eigou-1 0x001fb1d8, eigou-2 0x001f1ac8; cluster C03473
// Finds a slot whose object has the word +8 equal to key (64-bit compare with the sign-extended word; eigou-1 also takes every
// slot whose object has the word +0x70 set, and visits all six slots) and sets its state: with index < 0 (sign of all 64 bits) the
// reset of Game_ResetSlotObjectByKey (-1, 0, 0 and the Game_SetBit0ClearWordA0 call), otherwise the index (low word) at +0x5c,
// a3 at +0x60, 0 at +0x68 and Common_GetRecordTarget(kData_RecordMgr_2b68ec, index) at +0x64. eigou-1 uses +0x60 for the index,
// +0x64 for a3, +0x6c = 0 and +0x68 for the record target. The other discs stop at the first match.
void Game_SetSlotObjectState(gptr<void> self, int64_t key, int64_t index, uint32_t value)
{
#if GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kFrameSize = 0x50u;
    constexpr uint32_t kCallOffset = 0x88u;
    constexpr uint32_t kJrOffset = 0xE0u;
#else
    constexpr uint32_t kFrameSize = 0x10u;
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kCallOffset = 0x4Cu;
#else
    constexpr uint32_t kCallOffset = 0x50u;
#endif
    constexpr uint32_t kJrOffset = 0x98u;
#endif
    R5900Context *ctx = ::ga2::g_env.ctx;
    const uint64_t frameSp = addiuSp(scalarReg(ctx, 29), 0u - kFrameSize);
    ::ga2::abi::setScalarReg(ctx->r[29], frameSp);
#if !GA2_DISC_IS(EIGOU_1)
    ::ga2::abi::setScalarReg(ctx->r[4], sign32(self.addr + 0x50u));
#endif
    const uint32_t frameAddress = static_cast<uint32_t>(frameSp);
#if GA2_DISC_IS(EIGOU_1)
    ::ga2::store<uint64_t>(frameAddress + 0x00u, scalarReg(ctx, 16));
    ::ga2::store<uint64_t>(frameAddress + 0x08u, scalarReg(ctx, 17));
    ::ga2::store<uint64_t>(frameAddress + 0x10u, scalarReg(ctx, 18));
    ::ga2::store<uint64_t>(frameAddress + 0x18u, scalarReg(ctx, 19));
    ::ga2::store<uint64_t>(frameAddress + 0x20u, scalarReg(ctx, 20));
    ::ga2::store<uint64_t>(frameAddress + 0x28u, scalarReg(ctx, 21));
    ::ga2::store<uint64_t>(frameAddress + 0x30u, scalarReg(ctx, 22));
    ::ga2::store<uint64_t>(frameAddress + 0x38u, scalarReg(ctx, 23));
    ::ga2::store<uint64_t>(frameAddress + 0x40u, scalarReg(ctx, 31));
    ::ga2::abi::setScalarReg(ctx->r[17], sign32(self.addr + 0x58u));
    ::ga2::abi::setScalarReg(ctx->r[18], static_cast<uint64_t>(index));
    ::ga2::abi::setScalarReg(ctx->r[19], 5u);
    ::ga2::abi::setScalarReg(ctx->r[20], value);
    ::ga2::abi::setScalarReg(ctx->r[21], static_cast<uint64_t>(key));
    ::ga2::abi::setScalarReg(ctx->r[22], 0x002E0000u);
    ::ga2::abi::setScalarReg(ctx->r[23], sign32(0xFFFFFFFFu));
    ::ga2::abi::setScalarReg(ctx->r[16], sign32(field<uint32_t>(self, 0x50u)));
#else
    ::ga2::store<uint64_t>(frameAddress, scalarReg(ctx, 16));
    ::ga2::store<uint64_t>(frameAddress + 8u, scalarReg(ctx, 31));
    ::ga2::abi::setScalarReg(ctx->r[3], 0u);
    ::ga2::abi::setScalarReg(ctx->r[16], sign32(field<uint32_t>(self, 0x50u)));
    ::ga2::abi::setScalarReg(ctx->r[4], sign32(self.addr + 0x58u));
    ::ga2::abi::setScalarReg(ctx->r[8], sign32(0xFFFFFFFFu));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    ::ga2::abi::setScalarReg(ctx->r[9], 0x002B0000u);
#else
    ::ga2::abi::setScalarReg(ctx->r[9], 0x002D0000u);
#endif
#endif
#if GA2_DISC_IS(EIGOU_1)
    // Eigou-1's signed s3 decrement and branch condition determine continuation; it is not a fixed six-pass loop.
    for (uint32_t i = 0;; ++i)
#else
    for (uint32_t i = 0; i < kSlots; ++i)
#endif
    {
        ctx = ::ga2::g_env.ctx;
        const uint32_t obj = static_cast<uint32_t>(scalarReg(ctx, 16));
        if (obj == 0u)
        {
#if GA2_DISC_IS(EIGOU_1)
            if (!setSlotLoopBackedge(self, i + 1u))
                break;
#else
            if (!setSlotLoopBackedge(self, i + 1u, true))
                break;
            ctx = ::ga2::g_env.ctx;
            i = static_cast<uint32_t>(scalarReg(ctx, 3)) - 1u;
#endif
            continue;
        }
        const gptr<void> o(obj);
#if GA2_DISC_IS(EIGOU_1)
        if (static_cast<int64_t>(field<int32_t>(o, 8)) != key && field<int32_t>(o, 0x70) == 0)
        {
#if GA2_DISC_IS(EIGOU_1)
            if (!setSlotLoopBackedge(self, i + 1u))
                break;
#else
            if (!setSlotLoopBackedge(self, i + 1u))
                break;
            ctx = ::ga2::g_env.ctx;
            i = static_cast<uint32_t>(scalarReg(ctx, 3)) - 1u;
#endif
            continue;
        }
        if (index >= 0)
        {
            field<uint32_t>(o, 0x60) = static_cast<uint32_t>(index);
            field<uint32_t>(o, 0x64) = value;
            field<uint32_t>(o, 0x6C) = 0u;
#if GA2_DISC_IS(EIGOU_1)
            const gptr<void> target = callRecordTargetAt(kAddr_Game_SetSlotObjectState + 0xA4u,
                                                         kAddr_Game_SetSlotObjectState + 0xACu,
                                                         index);
#else
            const gptr<void> target = callRecordTargetAt(kAddr_Game_SetSlotObjectState + 0x6Cu,
                                                         kAddr_Game_SetSlotObjectState + 0x74u,
                                                         index);
#endif
            field<uint32_t>(gptr<void>(static_cast<uint32_t>(scalarReg(::ga2::g_env.ctx, 16))), 0x68) = target.addr;
        }
        else
        {
            const uint32_t target = field<uint32_t>(o, 0x10);
            field<uint32_t>(o, 0x60) = 0xFFFFFFFFu;
            field<uint32_t>(o, 0x64) = 0u;
            field<uint32_t>(o, 0x68) = 0u;
#if GA2_DISC_IS(EIGOU_1)
            ctx = ::ga2::g_env.ctx;
            ::ga2::abi::setScalarReg(ctx->r[2], sign32(target));
            ::ga2::abi::setScalarReg(ctx->r[16], sign32(obj));
            ::ga2::abi::setScalarReg(ctx->r[18], static_cast<uint64_t>(index));
            ::ga2::abi::setScalarReg(ctx->r[20], value);
            ::ga2::abi::setScalarReg(ctx->r[21], static_cast<uint64_t>(key));
            ::ga2::abi::setScalarReg(ctx->r[22], 0x002E0000u);
            ::ga2::abi::setScalarReg(ctx->r[23], sign32(0xFFFFFFFFu));
#else
            ctx = ::ga2::g_env.ctx;
            ::ga2::abi::setScalarReg(ctx->r[2], sign32(target));
            ::ga2::abi::setScalarReg(ctx->r[3], i);
            ::ga2::abi::setScalarReg(ctx->r[8], sign32(0xFFFFFFFFu));
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            ::ga2::abi::setScalarReg(ctx->r[9], 0x002B0000u);
#else
            ::ga2::abi::setScalarReg(ctx->r[9], 0x002D0000u);
#endif
            ::ga2::abi::setScalarReg(ctx->r[16], sign32(obj));
            ::ga2::abi::setScalarReg(ctx->r[4], sign32(target));
            ::ga2::abi::setScalarReg(ctx->r[5], 0u);
            ::ga2::abi::setScalarReg(ctx->r[6], static_cast<uint64_t>(index));
            ::ga2::abi::setScalarReg(ctx->r[7], value);
#endif
            if (target != 0u)
                callSetBit0At(kAddr_Game_SetSlotObjectState + kCallOffset,
                              kAddr_Game_SetSlotObjectState + kCallOffset + 8u, target);
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
            else
                callSetBit0At(kAddr_Game_SetSlotObjectState + kCallOffset,
                              kAddr_Game_SetSlotObjectState + kCallOffset + 8u, target);
#endif
        }
#else
        if (static_cast<int64_t>(field<int32_t>(o, 8)) != key)
        {
            if (!setSlotLoopBackedge(self, i + 1u))
                break;
            ctx = ::ga2::g_env.ctx;
            i = static_cast<uint32_t>(scalarReg(ctx, 3)) - 1u;
            continue;
        }
        if (index >= 0)
        {
            field<uint32_t>(o, 0x60) = value;
            field<uint32_t>(o, 0x5C) = static_cast<uint32_t>(index);
            field<uint32_t>(o, 0x68) = 0u;
#if GA2_DISC_IS(EIGOU_1)
            const gptr<void> target = callRecordTargetAt(kAddr_Game_SetSlotObjectState + 0xA4u,
                                                         kAddr_Game_SetSlotObjectState + 0xACu,
                                                         index);
#else
            const gptr<void> target = callRecordTargetAt(kAddr_Game_SetSlotObjectState + 0x6Cu,
                                                         kAddr_Game_SetSlotObjectState + 0x74u,
                                                         index);
#endif
            field<uint32_t>(gptr<void>(static_cast<uint32_t>(scalarReg(::ga2::g_env.ctx, 16))), 0x64) = target.addr;
        }
        else
        {
#if GA2_DISC_IS(MUGEN_1) || GA2_DISC_IS(EIGOU_2)
            const uint32_t target = field<uint32_t>(o, 0x10);
            field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
            field<uint32_t>(o, 0x60) = 0u;
            field<uint32_t>(o, 0x64) = 0u;
            if (target != 0u)
            {
                ctx = ::ga2::g_env.ctx;
                ::ga2::abi::setScalarReg(ctx->r[2], sign32(target));
                ::ga2::abi::setScalarReg(ctx->r[3], i);
                ::ga2::abi::setScalarReg(ctx->r[8], sign32(0xFFFFFFFFu));
                ::ga2::abi::setScalarReg(ctx->r[9], 0x002D0000u);
                ::ga2::abi::setScalarReg(ctx->r[16], sign32(obj));
                ::ga2::abi::setScalarReg(ctx->r[4], sign32(target));
                ::ga2::abi::setScalarReg(ctx->r[5], 0u);
                ::ga2::abi::setScalarReg(ctx->r[6], static_cast<uint64_t>(index));
                ::ga2::abi::setScalarReg(ctx->r[7], value);
                callSetBit0At(kAddr_Game_SetSlotObjectState + kCallOffset,
                              kAddr_Game_SetSlotObjectState + kCallOffset + 8u, target);
            }
#else
            field<uint32_t>(o, 0x5C) = 0xFFFFFFFFu;
            field<uint32_t>(o, 0x60) = 0u;
            field<uint32_t>(o, 0x64) = 0u;
            const uint32_t target = field<uint32_t>(o, 0x10);
            ctx = ::ga2::g_env.ctx;
            ::ga2::abi::setScalarReg(ctx->r[2], sign32(target));
            ::ga2::abi::setScalarReg(ctx->r[3], i);
            ::ga2::abi::setScalarReg(ctx->r[8], sign32(0xFFFFFFFFu));
            ::ga2::abi::setScalarReg(ctx->r[9], 0x002B0000u);
            ::ga2::abi::setScalarReg(ctx->r[16], sign32(obj));
            ::ga2::abi::setScalarReg(ctx->r[4], sign32(target));
            ::ga2::abi::setScalarReg(ctx->r[5], 0u);
            ::ga2::abi::setScalarReg(ctx->r[6], static_cast<uint64_t>(index));
            ::ga2::abi::setScalarReg(ctx->r[7], value);
            callSetBit0At(kAddr_Game_SetSlotObjectState + kCallOffset,
                          kAddr_Game_SetSlotObjectState + kCallOffset + 8u, target);
#endif
        }
        restoreOuterFrame(kFrameSize, 8u, kAddr_Game_SetSlotObjectState + kJrOffset, 0u, 1u);
        return;
#endif
#if GA2_DISC_IS(EIGOU_1)
        if (!setSlotLoopBackedge(self, i + 1u))
            break;
#endif
    }
#if GA2_DISC_IS(EIGOU_1)
    R5900Context *finishCtx = ::ga2::g_env.ctx;
    const uint32_t finishFrame = static_cast<uint32_t>(scalarReg(finishCtx, 29));
    for (uint32_t i = 0; i < 8u; ++i)
        ::ga2::abi::setScalarReg(finishCtx->r[16u + i], ::ga2::load<uint64_t>(finishFrame + i * 8u));
    const uint64_t finishRa = ::ga2::load<uint64_t>(finishFrame + 0x40u);
    ::ga2::abi::setScalarReg(finishCtx->r[31], finishRa);
    ::ga2::abi::setScalarReg(finishCtx->r[29], addiuSp(scalarReg(finishCtx, 29), kFrameSize));
    finishCtx->pc = static_cast<uint32_t>(finishRa);
    finishCtx->branch_pc = kAddr_Game_SetSlotObjectState + kJrOffset;
    finishCtx->in_delay_slot = false;
#else
    restoreOuterFrame(kFrameSize, 8u, kAddr_Game_SetSlotObjectState + kJrOffset, 0u, 1u);
#endif
}

// orig mugen-1 0x001efdc0, eigou-1 0x001f9ee0, eigou-2 0x001f09a0; cluster C03424
// Summarises the slots (4; 6 on eigou-1) into 8 byte records at out: an empty slot gives (word 0, halfword -1, bytes 0, 0);
// otherwise word +0 = the object's word +0xc, halfword +4 = the low half of its word +8, byte +6 = Cg_GetWord0C(object +4,
// object +0x18) - 0x4b0 (low byte) and byte +7 = flags: 1 when Game_GetBit1OfWord0, 2 when Game_GetBit4OfWord0, 4 when
// Game_GetBit2 of the object at +0x10 (each only when that pointer is not 0); eigou-1 adds 8 for Game_GetBit5OfWord0 and 0x10
// when the object's word +0x70 is not 0.
void Game_SummariseSlots(gptr<void> self, gptr<void> out)
{
    uint32_t dst = out.addr;
    for (uint32_t i = 0; i < kSlots; ++i, dst += 8u)
    {
        const uint32_t obj = field<uint32_t>(self, 0x50u + i * 8u);
        const gptr<void> d(dst);
        if (obj == 0u)
        {
            field<uint16_t>(d, 4) = 0xFFFFu;
            field<uint32_t>(d, 0) = 0u;
            field<uint8_t>(d, 6) = 0;
            field<uint8_t>(d, 7) = 0;
            continue;
        }
        const gptr<void> o(obj);
        const uint32_t w0c = field<uint32_t>(o, 0xC);
        const uint32_t w8 = field<uint32_t>(o, 8);
        field<uint32_t>(d, 0) = w0c;
        field<uint16_t>(d, 4) = static_cast<uint16_t>(w8);
        const uint32_t id = Cg_GetWord0C(gptr<void>(field<uint32_t>(o, 4)), gptr<void>(field<uint32_t>(o, 0x18)));
        field<uint8_t>(d, 7) = 0;
        field<uint8_t>(d, 6) = static_cast<uint8_t>(id - 0x4B0u);
        uint32_t flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit1OfWord0(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 1u);
        flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit4OfWord0(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 2u);
        flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit2(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 4u);
#if GA2_DISC_IS(EIGOU_1)
        flag = 0;
        if (field<uint32_t>(o, 0x10) != 0u)
            flag = Game_GetBit5OfWord0(gptr<void>(field<uint32_t>(o, 0x10)));
        if (flag != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 8u);
        if (field<uint32_t>(o, 0x70) != 0u)
            field<uint8_t>(d, 7) = static_cast<uint8_t>(field<uint8_t>(d, 7) | 0x10u);
#endif
    }
}
GA2_END_DISC_NS
