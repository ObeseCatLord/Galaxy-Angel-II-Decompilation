// Wave t113, common: C00497 (an opcode stream runner that dispatches through a handler table) and C00084 (a per-slot list
// update that calls a virtual function of every node). Both call through function pointers (ga2::call, signatures spelled out at
// the calls); the per-disc differences of their listings are the addresses of the callees only.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <bit>
#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint32_t fpr(unsigned reg) { return std::bit_cast<uint32_t>(::ga2::g_env.ctx->f[reg]); }
}

// orig zettai 0x0011ab80, mugen-1 0x0011ad98, mugen-2 0x0011ac00, eigou-1 0x0011ad98, eigou-2 0x0011ad98; cluster C00497
// Runs the opcode stream of the state object at +0 of a0 (the stream: word +8 is the read position, byte +0 of it the opcode, byte
// +1 its operand; +0 the handler table, +0xC the run state). Returns 2 when the run state is 0 and 1 when it is already 2
// (nothing is run). Otherwise, per step: the operand byte goes to the stream's word +0x10 (Common_SetStreamWord10), the handler
// table[opcode] is called through jalr with a0 = the object, a1 = the second argument and f12 = the float argument (a whole
// register result), the read position then advances by the stream's word +0x10 (read back with Common_GetWord10OfWord0, so a
// handler may change it). A handler result of 0 continues with the next step, 2 stores 2 into the run state and returns 1, any
// other value returns 0. The original keeps the object in s0, the result in s1, the second argument in s2 and the float in
// f20 (saved in its 0x30 byte frame: s0 +0, s1 +8, s2 +0x10, ra +0x18, f20 +0x20).
int32_t Common_RunOpcodeStream_C00497(gptr<void> self, uint64_t argument, float value)
{
    ::ga2::GuestFrame frame(0x30u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(31));
    ::ga2::store<uint32_t>(frame.addr() + 0x20u, fpr(20));
    uint32_t state = field<uint32_t>(self, 0);
    const uint32_t mode = field<uint32_t>(gptr<void>(state), 0xC);
    if (mode == 0u)
        return 2;
    if (mode == 2u)
        return 1;
    for (;;)
    {
        const uint32_t position = field<uint32_t>(gptr<void>(state), 8);
        Common_SetStreamWord10(gptr<uint32_t>(self.addr), ::ga2::load<uint8_t>(position + 1u));
        const uint32_t current = field<uint32_t>(self, 0);
        const uint32_t table = field<uint32_t>(gptr<void>(current), 0);
        const uint32_t opcode = ::ga2::load<uint8_t>(field<uint32_t>(gptr<void>(current), 8));
        const uint32_t handler = field<uint32_t>(gptr<void>(table + (opcode << 2)), 0);
        const int64_t result = ::ga2::call<int64_t(gptr<void>, uint64_t, float)>(handler, self, argument, value);
        const uint32_t advance = Common_GetWord10OfWord0(self);
        state = field<uint32_t>(self, 0);
        field<uint32_t>(gptr<void>(state), 8) = field<uint32_t>(gptr<void>(state), 8) + advance;
        if (result == 0)
            continue;
        if (result != 2)
            return 0;
        field<uint32_t>(gptr<void>(state), 0xC) = static_cast<uint32_t>(result);
        return 1;
    }
}

// orig zettai 0x00105400, mugen-1 0x00105460, mugen-2 0x00105488, eigou-1 0x00105460, eigou-2 0x00105460; cluster C00084
// For the slots first..last-1 (whole signed registers, count and addresses in 32 bits): a slot whose flag word (a0 + 0xC30 + 4 *
// slot) has bit 0 set is skipped; otherwise the intrusive list headed by the word at a0 + 0x30 + 12 * slot is walked (a link
// points 0x1C into a node, so the node is link - 0x1C and 0 ends the list). Every node whose flag word at +0x3C has neither bit 0
// nor bit 1 gets its virtual function called: the function of the vtable entry at +0x10 (vtable pointer at +8), a0 = node + the
// entry's halfword, f12 = the slot's float (a0 + 0x1030 + 4 * slot) times the first argument. The next node is read after the call.
// The original keeps first/last, the slot pointers and the node in s0..s3 (0x40 byte frame: s0 +0, s1 +8, s2 +0x10, s3 +0x18, ra
// +0x20, f20 +0x28, f21 +0x30).
void Common_UpdateSlotLists_C00084(float scale, gptr<void> base, int64_t first, int64_t last)
{
    ::ga2::GuestFrame frame(0x40u);
    ::ga2::store<uint64_t>(frame.addr(), gpr(16));
    ::ga2::store<uint64_t>(frame.addr() + 8u, gpr(17));
    ::ga2::store<uint64_t>(frame.addr() + 0x10u, gpr(18));
    ::ga2::store<uint64_t>(frame.addr() + 0x18u, gpr(19));
    ::ga2::store<uint64_t>(frame.addr() + 0x20u, gpr(31));
    ::ga2::store<uint32_t>(frame.addr() + 0x28u, fpr(20));
    ::ga2::store<uint32_t>(frame.addr() + 0x30u, fpr(21));
    if (!(first < last))
        return;
    const uint32_t slot = static_cast<uint32_t>(first);
    uint32_t count = static_cast<uint32_t>(last) - slot;
    uint32_t floats = (slot << 2) + base.addr + 0x1030u; // s2
    uint32_t links = slot * 3u * 4u + base.addr + 0x30u;   // s3
    do
    {
        if ((::ga2::load<uint32_t>(floats - 0x400u) & 1u) == 0u)
        {
            const uint32_t link = ::ga2::load<uint32_t>(links);
            uint32_t node = link == 0u ? 0u : link - 0x1Cu;
            const float factor = ::ga2::load<float>(floats);
            while (node != 0u)
            {
                const uint32_t flags = ::ga2::load<uint32_t>(node + 0x3Cu);
                uint32_t next;
                if ((flags & 1u) == 0u && (flags & 2u) == 0u)
                {
                    const uint32_t entry = ::ga2::load<uint32_t>(node + 8u) + 0x10u;
                    const int32_t adjust = static_cast<int32_t>(::ga2::load<int16_t>(entry));
                    const uint32_t function = ::ga2::load<uint32_t>(entry + 4u);
                    ::ga2::call<void(gptr<void>, float)>(function, gptr<void>(node + static_cast<uint32_t>(adjust)), scale * factor);
                }
                next = ::ga2::load<uint32_t>(node + 0x1Cu);
                node = next == 0u ? 0u : next - 0x1Cu;
            }
        }
        --count;
        floats += 4u;
        links += 0xCu;
    } while (count != 0u);
}

GA2_END_DISC_NS
