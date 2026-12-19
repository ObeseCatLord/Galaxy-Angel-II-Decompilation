// Wave t127, game: CEnemyUnitModel::vfn_3 (C02333), the destructor loop over the vector of model objects at +8 / +0xc.
#include "ga2gen.h"

#include "ga2/ee.h"
#include "ga2/field.h"
#include "runtime/ga2_abi.h"

#include <cstdint>

GA2_BEGIN_DISC_NS
using ::ga2::field;
using ::ga2::gptr;

namespace
{
    uint64_t gpr(unsigned reg) { return static_cast<uint64_t>(_mm_cvtsi128_si64(::ga2::gpr128(reg))); }
    uint64_t widen(uint32_t word) { return static_cast<uint64_t>(static_cast<int64_t>(static_cast<int32_t>(word))); }
}

// orig zettai 0x0018ee00, mugen-1 0x0019c390, mugen-2 0x001908a0, eigou-1 0x001a1760, eigou-2 0x0019cf18; cluster C02333
// CEnemyUnitModel::vfn_3 (name hint of the cluster: vtable slot 3). The vector of object pointers from word +8 to word +0xc (the
// end is re-read after every object) is walked: a nonzero pointer p gets CLODModel::vfn_3(p + 4), C01795(p + 0xa4, 2) (+ 0xa0 on
// mugen-1, eigou-1 and eigou-2), CLODModel::vfn_1(p + 4, 2) and C00060(p); zero pointers are skipped. Afterwards the vector is
// "erased" with Libc_memmove(begin, end, 0) (begin = the word +8 loaded last, end = word +0xc) and word +0xc reduced by end - begin
// (the word +0xc re-read after the call); v0 is the memmove result. Frame 0x40: s0 +0x10, s1 +0x18, s2 +0x20, s3 +0x28, ra +0x30.
uint64_t CEnemyUnitModel_vfn_3(gptr<void> self)
{
#if GA2_DISC_IS(ZETTAI) || GA2_DISC_IS(MUGEN_2)
    constexpr uint32_t kC01795Offset = 0xa4u;
#else
    constexpr uint32_t kC01795Offset = 0xa0u;
#endif
    ::ga2::GuestFrame frame(0x40u);
    for (unsigned n = 0; n < 4u; ++n)
        ::ga2::store<uint64_t>(frame.addr() + 0x10u + 8u * n, gpr(16u + n));
    ::ga2::store<uint64_t>(frame.addr() + 0x30u, gpr(31u));
    const gptr<void> vector(self.addr + 4u); // s3
    uint32_t cursor = field<uint32_t>(vector, 4u); // s2
    uint32_t end = field<uint32_t>(vector, 8u);    // v0
    while (cursor != end)
    {
        const uint32_t object = field<uint32_t>(gptr<void>(cursor), 0u); // s0
        cursor += 4u;
        if (object != 0u)
        {
            const gptr<void> model(object + 4u); // s1
            CLODModel_vfn_3(model);
            C01795(gptr<void>(object + kC01795Offset), 2u);
            (void)CLODModel_vfn_1(model, 2u);
            (void)C00060(gptr<void>(object));
        }
        end = field<uint32_t>(vector, 8u);
    }
    const uint32_t begin = field<uint32_t>(vector, 4u); // s1 (the delay slot of the taken beql)
    const uint32_t last = field<uint32_t>(vector, 8u);  // s0
    const gptr<void> moved = Libc_memmove(gptr<void>(begin), gptr<const void>(last), 0u);
    field<uint32_t>(vector, 8u) = field<uint32_t>(vector, 8u) - (last - begin);
    return widen(moved.addr);
}

GA2_END_DISC_NS
