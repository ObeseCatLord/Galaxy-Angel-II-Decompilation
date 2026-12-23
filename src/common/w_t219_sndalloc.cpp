// t219: the allocator of sound memory blocks.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

namespace
{
    void say219(uint32_t format, uint64_t value = 0u)
    {
        (void)Libc_PrintBufferedDiagnostic_C05848(gptr<const char>(format), value, 0u, 0u, 0u, 0u, 0u, 0u);
    }

    // The two diagnostics of a failure, the unlock, and the failure's code.
    // `a1` is what the listing leaves there for the first message, where it knows it (the list pointer's address,
    // zettai 211000 addiu a1); the messages do not name it.
    int32_t fail219(uint32_t first, uint32_t second, int32_t code, uint64_t a1 = 0u)
    {
        say219(first, a1);
        say219(second);
        (void)C04409();
        return code;
    }
}

// orig zettai 0x00210f60, mugen-1 0x0022a790, mugen-2 0x00212a10, eigou-1 0x00237490, eigou-2 0x0022b800; cluster C04289
// descriptive name: takes a block of the size of bank kind `kind` (0 .. 9) from the list of used sound memory blocks
// (0x14 bytes each: address, size, next). The address space is searched in up to 16 windows of 0x20000 below
// 0x200000 for the widest gap before a block at or above the window's end, or the first gap that fits exactly; the new
// block is taken from the free list and linked behind the gap's block. Returns its address, -1 for a bad kind, no
// allocator or no free block, -2 when no gap is found. Frame 0x50.
int32_t Common_AllocSoundBlock_C04289(int64_t kind)
{
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kS1);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x30u, 22);
    w114::save(frame, 0x38u, 23);
    w114::save(frame, 0x40u, 30);
    w114::save(frame, 0x48u, w114::kRa);
    (void)C04410();
    uint32_t size = 0xffffffffu;
    if (kind < 10)
    {
        size = load<uint32_t>(kData_Table_SndBankSizes_t219 + static_cast<uint32_t>(kind) * 4u);
    }
    else
    {
        say219(kData_Str_SndBankRange_t219);
        say219(kData_Str_SndBankNumber_t219, static_cast<uint64_t>(kind));
    }
    if (size == 0xffffffffu)
        return fail219(kData_Str_SndAllocFail_t219, kData_Str_SndAllocKind_t219, -1);
    const uint32_t blocks = kData_Ptr_SndBlocks_t219;
    if (load<uint32_t>(blocks) == 0u)
        return fail219(kData_Str_SndAllocFail_t219, kData_Str_SndAllocNoInit_t219, -1, w219::sx(blocks));
    const uint32_t used = kData_Half_SndBlockCount_t219;
    if (load<uint16_t>(used) == load<uint32_t>(kData_Word_SndBlockLimit_t219))
        return fail219(kData_Str_SndAllocFull_t219, kData_Str_SndAllocFullTwo_t219, -1, w219::sx(blocks));

    uint32_t gap = 0u;     // s1: the last gap looked at
    uint32_t address = 0u; // s2
    uint32_t before = 0u;  // s3
    uint32_t widest = 0u;  // t8
    uint32_t top = 0x200000u;
    const int32_t first = static_cast<int32_t>(static_cast<uint32_t>(load<uint16_t>(used)) + 1u);
    for (int32_t window = 0; window < 0x10; ++window, top -= 0x20000u)
    {
        uint32_t block = load<uint32_t>(blocks);
        if (first != 0)
        {
            const int32_t limit = static_cast<int32_t>(static_cast<uint32_t>(load<uint16_t>(used)) + 1u);
            const int32_t lowest = static_cast<int32_t>(top - size);
            const int32_t last = static_cast<int32_t>(top - 1u);
            int32_t seen = 0;
            do
            {
                const uint32_t link = load<uint32_t>(block + 8u);
                const uint32_t length = load<uint32_t>(block + 4u);
                const uint32_t next = load<uint32_t>(blocks) + link * 20u;
                const uint32_t end = load<uint32_t>(block) + length;
                const uint32_t start = load<uint32_t>(next);
                gap = start - end;
                if (last < static_cast<int32_t>(start) && !(lowest < static_cast<int32_t>(end)))
                {
                    if (gap == size)
                    {
                        before = block;
                        address = static_cast<uint32_t>(lowest);
                        break;
                    }
                    if (widest < gap)
                    {
                        widest = gap;
                        address = static_cast<uint32_t>(lowest);
                        before = block;
                    }
                }
                ++seen;
                block = next;
            } while (seen < limit);
        }
        if (gap == size)
            break;
    }
    if (address == 0u)
        return fail219(kData_Str_SndAllocNoRoom_t219, kData_Str_SndAllocNoRoomTwo_t219, -2);

    const uint32_t base = load<uint32_t>(blocks);
    const uint32_t freeWord = kData_Word_SndBlockFree_t219;
    const uint32_t index = load<uint32_t>(freeWord);
    const uint32_t count = static_cast<uint32_t>(load<uint16_t>(used)) + 1u;
    const uint32_t entry = base + index * 20u;
    store<uint32_t>(freeWord, load<uint32_t>(entry + 8u));
    store<uint32_t>(entry + 4u, size);
    store<uint32_t>(entry, address);
    store<uint32_t>(entry + 8u, load<uint32_t>(before + 8u));
    store<uint32_t>(before + 8u, index);
    store<uint16_t>(used, static_cast<uint16_t>(count));
    (void)C04409();
    return static_cast<int32_t>(address);
}

GA2_END_DISC_NS
