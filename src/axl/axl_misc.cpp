// Small Axl library functions (N1): accessors of the library's objects and helpers that touch no global state.
// Objects are named by what the code does with them; the offset is the member's name (nothing else is known).
#include "ga2gen.h"

#include "ga2/data_addr_n1.h"
#include "ga2/field.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::field;
}

// orig zettai 0x0022ef90, mugen-1 0x002489e8, mugen-2 0x00230a40, eigou-1 0x002556e8, eigou-2 0x00249a58; cluster 4715
// The unsigned halfword at +0x54.
uint32_t Axl_GetU16_54(gptr<void> self)
{
    return field<uint16_t>(self, 0x54);
}

// orig zettai 0x0022ef98, mugen-1 0x002489f0, mugen-2 0x00230a48, eigou-1 0x002556f0, eigou-2 0x00249a60; cluster 4716
// The unsigned halfword at +0x56.
uint32_t Axl_GetU16_56(gptr<void> self)
{
    return field<uint16_t>(self, 0x56);
}

// orig zettai 0x0023a270, mugen-1 0x00253cf0, mugen-2 0x0023bd20, eigou-1 0x002609f0, eigou-2 0x00254d60; cluster 4870
// The word at +0x58.
uint32_t Axl_GetWord_58(gptr<void> self)
{
    return field<uint32_t>(self, 0x58);
}

// orig zettai 0x0022efb8, mugen-1 0x00248a10, mugen-2 0x00230a68, eigou-1 0x00255710, eigou-2 0x00249a80; cluster 4717
// The byte at +0x58.
uint32_t Axl_GetByte_58(gptr<void> self)
{
    return field<uint8_t>(self, 0x58);
}

// orig zettai 0x0022ef88, mugen-1 0x002489e0, mugen-2 0x00230a38, eigou-1 0x002556e0, eigou-2 0x00249a50; cluster 4714
// The address of the member at +0x34.
gptr<void> Axl_AddrOf_34(gptr<void> self)
{
    return gptr<void>(self.addr + 0x34u);
}

// orig zettai 0x0023c5d8, mugen-1 0x00256058, mugen-2 0x0023e088, eigou-1 0x00262d58, eigou-2 0x002570c8; cluster 4892
// Stores a word at +0.
void Axl_SetWord_0(gptr<void> self, uint32_t value)
{
    field<uint32_t>(self, 0) = value;
}

// orig zettai 0x0023c5e0, mugen-1 0x00256060, mugen-2 0x0023e090, eigou-1 0x00262d60, eigou-2 0x002570d0; cluster 4893
// Stores a float at +4.
void Axl_SetFloat_4(gptr<void> self, float value)
{
    field<float>(self, 4) = value;
}

// orig zettai 0x0022ebc0, mugen-1 0x00248618, mugen-2 0x00230670, eigou-1 0x00255318, eigou-2 0x00249688; cluster 4709
// Increments the word at +0x18 (a reference count).
void Axl_AddRef(gptr<void> self)
{
    field<int32_t>(self, 0x18) = field<int32_t>(self, 0x18) + 1;
}

// orig zettai 0x002287d0, mugen-1 0x00242228, mugen-2 0x0022a280, eigou-1 0x0024ef28, eigou-2 0x00243298; cluster 4652
// The address of a member of the state block (kData_AxlBss - 0x2460).
gptr<void> Axl_GetStateMember()
{
    return gptr<void>(kData_AxlBss - 0x2460u);
}

// orig zettai 0x0022efc0, mugen-1 0x00248a18, mugen-2 0x00230a70, eigou-1 0x00255718, eigou-2 0x00249a88; cluster 4718
// From a 64-bit descriptor word: *a = 1 << bits 26..29 and *b = 1 << bits 30..33 (texture width and height as powers of two).
void Axl_GetSizesFromWord(gptr<uint64_t> desc, gptr<int32_t> a, gptr<int32_t> b)
{
    const uint64_t d = *desc;
    const int32_t sa = static_cast<int32_t>((d >> 26) & 0xf);
    const int32_t sb = static_cast<int32_t>((d >> 30) & 0xf);
    *a = 1 << sa;
    *b = 1 << sb;
}

// orig zettai 0x0022f1f0, mugen-1 0x00248c48, mugen-2 0x00230ca0, eigou-1 0x00255948, eigou-2 0x00249cb8; cluster 4720
// Stores a doubleword at +0x10.
void Axl_SetU64_10(gptr<void> self, uint64_t value)
{
    field<uint64_t>(self, 0x10) = value;
}

// orig zettai 0x0022f200, mugen-1 0x00248c58, mugen-2 0x00230cb0, eigou-1 0x00255958, eigou-2 0x00249cc8; cluster 4721
// The low 14 bits of the doubleword at *p.
uint32_t Axl_GetLow14(gptr<uint64_t> p)
{
    return static_cast<uint32_t>(*p) & 0x3fffu;
}

// orig zettai 0x0022e928, mugen-1 0x00248380, mugen-2 0x002303d8, eigou-1 0x00255080, eigou-2 0x002493f0; cluster 4703
// The size in bytes of a width x height image in pixel format fmt (0: 4 bytes a pixel, 1: 3, 2: 2, 3: 1, 4: half a byte
// (rounded up per row); any other format 0).
int32_t Axl_ImageBytes(uint32_t fmt, int32_t width, int32_t height)
{
    switch (fmt & 7u)
    {
    case 0: return width * height * 4;
    case 1: return width * height * 3;
    case 2: return width * height * 2;
    case 3: return width * height;
    case 4: return static_cast<int32_t>(((static_cast<uint32_t>(width + 1) >> 1) * static_cast<uint32_t>(height)) & 0x7fffffffu);
    default: return 0;
    }
}

// orig zettai 0x0023a950, mugen-1 0x002543d0, mugen-2 0x0023c400, eigou-1 0x002610d0, eigou-2 0x00255440; cluster 4879
// Appends the node's link (at +0x10 of the node) to the circular list whose head is at +0x50 of the list object
// (+0x54 is the last link, +0x58 the count).
void Axl_ListAppend(gptr<void> list, gptr<void> node)
{
    const uint32_t last = field<uint32_t>(list, 0x54);
    field<uint32_t>(node, 0x10) = list.addr + 0x50u;
    field<uint32_t>(node, 0x14) = last;
    const uint32_t link = node.addr + 0x10u;
    field<uint32_t>(gptr<void>(field<uint32_t>(list, 0x54)), 0) = link;
    field<uint32_t>(list, 0x54) = link;
    field<int32_t>(list, 0x58) = field<int32_t>(list, 0x58) + 1;
}

// orig zettai 0x0023aad0, mugen-1 0x00254550, mugen-2 0x0023c580, eigou-1 0x00261250, eigou-2 0x002555c0; cluster 4881
// Walks a chain of tagged blocks (tag word, size word, 8 bytes more, then size bytes of data) from p to the first one
// with this tag; 0 at the end tag ("END ").
gptr<void> Axl_FindChunk(gptr<void> p, uint32_t tag)
{
    for (;;)
    {
        const uint32_t t = field<uint32_t>(p, 0);
        if (t == tag)
            return p;
        if (t == 0x20444e45u)
            return gptr<void>(0u);
        p = gptr<void>(p.addr + field<uint32_t>(p, 4) + 0x10u);
    }
}
GA2_END_DISC_NS
