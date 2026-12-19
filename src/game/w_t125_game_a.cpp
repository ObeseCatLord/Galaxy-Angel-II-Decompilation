// t125, game area part A: the active entry collector C03491 (two vtable calls per child, then a 16 byte record copy) and the
// zettai / mugen-2 form C07224 of the event mode bit forwarding (C03769 is the mugen-1, eigou-1 and eigou-2 form).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t118.h"
#include "../common/w_t115_vcall.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // ldl/ldr and sdl/sdr pairs: an unaligned 8 byte load / store (little endian).
    uint64_t load64(uint32_t address)
    {
        uint64_t value;
        std::memcpy(&value, &at<uint8_t>(address), 8);
        return value;
    }
    void store64(uint32_t address, uint64_t value)
    {
        std::memcpy(&at<uint8_t>(address), &value, 8);
    }

    // Lazy creation shared with C03816 / C03817 / C03769: the RA handle table object (0x144c bytes from C00059, set up by C00077,
    // stored in the word kData_Word_2b64c0_t118) and the event mode object (0xf8 bytes on zettai and mugen-2, C00059 then
    // the constructor C03716, stored in kData_Word_2d4814_t118), then the node the table gives for word 1 of the event mode
    // object (C03724 with index 1, HandleTable_GetValue).
    uint32_t eventModeNode()
    {
        uint32_t table = at<uint32_t>(kData_Word_2b64c0_t118);
        if (table == 0u)
        {
            const gptr<void> block = C00059(0x144cu);
            Common_InitRaHandleTables_C00077(block);
            table = block.addr;
            at<uint32_t>(kData_Word_2b64c0_t118) = table;
        }
        uint32_t eventMode = at<uint32_t>(kData_Word_2d4814_t118);
        if (eventMode == 0u)
        {
            const gptr<void> block = C00059(0xf8u);
            AdvMode_CEventMode_CEventMode(block);
            eventMode = block.addr;
            at<uint32_t>(kData_Word_2d4814_t118) = eventMode;
        }
        const uint32_t handle = Game_GetTableWord14(gptr<void>(eventMode), 1u);
        return HandleTable_GetValue(gptr<void>(table), handle);
    }
}

// orig zettai 0x001d9b18, mugen-1 0x001f21b8, mugen-2 0x001db5c0, eigou-1 0x001fc4f0, eigou-2 0x001f2d98; cluster C03491
// Descriptive name. Walks the 16 child pointers at +0x4c (null ones skipped) together with the 16 byte records at +0x8c: a child
// is kept when its vtable (word at +0x18) slot 0x10 and then slot 0x28 (adjusted this at +0, function at +4; the child is also
// passed in a1) both return a non-zero whole v0 (the child pointer is read again for the second call). The record of every kept
// child is copied (unaligned 8 byte loads, then the stores) to out + 4 + 16 * kept; the count of kept children is stored at out.
// Frame 0x40: s0..s5 at 0..0x28, ra at 0x30.
void Game_CollectActiveChildRecords_C03491(gptr<void> self, gptr<void> out)
{
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 21u);
    t115::spill(frame, 0x30u, 31u);
    uint32_t childAddress = self.addr + 0x4cu; // s0
    uint32_t destination = out.addr + 4u;      // s1
    uint32_t record = self.addr + 0x8cu;       // s2
    uint32_t count = 0u;                       // s4
    for (int32_t remaining = 0xf; remaining >= 0; --remaining)
    {
        const uint32_t child = at<uint32_t>(childAddress);
        if (child != 0u)
        {
            const t115::Slot first = t115::slotIn(child, at<uint32_t>(child + 0x18u) + 0x10u);
            if (::ga2::call<uint64_t(gptr<void>, int32_t)>(first.function, gptr<void>(first.self), static_cast<int32_t>(child)) != 0u)
            {
                const uint32_t again = at<uint32_t>(childAddress);
                const t115::Slot second = t115::slotIn(again, at<uint32_t>(again + 0x18u) + 0x28u);
                if (::ga2::call<uint64_t(gptr<void>, int32_t)>(second.function, gptr<void>(second.self), static_cast<int32_t>(again)) != 0u)
                {
                    const uint64_t low = load64(record);
                    const uint64_t high = load64(record + 8u);
                    store64(destination, low);
                    store64(destination + 8u, high);
                    ++count;
                    destination += 0x10u;
                }
            }
        }
        record += 0x10u;
        childAddress += 4u;
    }
    field<uint32_t>(out, 0u) = count;
}

// orig zettai 0x001ed900, mugen-2 0x001ef3b8; cluster C07224 (no code on mugen-1, eigou-1 and eigou-2)
// Descriptive name. a3 (a0..a2 are not read) selects the mode: its low word minus 2 below 2 (mode 2 or 3) else the result is 4 and
// nothing else happens. t0 points at three words: the key (negative values kept, others masked to 16 bits), the kind word (on =
// non-zero) and a flag. `fast` is 0 for a whole-register a3 below 3, else 1 when the flag word is not zero. Then the lazy creation
// of the RA handle table and event mode objects (as C03817) and Game_ForwardBit1ToEntryByKey_C03475(node of event mode word 1,
// key, on, fast). Returns 0. Frame 0x40 with s0..s5 and ra.
int32_t Game_ForwardEventModeBit1_C07224(uint64_t unk_a0, uint64_t unk_a1, uint64_t unk_a2, uint64_t mode, gptr<void> data)
{
    (void)unk_a0;
    (void)unk_a1;
    (void)unk_a2;
    ::ga2::GuestFrame frame(0x40u);
    t115::spill(frame, 0x00u, 16u);
    t115::spill(frame, 0x08u, 17u);
    t115::spill(frame, 0x10u, 18u);
    t115::spill(frame, 0x18u, 19u);
    t115::spill(frame, 0x20u, 20u);
    t115::spill(frame, 0x28u, 21u);
    t115::spill(frame, 0x30u, 31u);
    if (t115::word(static_cast<uint32_t>(mode) - 2u) >= 2u) // addiu -2, sltiu 2 on the sign-extended word
        return 4;
    uint64_t key = t115::word(field<uint32_t>(data, 0u)); // s2
    const uint32_t kind = field<uint32_t>(data, 4u);      // s4
    int64_t fast = 0;                                     // s5
    if (key < 0x8000000000000000ull)                      // slti v0, s2, 0 / movz
        key &= 0xffffull;
    if (!(static_cast<int64_t>(mode) < 3)) // slti a3, a3, 3 on the whole register
        fast = field<uint32_t>(data, 8u) != 0u ? 1 : 0;
    const uint32_t node = eventModeNode();
    Game_ForwardBit1ToEntryByKey_C03475(gptr<void>(node), static_cast<int64_t>(key), kind != 0u ? 1 : 0, fast);
    return 0;
}
GA2_END_DISC_NS
