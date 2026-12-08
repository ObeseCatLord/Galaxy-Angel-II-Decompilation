// Template instantiations of the game area whose owner the clustering could not tell (wave t22; scream_to_end files tagged
// gap/game or gap/unknown, called by game-area clusters, next to the wave-t18 functions of the same shapes in
// game/w_t18_game.cpp): std uninitialized_copy of records of several sizes (the null check of placement new; 8-byte,
// 0x14, 0x18, 0x60, 0x100 byte records and the two per-disc record sizes of C06366 and C06367), and red-black tree
// lookups keyed by C strings or ints (see Common_StrMapFind_C06166 for the node layout). Names are descriptive.
#include "ga2gen.h"

#include "ga2/field.h"

#include <cstdint>
#include <cstring>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::field;
    using ::ga2::gptr;

    // ldl/ldr and sdl/sdr pairs (and the aligned ld/sd): an 8-byte load and store (little endian).
    uint64_t load64(uint32_t addr)
    {
        uint64_t v;
        std::memcpy(&v, &at<uint8_t>(addr), 8);
        return v;
    }
    void store64(uint32_t addr, uint64_t v)
    {
        std::memcpy(&at<uint8_t>(addr), &v, 8);
    }

    // The registers hold 32-bit values sign-extended after addiu/addu: the cursor after one step.
    uint64_t stepped(uint64_t reg, uint32_t stride)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(static_cast<uint32_t>(reg) + stride)));
    }

    // `dwords` (1..4) 8-byte pieces and optionally the word after them, all loaded before the first store.
    void copyPieces(uint32_t src, uint32_t dst, uint32_t dwords, bool withWord)
    {
        uint64_t w[4] = {0, 0, 0, 0};
        for (uint32_t i = 0; i != dwords; ++i)
            w[i] = load64(src + i * 8u);
        const uint32_t word = withWord ? at<uint32_t>(src + dwords * 8u) : 0u;
        for (uint32_t i = 0; i != dwords; ++i)
            store64(dst + i * 8u, w[i]);
        if (withWord)
            at<uint32_t>(dst + dwords * 8u) = word;
    }

    // uninitialized_copy of records of `stride` bytes: `blocks` blocks of 32 bytes (four loads, then four stores), then a
    // tail of `tailDwords` 8-byte pieces and the word after them when `tailWord`. Records [first, last) go to dest; a record
    // whose destination is 0 is skipped (both cursors still advance). first, last and dest are whole registers (beq, beqz);
    // the cursors are the sign-extended 32-bit sums after the first step; returns the destination cursor.
    gptr<void> uninitCopy(uint64_t first, uint64_t last, uint64_t dest, uint32_t stride, uint32_t blocks, uint32_t tailDwords,
                          bool tailWord)
    {
        uint64_t src = first;
        uint64_t dst = dest;
        while (src != last)
        {
            if (dst != 0u)
            {
                const uint32_t s = static_cast<uint32_t>(src);
                const uint32_t d = static_cast<uint32_t>(dst);
                for (uint32_t b = 0; b != blocks; ++b)
                    copyPieces(s + b * 0x20u, d + b * 0x20u, 4u, false);
                if (tailDwords != 0u)
                    copyPieces(s + blocks * 0x20u, d + blocks * 0x20u, tailDwords, tailWord);
            }
            src = stepped(src, stride);
            dst = stepped(dst, stride);
        }
        return gptr<void>(static_cast<uint32_t>(dst));
    }

    // The descent of std::map::lower_bound for C string keys: the first node whose key is not less than `key` (the header
    // when none), strcmp(node key, key) once per visited node.
    uint32_t strLowerBound(gptr<void> tree, gptr<const char> key)
    {
        const uint32_t header = field<uint32_t>(tree, 4);
        uint32_t candidate = header;
        uint32_t node = field<uint32_t>(gptr<void>(header), 4);
        while (node != 0u)
        {
            if (Libc_strcmp(gptr<const char>(node + 0x10u), key) < 0)
            {
                node = field<uint32_t>(gptr<void>(node), 0xC);
            }
            else
            {
                candidate = node;
                node = field<uint32_t>(gptr<void>(node), 8);
            }
        }
        return candidate;
    }
}

// orig zettai 0x0028e6c0, mugen-1 0x002a1550, mugen-2 0x002901d0, eigou-1 0x002ae2d0, eigou-2 0x002a25d0; cluster C06228
// uninitialized_copy of records of 0x14 bytes (two 8-byte pieces and the word at +0x10) [first, last) to dest; returns the
// destination cursor (register v0 at the end).
gptr<void> Game_UninitCopy14_C06228(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 0x14u, 0u, 2u, true);
}

// orig zettai 0x0028df10, mugen-1 0x002aa1a0, mugen-2 0x0028fa20, eigou-1 0x002b8160, eigou-2 0x002ab220; cluster C06429
// Byte-identical to Game_UninitCopy14_C06228 (another instantiation, another caller).
gptr<void> Game_UninitCopy14_C06429(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 0x14u, 0u, 2u, true);
}

// orig zettai 0x00285828, mugen-1 0x002a1638, mugen-2 0x002872e8, eigou-1 0x002ae3b8, eigou-2 0x002a26b8; cluster C06231
// uninitialized_copy of 8-byte records [first, last) to dest; returns the destination cursor.
gptr<void> Game_UninitCopy8_C06231(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 8u, 0u, 1u, false);
}

// orig zettai 0x00291a38, mugen-1 0x002adee8, mugen-2 0x00293548, eigou-1 0x002bbf30, eigou-2 0x002aef68; cluster C06532
// Byte-identical to Game_UninitCopy8_C06231 (another instantiation, another caller).
gptr<void> Game_UninitCopy8_C06532(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 8u, 0u, 1u, false);
}

// orig mugen-1 0x002aab78, eigou-1 0x002b8ba0, eigou-2 0x002abbf8; cluster C06441 (not on zettai and mugen-2)
// uninitialized_copy of records of 0x18 bytes (three 8-byte pieces) [first, last) to dest; returns the destination cursor.
gptr<void> Game_UninitCopy18_C06441(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 0x18u, 0u, 3u, false);
}

// orig zettai 0x00294080, mugen-1 0x002b0530, mugen-2 0x00295b90, eigou-1 0x002be578, eigou-2 0x002b15b0; cluster C06568
// uninitialized_copy of records of 0x100 bytes (eight 32-byte blocks) [first, last) to dest; returns the destination
// cursor.
gptr<void> Game_UninitCopy100_C06568(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 0x100u, 8u, 0u, false);
}

// orig zettai 0x00295660, mugen-1 0x002b1b10, mugen-2 0x00297170, eigou-1 0x002bfb58, eigou-2 0x002b2b90; cluster C06604
// uninitialized_copy of records of 0x60 bytes (three 32-byte blocks) [first, last) to dest; returns the destination
// cursor.
gptr<void> Game_UninitCopy60_C06604(uint64_t first, uint64_t last, uint64_t dest)
{
    return uninitCopy(first, last, dest, 0x60u, 3u, 0u, false);
}

// orig zettai 0x0028a258, mugen-1 0x002a6500, mugen-2 0x0028bd68, eigou-1 0x002b4320, eigou-2 0x002a7580; cluster C06366
// uninitialized_copy of records [first, last) to dest whose size differs per disc: 0x48 bytes (two blocks and one 8-byte
// piece; zettai, mugen-2), 0x8c (four blocks, a piece and a word; mugen-1, eigou-2) or 0x94 (four blocks, two pieces and a
// word; eigou-1); returns the destination cursor.
gptr<void> Game_UninitCopyRecords_C06366(uint64_t first, uint64_t last, uint64_t dest)
{
#if GA2_FAMILY_IS(A)
    return uninitCopy(first, last, dest, 0x48u, 2u, 1u, false);
#elif GA2_FAMILY_IS(B)
    return uninitCopy(first, last, dest, 0x8cu, 4u, 1u, true);
#else
    return uninitCopy(first, last, dest, 0x94u, 4u, 2u, true);
#endif
}

// orig zettai 0x0028a338, mugen-1 0x002a65e8, mugen-2 0x0028be48, eigou-1 0x002b4418, eigou-2 0x002a7668; cluster C06367
// uninitialized_copy of records [first, last) to dest: 0x7c bytes (three blocks, three pieces and a word) on zettai and
// mugen-2, 0x80 bytes (four blocks) on the other discs; returns the destination cursor.
gptr<void> Game_UninitCopyRecords_C06367(uint64_t first, uint64_t last, uint64_t dest)
{
#if GA2_FAMILY_IS(A)
    return uninitCopy(first, last, dest, 0x7cu, 3u, 3u, true);
#else
    return uninitCopy(first, last, dest, 0x80u, 4u, 0u, false);
#endif
}

// orig zettai 0x00288d18, mugen-1 0x002a4e00, mugen-2 0x0028a828, eigou-1 0x002b2568, eigou-2 0x002a5e80; cluster C06336
// find in a tree keyed by C strings (see Common_StrMapFind_C06166, the same code): stores the node whose key equals the
// string (the header node when there is none) in the word out points to; returns out.
gptr<void> Game_StrMapFind_C06336(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    const uint32_t candidate = strLowerBound(tree, key);
    uint32_t result = field<uint32_t>(tree, 4);
    if (candidate != result)
    {
        if (Libc_strcmp(key, gptr<const char>(candidate + 0x10u)) >= 0)
            result = candidate;
        else
            result = field<uint32_t>(tree, 4);
    }
    field<uint32_t>(out, 0) = result;
    return out;
}

// orig zettai 0x002892c8, mugen-1 0x002a53b0, mugen-2 0x0028add8, eigou-1 0x002b3068, eigou-2 0x002a6430; cluster C06341
// lower_bound in a tree keyed by C strings (see Common_StrMapLowerBound_C06168, the same code): stores the first node whose
// key is not less than the string (the header node when none) in the word out points to; returns out.
gptr<void> Game_StrMapLowerBound_C06341(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    field<uint32_t>(out, 0) = strLowerBound(tree, key);
    return out;
}

// orig zettai 0x0028aa48, mugen-1 0x002a6cd8, mugen-2 0x0028c558, eigou-1 0x002b4b88, eigou-2 0x002a7d58; cluster C06374
// Byte-identical to Game_StrMapLowerBound_C06341 (another instantiation, another caller).
gptr<void> Game_StrMapLowerBound_C06374(gptr<void> out, gptr<void> tree, gptr<const char> key)
{
    field<uint32_t>(out, 0) = strLowerBound(tree, key);
    return out;
}

// orig zettai 0x0028a200, mugen-1 0x002a64a8, mugen-2 0x0028bd10, eigou-1 0x002b4248, eigou-2 0x002a7528; cluster C06362
// lower_bound in a tree keyed by signed ints (key word at +0x10 of a node; the layout of Game_IntMapFind_C06405): stores
// the first node whose key is not less than *key (the header node when none) in the word out points to; returns out. The
// key is read only when the tree is not empty.
gptr<void> Game_IntMapLowerBound_C06362(gptr<void> out, gptr<void> tree, gptr<const int32_t> key)
{
    const uint32_t header = field<uint32_t>(tree, 4);
    uint32_t candidate = header;
    uint32_t node = field<uint32_t>(gptr<void>(header), 4);
    if (node != 0u)
    {
        const int32_t wanted = field<int32_t>(key, 0);
        while (node != 0u)
        {
            if (field<int32_t>(gptr<void>(node), 0x10) < wanted)
            {
                node = field<uint32_t>(gptr<void>(node), 0xC);
            }
            else
            {
                candidate = node;
                node = field<uint32_t>(gptr<void>(node), 8);
            }
        }
    }
    field<uint32_t>(out, 0) = candidate;
    return out;
}
GA2_END_DISC_NS
