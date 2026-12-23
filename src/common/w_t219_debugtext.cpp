// t219: the memory card status page of the debug text.
#include "ga2gen.h"

#include "common/w_t219_support.h"
#include "ga2/data_addr_wave_t219.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using w219::sx;

namespace
{
    // One line through C00392. The registers a line's format does not name are whatever the earlier calls left there in the
    // original (only spilled into the callee's frame, never read); they are passed as 0.
    void line219(int32_t x, int32_t y, uint32_t format, uint64_t a3, uint64_t a4 = 0u, uint64_t a5 = 0u)
    {
        Common_DrawFixedTextFormatted_C00392(x, y, gptr<const char>(format), a3, a4, a5, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f,
                                             0.0f, 0.0f, 0.0f, 0.0f);
    }
    uint64_t word219(uint32_t address) { return sx(load<uint32_t>(address)); }
}

// orig zettai 0x001350f8, mugen-1 0x00135b50, mugen-2 0x00135890, eigou-1 0x00135cb0, eigou-2 0x00135c28; cluster C00952
// descriptive name: a dark panel and the card state as text: flags, directory, sizes, one line for each file from index 2,
// the lines of the entry list (0x30 bytes each, up to an empty name) and sixty numbered words in six rows of ten.
void Common_DrawCardStatus_C00952()
{
    ::ga2::GuestFrame frame(0x40u);
    w114::save(frame, 0x8u, w114::kS1);
    w114::save(frame, 0x28u, w114::kS5);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x10u, w114::kS2);
    w114::save(frame, 0x18u, w114::kS3);
    w114::save(frame, 0x20u, w114::kS4);
    w114::save(frame, 0x30u, w114::kRa);
    Axl_SetRecordBytes_2cf4e0(0u, 0u, 0u, 0x40u);
    Axl_SetRecordCentered4_2cf4e0(0u, 0x50u, 0x280u, 0x1e0u, 0u);
    (void)Axl_CopyFloatBlock3ToPacket();
    {
        const uint64_t second = word219(kData_Word_McRootEntries_t219);
        line219(0x20, 0x50, kData_FmtFlags_t219, word219(kData_Word_McFlags_t219), second);
    }
    {
        const uint64_t second = word219(kData_Word_McDirFree_t219);
        line219(0x20, 0x64, kData_FmtDir_t219, sx(kData_Str_McDirName_t219), second);
    }
    line219(0x20, 0x78, kData_FmtSysRead_t219, word219(kData_Word_McSysRead_t219));
    {
        const uint64_t type = word219(kData_Word_McType_t219);
        const uint64_t free = word219(kData_Word_McFree_t219);
        const uint64_t format = word219(kData_Word_McFormat_t219);
        line219(0x20, 0x8c, kData_FmtType_t219, type, free, format);
    }
    {
        const uint32_t state = load<uint32_t>(kData_Word_McState_t219);
        const uint64_t slot = word219(kData_Word_McSlot_t219);
        const uint64_t name = word219(kData_Table_McStateNames_t219 + state * 4u);
        line219(0x20, 0xa0, kData_FmtState_t219, slot, sx(state), name);
    }
    int32_t file = 2;
    if (file < load<int32_t>(kData_Word_McFileCount_t219))
    {
        int32_t y = 0xc0;
        uint32_t text = kData_Table_McFiles_t219 + 0x80u;
        uint32_t size = kData_Table_McFiles_t219 + 0x70u;
        do
        {
            const uint64_t bytes = word219(size);
            size += 0x40u;
            const int32_t row = y;
            y += 0x10;
            const uint32_t name = text;
            text += 0x40u;
            line219(0x20, row, kData_FmtFile_t219, sx(name), bytes);
            ++file;
        } while (file < load<int32_t>(kData_Word_McFileCount_t219));
    }
    const uint32_t list = kData_Ptr_McEntries_t219;
    if (load<int8_t>(load<uint32_t>(list)) != 0)
    {
        uint32_t end = 0u;
        uint32_t offset = 0u;
        int32_t y = 0x64;
        uint32_t entries = load<uint32_t>(list);
        for (;;)
        {
            const uint32_t entry = entries + offset;
            offset += 0x30u;
            const uint64_t size = word219(entry + 0x24u);
            end += 0x30u;
            const uint64_t attribute = word219(entry + 0x28u);
            const int32_t row = y;
            y += 0x10;
            line219(0x140, row, kData_FmtEntry_t219, sx(entry), size, attribute);
            if (load<int8_t>(end + load<uint32_t>(list)) == 0)
                break;
            entries = load<uint32_t>(list);
        }
    }
    uint32_t words = kData_Table_McWords_t219;
    int32_t index = 0;
    do
    {
        const uint64_t value = word219(words);
        const int32_t current = index;
        ++index;
        words += 4u;
        const int32_t column = current % 10;
        const int32_t row = current / 10;
        line219(column * 56 + 0x20, row * 16 + 0x168, kData_FmtWord_t219, sx(static_cast<uint32_t>(current)), value);
    } while (index < 0x3c);
}

GA2_END_DISC_NS
