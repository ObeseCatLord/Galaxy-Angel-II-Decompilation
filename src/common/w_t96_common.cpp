// Wave t96, common library: the path entry field reader C00183, the release wrapper C00246 of the CIdxRead area, the float read of
// an enumerated CIdxRead entry C00269, the VU0 vector wrap C00756, the tail forwarder C00772 and the sound source control setter
// C00877. Names are descriptive except where the class name (RTTI vtable slot, db/clusters.tsv) gives them. Every per-disc number
// comes from the listing of that disc (the data header is db/wave/t96.data.tsv).
#include "ga2gen.h"

#include "ga2/data_addr_wave_t96.h"
#include "ga2/field.h"
#include "ga2/guest.h"
#include "ga2/types/CIdxRead.h"
#include "ga2/vu0.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;
using ::ga2::types::CIdxRead;

// orig zettai 0x10ae10, mugen-1 0x10ae70, mugen-2 0x10ae90, eigou-1 0x10ae70, eigou-2 0x10ae70; cluster C00183
// descriptive name (sibling of Common_GetPathEntryInfo_C00184): looks the path up with Common_FindPathEntry and, when found, stores the
// entry's word +0xc at *outFirst, then its word +0x10 at *outSecond (each loaded right before its store, so aliasing pointers see the
// first store), and returns the entry's word +8 (loaded last). Returns 0 and writes nothing when the path is not found.
uint32_t Common_GetPathEntryFields_C00183(gptr<const char> path, gptr<uint32_t> outFirst, gptr<uint32_t> outSecond)
{
    const gptr<void> entry = Common_FindPathEntry(path);
    if (entry.addr == 0u)
        return 0u;
    field<uint32_t>(outFirst, 0) = field<uint32_t>(entry, 0xC);
    field<uint32_t>(outSecond, 0) = field<uint32_t>(entry, 0x10);
    return field<uint32_t>(entry, 8);
}

// orig zettai 0x10f9a8, mugen-1 0x10fa10, mugen-2 0x10fa28, eigou-1 0x10fa10, eigou-2 0x10fa10; cluster C00246
// descriptive name (anchor common/cidxread.cpp): deleting destructor shape: releases the three buffers of self through
// Common_ReleaseThreeBuffers_C00249, then releases self itself through C00060 (a tail call) when bit 0 of flags (a whole register,
// andi 1) is set. v0 is not defined on the other path.
void Common_ReleaseThreeBuffersAndMaybeFree_C00246(gptr<void> self, uint64_t flags)
{
    Common_ReleaseThreeBuffers_C00249(self);
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}

// orig zettai 0x110748, mugen-1 0x1107b0, mugen-2 0x1107c8, eigou-1 0x1107b0, eigou-2 0x1107b0; cluster C00269
// descriptive name (sibling of CIdxRead_GetFloatFromKey_C00267): the value text of entry `index` of the selected section
// (CIdxRead::EnumEntry with outId / outKey passed on and a null default) parsed with strtod (end pointer null) and narrowed to float
// by __truncdfsf2; def (kept in f20 by the original) when the entry has no value text.
float CIdxRead_GetFloatFromEnumEntry_C00269(gptr<CIdxRead> self, int32_t index, gptr<int32_t> outId, gptr<gptr<const char>> outKey,
                                            float def)
{
    const gptr<const char> value = CIdxRead_EnumEntry(self, index, outId, outKey, gptr<const char>(0u));
    if (value.addr == 0u)
        return def;
    return Libgcc_truncdfsf2(Libc_strtod(value, gptr<uint32_t>(0u)));
}

// orig zettai 0x12bbc8, mugen-1 0x12c440, mugen-2 0x12c288, eigou-1 0x12c5a0, eigou-2 0x12c440; cluster C00756
// descriptive name: VU0 macro mode. The 16 byte constant block kData_Consts_2dbd10_t96 is vf4 (x, y, z, w; copied to the frame by two
// doubleword loads, the stack copy is dead). The vector at v (xyz) is reduced to r = v - w * (float(int((v + y) * z + x)) - x), its w lane
// kept, and stored back. vf4 .. vf7 are left as the original leaves them.
void Common_WrapVectorXYZ_C00756(gptr<void> v)
{
    namespace vu = ::ga2::vu0;
    const uint64_t high = ::ga2::load<uint64_t>(kData_Consts_2dbd10_t96 + 8u);
    const uint64_t low = ::ga2::load<uint64_t>(kData_Consts_2dbd10_t96);
    const vu::Vec vf4 = vu::qmtc2(_mm_set_epi64x(static_cast<long long>(high), static_cast<long long>(low)));
    vu::Vec vf5 = vu::lqc2(v.addr);
    vu::Vec vf6 = vu::reg(6);
    vu::Vec vf7 = vu::reg(7);
    vf7 = vu::add<vu::XYZ>(vf7, vf5, vu::bc<vu::y>(vf4));
    vf7 = vu::mul<vu::XYZ>(vf7, vf7, vu::bc<vu::z>(vf4));
    vf7 = vu::add<vu::XYZ>(vf7, vf7, vu::bc<vu::x>(vf4));
    vf6 = vu::ftoi<vu::XYZ, 0>(vf6, vf7);
    vf6 = vu::itof<vu::XYZ, 0>(vf6, vf6);
    vf6 = vu::sub<vu::XYZ>(vf6, vf6, vu::bc<vu::x>(vf4));
    vf6 = vu::mul<vu::XYZ>(vf6, vf6, vu::bc<vu::w>(vf4));
    vf5 = vu::sub<vu::XYZ>(vf5, vf5, vf6);
    vu::sqc2(v.addr, vf5);
    vu::set(4, vf4);
    vu::set(5, vf5);
    vu::set(6, vf6);
    vu::set(7, vf7);
}

// orig zettai 0x12c868, mugen-1 0x12d0e0, mugen-2 0x12cf28, eigou-1 0x12d240, eigou-2 0x12d0e0; cluster C00772
// descriptive name: forwards self to Common_InitIdentityMatrixAndClear_C00774 (the original saves ra, restores it and jumps there).
void Common_ForwardInitIdentityMatrix_C00772(gptr<void> self)
{
    Common_InitIdentityMatrixAndClear_C00774(self);
}

// orig zettai 0x131a88, mugen-1 0x132400, mugen-2 0x132148, eigou-1 0x132560, eigou-2 0x132400; cluster C00877
// CSpaceSoundSourceControlKeep2::vfn_7 (RTTI vtable slot, db/clusters.tsv): stores the float values (f12 ..) twice, at +0xb0 .. and at
// +0x70 .. (zettai and mugen-2: four values at +0xa0 .. +0xac and +0x70 .. +0x7c; the other discs five values, the fifth at +0xc0 and
// +0x80, taken from f16, which the zettai and mugen-2 code does not read), then sets bit 0 of the flag word +0x14 when `flag` (a whole
// register) is not zero and clears it otherwise.
void CSpaceSoundSourceControlKeep2_vfn_7(gptr<void> self, uint64_t flag, float a, float b, float c, float d, float e)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    (void)e;
    field<float>(self, 0xA0) = a;
    field<float>(self, 0xA4) = b;
    field<float>(self, 0xA8) = c;
    field<float>(self, 0xAC) = d;
    field<float>(self, 0x70) = a;
    field<float>(self, 0x74) = b;
    field<float>(self, 0x78) = c;
    field<float>(self, 0x7C) = d;
#else
    field<float>(self, 0xB0) = a;
    field<float>(self, 0xB4) = b;
    field<float>(self, 0xB8) = c;
    field<float>(self, 0xBC) = d;
    field<float>(self, 0xC0) = e;
    field<float>(self, 0x70) = a;
    field<float>(self, 0x74) = b;
    field<float>(self, 0x78) = c;
    field<float>(self, 0x7C) = d;
    field<float>(self, 0x80) = e;
#endif
    const uint32_t flags = field<uint32_t>(self, 0x14);
    field<uint32_t>(self, 0x14) = flag != 0u ? (flags | 1u) : (flags & 0xFFFFFFFEu);
}
GA2_END_DISC_NS
