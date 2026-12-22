// Wave t174, common: the name table of the multistream files (C00148) and the block allocation of the file cache (C00205,
// common/fcache.c). Descriptive names.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t174.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS

// orig zettai 0x00107a28, mugen-1 0x00107a88, mugen-2 0x00107ab0, eigou-1 0x00107a88, eigou-2 0x00107a88; cluster C00148
// Status of the file *handle (AxlMsFileGetStatus): 1 gives 0, anything but 2 gives 2. For 2 the 16 entries (0x84 bytes: name,
// handle at +0x80) are searched: the first empty one is remembered as free (and not compared), a name equal to `name` ends the
// search. Result 1; with `create` non-zero and a free index that is not negative, `name` (0x7f bytes) and the handle go into
// that entry. On the match path the free index word is never written: the stale word of the frame at +4 is used.
int32_t Common_RegisterMsFileName_C00148(::ga2::gptr<const char> name, int32_t create, ::ga2::gptr<uint32_t> handle)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x60u);
    const uint32_t sp = frame.addr();
    const uint32_t file = load<uint32_t>(handle.addr);
    store<int32_t>(sp + 8u, create);
    const uint32_t status = AxlMsFileGetStatus(file);
    if (status == 1u)
        return 0;
    if (status != 2u)
        return 2;
    const uint32_t table = kData_Obj_MsNameTable_t174;
    int32_t unused = -1;
    bool found = false;
    for (uint32_t i = 0u; i < 16u; ++i)
    {
        const uint32_t entry = table + i * 0x84u;
        if (unused == -1 && load<int8_t>(entry) == 0)
        {
            unused = static_cast<int32_t>(i);
            continue;
        }
        if (Libc_strcmp(gptr<const char>(entry), name) == 0)
        {
            store<uint32_t>(sp, 1u);
            found = true;
            break;
        }
    }
    if (!found)
    {
        store<uint32_t>(sp, 0u);
        store<int32_t>(sp + 4u, unused);
    }
    if (load<uint32_t>(sp + 8u) != 0u)
    {
        const int32_t index = load<int32_t>(sp + 4u);
        if (index >= 0)
        {
            const uint32_t entry = table + static_cast<uint32_t>(index) * 0x84u;
            (void)Libc_strncpy(gptr<char>(entry), name, 0x7fu);
            store<uint8_t>(entry + 0x7fu, 0u);
            store<uint32_t>(entry + 0x80u, file);
        }
    }
    return 1;
}

// orig zettai 0x0010cdc8, mugen-1 0x0010ce30, mugen-2 0x0010ce48, eigou-1 0x0010ce30, eigou-2 0x0010ce30; cluster C00205
// A cache block for `name`: `pitch` (when positive as a whole register) or else `size` bytes, rounded up to 0x40, behind a
// 0xc0 byte header (name, size +0x80, pitch +0x84, list links +0x88 older / +0x8c newer). Null without a heap or when the heap's
// region could never hold it. The listing asks through C00028, which is "Common_HeapFindBlockA(...) != 0"; that native takes
// its arguments from the context's registers, not from its parameters, when a context exists, so the search is called
// directly. While no block fits, the oldest entry (heap word +8) is unlinked and released (C00024); null when
// none is left. Result the data behind the header. Frame 0x40.
::ga2::gptr<void> Common_FileCacheAlloc_C00205(::ga2::gptr<const char> name, int32_t size, int64_t pitch)
{
    using ::ga2::gptr;
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x40u);
    const uint32_t cache = kData_Obj_CacheHeap_t174;
    const auto sext = [](uint32_t v) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(v))); };
    const uint32_t first = load<uint32_t>(cache);
    if (first == 0u)
        return gptr<void>(0u);
    const uint32_t bytes = pitch > 0 ? static_cast<uint32_t>(pitch) : static_cast<uint32_t>(size);
    uint32_t rounded = bytes + 0x3fu;
    if (static_cast<int32_t>(rounded) < 0)
        rounded = bytes + 0x7eu;
    const uint32_t need = (static_cast<uint32_t>(static_cast<int32_t>(rounded) >> 6) << 6) + 0xc0u;
    const uint32_t room = static_cast<uint32_t>(Common_RegionAlignedRemainder(gptr<void>(first), 0x40u));
    if (room < need)
        return gptr<void>(0u);
    while (Common_HeapFindBlockA(gptr<void>(load<uint32_t>(cache)), need, 0x40u) == 0u)
    {
        const uint32_t victim = load<uint32_t>(cache + 8u);
        if (victim == 0u)
            return gptr<void>(0u);
        const uint32_t older = load<uint32_t>(victim + 0x88u);
        if (older != 0u)
            store<uint32_t>(older + 0x8cu, load<uint32_t>(victim + 0x8cu));
        const uint32_t newer = load<uint32_t>(victim + 0x8cu);
        if (newer != 0u)
            store<uint32_t>(newer + 0x88u, load<uint32_t>(victim + 0x88u));
        if (load<uint32_t>(cache + 4u) == victim)
            store<uint32_t>(cache + 4u, load<uint32_t>(victim + 0x88u));
        if (load<uint32_t>(cache + 8u) == victim)
        {
            store<uint32_t>(cache + 8u, load<uint32_t>(victim + 0x8cu));
            store<uint32_t>(victim + 0x8cu, 0u);
        }
        else
            store<uint32_t>(victim + 0x8cu, 0u);
        store<uint32_t>(victim + 0x88u, 0u);
        (void)C00024(gptr<void>(load<uint32_t>(cache)), gptr<void>(victim), sext(kData_Str_FcacheFile_t174), 0xf5u);
    }
    const uint32_t block = C00022(gptr<void>(load<uint32_t>(cache)), sext(need), 0x40u,
                                  gptr<const char>(kData_Str_FcacheName_t174), gptr<const char>(kData_Str_FcacheFile_t174), 0xffu)
                               .addr;
    (void)Libc_strncpy(gptr<char>(block), name, 0x80u);
    store<uint8_t>(block + 0x7fu, 0u);
    store<int32_t>(block + 0x80u, size);
    const uint32_t head = load<uint32_t>(cache + 4u);
    store<uint32_t>(block + 0x84u, static_cast<uint32_t>(pitch));
    store<uint32_t>(block + 0x88u, head);
    if (head != 0u)
        store<uint32_t>(head + 0x8cu, block);
    store<uint32_t>(block + 0x8cu, 0u);
    store<uint32_t>(cache + 4u, block);
    if (load<uint32_t>(cache + 8u) == 0u)
        store<uint32_t>(cache + 8u, block);
    return gptr<void>(block + 0xc0u);
}

GA2_END_DISC_NS
