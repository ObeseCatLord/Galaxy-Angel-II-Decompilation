// Slot search of the Axl slot table (wave t79, gap/axl file axl_fbuf_to_axl_clutmgr): a first-fit search for a run of free
// entries in a circular table of 16 byte entries. Written as the listing's control flow (labels are the listing's addresses,
// zettai numbering) because the registers carry state across the branches. Per-disc data addresses come from
// data_addr_wave_t79.h.
#include "ga2gen.h"

#include "ga2/data_addr_wave_t79.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::at;

    // A 32 bit result (ADDU, SUBU, ADDIU, SLL, LW) as the sign extended 64 bit register.
    inline int64_t w(uint32_t v) { return static_cast<int64_t>(static_cast<int32_t>(v)); }
    inline uint32_t lo(int64_t v) { return static_cast<uint32_t>(v); }
    inline int64_t lw(int64_t address) { return w(at<uint32_t>(lo(address))); }
    inline int64_t lh(uint32_t address) { return static_cast<int64_t>(static_cast<int16_t>(at<uint16_t>(address))); }
}

// orig zettai 0x00229a58, mugen-1 0x002434b0, mugen-2 0x0022b508, eigou-1 0x002501b0, eigou-2 0x00244520; cluster C04667
// Descriptive name: first-fit search of `count` consecutive usable entries of the table at kData_Obj_7f96e8 + 0xc (16 byte
// entries whose first word is 0 or a pointer to an object whose first word has bit 16 set when the entry is taken), starting
// at index `first` (the whole 64 bit register, as the original keeps it) in the circular range of the halfwords
// +0x2008 (begin) and +0x200a (end). Entries with a nonzero pointer to an object without bit 16 are usable, as are empty
// ones; a run may not wrap. Returns the index of the first entry of the run, or -1 once more than end - begin entries have
// been stepped over. The step counter and the registers follow the listing (labels are zettai listing addresses).
int64_t Axl_FindFreeSlotRun_C04667(int64_t first, int32_t count)
{
    const uint32_t base = kData_Obj_7f96e8;
    const int64_t t6 = w(static_cast<uint32_t>(count));
    const int64_t t7 = w(base + 0xcu);
    const int64_t t8 = 0x10000;
    int64_t a2 = first;
    int64_t a1 = lh(base + 0x200au);
    int64_t a0 = lh(base + 0x2008u);
    int64_t t3 = 0;
    a1 = w(lo(a1) - lo(a0));
    int64_t t0 = w(lo(a2) << 4);
    int64_t v0, v1, a3, t1, t2, t5;

L_top: // 229a88
    v0 = w(lo(t0) + lo(t7));
    a3 = lw(v0);
L_a90:
    a0 = base;
    if (a3 == 0)
        goto L_aa8;
    v0 = lw(a3) & t8;
    if (v0 != 0)
        goto L_ac8;
L_aa8:
    v1 = lh(base + 0x200au);
    v0 = w(lo(v1) - lo(t6));
    v0 = v0 < a2 ? 1 : 0;
    if (v0 == 0)
    {
        a3 = a2; // BEQL delay slot, executed only when taken
        goto L_b38;
    }
    v0 = w(lo(v1) - lo(a2));
    a2 = lh(base + 0x2008u); // delay slot of the B to L_afc
    goto L_afc;

L_ac8: // an object with bit 16 set: step over it
    t2 = lh(base + 0x200au);
    t5 = w(base + 0xcu);
    t1 = w(lo(t2) - lo(t6));
L_ad8:
    a2 = w(lo(a2) + 1u);
    t3 = w(lo(t3) + 1u);
    t0 = w(lo(a2) << 4);
    v0 = t1 < a2 ? 1 : 0;
    a0 = w(lo(t0) + lo(t5));
    v1 = t3 < a1 ? 1 : 0; // delay slot of the BEQZ
    if (v0 == 0)
        goto L_b18;
    v0 = w(lo(t2) - lo(a2));
    a2 = lh(base + 0x2008u);
L_afc:
    t3 = w(lo(t3) + lo(v0));
    v1 = t3 < a1 ? 1 : 0;
    t0 = w(lo(a2) << 4); // delay slot of the BNEZ
    if (v1 != 0)
        goto L_top;
    return -1;

L_b18:
    if (v1 == 0)
        return -1; // the delay slot sets v0 = -1
    v0 = lw(a0);
    {
        const int64_t same = a3 == v0 ? 1 : 0;
        v0 = w(lo(t0) + lo(t7)); // delay slot of the BEQ
        if (same != 0)
            goto L_ad8;
    }
    a3 = lw(v0); // delay slot of the B to L_a90
    goto L_a90;

L_b38: // a3 = the candidate first index, scan the run
    a0 = w(lo(a3) + lo(t6));
    v0 = a3 < a0 ? 1 : 0;
    t1 = 0; // delay slot of the BEQZ
    if (v0 == 0)
        goto L_ba4;
    v0 = w(lo(t0) + lo(t7));
    v1 = lw(v0);
    if (v1 == 0)
    {
        a2 = w(lo(a2) + 1u); // BEQL delay slot, executed only when taken
        goto L_b64;
    }
    v0 = lw(v1);
    goto L_b98;
L_b60:
    a2 = w(lo(a2) + 1u);
L_b64:
    t3 = w(lo(t3) + 1u);
    v0 = w(lo(a2) << 4);
    v1 = a2 < a0 ? 1 : 0;
    v0 = w(lo(v0) + lo(t7)); // delay slot of the BEQZ
    if (v1 == 0)
        goto L_ba4;
    v1 = lw(v0);
    if (v1 == 0)
    {
        a2 = w(lo(a2) + 1u);
        goto L_b64;
    }
    if (v1 == t1)
    {
        a2 = w(lo(a2) + 1u);
        goto L_b64;
    }
    v0 = lw(v1);
L_b98:
    v0 &= t8;
    if (v0 == 0)
    {
        t1 = v1; // BEQL delay slot, executed only when taken
        goto L_b60;
    }
L_ba4:
    t0 = w(lo(a2) << 4); // delay slot of the BNE
    if (a2 != a0)
        goto L_top;
    return a3;
}
GA2_END_DISC_NS
