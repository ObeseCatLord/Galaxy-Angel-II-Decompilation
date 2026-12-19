// Wave t121, common: small handle-table routines.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t116.h"
#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x1060f0, mugen-1 0x106150, mugen-2 0x106178, eigou-1 0x106150, eigou-2 0x106150; cluster C00098
// Descriptive name: looks the handle up (HandleTable_Get) and, when the slot holds a nonzero word, hands that word (sign-extended,
// as lw leaves it) to Common_QueueNodeAndNotify_C00081 and returns its v0; otherwise (no slot, or an empty slot) returns the slot
// pointer as the register the lookup left (0 when there is none). The original spills a1 twice into its own frame (sp + 0 and +4)
// before the lookup; that frame is dead.
uint64_t Common_QueueHandleObjectNode_C00098(::ga2::gptr<void> self, uint32_t handle)
{
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(0x20u);
    ::ga2::store<uint32_t>(frame.addr(), handle);
    ::ga2::store<uint32_t>(frame.addr() + 4u, handle);
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, reg(31u));
    const ::ga2::gptr<void> slot = HandleTable_Get(self, handle);
    uint64_t object = 0u;
    if (slot.addr != 0u)
        object = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(::ga2::field<uint32_t>(slot, 0))));
    if (object == 0u)
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(slot.addr)));
    return Common_QueueNodeAndNotify_C00081(self, object);
}

// orig zettai 0x105a30, mugen-1 0x105a90, mugen-2 0x105ab8, eigou-1 0x105a90, eigou-2 0x105a90; cluster C00089
// Descriptive name. When bit 1 of the word +0x3c of self is set the result is that masked value (2). Otherwise the global RA
// handle table (kData_Ptr_C03487_Handles) is created on demand (C00059(0x144c) then Common_InitRaHandleTables_C00077, then the
// pointer is stored) and the word +0x30 of self is handled as in C00098: HandleTable_Get(table, word), and a nonzero slot word
// goes (sign-extended) to Common_QueueNodeAndNotify_C00081(table, word); the result is that call's v0, else the slot pointer.
// Frame 0x30: the handle at +0 and +4, s0 at +0x10, s1 +0x18, s2 +0x20, ra +0x28.
uint64_t Common_QueueWord30HandleNode_C00089(::ga2::gptr<void> self)
{
    const auto reg = [](unsigned index) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(index))); };
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, reg(17u));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, reg(18u));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, reg(16u));
    ::ga2::store<uint64_t>(frame.addr() + 0x28u, reg(31u));
    const uint32_t flags = ::ga2::field<uint32_t>(self, 0x3cu);
    if ((flags & 2u) != 0u)
        return static_cast<uint64_t>(flags & 2u);
    uint32_t table = ::ga2::at<uint32_t>(kData_Ptr_C03487_Handles);
    if (table == 0u)
    {
        const ::ga2::gptr<void> block = C00059(0x144cu);
        Common_InitRaHandleTables_C00077(block);
        table = block.addr;
        ::ga2::at<uint32_t>(kData_Ptr_C03487_Handles) = table;
    }
    const uint32_t handle = ::ga2::field<uint32_t>(self, 0x30u);
    ::ga2::store<uint32_t>(frame.addr(), handle);
    ::ga2::store<uint32_t>(frame.addr() + 4u, handle);
    const ::ga2::gptr<void> slot = HandleTable_Get(::ga2::gptr<void>(table), handle);
    uint64_t object = 0u;
    if (slot.addr != 0u)
        object = static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(::ga2::field<uint32_t>(slot, 0))));
    if (object == 0u)
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(slot.addr)));
    return Common_QueueNodeAndNotify_C00081(::ga2::gptr<void>(table), object);
}

GA2_END_DISC_NS
