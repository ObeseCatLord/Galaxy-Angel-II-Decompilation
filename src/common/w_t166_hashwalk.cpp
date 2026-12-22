// Wave t166, common: the walk over the chained table of asn/st.c (string of the eigou/mugen-1 copy). Table: +4 bucket
// count, +8 entry count, +0xc bucket array; entry: +4 and +8 the two words the callback gets, +0xc next.
#include "ga2gen.h"

#include "common/w_t114_frame.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    uint32_t word166h(uint32_t at) { return ::ga2::load<uint32_t>(at); }

    // callback(word +4, word +8, user, 0) for every entry. Its whole v0: 0 = go on, 1 = stop, 2 = unlink and free the
    // entry, 3 = go on after checking that the entry is still in its bucket (else callback(0, 0, user, 1) and stop);
    // any other value calls it again for the same entry.
    void walkTable166(uint32_t table, uint32_t callback, uint64_t user)
    {
        using ::ga2::gptr;
        ::ga2::GuestFrame frame(0x50u);
        w114::save(frame, 0x08, w114::kS1);
        w114::save(frame, 0x20, w114::kS4);
        w114::save(frame, 0x28, w114::kS5);
        w114::save(frame, 0x30, 22u); // s6
        w114::save(frame, 0x00, w114::kS0);
        w114::save(frame, 0x10, w114::kS2);
        w114::save(frame, 0x18, w114::kS3);
        w114::save(frame, 0x38, 23u); // s7
        w114::save(frame, 0x40, 30u); // fp
        w114::save(frame, 0x48, w114::kRa);

        int32_t count = static_cast<int32_t>(word166h(table + 4u));
        if (count <= 0)
            return;
        int32_t bucket = 0;
        do
        {
            const uint32_t offset = static_cast<uint32_t>(bucket) << 2;
            uint32_t entry = word166h(word166h(table + 0xcu) + offset);
            uint32_t previous = 0u;
            if (entry != 0u)
            {
                while (entry != 0u)
                {
                    const uint64_t verdict = ::ga2::call<uint64_t(uint32_t, uint32_t, uint64_t, uint32_t)>(
                        callback, word166h(entry + 4u), word166h(entry + 8u), user, 0u);
                    if (verdict == 1u)
                        return;
                    bool advance = verdict == 0u;
                    if (verdict == 2u)
                    {
                        if (previous == 0u)
                        {
                            const uint32_t array = word166h(table + 0xcu);
                            const uint32_t next = word166h(entry + 0xcu);
                            ::ga2::store<uint32_t>(array + offset, next);
                        }
                        else
                            ::ga2::store<uint32_t>(previous + 0xcu, word166h(entry + 0xcu));
                        const uint32_t dead = entry;
                        entry = word166h(entry + 0xcu);
                        (void)Asn_FreeBlock_C04487(gptr<void>(dead));
                        ::ga2::store<uint32_t>(table + 8u, word166h(table + 8u) - 1u);
                    }
                    else if (verdict == 3u)
                    {
                        uint32_t found = 0u;
                        if (bucket < static_cast<int32_t>(word166h(table + 4u)))
                        {
                            found = word166h(word166h(table + 0xcu) + offset);
                            while (found != 0u && found != entry)
                                found = word166h(found + 0xcu);
                        }
                        if (found == 0u)
                        {
                            (void)::ga2::call<uint64_t(uint32_t, uint32_t, uint64_t, uint32_t)>(callback, 0u, 0u, user, 1u);
                            return;
                        }
                        advance = true;
                    }
                    if (advance)
                    {
                        previous = entry;
                        entry = word166h(entry + 0xcu);
                    }
                }
                count = static_cast<int32_t>(word166h(table + 4u));
            }
            ++bucket;
        } while (bucket < count);
    }
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x0021b948, mugen-2 0x0021d3f8; cluster C07240
// descriptive name: the table walk (no file and line arguments at the release).
void Asn_ForEachEntry_C07240(::ga2::gptr<void> table, uint32_t callback, uint64_t user)
{
    walkTable166(table.addr, callback, user);
}
#else
// orig mugen-1 0x00235408, eigou-1 0x00242108, eigou-2 0x00236478; cluster C04471
// descriptive name (string asn/st.c): the table walk. The original passes "asn/st.c" and 0x209 to the release, which
// Asn_FreeBlock_C04487 does not read (it loads its own file and line).
void Asn_ForEachEntry_C04471(::ga2::gptr<void> table, uint32_t callback, uint64_t user)
{
    walkTable166(table.addr, callback, user);
}
#endif
GA2_END_DISC_NS
