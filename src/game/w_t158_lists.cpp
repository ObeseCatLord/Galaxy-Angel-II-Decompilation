// Wave t158, game: a debug dump of three script lists and the loader of an (id, name) vector from an IDX section.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t158.h"
#include "ga2/field.h"
#include "ga2/types/CIdxRead.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

namespace
{
    uint64_t sx158l(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }
    // jal printf; the words the format does not take are only spilled into printf's own dead frame.
    void print158(uint32_t format, uint64_t a1, uint64_t a2)
    {
        (void)Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x001ccb40, mugen-1 0x001e4648, mugen-2 0x001ce5e0, eigou-1 0x001ee588, eigou-2 0x001e5228; cluster C03257
// descriptive name: prints the three vectors of 0x24 byte records at self +0x08, +0x18 and +0x28 (begin at vector +4, end at
// +8), one header line per record and a line for its type word: 0 a script name, 1 a packed range, 3 a next number.
void Game_PrintScriptLists_C03257(gptr<void> self)
{
    using ::ga2::load;
    ::ga2::GuestFrame frame(0x50u);
    w114::save(frame, 0x00, w114::kS0);
    w114::save(frame, 0x10, w114::kS2);
    w114::save(frame, 0x28, w114::kS5);
    w114::save(frame, 0x08, w114::kS1);
    w114::save(frame, 0x18, w114::kS3);
    w114::save(frame, 0x20, w114::kS4);
    w114::save(frame, 0x30, 22u);
    w114::save(frame, 0x38, 23u);
    w114::save(frame, 0x40, 30u);
    w114::save(frame, 0x48, w114::kRa);
    const uint32_t headers[]{kData_Str_EyeHdr_C03257_t158, kData_Str_RmbHdr_C03257_t158, kData_Str_SlgHdr_C03257_t158};
    for (uint32_t list = 0; list < 3u; ++list)
    {
        const uint32_t vector = self.addr + 0x08u + 0x10u * list;
        const auto count = [vector] {
            const uint32_t end = load<uint32_t>(vector + 8u), begin = load<uint32_t>(vector + 4u);
            return static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 2) * 0x38E38E39u;
        };
        if (count() == 0u)
            continue;
        uint32_t index = 0, offset = 0;
        do
        {
            print158(headers[list], sx158l(index), 0u);
            ++index;
            const uint32_t record = load<uint32_t>(vector + 4u) + offset;
            offset += 0x24u;
            const int32_t type = load<int32_t>(record);
            if (type == 1)
            {
                const uint32_t range = load<uint32_t>(record + 4u);
                print158(kData_Str_Range_C03257_t158, sx158l(static_cast<uint32_t>(static_cast<int32_t>(range) >> 16)),
                         range & 0xffffu);
            }
            else if (type >= 2)
            {
                if (type == 3)
                    print158(kData_Str_Next_C03257_t158, sx158l(load<uint32_t>(record + 4u)), 1u);
            }
            else if (type == 0)
                print158(kData_Str_Script_C03257_t158, sx158l(record + 4u), 1u);
        } while (index < count());
    }
}

// orig zettai 0x001ff3c8, mugen-1 0x00218a68, mugen-2 0x00200e70, eigou-1 0x00225668, eigou-2 0x00219ad8; cluster C04083
// descriptive name: the vector of {id, name} pairs at self (+4 begin, +8 end) is resized to the number of keys of the current
// section that start with '#' and filled with their numbers and a heap copy of their values.
void Game_LoadIdNameVecFromIdx_C04083(gptr<void> self, gptr<CIdxRead> idx)
{
    using ::ga2::load;
    using ::ga2::store;
    ::ga2::GuestFrame frame(0x80u);
    w114::save(frame, 0x70, 30u);
    w114::save(frame, 0x68, 23u);
    w114::save(frame, 0x30, w114::kS0);
    w114::save(frame, 0x38, w114::kS1);
    w114::save(frame, 0x60, 22u);
    w114::save(frame, 0x40, w114::kS2);
    w114::save(frame, 0x48, w114::kS3);
    w114::save(frame, 0x50, w114::kS4);
    w114::save(frame, 0x58, w114::kS5);
    w114::save(frame, 0x78, w114::kRa);
    const uint32_t sp = frame.addr();
    const auto entryAt = [&](int32_t index) {
        return CIdxRead_EnumEntry(idx, index, gptr<int32_t>(sp), gptr<gptr<const char>>(sp + 4u), gptr<const char>(0u));
    };
    const auto numbered = [&] { return load<int8_t>(load<uint32_t>(sp + 4u)) == 0x23; };

    const int32_t keys = CIdxRead_GetKeyCount(idx);
    uint32_t wanted = 0;
    for (int32_t i = 0; i < keys; ++i)
    {
        (void)entryAt(i);
        if (numbered())
            ++wanted;
    }
    const uint32_t end = load<uint32_t>(self.addr + 8u), begin = load<uint32_t>(self.addr + 4u);
    store<uint32_t>(sp + 0x10u, 0u);
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 3);
    store<uint32_t>(sp + 0x14u, 0u);
    if (wanted < size)
    {
        const uint32_t newEnd = begin + (wanted << 3);
        store<uint32_t>(sp + 0x20u, newEnd);
        store<uint32_t>(self.addr + 8u, newEnd);
    }
    else
        Game_PairVectorFillInsert_C06617(self, sx158l(end), sx158l(wanted - size), gptr<const void>(sp + 0x10u));

    uint32_t slot = 0;
    for (int32_t i = 0; i < keys; ++i)
    {
        const gptr<const char> value = entryAt(i);
        if (!numbered())
            continue;
        const uint32_t entry = load<uint32_t>(self.addr + 4u) + (slot << 3);
        ++slot;
        store<uint32_t>(entry, load<uint32_t>(sp));
        const uint32_t bytes = Libc_strlen(value) + 1u;
        const gptr<void> copy = C00061(sx158l(bytes));
        (void)Libc_memcpy(copy, gptr<const void>(value.addr), bytes);
        store<uint32_t>(entry + 4u, copy.addr);
    }
}

GA2_END_DISC_NS
