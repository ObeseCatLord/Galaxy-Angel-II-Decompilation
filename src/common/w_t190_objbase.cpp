// t190: the constructor and the deleting destructor of CObjBase (the RTTI class of CObjBase::vfn_2).
#include "ga2gen.h"

#include "common/w_t114_frame.h"
#include "ga2/data_addr_wave_t190.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::gptr;

namespace
{
    uint64_t sxObj190(uint32_t value) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(value))); }

    // The default handler of +0x4c (a function of the program).
#if GA2_DISC_IS(ZETTAI)
    constexpr uint32_t kDefaultHandler190 = 0x001562a8u;
#elif GA2_DISC_IS(MUGEN_1)
    constexpr uint32_t kDefaultHandler190 = 0x0015bf38u;
#elif GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kDefaultHandler190 = 0x00157d40u;
#elif GA2_DISC_IS(EIGOU_1)
    constexpr uint32_t kDefaultHandler190 = 0x0015dfa0u;
#else
    constexpr uint32_t kDefaultHandler190 = 0x0015c968u;
#endif

    void storeObjBaseVtables190(uint32_t self)
    {
        ::ga2::store<uint32_t>(self + 8u, kData_Vtbl_ObjBaseA_t190);
        ::ga2::store<uint32_t>(self + 0x24u, kData_Vtbl_ObjBaseB_t190);
        ::ga2::store<uint32_t>(self + 0x2cu, kData_Vtbl_ObjBaseC_t190);
    }
}

// orig zettai 0x001562b0, mugen-1 0x0015bf40, mugen-2 0x00157d48, eigou-1 0x0015dfa8, eigou-2 0x0015c970; cluster C01461
// Constructor: the task base of group, the vtables, the handler at +0x4c (the default one when handler is 0 as a whole
// register), arg at +0x50 and a cleared 0x100-byte area at +0x60, whose address is returned.
gptr<void> Common_ConstructObjBase_C01461(gptr<void> self, uint32_t group, uint64_t handler, uint32_t arg)
{
    const uint32_t s = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x10u, w114::kS2);
        w114::save(frame, 0x18u, w114::kRa);
        (void)Common_ConstructTaskBase_C00086(self, group, 0u);
        storeObjBaseVtables190(s);
        ::ga2::store<uint32_t>(s + 0x48u, 0u);
        ::ga2::store<uint32_t>(s + 0x4cu, handler != 0u ? static_cast<uint32_t>(handler) : kDefaultHandler190);
        ::ga2::store<uint32_t>(s + 0x50u, arg);
    }
    return Libc_memset(gptr<void>(s + 0x60u), 0, 0x100u);
}

// orig zettai 0x00156340, mugen-1 0x0015bfd0, mugen-2 0x00157dd8, eigou-1 0x0015e038, eigou-2 0x0015ca00; cluster C01462
// Deleting destructor: the vtables, the function at +0x50 (when set) called with self and flags, the task base
// destructor, and self freed when bit 0 of flags is set.
uint64_t CObjBase_vfn_1(gptr<void> self, uint64_t flags)
{
    const uint32_t s = self.addr;
    {
        ::ga2::GuestFrame frame(0x20u);
        w114::save(frame, 0x00u, w114::kS0);
        w114::save(frame, 0x08u, w114::kS1);
        w114::save(frame, 0x10u, w114::kRa);
        const uint32_t callback = ::ga2::load<uint32_t>(s + 0x50u);
        storeObjBaseVtables190(s);
        if (callback != 0u)
            ::ga2::call<void(uint64_t, uint64_t, uint64_t, uint64_t)>(callback, sxObj190(s), flags,
                                                                      sxObj190(kData_Vtbl_ObjBaseC_t190), sxObj190(callback));
        (void)CTaskBase_vfn_1(self, 0u);
    }
    if ((flags & 1u) != 0u)
        return C00060(self);
    return 0u;
}
GA2_END_DISC_NS
