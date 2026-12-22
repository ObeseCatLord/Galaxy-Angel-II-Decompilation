// Wave t159, game: the lookup of a script entry element, which prints what it finds (names are descriptive).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t159.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::gptr;
    uint32_t word(uint32_t address) { return ::ga2::load<uint32_t>(address); }
    uint64_t sext(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    void say(uint32_t format, uint64_t a1, uint64_t a2)
    {
        Libc_printf(gptr<const char>(format), a1, a2, 0u, 0u, 0u, 0u, 0u, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f);
    }
}

// orig zettai 0x1cd008, mugen-1 0x1e4b10, mugen-2 0x1ceaa8, eigou-1 0x1eea50, eigou-2 0x1e56f0; cluster C03259
// The vector at table +4/+8 holds 0x38 byte entries keyed by two words (+0, +4). For the entry (key0, key1) the list `kind`
// (0: +0xc/+0x10, 1: +0x1c/+0x20, 2: +0x2c/+0x30; 0x24 byte elements) gives element `index` (kinds 1 and 2 count from 1);
// returns it, or 0. A printable element (type 0 string, 1 two halves, 3 number) is printed.
::ga2::gptr<void> Game_FindScriptElement_C03259(::ga2::gptr<void> table, int64_t kind, int64_t key0, int64_t key1,
                                                int64_t index)
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x00u, w114::kS0);
    w114::save(frame, 0x08u, w114::kRa);
    const uint32_t first = word(table.addr + 4u);
    const uint32_t end = word(table.addr + 8u);
    // ((end - first) >> 3) * 7^-1: the number of entries, as the code's compare reads it (sign-extended, unsigned)
    const auto count = [first, end]
    { return sext(static_cast<uint32_t>(static_cast<int32_t>(end - first) >> 3) * 0xB6DB6DB7u); };
    int64_t found = -1;
    if (count() != 0u)
    {
        uint32_t i = 0u, offset = 0u;
        do
        {
            const uint32_t entry = first + offset;
            offset += 0x38u;
            if (sext(word(entry)) == static_cast<uint64_t>(key0) && sext(word(entry + 4u)) == static_cast<uint64_t>(key1))
            {
                found = static_cast<int32_t>(i);
                break;
            }
            ++i;
        } while (sext(i) < count());
    }
    if (found < 0)
        return gptr<void>(0u);
    uint32_t list;
    if (kind == 0)
        list = 0x8u;
    else if (kind == 1)
        list = 0x18u;
    else if (kind == 2)
        list = 0x28u;
    else
        return gptr<void>(0u);
    if (kind != 0)
        index = static_cast<int32_t>(static_cast<uint32_t>(index) - 1u);
    if (index < 0)
        return gptr<void>(0u);
    const uint32_t vector = first + static_cast<uint32_t>(found) * 0x38u + list;
    const uint32_t begin = word(vector + 4u);
    const uint32_t finish = word(vector + 8u);
    // ((finish - begin) >> 2) * 9^-1
    const uint64_t size = sext(static_cast<uint32_t>(static_cast<int32_t>(finish - begin) >> 2) * 0x38E38E39u);
    if (!(static_cast<uint64_t>(index) < size))
        return gptr<void>(0u);
    const uint32_t element = begin + static_cast<uint32_t>(index) * 0x24u;
    const int32_t type = static_cast<int32_t>(word(element));
    if (type == 1)
    {
        const uint32_t value = word(element + 4u);
        say(kData_Str_ScriptRmb_t159, sext(static_cast<uint32_t>(static_cast<int32_t>(value) >> 16)), value & 0xFFFFu);
    }
    else if (type == 0)
        say(kData_Str_Script_t159, sext(element + 4u), 0u);
    else if (type == 3)
        say(kData_Str_ScriptNext_t159, sext(word(element + 4u)), 0u);
    return gptr<void>(element);
}
GA2_END_DISC_NS
