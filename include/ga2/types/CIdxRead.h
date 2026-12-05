#pragma once
// CIdxRead: the reader of the game's text index tables ("IDX" files: sections of "key=value" lines). The object holds a
// pointer to a parsed table (IdxData) that several readers may share (reference count).
//
// Layout read off the parser (C00233), the loader (C00234), the destructor path (C00235) and the lookup methods
// (C00236-C00262). Field names are descriptive labels for the role the code gives the field; no source names exist.
#include "ga2/guest.h"

namespace ga2::types
{
    // One section: "[name]" line. Sections are stored in file order; keys of a section are the keys
    // [firstKey, next section's firstKey) (the last section ends at IdxData::keyCount).
    struct IdxSection
    {
        uint32_t hash;                 // +0x00  hash of the name: h = h * 0x25 + byte over the name's bytes
        ::ga2::gptr<const char> name;  // +0x04
        int32_t firstKey;              // +0x08  index into IdxData::keys
    };
    GA2_ASSERT_OFFSET(IdxSection, hash, 0x00);
    GA2_ASSERT_OFFSET(IdxSection, name, 0x04);
    GA2_ASSERT_OFFSET(IdxSection, firstKey, 0x08);
    GA2_ASSERT_SIZE(IdxSection, 0x0c);

    // One "key=value" line. A key that starts with '#' carries a number (the text after the '#', base 10) in id;
    // every other key has id -1.
    struct IdxKey
    {
        uint32_t hash;                 // +0x00  same hash, over the key text
        int32_t id;                    // +0x04
        ::ga2::gptr<const char> key;   // +0x08  NUL-terminated, inside the table text
        ::ga2::gptr<const char> value; // +0x0c  NUL-terminated, inside the table text
        int32_t unk_10;                // +0x10  written by the parser (the value's length); no lookup reads it
    };
    GA2_ASSERT_OFFSET(IdxKey, hash, 0x00);
    GA2_ASSERT_OFFSET(IdxKey, id, 0x04);
    GA2_ASSERT_OFFSET(IdxKey, key, 0x08);
    GA2_ASSERT_OFFSET(IdxKey, value, 0x0c);
    GA2_ASSERT_OFFSET(IdxKey, unk_10, 0x10);
    GA2_ASSERT_SIZE(IdxKey, 0x14);

    // The parsed table, shared by readers (the loader sets referenceCount to 1; the destructor path frees the arrays
    // when it reaches zero).
    struct IdxData
    {
        int32_t referenceCount;        // +0x00
        ::ga2::gptr<char> text;        // +0x04  the file text (modified in place by the parser: NULs at line ends)
        ::ga2::gptr<IdxSection> sections; // +0x08
        ::ga2::gptr<IdxKey> keys;      // +0x0c
        uint32_t sectionCount;         // +0x10
        int32_t keyCount;              // +0x14
    };
    GA2_ASSERT_OFFSET(IdxData, referenceCount, 0x00);
    GA2_ASSERT_OFFSET(IdxData, text, 0x04);
    GA2_ASSERT_OFFSET(IdxData, sections, 0x08);
    GA2_ASSERT_OFFSET(IdxData, keys, 0x0c);
    GA2_ASSERT_OFFSET(IdxData, sectionCount, 0x10);
    GA2_ASSERT_OFFSET(IdxData, keyCount, 0x14);
    GA2_ASSERT_SIZE(IdxData, 0x18);

    // The reader. flags: bit 0 = a table is loaded, bit 1 = a section is selected (section is valid), bit 2 = the
    // table's memory comes from the second allocator (loader parameter).
    struct CIdxRead
    {
        uint32_t unk_00;               // +0x00  zeroed by the constructor, the close path and the section close
        uint32_t flags;                // +0x04
        uint32_t section;              // +0x08  index of the selected section (valid when flags & 2)
        ::ga2::gptr<IdxData> data;     // +0x0c
        ::ga2::gptr<void> vptr;        // +0x10  vtable pointer (old g++ ABI: the object has its vptr at +0x10)
    };
    GA2_ASSERT_OFFSET(CIdxRead, unk_00, 0x00);
    GA2_ASSERT_OFFSET(CIdxRead, flags, 0x04);
    GA2_ASSERT_OFFSET(CIdxRead, section, 0x08);
    GA2_ASSERT_OFFSET(CIdxRead, data, 0x0c);
    GA2_ASSERT_OFFSET(CIdxRead, vptr, 0x10);
    GA2_ASSERT_SIZE(CIdxRead, 0x14);
}
