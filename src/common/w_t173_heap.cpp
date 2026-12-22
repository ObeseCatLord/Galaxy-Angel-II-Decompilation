// t173: a resizable texture heap of an object and the shared "font_tex" texture.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t173.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

GA2_BEGIN_DISC_NS
using ::ga2::at;
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t word173(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
}

// orig zettai 0x00112ef0, mugen-1 0x00112f80, mugen-2 0x00112f70, eigou-1 0x00112f80, eigou-2 0x00112f80; cluster C00298
// Gives the object's texture heap `size` bytes (the whole register is compared). Nothing (1) when the size is the stored
// one; 0 when AxlTexMgrSetTextureAllocator(null) refuses. Else the old block is freed, and for size 0 the stored size is
// cleared (1). Else a block of `size` bytes (alignment 0x40) is taken from the default heap, size and block are stored, a
// heap is set up over it at the object's embedded descriptor, and that heap with C00025 / C00026 is installed as the
// texture allocator; returns whether that succeeded. The members are at +0xac/+0xb0/+0x3c on mugen-1 and eigou and at
// +0xa8/+0xac/+0x38 on zettai and mugen-2. Descriptive name. Frame 0x30: the allocator description at +0.
int32_t Common_ResizeTextureHeap_C00298(gptr<void> self, uint64_t size)
{
#if GA2_FAMILY_IS(A)
    constexpr uint32_t kBlock = 0xa8u, kSize = 0xacu, kHeap = 0x38u, kFreeLine = 0x2d5u, kAllocLine = 0x2e4u;
#else
    constexpr uint32_t kBlock = 0xacu, kSize = 0xb0u, kHeap = 0x3cu, kFreeLine = 0x2e0u, kAllocLine = 0x2efu;
#endif
    ::ga2::GuestFrame frame(0x30u);
    if (word173(field<uint32_t>(self, kSize)) == size)
        return 1;
    if (AxlTexMgrSetTextureAllocator(gptr<void>(0u)) == 0u)
        return 0;
    const gptr<void> heap(kData_Heap_t173);
    const uint32_t old = field<uint32_t>(self, kBlock);
    if (old != 0u)
    {
        (void)C00024(heap, gptr<void>(old), word173(kData_Str_HeapFile_t173), kFreeLine);
        field<uint32_t>(self, kBlock) = 0u;
    }
    if (size == 0u)
    {
        field<uint32_t>(self, kSize) = 0u;
        return 1;
    }
    const gptr<void> block = C00022(heap, size, 0x40u, gptr<const char>(kData_Str_HeapName_t173),
                                    gptr<const char>(kData_Str_HeapFile_t173), kAllocLine);
    const uint32_t embedded = self.addr + kHeap;
    field<uint32_t>(self, kSize) = static_cast<uint32_t>(size);
    field<uint32_t>(self, kBlock) = block.addr;
    Common_HeapInit_C00012(gptr<void>(embedded), block.addr, static_cast<uint32_t>(size), kData_Str_HeapTag_t173);
    const gptr<void> description = frame.ptr<void>();
    field<uint32_t>(description, 0x0) = embedded;
    field<uint32_t>(description, 0x4) = kAddr_C00025;
    field<uint32_t>(description, 0x8) = kAddr_C00026;
    return AxlTexMgrSetTextureAllocator(description) != 0u ? 1 : 0;
}

// orig zettai 0x00110b48, mugen-1 0x00110bb0, mugen-2 0x00110bc8, eigou-1 0x00110bb0, eigou-2 0x00110bb0; cluster C00275
// Counts a reference of the shared 24x24 4 bit texture "font_tex"; the first one reserves texture blocks for the image and
// its 8x2 colour table, creates the entry, fills the 16 colour words (word 0 zero, word i = i << 27 | 0xffffff) and tail
// calls the table's upload, whose result is returned. A later reference returns the address of the count (what is left in
// v0). Descriptive name.
int32_t Common_RefFontTexture_C00275()
{
    int32_t &references = at<int32_t>(kData_Word_FontRefs_t173);
    const int32_t count = static_cast<int32_t>(static_cast<uint32_t>(references) + 1u);
    references = count;
    if (count != 1)
        return static_cast<int32_t>(kData_Word_FontRefs_t173);
    const uint32_t image = Axl_TexSizeCount(0x14u, 0x18u, 0x18u);
    const uint32_t table = Axl_TexSizeCount(0u, 8u, 2u);
    const int64_t blocks = static_cast<int32_t>((image + table + 0x1fu) >> 5);
    const int32_t block = Axl_ReserveBlockRange(blocks);
    at<int32_t>(kData_Word_FontBlock_t173) = block;
    const gptr<void> entry = Axl_CreateTextureEntry(gptr<const char>(kData_Str_FontTex_t173), 0x14u, 0x18u, 0x18u,
                                                    static_cast<uint32_t>(block), 2u,
                                                    word173(static_cast<uint32_t>(block) + image));
    at<uint32_t>(kData_Word_FontTexture_t173) = entry.addr;
    for (int32_t i = 0; i < 16; ++i)
        at<uint32_t>(kData_Tbl_FontClut_t173 + 4u * static_cast<uint32_t>(i)) =
            i == 0 ? 0u : (static_cast<uint32_t>(i) << 27) | 0x00ffffffu;
    const uint32_t base = at<uint32_t>(kData_Word_FontBlock_t173);
    return AxlTexMgrAddUploadImagePacket(base + image, 1u, 0u, 0u, 0u, 8u, 2u, kData_Tbl_FontClut_t173);
}
GA2_END_DISC_NS
