// t128, common: the deleting destructor slot (vtable slot 1) of three CReferManager instances, siblings of
// CReferManager_CSLGModelColData_vfn_1_C06320 (w_t90_refer.cpp): CReferManager<CAxo> (C06144), CReferManager<CAmt> (C06146) and
// CReferManager<CIdxReadObj> (C06318). Names are the Ghidra names of the vtable slots (RTTI class names, string common/repalloc.h).
#include "ga2gen.h"

#include "common/w_t115_vcall.h"
#include "ga2/data_addr_wave_t128.h"
#include "ga2/field.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
namespace
{
    using ::ga2::field;
    using ::ga2::gptr;

    // A 32 bit result (addiu / lw) lives sign-extended in a 64 bit register.
    uint64_t widen(uint32_t word)
    {
        return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word)));
    }

    // The common body. `clear` empties the owned objects and tree (the first callee), `release` is the node release walk, `file` is
    // the repalloc.h file string passed to C00024 with the heap object and the line 0x86. Frame 0x20: s0 +0, s1 +8, s2 +0x10, ra
    // +0x18; it is popped before the tail call of C00060.
    template <void (*clear)(gptr<void>), void (*release)(uint64_t, uint64_t), uint32_t file>
    uint64_t destroyReferManager(gptr<void> self, uint64_t flags)
    {
        {
            ::ga2::GuestFrame frame(0x20u);
            t115::spill(frame, 0x00u, 16u);
            t115::spill(frame, 0x08u, 17u);
            t115::spill(frame, 0x10u, 18u);
            t115::spill(frame, 0x18u, 31u);
            clear(self);
            // UNVERIFIED: the callee resets the tree and the count itself, so the count is 0 here and this block does not run
            if (field<uint32_t>(self, 0xCu) != 0u)
            {
                release(widen(self.addr + 4u), widen(field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 4)));
                field<uint32_t>(self, 0xCu) = 0u;
                field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 8) = field<uint32_t>(self, 8);
                field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 4) = 0u;
                field<uint32_t>(gptr<void>(field<uint32_t>(self, 8)), 0xC) = field<uint32_t>(self, 8);
            }
            (void)C00024(gptr<void>(kData_Heap_2b6420_t128), gptr<void>(field<uint32_t>(self, 8)), file, 0x86u);
        }
        if ((flags & 1u) != 0u)
            return C00060(self);
        return 0u;
    }
}

// orig zettai 0x002812d8, mugen-1 0x0029ce38, mugen-2 0x00282d98, eigou-1 0x002a9bb8, eigou-2 0x0029deb8; cluster C06144
// RTTI virtual slot 1 of CReferManager<CAxo> (Ghidra name; common/repalloc.h): the deleting destructor. The tree payloads are
// destroyed (Common_DestroyTreePayloads_C06147, which also releases and resets the tree); when the count word +0xc is still not 0
// the tree below the header node (+8) is released with Common_ReleaseTreeNodes_C06157 and reset by hand; the header node goes to
// C00024 on the default heap with the repalloc.h file string and line 0x86. Bit 0 of flags: tail call to C00060(self), whose result
// is returned; otherwise 0 (the original's v0 is the `andi` of the flag test).
uint64_t CReferManager_CAxo_vfn_1_C06144(gptr<void> self, uint64_t flags)
{
    return destroyReferManager<&Common_DestroyTreePayloads_C06147, &Common_ReleaseTreeNodes_C06157, kData_File_2d9ed0_t128>(self, flags);
}

// orig zettai 0x00281430, mugen-1 0x0029cf90, mugen-2 0x00282ef0, eigou-1 0x002a9d10, eigou-2 0x0029e010; cluster C06146
// RTTI virtual slot 1 of CReferManager<CAmt>: the same with Common_ClearTreeOfObjects_C06148 and Common_ReleaseTreeNodes_C06159.
uint64_t CReferManager_CAmt_vfn_1_C06146(gptr<void> self, uint64_t flags)
{
    return destroyReferManager<&Common_ClearTreeOfObjects_C06148, &Common_ReleaseTreeNodes_C06159, kData_File_2d9ed0_t128>(self, flags);
}

// orig zettai 0x00287120, mugen-1 0x002a3330, mugen-2 0x00288c30, eigou-1 0x002b02a0, eigou-2 0x002a43b0; cluster C06318
// RTTI virtual slot 1 of CReferManager<CIdxReadObj>: the same with Common_ClearTreeOfObjects_C06322, Common_ReleaseTreeNodes_C06333
// and the file string at the zettai address 0x2dee68.
uint64_t CReferManager_CIdxReadObj_vfn_1_C06318(gptr<void> self, uint64_t flags)
{
    return destroyReferManager<&Common_ClearTreeOfObjects_C06322, &Common_ReleaseTreeNodes_C06333, kData_File_2dee68_t128>(self, flags);
}
GA2_END_DISC_NS
