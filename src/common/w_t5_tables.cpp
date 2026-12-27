// Table and image helpers of the common library (wave t5): clearing and searching the program's small tables, the CRC-32
// routine with its lazily built table, the image relocation and the 360-unit angle unwrapping. Names are descriptive.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t2.h"
#include "ga2/data_addr_wave_t5.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;
}

// orig zettai 0x001381e0, mugen-1 0x00138d58, mugen-2 0x00138a08, eigou-1 0x00138eb8, eigou-2 0x00139a70; cluster C00965
// Clears two adjacent words of the program's data (the first of them a table's count) and returns 1.
uint32_t Common_ClearTwoWords()
{
    at<uint32_t>(kData_Word_2bca84) = 0;
    at<uint32_t>(kData_Word_2bca88) = 0;
    return 1;
}

// orig zettai 0x001381f8, mugen-1 0x00138d70, mugen-2 0x00138a20, eigou-1 0x00138ed0, eigou-2 0x00139a88; cluster C00966
// Searches the table of 0x40-byte entries (the word at +0, a name at +0x10; the count in a program word) for the name
// with the C library's strcmp: the entry's word at +0 for the first match, -1 for none (or a count of 0 or less).
int32_t Common_FindWordByName(gptr<const char> name)
{
    if (static_cast<int32_t>(at<uint32_t>(kData_NamedTableCount_2bcaa4)) <= 0)
        return -1;
    int32_t i = 0;
    for (;;)
    {
        const uint32_t entry = kData_NamedTableEntries_7ea410 + static_cast<uint32_t>(i) * 0x40u;
        if (Libc_strcmp(gptr<const char>(entry + 0x10u), name) == 0)
            return at<int32_t>(entry);
        ++i;
        if (!(i < static_cast<int32_t>(at<uint32_t>(kData_NamedTableCount_2bcaa4))))
            return -1;
    }
}

// orig zettai 0x001386f0, mugen-1 0x00139268, mugen-2 0x00138f18, eigou-1 0x001393c8, eigou-2 0x00139f80; cluster C00974
// CRC-32 (reflected, polynomial 0xedb88320, start 0xffffffff, result complemented) of `length` bytes. The 256-word table
// is built on the first call (a program word is the flag); a length of 0 or less gives 0.
uint32_t Common_Crc32(gptr<const void> data, int32_t length)
{
    if (at<uint32_t>(kData_CrcTableReady_2bcea4) == 0)
    {
        for (uint32_t i = 0; i < 0x100u; ++i)
        {
            uint32_t v = i;
            for (int32_t bit = 7; bit >= 0; --bit)
                v = (v & 1u) != 0 ? (v >> 1) ^ 0xedb88320u : v >> 1;
            at<uint32_t>(kData_CrcTable_7eaf70 + i * 4u) = v;
        }
        at<uint32_t>(kData_CrcTableReady_2bcea4) = 1;
    }
    uint32_t crc = 0xffffffffu;
    for (int32_t k = 0; k < length; ++k)
    {
        const uint32_t b = field<uint8_t>(data, static_cast<uint32_t>(k));
        crc = at<uint32_t>(kData_CrcTable_7eaf70 + (((crc ^ b) & 0xffu) << 2)) ^ (crc >> 8);
    }
    return ~crc;
}

// orig zettai 0x0010d970, mugen-1 0x0010d9d8, mugen-2 0x0010d9f0, eigou-1 0x0010d9d8, eigou-2 0x0010d9d8; cluster C00220
// Relocates a loaded image whose first word is 0x53545346: its count (+4) of 16-byte table entries starting at the
// offset in +8 each get the image address plus the offset in +0xc added to their first word. Fills out = {image, count,
// table address} and returns 1; any other first word returns 0 and leaves out alone.
uint32_t Common_RelocateImageTable(gptr<void> out, gptr<void> image)
{
    if (field<uint32_t>(image, 0) != 0x53545346u)
        return 0;
    const uint32_t tableOffset = field<uint32_t>(image, 8);
    const uint32_t base = field<uint32_t>(image, 0xc);
    const uint32_t count = field<uint32_t>(image, 4);
    const uint32_t table = image.addr + tableOffset;
    const uint32_t delta = image.addr + base;
    if (count != 0)
    {
        uint32_t entry = table;
        uint32_t i = 0;
        do
        {
            field<uint32_t>(gptr<void>(entry), 0) += delta;
            ++i;
            entry += 0x10u;
        } while (i < count);
    }
    field<uint32_t>(out, 8) = table;
    field<uint32_t>(out, 0) = image.addr;
    field<uint32_t>(out, 4) = count;
    return 1;
}

// orig zettai 0x00133528, mugen-1 0x00133f80, mugen-2 0x00133be8, eigou-1 0x001340e0, eigou-2 0x00133f80; cluster C00934
// Unwraps five angles of a 360-unit circle: every input must be below 0x168 (unsigned), and each must not fall more than
// one turn behind the previous unwrapped value (an input below the previous one has 0x168 added). Writes 16 words:
// out[0..4] = unwrapped - 0x168, out[5..9] = unwrapped, out[10..14] = unwrapped + 0x168, out[15] = first + 0x2d0.
// Returns 1, or 0 (nothing written) on a rejected input.
uint32_t Common_UnwrapAngles5(gptr<int32_t> out, gptr<const int32_t> in)
{
    // These five scratch words can be read later in a reused frame.
    ::ga2::GuestFrame frame(0x20u);
    const auto t=frame.ptr<int32_t>(0u);
    for (uint32_t k = 0; k < 5; ++k)
    {
        if (field<uint32_t>(in, k * 4u) >= 0x168u)
            return 0;
    }
    field<int32_t>(t,4u*(0)) = field<int32_t>(in, 0);
    for (uint32_t k = 1; k < 5; ++k)
    {
        const int32_t cur = field<int32_t>(in, k * 4u);
        const int32_t prev = field<int32_t>(t,4u*(k - 1));
        const int32_t plus = cur + 0x168;
        field<int32_t>(t,4u*(k)) = cur;
        if (cur < prev)
        {
            field<int32_t>(t,4u*(k)) = plus;
            if (plus < prev)
                return 0;
        }
    }
    for (uint32_t k = 0; k < 5; ++k)
    {
        field<int32_t>(out, k * 4u) = field<int32_t>(t,4u*(k)) - 0x168;
        field<int32_t>(out, 0x28u + k * 4u) = field<int32_t>(t,4u*(k)) + 0x168;
        field<int32_t>(out, 0x14u + k * 4u) = field<int32_t>(t,4u*(k));
    }
    field<int32_t>(out, 0x3c) = field<int32_t>(t,4u*(0)) + 0x2d0;
    return 1;
}

// orig zettai 0x00123650, mugen-1 0x00123868, mugen-2 0x001236d0, eigou-1 0x00123868, eigou-2 0x00123868; cluster C00628
// Resets the state of the slot `index` of the program's controller tables: -1 in four word tables (the first of them the
// word buffer of CDeviceController::vfn_4) and zeros in three tables of 12-byte rows (three words per slot).
void Common_ResetControllerSlot(int32_t index)
{
    const uint32_t w = static_cast<uint32_t>(index) << 2;
    const uint32_t r = static_cast<uint32_t>(index) * 12u;
    at<int32_t>(kData_CtlResetWords_7e9380 + w) = -1;
    at<uint32_t>(kData_CtlResetTripleA_7e9388 + r + 8u) = 0;
    at<uint32_t>(kData_CtlResetTripleB_7e93a0 + r + 8u) = 0;
    at<uint32_t>(kData_CtlResetTripleC_7e93b8 + r + 8u) = 0;
    at<uint32_t>(kData_CtlResetTripleA_7e9388 + r + 4u) = 0;
    at<uint32_t>(kData_CtlResetTripleB_7e93a0 + r + 4u) = 0;
    at<uint32_t>(kData_CtlResetTripleC_7e93b8 + r + 4u) = 0;
    at<uint32_t>(kData_CtlResetTripleA_7e9388 + r) = 0;
    at<uint32_t>(kData_CtlResetTripleB_7e93a0 + r) = 0;
    at<uint32_t>(kData_CtlResetTripleC_7e93b8 + r) = 0;
    at<int32_t>(kData_DeviceControllerWordBuffer + w) = -1;
    at<int32_t>(kData_CtlResetWords_7e9360 + w) = -1;
    at<int32_t>(kData_CtlResetWords_7e9370 + w) = -1;
}
GA2_END_DISC_NS
