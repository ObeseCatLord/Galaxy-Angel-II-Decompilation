// CIdxRead: lookups in a parsed index table (types/CIdxRead.h). A table is a list of sections, each with keys and
// values as text; the loader (not decompiled here) fills IdxData, the functions below read it.
//
// Names are taken from BaseLib's CIdxRead in the PC game studied in the private research tree (its exported method
// names: OpenSection, CloseSection, GetStrFromIdx, GetStrFromKey, GetIntFromIdx, GetIntFromKey, EnumKeys, EnumIndexes);
// a method that has an overload there carries the original's choice where the behaviour matches, and a suffix where
// two methods of this program share a name ("Ptr" returns the stored string, the unsuffixed one copies it into a
// buffer). Methods without a counterpart have descriptive names (EnumEntry, FindSection, ...). "Idx" means a key's
// number (the id of a key written "#n"), "Key" its text.
#include "ga2gen.h"

#include "ga2/data_addr.h"
#include "ga2/libc_host.h"
#include "ga2/types/CIdxRead.h"

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    using ::ga2::types::CIdxRead;
    using ::ga2::types::IdxData;
    using ::ga2::types::IdxKey;
    using ::ga2::types::IdxSection;

    // The table's text hash: h = h * 0x25 + byte over the bytes before the NUL (inlined in the original).
    uint32_t nameHash(gptr<const char> s)
    {
        uint32_t h = 0;
        uint8_t b = static_cast<uint8_t>(s[0]);
        gptr<const char> p = s;
        while (b != 0)
        {
            b = static_cast<uint8_t>(p[0]);
            p = p + 1;
            h = h * 0x25 + b;
            b = static_cast<uint8_t>(p[0]);
        }
        return h;
    }

    // The keys of the selected section are [first, end) (inlined in the original, also exported: C00260, C00261).
    int32_t firstKey(gptr<CIdxRead> self)
    {
        return self->data->sections[self->section].firstKey;
    }
    int32_t endKey(gptr<CIdxRead> self)
    {
        const gptr<IdxData> data = self->data;
        if (self->section + 1u < data->sectionCount)
            return data->sections[self->section + 1u].firstKey;
        return data->keyCount;
    }

    // The int the library parse gives, in the range the callers accept: the library's overflow results and anything
    // below the 32-bit minimum read as 0; larger values are cut to 32 bits.
    int32_t clampInt(int64_t v)
    {
        if (v == 0x7fffffffffffffffll || v == static_cast<int64_t>(0x8000000000000000ull) || v < -0x80000000ll)
            return 0;
        return static_cast<int32_t>(v);
    }

    // The value of the first key with this id in the selected section, or null (inlined in C00240, C00241, C00243).
    gptr<const char> valueOfId(gptr<CIdxRead> self, int32_t id)
    {
        if ((self->flags & 2) != 0)
        {
            const gptr<IdxData> data = self->data;
            int32_t i = firstKey(self);
            const int32_t end = endKey(self);
            if (i < end)
            {
                gptr<IdxKey> k = data->keys + i;
                do
                {
                    if (k->id == id)
                        return k->value;
                    k = k + 1;
                    i = i + 1;
                } while (i < end);
            }
        }
        return gptr<const char>(0);
    }
}

// orig zettai 0x0010ead8, mugen-1 0x0010eb40, mugen-2 0x0010eb58, eigou-1 0x0010eb40, eigou-2 0x0010eb40; cluster 236
// Selects the section called name (the first with that name). 1 when found, 0 when there is no table or no such section.
int32_t CIdxRead_OpenSection(gptr<CIdxRead> self, gptr<const char> name)
{
    if ((self->flags & 1) == 0)
        return 0;
    const uint32_t hash = nameHash(name);
    uint32_t i = 0;
    if (self->data->sectionCount != 0)
    {
        for (;;)
        {
            const gptr<IdxSection> s = self->data->sections + i;
            if (hash == s->hash && host::strcmp(s->name, name) == 0)
                goto found;
            i = i + 1;
            if (self->data->sectionCount <= i)
                break;
        }
    }
    i = 0xffffffffu;
found:
    if (-1 < static_cast<int32_t>(i))
    {
        self->section = i;
        self->flags = self->flags | 2;
        return 1;
    }
    return 0;
}

// orig zettai 0x0010ebe0, mugen-1 0x0010ec48, mugen-2 0x0010ec60, eigou-1 0x0010ec48, eigou-2 0x0010ec48; cluster 237
// Copies the value of the key with this id into buf (size bytes including the NUL); def (the empty string when null)
// is copied instead when there is no such key or the value does not fit. 1 when the value was copied, 0 otherwise
// (also 0, and nothing written, when buf is null or size is 0).
int32_t CIdxRead_GetStrFromIdx(gptr<CIdxRead> self, int32_t id, gptr<char> buf, int32_t size, gptr<const char> def)
{
    if (def.addr == 0)
        def = gptr<const char>(kData_EmptyString);
    if (size != 0 && buf.addr != 0)
    {
        if ((self->flags & 2) != 0)
        {
            const gptr<IdxData> data = self->data;
            int32_t i = firstKey(self);
            const int32_t end = endKey(self);
            if (i < end)
            {
                gptr<IdxKey> k = data->keys + i;
                do
                {
                    i = i + 1;
                    if (k->id == id)
                    {
                        const uint32_t length = host::strlen(k->value);
                        if (length <= static_cast<uint32_t>(size) - 1u)
                        {
                            host::strcpy(buf, k->value);
                            return 1;
                        }
                        break;
                    }
                    k = k + 1;
                } while (i < end);
            }
        }
        host::strcpy(buf, def);
    }
    return 0;
}

// orig zettai 0x0010ed18, mugen-1 0x0010ed80, mugen-2 0x0010ed98, eigou-1 0x0010ed80, eigou-2 0x0010ed80; cluster 238
// The value of the first key called key in the selected section, or def; null when no section is selected.
gptr<const char> CIdxRead_GetStrPtrFromKey(gptr<CIdxRead> self, gptr<const char> key, gptr<const char> def)
{
    gptr<const char> result;
    if ((self->flags & 2) != 0)
    {
        const gptr<IdxData> data = self->data;
        int32_t i = firstKey(self);
        const int32_t end = endKey(self);
        const uint32_t hash = nameHash(key);
        result = def;
        if (i < end)
        {
            for (;;)
            {
                const gptr<IdxKey> k = data->keys + i;
                i = i + 1;
                if (k->hash == hash && host::strcmp(k->key, key) == 0)
                {
                    result = k->value;
                    break;
                }
                if (end <= i)
                    return def;
            }
        }
    }
    return result;
}

// orig zettai 0x0010ee60, mugen-1 0x0010eec8, mugen-2 0x0010eee0, eigou-1 0x0010eec8, eigou-2 0x0010eec8; cluster 239
// As GetStrFromIdx, by key text. A null key finds nothing.
int32_t CIdxRead_GetStrFromKey(gptr<CIdxRead> self, gptr<const char> key, gptr<char> buf, int32_t size, gptr<const char> def)
{
    if (def.addr == 0)
        def = gptr<const char>(kData_EmptyString);
    if (size != 0 && buf.addr != 0)
    {
        if ((self->flags & 2) != 0 && key.addr != 0)
        {
            const gptr<IdxData> data = self->data;
            int32_t i = firstKey(self);
            const int32_t end = endKey(self);
            const uint32_t hash = nameHash(key);
            if (i < end)
            {
                gptr<IdxKey> k;
                bool found = false;
                for (;;)
                {
                    k = data->keys + i;
                    i = i + 1;
                    if (k->hash == hash && host::strcmp(k->key, key) == 0)
                    {
                        found = true;
                        break;
                    }
                    if (end <= i)
                        break;
                }
                if (found)
                {
                    const uint32_t length = host::strlen(k->value);
                    if (length <= static_cast<uint32_t>(size) - 1u)
                    {
                        host::strcpy(buf, k->value);
                        return 1;
                    }
                }
            }
        }
        host::strcpy(buf, def);
    }
    return 0;
}

// orig zettai 0x0010f028, mugen-1 0x0010f090, mugen-2 0x0010f0a8, eigou-1 0x0010f090, eigou-2 0x0010f090; cluster 240
// The value of the key with this id as an int (see clampInt); def when there is no such key or its value is empty.
int32_t CIdxRead_GetIntFromIdx(gptr<CIdxRead> self, int32_t id, int32_t def)
{
    const gptr<const char> value = valueOfId(self, id);
    if (value.addr != 0 && value[0] != '\0')
        def = clampInt(host::strtol(value, nullptr, 0));
    return def;
}

// orig zettai 0x0010f158, mugen-1 0x0010f1c0, mugen-2 0x0010f1d8, eigou-1 0x0010f1c0, eigou-2 0x0010f1c0; cluster 241
// Reads a comma separated list of up to count ints from the value of the key with this id into out; returns how many.
int32_t CIdxRead_GetIntsFromIdx(gptr<CIdxRead> self, int32_t id, gptr<int32_t> out, int32_t count)
{
    gptr<const char> p = valueOfId(self, id);
    int32_t n = 0;
    if (p.addr != 0 && 0 < count)
    {
        gptr<const char> end;
        for (;;)
        {
            const int64_t v = host::strtol(p, &end, 0);
            if (p == end)
                break;
            out[0] = clampInt(v);
            out = out + 1;
            if (end[0] != ',')
                return n + 1;
            p = end + 1;
            if (p[0] == '\0')
                return n + 1;
            n = n + 1;
            if (count <= n)
                return n;
        }
    }
    return n;
}

// orig zettai 0x0010f310, mugen-1 0x0010f378, mugen-2 0x0010f390, eigou-1 0x0010f378, eigou-2 0x0010f378; cluster 242
// As GetIntsFromIdx, by key text.
int32_t CIdxRead_GetIntsFromKey(gptr<CIdxRead> self, gptr<const char> key, gptr<int32_t> out, int32_t count)
{
    gptr<const char> p = CIdxRead_GetStrPtrFromKey(self, key, gptr<const char>(0));
    int32_t n = 0;
    if (p.addr != 0 && 0 < count)
    {
        gptr<const char> end;
        for (;;)
        {
            const int64_t v = host::strtol(p, &end, 0);
            if (p == end)
                break;
            out[0] = clampInt(v);
            if (end[0] != ',')
                return n + 1;
            p = end + 1;
            n = n + 1;
            if (p[0] == '\0')
                return n;
            out = out + 1;
            if (count <= n)
                return n;
        }
    }
    return n;
}

// orig zettai 0x0010f680, mugen-1 0x0010f6e8, mugen-2 0x0010f700, eigou-1 0x0010f6e8, eigou-2 0x0010f6e8; cluster 245
// The index-th entry of the selected section: its value, with its id stored through outId and its key text through
// outKey (either may be null). Past the end: def, id -1 and the empty string. 0 when no section is selected.
// (T1 sizes this cluster at 808 bytes on zettai: the function is 0x10f680-0x10f764, two further unreferenced
// functions follow at 0x10f764 and 0x10f818 up to the next known start.)
gptr<const char> CIdxRead_EnumEntry(gptr<CIdxRead> self, int32_t index, gptr<int32_t> outId, gptr<gptr<const char>> outKey,
                                    gptr<const char> def)
{
    gptr<const char> result;
    if ((self->flags & 2) != 0)
    {
        const gptr<IdxData> data = self->data;
        const gptr<IdxSection> section = data->sections + self->section;
        int32_t end;
        if (self->section + 1u < data->sectionCount)
            end = (section + 1)->firstKey;
        else
            end = data->keyCount;
        index = section->firstKey + index;
        if (index < end)
        {
            if (outId.addr != 0)
                outId[0] = data->keys[index].id;
            if (outKey.addr != 0)
                outKey[0] = data->keys[index].key;
            return data->keys[index].value;
        }
        if (outId.addr != 0)
            outId[0] = -1;
        result = def;
        if (outKey.addr != 0)
            outKey[0] = gptr<const char>(::ga2::load<uint32_t>(kData_EmptyStringVar));
    }
    return result;
}

// orig zettai 0x0010fde0, mugen-1 0x0010fe48, mugen-2 0x0010fe60, eigou-1 0x0010fe48, eigou-2 0x0010fe48; cluster 253
// The index of the first section called name (no table check), or -1.
uint32_t CIdxRead_FindSection(gptr<CIdxRead> self, gptr<const char> name)
{
    const uint32_t hash = nameHash(name);
    uint32_t i = 0;
    if (self->data->sectionCount != 0)
    {
        for (;;)
        {
            const gptr<IdxSection> s = self->data->sections + i;
            if (hash == s->hash && host::strcmp(s->name, name) == 0)
                return i;
            i = i + 1;
            if (self->data->sectionCount <= i)
                break;
        }
    }
    return 0xffffffffu;
}

// orig zettai 0x0010fec0, mugen-1 0x0010ff28, mugen-2 0x0010ff40, eigou-1 0x0010ff28, eigou-2 0x0010ff28; cluster 254
void CIdxRead_CloseSection(gptr<CIdxRead> self)
{
    self->unk_00 = 0;
    self->section = 0;
    self->flags = self->flags & 0xfffffffdu;
}

// orig zettai 0x0010fee0, mugen-1 0x0010ff48, mugen-2 0x0010ff60, eigou-1 0x0010ff48, eigou-2 0x0010ff48; cluster 255
// 1 when a section called name exists, else 0.
uint32_t CIdxRead_HasSection(gptr<CIdxRead> self, gptr<const char> name)
{
    const uint32_t hash = nameHash(name);
    uint32_t i = 0;
    if (self->data->sectionCount != 0)
    {
        for (;;)
        {
            const gptr<IdxSection> s = self->data->sections + i;
            if (hash == s->hash && host::strcmp(s->name, name) == 0)
                return ~i >> 0x1f;
            i = i + 1;
            if (self->data->sectionCount <= i)
                break;
        }
    }
    i = 0xffffffffu;
    return ~i >> 0x1f;
}

// orig zettai 0x0010ffe0, mugen-1 0x00110048, mugen-2 0x00110060, eigou-1 0x00110048, eigou-2 0x00110048; cluster 256
// The number of keys in the selected section (0 when none is selected).
int32_t CIdxRead_GetKeyCount(gptr<CIdxRead> self)
{
    int32_t n = 0;
    if ((self->flags & 2) != 0)
    {
        const int32_t first = CIdxRead_GetSectionFirstKey(self);
        const int32_t end = CIdxRead_GetSectionEndKey(self);
        n = end - first;
    }
    return n;
}

// orig zettai 0x00110030, mugen-1 0x00110098, mugen-2 0x001100b0, eigou-1 0x00110098, eigou-2 0x00110098; cluster 257
// The largest key id of the selected section (-1 when there is none).
int32_t CIdxRead_GetMaxId(gptr<CIdxRead> self)
{
    int32_t best = -1;
    if ((self->flags & 2) != 0)
    {
        const int32_t first = CIdxRead_GetSectionFirstKey(self);
        const int32_t end = CIdxRead_GetSectionEndKey(self);
        best = -1;
        if (first < end)
        {
            int32_t left = end - first;
            gptr<IdxKey> k = self->data->keys + first;
            do
            {
                const int32_t id = k->id;
                k = k + 1;
                left = left + -1;
                if (best <= id)
                    best = id;
            } while (left != 0);
        }
    }
    return best;
}

// orig zettai 0x001100d0, mugen-1 0x00110138, mugen-2 0x00110150, eigou-1 0x00110138, eigou-2 0x00110138; cluster 258
// The id of the index-th key of the selected section (-1 when past the end or no section is selected).
int32_t CIdxRead_GetIdAt(gptr<CIdxRead> self, int32_t index)
{
    int32_t id = -1;
    if ((self->flags & 2) != 0)
    {
        const int32_t first = CIdxRead_GetSectionFirstKey(self);
        const int32_t end = CIdxRead_GetSectionEndKey(self);
        if (first + index < end)
            id = self->data->keys[first + index].id;
        else
            id = -1;
    }
    return id;
}

// orig zettai 0x00110160, mugen-1 0x001101c8, mugen-2 0x001101e0, eigou-1 0x001101c8, eigou-2 0x001101c8; cluster 259
// The key text of the index-th key of the selected section (null when past the end or no section is selected).
gptr<const char> CIdxRead_GetKeyAt(gptr<CIdxRead> self, int32_t index)
{
    gptr<const char> key;
    if ((self->flags & 2) != 0)
    {
        const int32_t first = CIdxRead_GetSectionFirstKey(self);
        const int32_t end = CIdxRead_GetSectionEndKey(self);
        if (first + index < end)
            key = self->data->keys[first + index].key;
        else
            key = gptr<const char>(0);
    }
    return key;
}

// orig zettai 0x001101f0, mugen-1 0x00110258, mugen-2 0x00110270, eigou-1 0x00110258, eigou-2 0x00110258; cluster 260
// The first key index of the selected section (no flag check).
int32_t CIdxRead_GetSectionFirstKey(gptr<CIdxRead> self)
{
    return firstKey(self);
}

// orig zettai 0x00110218, mugen-1 0x00110280, mugen-2 0x00110298, eigou-1 0x00110280, eigou-2 0x00110280; cluster 261
// One past the last key index of the selected section (no flag check).
int32_t CIdxRead_GetSectionEndKey(gptr<CIdxRead> self)
{
    return endKey(self);
}

// orig zettai 0x00110258, mugen-1 0x001102c0, mugen-2 0x001102d8, eigou-1 0x001102c0, eigou-2 0x001102c0; cluster 262
// The value of the key with this id, or def when there is none; 0 when no section is selected.
gptr<const char> CIdxRead_GetStrPtrFromIdx(gptr<CIdxRead> self, int32_t id, gptr<const char> def)
{
    gptr<const char> result;
    if ((self->flags & 2) != 0)
    {
        const gptr<IdxData> data = self->data;
        const gptr<IdxSection> section = data->sections + self->section;
        int32_t i = section->firstKey;
        int32_t end;
        if (self->section + 1u < data->sectionCount)
            end = (section + 1)->firstKey;
        else
            end = data->keyCount;
        result = def;
        if (i < end)
        {
            gptr<IdxKey> k = data->keys + i;
            do
            {
                const int32_t kid = k->id;
                k = k + 1;
                if (kid == id)
                    return (k + -1)->value;
                i = i + 1;
            } while (i < end);
        }
    }
    return result;
}

// orig zettai 0x00110358, mugen-1 0x001103c0, mugen-2 0x001103d8, eigou-1 0x001103c0, eigou-2 0x001103c0; cluster 263
// The value of the key called key as an int (see clampInt); def when there is no such key or its value is empty.
int32_t CIdxRead_GetIntFromKey(gptr<CIdxRead> self, gptr<const char> key, int32_t def)
{
    const gptr<const char> value = CIdxRead_GetStrPtrFromKey(self, key, gptr<const char>(0));
    if (value.addr != 0 && value[0] != '\0')
        def = clampInt(host::strtol(value, nullptr, 0));
    return def;
}

// orig zettai 0x001103e0, mugen-1 0x00110448, mugen-2 0x00110460, eigou-1 0x00110448, eigou-2 0x00110448; cluster 264
// Parses a comma separated list of up to count ints from the text at p into out; returns how many were stored.
// (Not a method: it has no object.)
int32_t Idx_ParseInts(gptr<const char> p, gptr<int32_t> out, int32_t count)
{
    int32_t n = 0;
    if (0 < count)
    {
        gptr<const char> end;
        for (;;)
        {
            const int64_t v = host::strtol(p, &end, 0);
            if (p == end)
                break;
            out[0] = clampInt(v);
            if (end[0] != ',')
                return n + 1;
            p = end + 1;
            n = n + 1;
            if (p[0] == '\0')
                return n;
            out = out + 1;
            if (count <= n)
                return n;
        }
    }
    return n;
}

// orig zettai 0x001106c0, mugen-1 0x00110728, mugen-2 0x00110740, eigou-1 0x00110728, eigou-2 0x00110728; cluster 268
// The index-th entry's value (EnumEntry) as an int; def when the entry does not exist. No empty-string test: an empty
// value reads as 0.
int32_t CIdxRead_EnumEntryInt(gptr<CIdxRead> self, int32_t index, gptr<int32_t> outId, gptr<gptr<const char>> outKey,
                              int32_t def)
{
    const gptr<const char> value = CIdxRead_EnumEntry(self, index, outId, outKey, gptr<const char>(0));
    if (value.addr != 0)
        def = clampInt(host::strtol(value, nullptr, 0));
    return def;
}
GA2_END_DISC_NS
