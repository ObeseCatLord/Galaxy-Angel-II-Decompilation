// t69, common: a wrapped vector interpolation (VU0 macro mode), the file cache initialiser (common/filecache.cpp), a path entry
// name copy, a lookup of a named node and a heap block shrink.
#include "ga2gen.h"

#include <cstdint>
#include <cstring>

#include "ga2/data_addr_wave_t69.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/vu0.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    // lw / lui+addiu: the word of a 64 bit register (sign extended)
    uint64_t word(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x12bc18, mugen-1 0x12c490, mugen-2 0x12c2d8, eigou-1 0x12c5f0, eigou-2 0x12c490; cluster C00757
// descriptive name: VU0 macro mode. d = b - a (xyz); d is reduced with the constant block vf4 (kData_Consts_C00757: x, y, z, w
// copied to the frame, the float t at frame + 0x10, whose y, z and w lanes are the stale words of the dead stack); the result
// a + d * t is reduced the same way and stored to a (four lanes: the w lane is b's). The reduction is r = v - w * (ftoi(
// (v + y) * z + x) as float - x) on the lanes xyz. vf3..vf8 are left as the original leaves them.
void Vu0_LerpWrapped_C00757(gptr<void> a, gptr<const void> b, float t)
{
    namespace vu = ::ga2::vu0;
    ::ga2::GuestFrame frame(0x20u);
    const uint32_t sp = frame.addr();
    uint32_t tBits;
    std::memcpy(&tBits, &t, 4);
    ::ga2::store<uint32_t>(sp + 0x10u, tBits);
    const uint64_t high = ::ga2::load<uint64_t>(kData_Consts_C00757 + 8u);
    const uint64_t low = ::ga2::load<uint64_t>(kData_Consts_C00757);
    ::ga2::store<uint64_t>(sp + 8u, high);
    ::ga2::store<uint64_t>(sp, low);

    const vu::Vec vf5 = vu::lqc2(a.addr);
    vu::Vec vf6 = vu::lqc2(b.addr);
    const vu::Vec vf4 = vu::lqc2(sp);
    const vu::Vec vf3 = vu::lqc2(sp + 0x10u);
    vu::Vec vf7 = vu::reg(7);
    vu::Vec vf8 = vu::reg(8);

    vf6 = vu::sub<vu::XYZ>(vf6, vf6, vf5);
    vf8 = vu::add<vu::XYZ>(vf8, vf6, vu::bc<vu::y>(vf4));
    vf8 = vu::mul<vu::XYZ>(vf8, vf8, vu::bc<vu::z>(vf4));
    vf8 = vu::add<vu::XYZ>(vf8, vf8, vu::bc<vu::x>(vf4));
    vf7 = vu::ftoi<vu::XYZ, 0>(vf7, vf8);
    vf7 = vu::itof<vu::XYZ, 0>(vf7, vf7);
    vf7 = vu::sub<vu::XYZ>(vf7, vf7, vu::bc<vu::x>(vf4));
    vf7 = vu::mul<vu::XYZ>(vf7, vf7, vu::bc<vu::w>(vf4));
    vf6 = vu::sub<vu::XYZ>(vf6, vf6, vf7);
    vf6 = vu::mul<vu::XYZ>(vf6, vf6, vu::bc<vu::x>(vf3));
    vf6 = vu::add<vu::XYZ>(vf6, vf6, vf5);
    vf8 = vu::add<vu::XYZ>(vf8, vf6, vu::bc<vu::y>(vf4));
    vf8 = vu::mul<vu::XYZ>(vf8, vf8, vu::bc<vu::z>(vf4));
    vf8 = vu::add<vu::XYZ>(vf8, vf8, vu::bc<vu::x>(vf4));
    vf7 = vu::ftoi<vu::XYZ, 0>(vf7, vf8);
    vf7 = vu::itof<vu::XYZ, 0>(vf7, vf7);
    vf7 = vu::sub<vu::XYZ>(vf7, vf7, vu::bc<vu::x>(vf4));
    vf7 = vu::mul<vu::XYZ>(vf7, vf7, vu::bc<vu::w>(vf4));
    vf6 = vu::sub<vu::XYZ>(vf6, vf6, vf7);
    vu::sqc2(a.addr, vf6);
    vu::set(3, vf3);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
    vu::set(8, vf8);
}

// orig zettai 0x12a1a0, mugen-1 0x12aa18, mugen-2 0x12a860, eigou-1 0x12ab78, eigou-2 0x12aa18; cluster C00733
// descriptive name (anchor common/filecache.cpp, kData_File_C00733): initialises a file cache object. Zeroes +0x80; the heap
// (a whole register; 0 means the default heap kData_Heap_C00733) goes to +0x74; size bytes are allocated from it through
// C00022 (alignment 0x10, name kData_Name_C00733, line 0x217) and stored at +0x70; C00012 initialises the object as a heap of
// that block (tag kData_Name_C00733); +0x78 / +0x7c form an empty ring through the address self + 0x78.
void Common_InitFileCache_C00733(gptr<void> self, uint64_t size, uint64_t heap)
{
    field<uint32_t>(self, 0x80) = 0u;
    if (heap == 0u)
        heap = word(kData_Heap_C00733);
    field<uint32_t>(self, 0x74) = static_cast<uint32_t>(heap);
    const gptr<void> block = C00022(gptr<void>(static_cast<uint32_t>(heap)), size, 0x10u, gptr<const char>(kData_Name_C00733),
                                    gptr<const char>(kData_File_C00733), 0x217u);
    field<uint32_t>(self, 0x70) = block.addr;
    Common_HeapInit_C00012(self, block.addr, static_cast<uint32_t>(size), kData_Name_C00733);
    const uint32_t ring = self.addr + 0x78u;
    field<uint32_t>(gptr<void>(ring), 0) = ring;
    field<uint32_t>(self, 0x7c) = ring;
}

// orig zettai 0x10b038, mugen-1 0x10b098, mugen-2 0x10b0b8, eigou-1 0x10b098, eigou-2 0x10b098; cluster C00188
// descriptive name: looks the directory path kData_Path_C00188 up through C00180 into a local pair (first entry, count). When
// found, copies the name pointer (+4) of each 0x18 byte entry into a 0x100 byte local buffer with Libc_strncpy (0x100) and
// terminates it at +0xff; the buffer is not used afterwards. The re-checks of the index (not negative, below the count read
// again) are the original's.
void Common_CopyPathEntryNames_C00188()
{
    ::ga2::GuestFrame frame(0x130u);
    const uint32_t local = frame.addr();
    if (Common_FindPathDirectory_C00180(gptr<uint32_t>(local), gptr<const char>(kData_Path_C00188)) == 0u)
        return;
    const int32_t count = field<int32_t>(gptr<void>(local), 4);
    if (!(count > 0))
        return;
    int32_t index = 0;
    uint32_t offset = 0u;
    do
    {
        if (!(index < 0) && index < field<int32_t>(gptr<void>(local), 4))
        {
            const uint32_t entry = offset + field<uint32_t>(gptr<void>(local), 0);
            (void)Libc_strncpy(gptr<char>(local + 0x10u), gptr<const char>(field<uint32_t>(gptr<void>(entry), 4)), 0x100u);
            field<uint8_t>(gptr<void>(local), 0x10f) = 0u;
        }
        index += 1;
        offset += 0x18u;
    } while (index < count);
}

// orig zettai 0x12a4a8, mugen-1 0x12ad20, mugen-2 0x12ab68, eigou-1 0x12ae80, eigou-2 0x12ad20; cluster C00740
// descriptive name: walks the ring of links at +0x78 (a link's node starts 0x88 bytes before it, with its name text at +0) for a
// node whose name equals the text (Libc_strcmp); returns C00746 of the node found (tail call), 0 when there is none.
uint32_t Common_GetNamedNodeState90_C00740(gptr<void> self, gptr<const char> name)
{
    const uint32_t head = self.addr + 0x78u;
    uint32_t link = field<uint32_t>(self, 0x78);
    uint32_t node = 0u;
    if (link != head)
    {
        for (;;)
        {
            node = link - 0x88u;
            if (Libc_strcmp(gptr<const char>(node), name) == 0)
                break;
            link = field<uint32_t>(gptr<void>(link), 0);
            if (link == head)
            {
                node = 0u;
                break;
            }
        }
    }
    if (node != 0u)
        return Common_GetNodeState90(gptr<void>(node));
    return 0u;
}

// orig zettai 0x102498, mugen-1 0x1024f8, mugen-2 0x102520, eigou-1 0x1024f8, eigou-2 0x1024f8; cluster C00027
// descriptive name (heap family C00010 / C00009): shrinks the allocation payload to size bytes. The block starts 0x10 bytes
// before the payload, or, when its word +8 (low 24 bits, a multiple of 16) is not 0, that far before the header word's block.
// The block's size word (+4) is saved, C00010 carves the rest off (size is a whole register); when it returns a block the
// debug word kData_Flag_C00027 (non-zero) makes C00005 fill its payload with 0xdddddddd, C00009 inserts it into the heap's
// size tree, and if the size word changed the heap's word +0x30 drops by the difference.
void Common_HeapShrinkBlock_C00027(gptr<void> heap, gptr<void> payload, uint64_t size)
{
    uint32_t base = payload.addr;
    uint32_t block = base - 0x10u;
    const uint32_t offset = field<uint32_t>(gptr<void>(block), 8) & 0x00FFFFF0u;
    base = base - offset;
    if (offset != 0u)
        block = base - 0x10u;
    const uint32_t savedSize = field<uint32_t>(gptr<void>(block), 4);
    const gptr<void> carved = Common_HeapCarveBlock_C00010(gptr<void>(block), size);
    if (carved.addr == 0u)
        return;
    if (at<uint32_t>(kData_Flag_C00027) != 0u)
        Game_FillMemoryWithCacheSweep(word(carved.addr + 0x10u), 0xFFFFFFFFDDDDDDDDull, word(field<uint32_t>(carved, 0xC)));
    Common_SizeTreeInsert(heap, carved);
    const uint32_t newSize = field<uint32_t>(gptr<void>(block), 4);
    if (savedSize != newSize)
        field<uint32_t>(heap, 0x30) = field<uint32_t>(heap, 0x30) - (savedSize - newSize);
}
GA2_END_DISC_NS
