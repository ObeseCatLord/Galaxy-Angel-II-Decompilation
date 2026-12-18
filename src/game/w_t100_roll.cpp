// t100, game: the staff roll text loader C04190 (the cluster file name is thumbnail_to_staffroll; the vector inserts it calls are
// named RollText). Names are descriptive (no symbols); every per-disc number comes from the disc's listing (only data addresses and
// call targets differ).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t100b.h"
#include "ga2/field.h"
#include "ga2/guest.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;
    using ::ga2::gptr;

    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }

    // The line step the listing repeats three times: from the first CR or LF at or after p (a NUL first gives 0) over every CR and LF
    // to the first other character (a NUL there gives 0). Returns that address, or 0.
    uint32_t nextLine(uint32_t p)
    {
        for (;;)
        {
            const int8_t c = at<int8_t>(p);
            if (c == 0)
                return 0u;
            if (c == 0xD || c == 0xA)
                break;
            p = p + 1u;
        }
        for (;;)
        {
            const int8_t c = at<int8_t>(p);
            if (c == 0)
                return 0u;
            if (c != 0xD && c != 0xA)
                return p;
            p = p + 1u;
        }
    }

    // The loops `v += 0x2a` until the end of the range, which the original runs over the elements it drops (nothing to destroy).
    void skipElements(uint32_t begin, uint32_t end)
    {
        uint32_t v = begin;
        if (v != end)
        {
            do
            {
                v = v + 0x2Au;
            } while (v != end);
        }
    }

    void releaseBuffer(uint32_t buffer)
    {
        (void)C00024(gptr<void>(kData_Heap_C00077), gptr<void>(buffer), kData_Str_File_C04190, 0x86u);
    }
}

// orig zettai 0x00205128, mugen-1 0x0021e858, mugen-2 0x00206bd0, eigou-1 0x0022b510, eigou-2 0x0021f8c8; cluster C04190
// descriptive name: loads a text of `[n]` section headers and record lines into the vector `self` of 0x10 byte section records (begin
// +4, end +8; each record holds a vector of 0x2a byte entries: begin +4, end +8). Pass 1 walks the lines: every section header
// (Game_FindSectionName_C04185) whose number (Libc_strtoul, base 10) is at most 0x7ffffffe is copied into a local name buffer (at most
// 0x1f bytes) and raises the highest number seen. The section vector is then resized to that number + 1: records dropped by a shrink
// release their entry buffers (C00024, line 0x86), a growth inserts copies of an empty record (Game_VectorFillInsertRollText_C06641;
// the record's word +0 is the stack word the listing never initialises). Pass 2 walks the lines again: a section header resizes the
// entry vector of its section to the number of record lines behind it (Game_CountScriptRecords_C04189; a shrink only moves the end
// pointer, a growth inserts copies of a zeroed entry through Game_VectorFillInsert42_C06643) and restarts the entry index; every
// other line is parsed (Game_ParseScriptRecord_C04188) into the entry of the current section at that index, which is counted when the
// parse succeeds. Nothing is returned (v0 is a scratch value).
// UNVERIFIED: the loops over dropped elements never run on a consistent vector.
void Game_ParseRollTextSections_C04190(gptr<void> self, gptr<char> text)
{
    ::ga2::GuestFrame frame(0xE0u);
    const uint32_t sp = frame.addr();
    const gptr<void> heap(kData_Heap_C00077);
    const uint32_t s4 = self.addr;
    const uint32_t fp = text.addr;

    // pass 1: the highest section number
    int32_t highest = -1; // s1
    uint32_t s2 = fp;
    do
    {
        const gptr<const char> name = Game_FindSectionName_C04185(gptr<const char>(s2), gptr<int32_t>(sp));
        if (name.addr != 0u)
        {
            const uint64_t value = Libc_strtoul(name, gptr<gptr<const char>>(sp + 4u), 10);
            if (!(0x7FFFFFFEull < value))
            {
                const int32_t length = at<int32_t>(sp);
                const int32_t number = static_cast<int32_t>(value);
                const uint32_t copy = length < 0x20 ? static_cast<uint32_t>(length) : 0x1Fu;
                if (!(number < highest)) // movz in the delay slot of the call
                    highest = number;
                (void)Libc_strncpy(gptr<char>(sp + 0x10u), name, copy);
            }
        }
        s2 = nextLine(s2);
    } while (s2 != 0u);

    // the section vector becomes highest + 1 records long
    uint32_t end = at<uint32_t>(s4 + 8u); // s2 in the original
    const uint32_t wanted = static_cast<uint32_t>(highest) + 1u;
    uint32_t begin = at<uint32_t>(s4 + 4u);
    const uint32_t temporary = sp + 0x30u; // s7
    at<uint32_t>(sp + 0x34u) = 0u;
    at<uint32_t>(sp + 0x38u) = 0u;
    const uint32_t size = static_cast<uint32_t>(static_cast<int32_t>(end - begin) >> 4);
    at<uint32_t>(sp + 0x3Cu) = 0u;
    if (widen(wanted) < widen(size))
    {
        const uint32_t cut = begin + (wanted << 4); // s1
        at<uint32_t>(sp + 0x50u) = cut;
        uint32_t last = end; // a1
        if (cut != end)
        {
            uint32_t record = cut;
            do
            {
                const uint32_t nestedBegin = at<uint32_t>(record + 4u);
                at<uint32_t>(sp + 0x54u) = nestedBegin;
                skipElements(nestedBegin, at<uint32_t>(record + 8u));
                const uint32_t buffer = at<uint32_t>(record + 4u);
                if (buffer != 0u)
                    releaseBuffer(buffer);
                record = record + 0x10u;
            } while (record != end);
            last = at<uint32_t>(s4 + 8u);
        }
        at<uint32_t>(s4 + 8u) = last - (end - cut);
    }
    else
    {
        Game_VectorFillInsertRollText_C06641(self, widen(end), widen(wanted - size), gptr<const void>(temporary));
    }
    // the empty record the growth copied is destroyed
    {
        const uint32_t nestedBegin = at<uint32_t>(sp + 0x34u);
        at<uint32_t>(sp + 0x54u) = nestedBegin;
        skipElements(nestedBegin, at<uint32_t>(sp + 0x38u));
        const uint32_t buffer = at<uint32_t>(temporary + 4u);
        if (buffer != 0u)
            releaseBuffer(buffer);
    }
    at<uint32_t>(sp + 0x58u) = 0u;

    // pass 2: the records of every section
    s2 = fp;
    int32_t section = -1; // s5
    uint32_t index = 0u;  // s1
    for (;;)
    {
        const gptr<const char> name = Game_FindSectionName_C04185(gptr<const char>(s2), gptr<int32_t>(sp));
        if (name.addr != 0u)
        {
            const uint64_t value = Libc_strtoul(name, gptr<gptr<const char>>(sp + 4u), 10);
            if (!(0x7FFFFFFEull < value))
            {
                section = static_cast<int32_t>(value);
                const uint32_t following = nextLine(s2);
                const int32_t count = Game_CountScriptRecords_C04189(gptr<char>(following));
                const uint32_t record = at<uint32_t>(s4 + 4u) + (static_cast<uint32_t>(section) << 4);
                (void)Libc_memset(gptr<void>(sp + 0x60u), 0, 0x2Au);
                const uint32_t entriesEnd = at<uint32_t>(record + 8u);          // a1
                const uint32_t entriesBegin = at<uint32_t>(record + 4u);        // a2
                const uint32_t entries = static_cast<uint32_t>(static_cast<int32_t>(entriesEnd - entriesBegin) >> 1) * 0x3CF3CF3Du;
                if (!(widen(static_cast<uint32_t>(count)) < widen(entries)))
                {
                    Game_VectorFillInsert42_C06643(gptr<void>(record), widen(entriesEnd), widen(static_cast<uint32_t>(count) - entries),
                                                    gptr<const void>(sp + 0x60u));
                }
                else
                {
                    const uint32_t cut = entriesBegin + static_cast<uint32_t>(count) * 0x2Au;
                    at<uint32_t>(sp + 0x54u) = cut;
                    skipElements(cut, entriesEnd);
                    at<uint32_t>(record + 8u) = at<uint32_t>(record + 8u) - (entriesEnd - cut);
                }
                at<uint32_t>(sp + 0x58u) = 0u;
                index = 0u;
            }
        }
        else if (section >= 0)
        {
            const uint32_t record = at<uint32_t>(s4 + 4u) + (static_cast<uint32_t>(section) << 4);
            const uint32_t entry = at<uint32_t>(record + 4u) + index * 0x2Au;
            if (Game_ParseScriptRecord_C04188(gptr<char>(s2), gptr<void>(entry), gptr<int32_t>(sp + 0x58u)) != 0)
                index = index + 1u;
        }
        s2 = nextLine(s2);
        if (s2 == 0u)
            return;
    }
}
GA2_END_DISC_NS
