// t242: a destructor of the movie manager, one of a sound object of the first two discs and the type_info initializer of
// CAtomicObj.
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t242.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;
using ::ga2::load;
using ::ga2::store;

// orig zettai 0x0011a168, mugen-1 0x0011a2c0, mugen-2 0x0011a1e8, eigou-1 0x0011a2c0, eigou-2 0x0011a2c0; cluster C00472
// CMovieManager::vfn_1 (vtable name), the destructor: the class table stored, the movie request released (C00469), the
// word +4 freed (C00060) and, with bit 0 of the flags, the object (tail call, its result). Else the result of the first
// C00060. Frame 0x20: s0 +0, s1 +8, ra +0x10.
uint64_t CMovieManager_vfn_1(gptr<void> self, uint64_t flags)
{
    uint64_t released = 0u;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        store<uint32_t>(self.addr, kData_Vtbl_CMovieManager_t242);
        Common_ReleaseMovieRequest_C00469(self);
        released = C00060(gptr<void>(load<uint32_t>(self.addr + 4u)));
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return released;
}

#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
// orig zettai 0x00132658, mugen-2 0x00132d18; cluster C06714
// The destructor of an object with a voice slot at +0x20: the slot destroyed (C00830), C00910 on the object and, with
// bit 0 of the flags, the object freed (tail call). Frame 0x20: s0 +0, s1 +8, ra +0x10.
void Common_DestroyVoiceHolder_C06714(gptr<void> self, uint64_t flags)
{
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x0u, w114::kS0);
        w114::save(frame, 0x8u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        (void)Game_DestroyVoiceSlot_C00830(gptr<void>(self.addr + 0x20u), 0u);
        C00910(self, 0u);
    }
    if ((flags & 1u) != 0u)
        (void)C00060(self);
}
#endif

// orig zettai 0x00283a78, mugen-1 0x0029f5d8, mugen-2 0x00285538, eigou-1 0x002ac358, eigou-2 0x002a0658; cluster C06182
// __tf10CAtomicObj: when the type_info object is not set up, the parent's (__tf8CDrawObj, C06139) first, then
// __si_type_info with the name and the parent; returns the object. Frame 0x10: s0 +0, ra +8. The two accessors behind it
// in the cluster's range are not referenced.
gptr<void> __tf10CAtomicObj_C06182()
{
    ::ga2::GuestFrame frame(0x10u);
    w114::save(frame, 0x0u, w114::kS0);
    w114::save(frame, 0x8u, w114::kRa);
    const uint32_t object = kData_Obj_AtomicObjTypeInfo_t242;
    if (load<uint32_t>(object) == 0u)
    {
        (void)Common_DrawObjTypeInfo();
        (void)Abi_SiTypeInfoInitialize(object, kData_Str_AtomicObjTypeName_t242, kData_Obj_DrawObjTypeInfo_t242);
    }
    return gptr<void>(object);
}
GA2_END_DISC_NS
