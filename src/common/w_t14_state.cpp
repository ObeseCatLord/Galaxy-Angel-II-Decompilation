// Initialisers of the common library's program state (wave t14): the 0x200-byte import buffer that is copied into a
// static block and checksummed (C00947), the reset of the state words around the same block (C00948) and a path setter
// (C04503). Names are descriptive; members are named by offset only.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t14.h"
#include "ga2/field.h"

#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // An 8-byte load or store at any alignment (ldl/ldr, sdl/sdr or ld/sd in the original: the same eight bytes).
    uint64_t load64(uint32_t address)
    {
        uint64_t v;
        std::memcpy(&v, gptr<void>(address).get(), 8);
        return v;
    }
    void store64(uint32_t address, uint64_t v)
    {
        std::memcpy(gptr<void>(address).get(), &v, 8);
    }
    // An unaligned 32-bit store (swl/swr).
    void store32u(uint32_t address, uint32_t v)
    {
        std::memcpy(gptr<void>(address).get(), &v, 4);
    }
}

// orig zettai 0x00134980, mugen-1 0x001353d8, mugen-2 0x00135040, eigou-1 0x00135538, eigou-2 0x001353d8; cluster C00947
// Takes a 0x200-byte image `src`: clears the 0x50 words at kData_Words_2bcb60 (just below the block), copies the image to
// kData_Block_2bcca0 (32 bytes at a time: four 8-byte loads, then four stores), stores the word at src + 0x1ec in
// kData_State_2bcea0, writes the Common_Crc32 of the byte range (+0x1e8, length +0x1d8 - 4) of the block into the last
// four bytes of that range and the CRC of (+0x1e0, length +0x1d4 - 4) into the last four bytes of its range, clears the
// 0x3c4-byte block kData_Block_7ea980 and fills it from the first block: +0 = the word kData_Word_2dc820, +6 = the
// halfword at +0xa4, +0xc = the word at +0xa8, +0x10 .. +0xbf = the bytes +0xac .. +0x15b (8 at a time), then four strings
// (+0x60, +0x15c, +0x17c, +0x19c) to +0xc0, +0x104, +0x144, +0x184. The result is the last strcpy's.
gptr<char> Common_ImportBuffer200(gptr<const void> src)
{
    const uint32_t zeroed = kData_Words_2bcb60;
    for (uint32_t i = 0; i < 0x50u; ++i)
        at<uint32_t>(zeroed + i * 4u) = 0;

    const uint32_t block = kData_Block_2bcca0;
    {
        uint32_t from = src.addr;
        const uint32_t end = src.addr + 0x200u;
        uint32_t to = block;
        do
        {
            const uint64_t w0 = load64(from), w1 = load64(from + 8u), w2 = load64(from + 0x10u), w3 = load64(from + 0x18u);
            store64(to, w0);
            store64(to + 8u, w1);
            store64(to + 0x10u, w2);
            store64(to + 0x18u, w3);
            from += 0x20u;
            to += 0x20u;
        } while (from != end);
    }

    const uint32_t word1ec = field<uint32_t>(src, 0x1ec);
    int32_t length = at<int32_t>(block + 0x1d8u);
    uint32_t data = at<uint32_t>(block + 0x1e8u);
    at<uint32_t>(kData_State_2bcea0) = word1ec;
    uint32_t crc = Common_Crc32(gptr<const void>(data), length - 4);
    store32u(data + static_cast<uint32_t>(length) - 4u, crc);

    length = at<int32_t>(block + 0x1d4u);
    data = at<uint32_t>(block + 0x1e0u);
    crc = Common_Crc32(gptr<const void>(data), length - 4);
    const uint32_t out = kData_Block_7ea980;
    store32u(data + static_cast<uint32_t>(length) - 4u, crc);

    Libc_memset(gptr<void>(out), 0, 0x3c4u);
    const uint32_t wordFirst = at<uint32_t>(kData_Word_2dc820);
    const uint16_t half = field<uint16_t>(gptr<void>(block), 0xa4);
    const uint32_t word = field<uint32_t>(gptr<void>(block), 0xa8);
    field<uint16_t>(gptr<void>(out), 0x6) = half;
    field<uint32_t>(gptr<void>(out), 0x0) = wordFirst;
    field<uint32_t>(gptr<void>(out), 0xc) = word;

    // +0xac .. +0x15b of the block to +0x10 .. +0xbf of the output: groups of four, four, four, two, four, two, two
    // 8-byte units, each group loaded before it is stored.
    static const struct
    {
        uint32_t first; // source offset of the first unit
        uint32_t count;
    } groups[] = {{0xac, 4}, {0xcc, 4}, {0xec, 4}, {0x10c, 2}, {0x11c, 4}, {0x13c, 2}, {0x14c, 2}};
    for (const auto &g : groups)
    {
        uint64_t w[4];
        for (uint32_t k = 0; k < g.count; ++k)
            w[k] = load64(block + g.first + k * 8u);
        for (uint32_t k = 0; k < g.count; ++k)
            store64(out + (g.first - 0x9cu) + k * 8u, w[k]);
    }

    Libc_strcpy(gptr<char>(out + 0xc0u), gptr<const char>(block + 0x60u));
    Libc_strcpy(gptr<char>(out + 0x104u), gptr<const char>(block + 0x15cu));
    Libc_strcpy(gptr<char>(out + 0x144u), gptr<const char>(block + 0x17cu));
    return Libc_strcpy(gptr<char>(out + 0x184u), gptr<const char>(block + 0x19cu));
}

// orig zettai 0x00134cb8, mugen-1 0x00135710, mugen-2 0x00135378, eigou-1 0x00135870, eigou-2 0x00135710; cluster C00948
// Resets program state words (kData_State_2bca80 = 2, _2bca84 = 7, _2bca88 = 0x31, _2bca98 and _2bca9c = -1, _2bcab0,
// _2bcabc, _7ead4c and _7ea940 = 0, _7ead44 and _7ead48 = 1) and clears the word at +0x20 of each of the (count at
// kData_Block_2bcca0 + 0x1f0) 0x24-byte entries of the table the block's +0x1f4 points to. Returns 1.
int32_t Common_ResetSettingsState()
{
    const uint32_t block = kData_Block_2bcca0;
    const int32_t count = at<int32_t>(block + 0x1f0u);
    at<uint32_t>(kData_State_2bca80) = 2;
    at<uint32_t>(kData_State_2bca88) = 0x31;
    at<uint32_t>(kData_State_2bca84) = 7;
    at<uint32_t>(kData_State_2bca9c) = 0xffffffffu;
    at<uint32_t>(kData_State_7ead44) = 1;
    at<uint32_t>(kData_State_2bcab0) = 0;
    at<uint32_t>(kData_State_2bcabc) = 0;
    at<uint32_t>(kData_State_2bca98) = 0xffffffffu;
    at<uint32_t>(kData_State_7ead4c) = 0;
    at<uint32_t>(kData_State_7ead48) = 1; // (the delay slot of the count test)
    if (count > 0)
    {
        int32_t i = 0;
        uint32_t entry = at<uint32_t>(block + 0x1f4u) + 0x20u;
        do
        {
            at<uint32_t>(entry) = 0;
            ++i;
            entry += 0x24u;
        } while (i < at<int32_t>(block + 0x1f0u));
    }
    at<uint32_t>(kData_State_7ea940) = 0;
    return 1;
}

// orig zettai 0x002206f0, mugen-1 0x0023a110, mugen-2 0x002221a0, eigou-1 0x00246e10, eigou-2 0x0023b180; cluster C04503
// Stores the directory path `path` at +0x3c of the object as a string that ends in '/': a null path clears the byte at
// +0x3c and returns 1; a path that already ends in '/' (the byte before its end, read even for an empty string) is copied
// when its length is below 0x20 and terminated; any other is copied with a '/' and a terminator appended when length + 1
// is below 0x20. Returns 1, or 0 (nothing written) when the path is too long.
int32_t Common_SetPathWithTrailingSlash(gptr<void> self, gptr<const char> path)
{
    if (path.addr == 0u)
    {
        field<uint8_t>(self, 0x3c) = 0;
        return 1;
    }
    const int32_t length = static_cast<int32_t>(Libc_strlen(path));
    const int8_t last = field<int8_t>(path, static_cast<uint32_t>(length) - 1u);
    if (last == 0x2f)
    {
        if (!(length < 0x20))
            return 0;
        Libc_memcpy(gptr<void>(self.addr + 0x3cu), gptr<const void>(path.addr), static_cast<uint32_t>(length));
        field<uint8_t>(self, 0x3cu + static_cast<uint32_t>(length)) = 0;
        return 1;
    }
    if (!(length + 1 < 0x20))
        return 0;
    Libc_memcpy(gptr<void>(self.addr + 0x3cu), gptr<const void>(path.addr), static_cast<uint32_t>(length));
    field<uint8_t>(self, 0x3cu + static_cast<uint32_t>(length)) = 0x2f;
    field<uint8_t>(self, 0x3du + static_cast<uint32_t>(length)) = 0;
    return 1;
}
GA2_END_DISC_NS
