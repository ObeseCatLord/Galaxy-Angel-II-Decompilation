// Wave t34: constructors and a destructor of heap-allocated list / callback objects of the game.
// Names are descriptive (no symbols), except vtbl_CCallbackDrawObj (Ghidra symbol of the table stored by C01905).
#include "ga2gen.h"

#include "ga2/field.h"
#include "ga2/data_addr_wave_t34.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x16edf8, mugen-1 0x179718, mugen-2 0x170898, eigou-1 0x17d3e0, eigou-2 0x17a238; cluster C01905
// Allocates a 0x28 byte record (C00059): kind 3 at +0, vtbl_CCallbackDrawObj at +0x1c, zeros elsewhere, stored at self + 0x160 and
// registered with C00422 on the object at +4 of the global word kData_Word_C01905. Then the record gets self at +0x24, a callback
// function address at +0x20 (the function C06838), 1 at +0x18 and +0x10 and 0 at +0x14.
void Game_CreateCallbackDrawRecord_C01905(gptr<void> self)
{
    // C06838 on each disc (lui / addiu of the listing): zettai, mugen-1, mugen-2, eigou-1, eigou-2
    constexpr uint32_t callback[]{0x16d580u, 0x1782f8u, 0x16f020u, 0x17bfc0u, 0x178e18u};
    const gptr<void> record = C00059(0x28u);
    field<uint32_t>(record, 0) = 3u;
    field<uint32_t>(record, 8) = 0u;
    field<uint32_t>(record, 4) = 0u;
    field<uint32_t>(record, 0xC) = 0u;
    field<uint32_t>(record, 0x1C) = kData_Vtbl_CCallbackDrawObj_C01905;
    field<uint32_t>(self, 0x160) = record.addr;
    field<uint32_t>(record, 0x10) = 0u;
    field<uint32_t>(record, 0x14) = 0u;
    field<uint32_t>(record, 0x18) = 0u;
    field<uint32_t>(record, 0x20) = 0u;
    field<uint32_t>(record, 0x24) = 0u;
    C00422(gptr<void>(field<uint32_t>(gptr<void>(::ga2::at<uint32_t>(kData_Word_C01905)), 4)), record.addr);
    const gptr<void> stored(field<uint32_t>(self, 0x160));
    field<uint32_t>(stored, 0x24) = self.addr;
    field<uint32_t>(stored, 0x18) = 1u;
    field<uint32_t>(stored, 0x20) = callback[GA2_DISC];
    field<uint32_t>(stored, 0x10) = 1u;
    field<uint32_t>(stored, 0x14) = 0u;
}

// orig zettai 0x1f08e0, mugen-1 0x209d08, mugen-2 0x1f2398, eigou-1 0x216330, eigou-2 0x20aa68; cluster C03880
// Constructor of the list object: allocates its 0x118 byte header node from the default heap (C00022 with name word
// kData_RepallocName_C03880, file common/repalloc.h, line 0x7b) and makes it an empty ring: self + 4 = node, byte self + 0xC = 0,
// self + 8 = 0, node + 0 = node + 4 = 0, node + 8 = node + 0xC = node.
void Game_InitHeapListObject_C03880(gptr<void> self)
{
    field<uint32_t>(self, 4) = 0u;
    const gptr<void> node = C00022(gptr<void>(kData_RepallocHeap_C03880), 0x118u, 0x10u,
                                   gptr<const char>(::ga2::at<uint32_t>(kData_RepallocName_C03880)),
                                   gptr<const char>(kData_RepallocFile_C03880), 0x7Bu);
    const uint32_t zeroByte = 0u; // the original reads back the byte it stored at sp + 0x10 before the call
    field<uint32_t>(self, 4) = node.addr;
    field<uint8_t>(self, 0xC) = static_cast<uint8_t>(zeroByte);
    field<uint32_t>(node, 4) = 0u;
    field<uint32_t>(self, 8) = 0u;
    const uint32_t head = field<uint32_t>(self, 4);
    field<uint32_t>(gptr<void>(head), 8) = head;
    const uint32_t second = field<uint32_t>(self, 4);
    field<uint32_t>(node, 0) = 0u;
    field<uint32_t>(gptr<void>(second), 0xC) = second;
}

// orig zettai 0x1f0968, mugen-1 0x209d90, mugen-2 0x1f2420, eigou-1 0x2163b8, eigou-2 0x20aaf0; cluster C03881
// Destructor of the list object of C03880: when the count at +8 is non-zero the nodes are released (C06598 with self and the
// word at +4 of the header node) and the header node is turned back into an empty ring; then the header node is returned to
// the default heap (C00024 with file common/repalloc.h, line 0x86). Bit 0 of flags: tail call to C00060(self), whose result is
// returned; otherwise 0 (the original's v0 is the `andi` of the flag test).
uint64_t Game_DestroyHeapListObject_C03881(gptr<void> self, uint32_t flags)
{
    if (field<uint32_t>(self, 8) != 0u)
    {
        C06598(self, gptr<void>(field<uint32_t>(gptr<void>(field<uint32_t>(self, 4)), 4)));
        field<uint32_t>(self, 8) = 0u;
        field<uint32_t>(gptr<void>(field<uint32_t>(self, 4)), 8) = field<uint32_t>(self, 4);
        field<uint32_t>(gptr<void>(field<uint32_t>(self, 4)), 4) = 0u;
        field<uint32_t>(gptr<void>(field<uint32_t>(self, 4)), 0xC) = field<uint32_t>(self, 4);
    }
    C00024(gptr<void>(kData_RepallocHeap_C03880), gptr<void>(field<uint32_t>(self, 4)), kData_RepallocFile_C03880, 0x86u);
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}

GA2_END_DISC_NS
